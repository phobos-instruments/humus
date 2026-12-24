// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <map>
#include <string>

#include <juce_core/juce_core.h>

namespace hum::describeoptions {

std::map<std::string, juce::var> of(const std::string& cls);

}
