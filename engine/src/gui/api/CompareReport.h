// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once

#include <juce_core/juce_core.h>

#include "core/match/MatchPlan.h"
#include "core/match/MixFingerprint.h"

namespace hum::comparereport {

juce::var soundJson(const match::MixFingerprint& sound);
juce::var differencesJson(const match::MixFingerprint& reference, const match::MixFingerprint& mix, const match::MatchPlan& plan);
juce::var startingPointJson(const match::MatchPlan& plan);
juce::StringArray biggest(const match::MixFingerprint& reference, const match::MixFingerprint& mix, const match::MatchPlan& plan);

}
