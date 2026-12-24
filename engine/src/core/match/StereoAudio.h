// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once

#include <cstddef>
#include <vector>

#include "core/match/MixFingerprint.h"

namespace hum::match {

struct StereoAudio {
    std::vector<float> left, right;
    double sampleRate = 48000.0;

    std::size_t frames() const { return left.size(); }
    double seconds() const { return sampleRate > 0.0 ? (double) frames() / sampleRate : 0.0; }
    void append(const float* const* channels, int channelCount, int frameCount);
};

MixFingerprint fingerprintOfSpan(const StereoAudio& audio, double fromSeconds, double toSeconds);

}
