// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <string>
#include <vector>

#include "gui/integrations/ChatProvider.h"

namespace hum::integrations {

class ModelServerChat final : public ChatProvider {
public:
    static constexpr const char* kId = "ollama";
    static constexpr const char* kAddressKey = "address";
    static constexpr const char* kModelKey = "model";
    static constexpr const char* kContextKey = "context";
    static constexpr const char* kServerKey = "server";
    static constexpr const char* kServerAddressKey = "server_address";
    static constexpr const char* kOtherServer = "other";
    static constexpr const char* kThinkKey = "think";

    ProviderInfo info() const override { return {kId, "LLMs", false}; }

    static std::vector<Option> modelsIn(const juce::var& tags);
    static void markLoaded(std::vector<Option>& installed, const juce::var& running);
    static juce::String address();
    static bool hasModel(const std::vector<Option>& installed, const std::string& model);
    static void markAbilities(std::vector<Option>& installed, const juce::String& address);
    static bool thinksAt(const ChatLink& to);
    static State stateFor(const std::vector<Option>& installed, const ChatLink& to);

protected:
    ChatLink link() const override;
    static ModelList ollamaModelsAt(const ChatLink& to);
    static juce::var ollamaAnswer(const AiClient::ChatRequest& request, const ChatLink& to, juce::String& error, AiClient::Ticket* ticket);
    ModelList modelsAt(const ChatLink& link) const override;
    juce::var answer(const AiClient::ChatRequest& request, const ChatLink& link, juce::String& error, AiClient::Ticket* ticket) const override;
};

}
