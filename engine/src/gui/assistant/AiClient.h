// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <atomic>
#include <functional>
#include <memory>
#include <mutex>

#include <juce_core/juce_core.h>

namespace hum {

class AiClient {
public:
    class Ticket {
    public:
        void cancel();
        void whenCancelled(std::function<void()> f);
        bool cancelled() const { return cancelled_.load(); }

    private:
        friend class AiClient;
        bool attach(juce::WebInputStream* s);

        std::atomic<bool> cancelled_{false};
        std::mutex lock_;
        juce::WebInputStream* stream_ = nullptr;
        std::function<void()> onCancel_;
    };
    using TicketPtr = std::shared_ptr<Ticket>;

    struct Request {
        juce::String system;
        juce::String user;
        int maxTokens = 1024;
    };

    struct ChatRequest {
        juce::String system;
        juce::var messages;
        juce::var tools;
        int maxTokens = 2048;
    };
    using ChatDone = std::function<void(juce::var response, juce::String error)>;

    struct Reply {
        juce::String body;
        juce::String error;
        int status = 0;
    };

    static Reply post(const juce::String& url, const juce::String& json, int timeoutMs, Ticket* ticket);
    static Reply get(const juce::String& url);
    static ChatRequest asChat(const Request& request);
    static juce::String textOf(const juce::var& response);

private:
    static Reply read(juce::WebInputStream& stream, const juce::String& url, int timeoutMs, Ticket* ticket);
};

}
