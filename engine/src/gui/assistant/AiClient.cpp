// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/assistant/AiClient.h"

#include <utility>

#include "gui/common/Localisation.h"

namespace hum {

namespace {

constexpr int kGetTimeoutMs = 5000;

constexpr int kMsPerSecond = 1000;
constexpr int kTimeoutSlackMs = 1000;

juce::String tooSlow(const juce::String& address, int timeoutMs) {
    return trn("ai-client.too-slow", "{address} did not answer within {n} second", "{address} did not answer within {n} seconds",
               timeoutMs / kMsPerSecond, {{"address", address}});
}

juce::String unreachable(const juce::String& address, int status) {
    if (status > 0)
        return tr("ai-client.could-not-reach-http", "Could not reach {address} (HTTP {status})",
                  {{"address", address}, {"status", juce::String(status)}});
    return tr("ai-client.could-not-reach", "Could not reach {address}", {{"address", address}});
}

}

void AiClient::Ticket::cancel() {
    std::function<void()> also;
    {
        const std::lock_guard<std::mutex> hold(lock_);
        cancelled_ = true;
        if (stream_ != nullptr) stream_->cancel();
        also = std::move(onCancel_);
    }
    if (also) also();
}

void AiClient::Ticket::whenCancelled(std::function<void()> f) {
    {
        const std::lock_guard<std::mutex> hold(lock_);
        if (!cancelled_) {
            onCancel_ = std::move(f);
            return;
        }
    }
    if (f) f();
}

bool AiClient::Ticket::attach(juce::WebInputStream* s) {
    const std::lock_guard<std::mutex> hold(lock_);
    stream_ = s;
    return !cancelled_;
}

AiClient::Reply AiClient::read(juce::WebInputStream& stream, const juce::String& url, int timeoutMs, Ticket* ticket) {
    Reply r;
    if (ticket != nullptr && !ticket->attach(&stream)) return r;
    const auto started = juce::Time::getMillisecondCounter();
    const bool connected = stream.connect(nullptr) && !stream.isError();
    if (connected) r.body = stream.readEntireStreamAsString();
    if (ticket != nullptr) ticket->attach(nullptr);
    r.status = stream.getStatusCode();
    const auto waited = (int) (juce::Time::getMillisecondCounter() - started);
    if (!connected)
        r.error = r.status == 0 && waited >= timeoutMs - kTimeoutSlackMs ? tooSlow(juce::URL(url).getDomain(), timeoutMs)
                                                                        : unreachable(juce::URL(url).getDomain(), r.status);
    return r;
}

AiClient::Reply AiClient::post(const juce::String& url, const juce::String& json, int timeoutMs, Ticket* ticket) {
    juce::WebInputStream stream(juce::URL(url).withPOSTData(json), true);
    stream.withExtraHeaders("content-type: application/json").withConnectionTimeout(timeoutMs);
    return read(stream, url, timeoutMs, ticket);
}

AiClient::Reply AiClient::get(const juce::String& url) {
    juce::WebInputStream stream(juce::URL(url), false);
    stream.withConnectionTimeout(kGetTimeoutMs);
    return read(stream, url, kGetTimeoutMs, nullptr);
}

AiClient::ChatRequest AiClient::asChat(const Request& request) {
    ChatRequest chat;
    chat.system = request.system;
    chat.maxTokens = request.maxTokens;
    auto* message = new juce::DynamicObject();
    message->setProperty("role", "user");
    message->setProperty("content", request.user);
    juce::Array<juce::var> messages;
    messages.add(juce::var(message));
    chat.messages = messages;
    return chat;
}

juce::String AiClient::textOf(const juce::var& response) {
    juce::String text;
    if (const auto* blocks = response["content"].getArray())
        for (const auto& b : *blocks)
            if (b["type"].toString() == "text") text << b["text"].toString();
    return text;
}

}
