// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <functional>
#include <memory>
#include <set>
#include <string>
#include <vector>

#include <juce_core/juce_core.h>

#include "core/assistant/ModelProfile.h"
#include "core/integrations/Provider.h"
#include "core/integrations/SettingFields.h"
#include "gui/assistant/AiClient.h"

namespace hum::integrations {

inline constexpr int kAnswerTimeoutMs = 180000;

struct ChatLink {
    juce::String address;
    juce::String model;
    int contextTokens = 0;
    juce::String server;
    bool think = false;
};

struct ModelList {
    std::vector<Option> models;
    State state;
};

class ChatProvider : public Provider, public std::enable_shared_from_this<ChatProvider> {
public:
    using ModelsDone = std::function<void(ModelList)>;

    bool provides(Service service, Want) const override { return service == Service::TextToText; }
    std::vector<std::string> hints(Service service) const override;
    StopAsk ask(const Ask& ask, AskProgress progress, AskDone done) const override;
    void check(Service service, StateDone done) const override;

    void chat(AiClient::ChatRequest request, AiClient::ChatDone done, AiClient::TicketPtr ticket) const;
    void listModels(ModelsDone done) const;
    harness::ModelProfile profile() const;
    juce::String modelName() const { return link().model; }

protected:
    virtual ChatLink link() const = 0;
    virtual ModelList modelsAt(const ChatLink& link) const = 0;
    virtual juce::var answer(const AiClient::ChatRequest& request, const ChatLink& link, juce::String& error, AiClient::Ticket* ticket) const = 0;
};

const std::vector<std::shared_ptr<const ChatProvider>>& chatProviders();
void registerChats(const std::set<std::string>& on);
std::shared_ptr<const ChatProvider> chosenChat();

}
