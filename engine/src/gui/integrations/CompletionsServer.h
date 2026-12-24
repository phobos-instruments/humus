// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <vector>

#include <juce_core/juce_core.h>

#include "core/integrations/SettingFields.h"
#include "gui/assistant/AiClient.h"
#include "gui/integrations/ChatProvider.h"

namespace hum::integrations::completions {

juce::var messagesFrom(const juce::String& system, const juce::var& messages);
juce::var responseFrom(const juce::var& reply);
juce::String withoutThinking(const juce::String& text);
std::vector<Option> modelsIn(const juce::var& listed);

ModelList modelsAt(const ChatLink& to);
juce::var answer(const AiClient::ChatRequest& request, const ChatLink& to, juce::String& error, AiClient::Ticket* ticket);

}
