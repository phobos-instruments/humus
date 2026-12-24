// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <functional>
#include <memory>
#include <string>

#include <juce_audio_basics/juce_audio_basics.h>

#include "core/integrations/Provider.h"

namespace hum::integrations {

inline constexpr const char* kBuiltInIntegration = "humus";

struct HearWants {
    bool beat = true;
    bool key = true;
};

std::shared_ptr<const Provider> builtInHear();

HearResult hearSound(const juce::AudioBuffer<float>& audio, double sampleRate, const std::string& file,
                     HearWants wants = {}, const std::function<bool()>& stopped = {});

}
