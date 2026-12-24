// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <cstddef>

#include "core/match/BandSpectrum.h"
#include "core/match/Loudness.h"

namespace hum::match {

inline constexpr double kLowEndHz = 120.0;
inline constexpr double kWidthLowHz = 200.0;
inline constexpr double kWidthHighHz = 8000.0;

struct MixFingerprint {
    LoudnessReading loudness;
    BandSpectrum spectrum;
    double crestDb = 0.0;
    double widthDb = kQuietBandDb;
    double lowWidthDb = kQuietBandDb;
};

MixFingerprint fingerprintOf(const float* left, const float* right, std::size_t frames, double sampleRate);

double sideToMidDb(const BandSpectrum& spectrum, double fromHz, double toHz);

}
