// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <vector>

#include <juce_audio_basics/juce_audio_basics.h>

#include "hum/dsp/BeatEstimate.h"

namespace hum {

inline constexpr double kBeatListenSeconds = 120.0;

std::vector<float> monoOf(const juce::AudioBuffer<float>& buf);

BeatEstimate detectBeat(const juce::AudioBuffer<float>& buf, double sampleRate,
                        double minBpm = 70.0, double maxBpm = 180.0);

}
