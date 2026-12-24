// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/integrations/ChatProvider.h"

#include <utility>

#include <juce_events/juce_events.h>

#include "core/integrations/ServiceRegistry.h"
#include "gui/common/Localisation.h"
#include "gui/integrations/ModelServerChat.h"

namespace hum::integrations {

namespace {

constexpr int kAskMaxTokens = 2000;

}

std::vector<std::string> ChatProvider::hints(Service service) const {
    if (service != Service::TextToText) return {};
    return {kHintInstructions};
}

StopAsk ChatProvider::ask(const Ask& ask, AskProgress, AskDone done) const {
    if (ask.service != Service::TextToText) {
        if (done) done(failedAnswer(Failure::NotOffered));
        return {};
    }
    if (modelName().isEmpty()) {
        if (done)
            done(failedAnswer(Failure::BadLink,
                              tr("ai-client.choose-model-first", "Choose a model under Answered by in the AI Assistant first.").toStdString()));
        return {};
    }
    auto ticket = std::make_shared<AiClient::Ticket>();
    chat(AiClient::asChat({juce::String(ask.hints[kHintInstructions].text()), juce::String(ask.text), kAskMaxTokens}),
         [done](juce::var response, juce::String error) {
             if (done == nullptr) return;
             const auto text = AiClient::textOf(response);
             if (error.isEmpty() && text.isEmpty()) error = tr("ai-client.empty-reply-from-the-model", "Empty reply from the model");
             if (error.isNotEmpty()) {
                 done(failedAnswer(Failure::ProgramFailed, error.toStdString()));
                 return;
             }
             Answer a;
             a.text = text.toStdString();
             done(std::move(a));
         },
         ticket);
    return [ticket] { ticket->cancel(); };
}

void ChatProvider::check(Service, StateDone done) const {
    if (done == nullptr) return;
    listModels([done](ModelList list) { done(std::move(list.state)); });
}

void ChatProvider::chat(AiClient::ChatRequest request, AiClient::ChatDone done, AiClient::TicketPtr ticket) const {
    juce::Thread::launch([self = shared_from_this(), to = link(), request = std::move(request), done = std::move(done), ticket = std::move(ticket)] {
        juce::String error;
        const auto response = self->answer(request, to, error, ticket.get());
        juce::MessageManager::callAsync([done, response, error, ticket] {
            if (ticket != nullptr && ticket->cancelled()) return;
            if (done) done(response, error);
        });
    });
}

harness::ModelProfile ChatProvider::profile() const {
    const auto to = link();
    return harness::profileFor(to.model.toStdString(), to.contextTokens, to.think);
}

void ChatProvider::listModels(ModelsDone done) const {
    juce::Thread::launch([self = shared_from_this(), to = link(), done = std::move(done)] {
        auto list = self->modelsAt(to);
        juce::MessageManager::callAsync([done, list = std::move(list)]() mutable { done(std::move(list)); });
    });
}

const std::vector<std::shared_ptr<const ChatProvider>>& chatProviders() {
    static const std::vector<std::shared_ptr<const ChatProvider>> all{std::make_shared<ModelServerChat>()};
    return all;
}

void registerChats(const std::set<std::string>& on) {
    auto& registry = ServiceRegistry::instance();
    for (const auto& chat : chatProviders()) {
        const auto id = chat->info().integration;
        registry.removeIntegration(id);
        registry.add(chat);
        registry.setOn(id, on.count(id) != 0);
    }
}

std::shared_ptr<const ChatProvider> chosenChat() {
    return std::dynamic_pointer_cast<const ChatProvider>(ServiceRegistry::instance().answering(Service::TextToText));
}

}
