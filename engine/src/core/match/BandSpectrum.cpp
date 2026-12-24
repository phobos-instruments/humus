// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "core/match/BandSpectrum.h"

#include <algorithm>
#include <cmath>
#include <cstddef>

#include "hum/dsp/FftFrame.h"

namespace hum::match {

namespace {

constexpr int kFrameSize = 8192;
constexpr int kHop = kFrameSize / 2;
constexpr double kEdge = 1.122462048309373;

double toDb(double energy) { return energy > 0.0 ? std::max(kQuietBandDb, 10.0 * std::log10(energy)) : kQuietBandDb; }

std::vector<double> bandEnergies(const std::vector<double>& binEnergy, double binHz) {
    const auto& centers = thirdOctaveCenters();
    std::vector<double> out(centers.size(), 0.0);
    for (std::size_t b = 0; b < centers.size(); ++b) {
        const double lo = centers[b] / kEdge, hi = centers[b] * kEdge;
        int counted = 0;
        for (std::size_t k = 1; k < binEnergy.size(); ++k) {
            const double hz = (double) k * binHz;
            if (hz < lo || hz >= hi) continue;
            out[b] += binEnergy[k];
            ++counted;
        }
        if (counted == 0) {
            const auto k = std::min(binEnergy.size() - 1, (std::size_t) std::lround(centers[b] / binHz));
            out[b] = binEnergy[k];
        }
    }
    return out;
}

}

const std::vector<double>& thirdOctaveCenters() {
    static const std::vector<double> centers{31.5, 40,   50,   63,   80,   100,  125,  160,   200,   250,
                                             315,  400,  500,  630,  800,  1000, 1250, 1600,  2000,  2500,
                                             3150, 4000, 5000, 6300, 8000, 10000, 12500, 16000};
    return centers;
}

BandSpectrum measureSpectrum(const float* left, const float* right, std::size_t frames, double sampleRate) {
    BandSpectrum out;
    out.centersHz = thirdOctaveCenters();
    out.midDb.assign(out.centersHz.size(), kQuietBandDb);
    out.sideDb.assign(out.centersHz.size(), kQuietBandDb);
    if (left == nullptr || right == nullptr || frames < (std::size_t) kFrameSize || sampleRate <= 0.0) return out;

    FftFrame fft;
    fft.prepare(kFrameSize);
    std::vector<float> mid((std::size_t) kFrameSize), side((std::size_t) kFrameSize);
    std::vector<double> midEnergy((std::size_t) fft.bins(), 0.0), sideEnergy((std::size_t) fft.bins(), 0.0);
    std::size_t measured = 0;
    for (std::size_t start = 0; start + (std::size_t) kFrameSize <= frames; start += (std::size_t) kHop) {
        for (int i = 0; i < kFrameSize; ++i) {
            const float l = left[start + (std::size_t) i], r = right[start + (std::size_t) i];
            mid[(std::size_t) i] = 0.5f * (l + r);
            side[(std::size_t) i] = 0.5f * (l - r);
        }
        fft.measure(mid.data());
        for (int k = 0; k < fft.bins(); ++k) midEnergy[(std::size_t) k] += std::pow(fft.magnitudes()[(std::size_t) k], 2.0);
        fft.measure(side.data());
        for (int k = 0; k < fft.bins(); ++k) sideEnergy[(std::size_t) k] += std::pow(fft.magnitudes()[(std::size_t) k], 2.0);
        ++measured;
    }
    for (auto* energies : {&midEnergy, &sideEnergy})
        for (auto& e : *energies) e /= (double) measured;

    const double binHz = fft.binHz(sampleRate);
    const auto midBands = bandEnergies(midEnergy, binHz), sideBands = bandEnergies(sideEnergy, binHz);
    for (std::size_t b = 0; b < out.centersHz.size(); ++b) {
        out.midDb[b] = toDb(midBands[b]);
        out.sideDb[b] = toDb(sideBands[b]);
    }
    return out;
}

}
