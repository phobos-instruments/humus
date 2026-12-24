// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "core/match/Loudness.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

#include "hum/dsp/Biquad.h"

namespace hum::match {

namespace {

constexpr double kBlockOffset = -0.691;
constexpr std::size_t kHopsPerBlock = 4;
constexpr std::size_t kHopsPerShortTerm = 30;
constexpr double kRelativeGateLu = -10.0;
constexpr double kRangeGateLu = -20.0;
constexpr double kKWeightShelfQ = 7.071752369554196e-1;

struct KWeighting {
    Biquad shelf, highPass;

    explicit KWeighting(double sampleRate) {
        const double shelfK = std::tan(kPi * 1681.974450955533 / sampleRate);
        const double shelfQ = kKWeightShelfQ;
        const double vh = std::pow(10.0, 3.999843853973347 / 20.0);
        const double vb = std::pow(vh, 0.4996667741545416);
        const double shelfA0 = 1.0 + shelfK / shelfQ + shelfK * shelfK;
        shelf.b0 = (vh + vb * shelfK / shelfQ + shelfK * shelfK) / shelfA0;
        shelf.b1 = 2.0 * (shelfK * shelfK - vh) / shelfA0;
        shelf.b2 = (vh - vb * shelfK / shelfQ + shelfK * shelfK) / shelfA0;
        shelf.a1 = 2.0 * (shelfK * shelfK - 1.0) / shelfA0;
        shelf.a2 = (1.0 - shelfK / shelfQ + shelfK * shelfK) / shelfA0;

        const double hpK = std::tan(kPi * 38.13547087602444 / sampleRate);
        const double hpQ = 0.5003270373238773;
        const double hpA0 = 1.0 + hpK / hpQ + hpK * hpK;
        highPass.b0 = 1.0;
        highPass.b1 = -2.0;
        highPass.b2 = 1.0;
        highPass.a1 = 2.0 * (hpK * hpK - 1.0) / hpA0;
        highPass.a2 = (1.0 - hpK / hpQ + hpK * hpK) / hpA0;
    }

    double weighted(float in) { return highPass.process(shelf.process(in)); }
};

double lufsOf(double meanSquare) {
    return meanSquare > 0.0 ? kBlockOffset + 10.0 * std::log10(meanSquare) : -200.0;
}

std::vector<double> hopPowers(const float* left, const float* right, std::size_t frames, double sampleRate,
                              double& peak) {
    const std::size_t hop = std::max<std::size_t>(1, (std::size_t) std::lround(sampleRate * 0.1));
    KWeighting kl(sampleRate), kr(sampleRate);
    std::vector<double> powers;
    powers.reserve(frames / hop + 1);
    double sum = 0.0;
    std::size_t inHop = 0;
    for (std::size_t i = 0; i < frames; ++i) {
        peak = std::max(peak, (double) std::max(std::fabs(left[i]), std::fabs(right[i])));
        const double l = kl.weighted(left[i]), r = kr.weighted(right[i]);
        sum += l * l + r * r;
        if (++inHop == hop) {
            powers.push_back(sum / (double) hop);
            sum = 0.0;
            inHop = 0;
        }
    }
    return powers;
}

std::vector<double> windowPowers(const std::vector<double>& hops, std::size_t width) {
    std::vector<double> out;
    if (hops.size() < width) return out;
    double sum = 0.0;
    for (std::size_t i = 0; i < hops.size(); ++i) {
        sum += hops[i];
        if (i >= width) sum -= hops[i - width];
        if (i + 1 >= width) out.push_back(sum / (double) width);
    }
    return out;
}

std::vector<double> aboveAbsoluteGate(const std::vector<double>& powers) {
    std::vector<double> kept;
    for (double p : powers)
        if (lufsOf(p) > kSilentLufs) kept.push_back(p);
    return kept;
}

double meanOf(const std::vector<double>& values) {
    double sum = 0.0;
    for (double v : values) sum += v;
    return values.empty() ? 0.0 : sum / (double) values.size();
}

double percentile(std::vector<double> values, double fraction) {
    std::sort(values.begin(), values.end());
    const auto at = (std::size_t) std::lround(fraction * (double) (values.size() - 1));
    return values[at];
}

}

LoudnessReading measureLoudness(const float* left, const float* right, std::size_t frames, double sampleRate) {
    LoudnessReading out;
    if (left == nullptr || right == nullptr || frames == 0 || sampleRate <= 0.0) return out;
    double peak = 0.0;
    const auto hops = hopPowers(left, right, frames, sampleRate, peak);
    out.peakDb = peak > 0.0 ? 20.0 * std::log10(peak) : -120.0;

    const auto blocks = aboveAbsoluteGate(windowPowers(hops, kHopsPerBlock));
    if (!blocks.empty()) {
        const double gate = lufsOf(meanOf(blocks)) + kRelativeGateLu;
        std::vector<double> gated;
        for (double p : blocks)
            if (lufsOf(p) > gate) gated.push_back(p);
        out.integratedLufs = std::max(kSilentLufs, lufsOf(meanOf(gated)));
    }

    const auto shortTerm = aboveAbsoluteGate(windowPowers(hops, kHopsPerShortTerm));
    if (!shortTerm.empty()) {
        const double gate = lufsOf(meanOf(shortTerm)) + kRangeGateLu;
        std::vector<double> loudness;
        for (double p : shortTerm)
            if (lufsOf(p) > gate) loudness.push_back(lufsOf(p));
        if (!loudness.empty()) {
            out.rangeLu = percentile(loudness, 0.95) - percentile(loudness, 0.10);
            out.shortTermHighLufs = percentile(loudness, 0.95);
        }
    }
    return out;
}

}
