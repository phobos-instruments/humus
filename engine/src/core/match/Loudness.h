// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <cstddef>

namespace hum::match {

inline constexpr double kSilentLufs = -70.0;

struct LoudnessReading {
    double integratedLufs = kSilentLufs;
    double rangeLu = 0.0;
    double shortTermHighLufs = kSilentLufs;
    double peakDb = -120.0;
};

LoudnessReading measureLoudness(const float* left, const float* right, std::size_t frames, double sampleRate);

}
