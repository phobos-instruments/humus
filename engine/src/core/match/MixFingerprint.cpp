// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "core/match/MixFingerprint.h"

#include <algorithm>
#include <cmath>
#include <cstddef>

namespace hum::match {

double sideToMidDb(const BandSpectrum& spectrum, double fromHz, double toHz) {
    double mid = 0.0, side = 0.0;
    for (std::size_t b = 0; b < spectrum.centersHz.size(); ++b) {
        if (spectrum.centersHz[b] < fromHz || spectrum.centersHz[b] > toHz) continue;
        mid += std::pow(10.0, spectrum.midDb[b] / 10.0);
        side += std::pow(10.0, spectrum.sideDb[b] / 10.0);
    }
    if (mid <= 0.0 || side <= 0.0) return kQuietBandDb;
    return std::max(kQuietBandDb, 10.0 * std::log10(side / mid));
}

MixFingerprint fingerprintOf(const float* left, const float* right, std::size_t frames, double sampleRate) {
    MixFingerprint out;
    out.loudness = measureLoudness(left, right, frames, sampleRate);
    out.spectrum = measureSpectrum(left, right, frames, sampleRate);
    out.crestDb = out.loudness.peakDb - out.loudness.integratedLufs;
    out.widthDb = sideToMidDb(out.spectrum, kWidthLowHz, kWidthHighHz);
    out.lowWidthDb = sideToMidDb(out.spectrum, 0.0, kLowEndHz);
    return out;
}

}
