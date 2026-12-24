// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <juce_audio_basics/juce_audio_basics.h>

#include "core/analysis/BeatDetector.h"
#include "hum/dsp/KeyEstimate.h"

namespace hum {

KeyEstimate detectKey(const juce::AudioBuffer<float>& buf, double sampleRate);

}
