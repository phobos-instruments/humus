// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once

#include <string>

#include <juce_core/juce_core.h>

#include "gui/host/AssistantHost.h"

namespace hum::controlroutes {

juce::var connectionsJson(AssistantHost& host);
void addTo(juce::DynamicObject& root, AssistantHost& host, const std::string& node);

}
