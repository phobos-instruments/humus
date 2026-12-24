// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <string>
#include <vector>

#include <juce_core/juce_core.h>

#include "core/assistant/HarnessTools.h"
#include "core/assistant/TurnOutcome.h"

namespace hum {

juce::String outcomeLine(const std::vector<harness::Change>& changes, const std::vector<std::string>& made = {});
juce::String cannotReply(const harness::CannotDo& cannot);

}
