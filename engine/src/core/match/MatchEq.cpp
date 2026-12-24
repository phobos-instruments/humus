// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <functional>

#include "core/match/MatchPlan.h"
#include "hum/dsp/Biquad.h"

namespace hum::match {

namespace {

constexpr double kModelRate = 48000.0;
constexpr double kShapeDb = 6.0;
constexpr double kSmallestBellDb = 0.5;
constexpr double kBellLowHz = 60.0;
constexpr double kBellHighHz = 12000.0;

double magnitudeDb(const Biquad& q, double hz) {
    const double w = 2.0 * kPi * hz / kModelRate;
    const double c1 = std::cos(w), c2 = std::cos(2.0 * w), s1 = std::sin(w), s2 = std::sin(2.0 * w);
    const double numRe = q.b0 + q.b1 * c1 + q.b2 * c2, numIm = q.b1 * s1 + q.b2 * s2;
    const double denRe = 1.0 + q.a1 * c1 + q.a2 * c2, denIm = q.a1 * s1 + q.a2 * s2;
    return 10.0 * std::log10((numRe * numRe + numIm * numIm) / (denRe * denRe + denIm * denIm));
}

double lowShelfDb(double cornerHz, double gainDb, double hz) {
    Biquad q;
    q.setLowShelf(kModelRate, cornerHz, gainDb);
    return magnitudeDb(q, hz);
}

double highShelfDb(double cornerHz, double gainDb, double hz) {
    Biquad q;
    q.setHighShelf(kModelRate, cornerHz, gainDb);
    return magnitudeDb(q, hz);
}

double bellDb(double centerHz, double bandwidthHz, double gainDb, double hz) {
    Biquad q;
    q.setPeaking(kModelRate, centerHz, centerHz / bandwidthHz, gainDb);
    return magnitudeDb(q, hz);
}

double bandwidthFor(double centerHz, double octaves) {
    const double r = std::pow(2.0, octaves);
    const double q = std::sqrt(r) / (r - 1.0);
    return std::clamp(centerHz / q, 20.0, 2000.0);
}

using Shape = std::function<double(double gainDb, double hz)>;

double bestGain(const Shape& shape, const std::vector<double>& centers, const std::vector<double>& target, double maxDb) {
    double dot = 0.0, norm = 0.0;
    for (std::size_t b = 0; b < centers.size(); ++b) {
        const double s = shape(kShapeDb, centers[b]) / kShapeDb;
        dot += target[b] * s;
        norm += s * s;
    }
    return norm > 0.0 ? std::clamp(dot / norm, -maxDb, maxDb) : 0.0;
}

double errorOf(const Shape& shape, double gainDb, const std::vector<double>& centers, const std::vector<double>& target) {
    double sum = 0.0;
    for (std::size_t b = 0; b < centers.size(); ++b) {
        const double e = target[b] - shape(gainDb, centers[b]);
        sum += e * e;
    }
    return sum;
}

std::vector<double> minus(const std::vector<double>& target, const Shape& shape, double gainDb,
                          const std::vector<double>& centers) {
    std::vector<double> out(target);
    for (std::size_t b = 0; b < centers.size(); ++b) out[b] -= shape(gainDb, centers[b]);
    return out;
}

struct Bell {
    double hz = 0.0, bandwidthHz = 0.0, db = 0.0;
};

Bell fitBell(const std::vector<double>& centers, const std::vector<double>& residual, double maxDb, double avoidHz) {
    Bell best;
    double bestError = errorOf([](double, double) { return 0.0; }, 0.0, centers, residual);
    for (double hz : centers) {
        if (hz < kBellLowHz || hz > kBellHighHz) continue;
        if (avoidHz > 0.0 && std::fabs(std::log2(hz / avoidHz)) < 1.0) continue;
        for (double octaves : {0.5, 1.0, 2.0}) {
            const double bw = bandwidthFor(hz, octaves);
            const Shape shape = [hz, bw](double g, double f) { return bellDb(hz, bw, g, f); };
            const double gain = bestGain(shape, centers, residual, maxDb);
            const double error = errorOf(shape, gain, centers, residual);
            if (std::fabs(gain) >= kSmallestBellDb && error < bestError) {
                bestError = error;
                best = {hz, bw, gain};
            }
        }
    }
    return best;
}

}

double eqResponseDb(const EqMove& eq, double hz) {
    return lowShelfDb(eq.lowHz, eq.lowDb, hz) + bellDb(eq.bell1Hz, eq.bell1BandwidthHz, eq.bell1Db, hz)
           + bellDb(eq.bell2Hz, eq.bell2BandwidthHz, eq.bell2Db, hz) + highShelfDb(eq.highHz, eq.highDb, hz);
}

EqMove fitEq(const std::vector<double>& centers, const std::vector<double>& target, double maxDb) {
    EqMove best;
    double bestError = -1.0;
    for (double lowHz : {80.0, 120.0, 200.0}) {
        for (double highHz : {4000.0, 6000.0, 9000.0}) {
            const Shape low = [lowHz](double g, double f) { return lowShelfDb(lowHz, g, f); };
            const Shape high = [highHz](double g, double f) { return highShelfDb(highHz, g, f); };
            const double lowDb = bestGain(low, centers, target, maxDb);
            const auto afterLow = minus(target, low, lowDb, centers);
            const double highDb = bestGain(high, centers, afterLow, maxDb);
            const double error = errorOf(high, highDb, centers, afterLow);
            if (bestError < 0.0 || error < bestError) {
                bestError = error;
                best.lowHz = lowHz;
                best.lowDb = lowDb;
                best.highHz = highHz;
                best.highDb = highDb;
            }
        }
    }
    auto residual = minus(target, [&](double g, double f) { return lowShelfDb(best.lowHz, g, f); }, best.lowDb, centers);
    residual = minus(residual, [&](double g, double f) { return highShelfDb(best.highHz, g, f); }, best.highDb, centers);

    const Bell first = fitBell(centers, residual, maxDb, 0.0);
    if (first.db != 0.0) {
        best.bell1Hz = first.hz;
        best.bell1BandwidthHz = first.bandwidthHz;
        best.bell1Db = first.db;
        residual = minus(residual, [&](double g, double f) { return bellDb(first.hz, first.bandwidthHz, g, f); },
                         first.db, centers);
    }
    const Bell second = fitBell(centers, residual, maxDb, first.db != 0.0 ? first.hz : 0.0);
    if (second.db != 0.0) {
        best.bell2Hz = second.hz;
        best.bell2BandwidthHz = second.bandwidthHz;
        best.bell2Db = second.db;
    }
    return best;
}

}
