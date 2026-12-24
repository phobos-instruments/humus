// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <cstddef>
#include <vector>

namespace hum::match {

inline constexpr double kQuietBandDb = -150.0;

struct BandSpectrum {
    std::vector<double> centersHz;
    std::vector<double> midDb;
    std::vector<double> sideDb;
};

const std::vector<double>& thirdOctaveCenters();

BandSpectrum measureSpectrum(const float* left, const float* right, std::size_t frames, double sampleRate);

}
