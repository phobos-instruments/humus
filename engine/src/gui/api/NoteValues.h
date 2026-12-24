// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once

#include <string>

#include <juce_core/juce_core.h>

namespace hum::notevalues {

juce::var options();
bool offered(const std::string& text);
juce::String listed();

}
