// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/api/ApiDesk.h"

#include <algorithm>
#include <cstdint>
#include <utility>

#include "core/api/HumusApi.h"

namespace hum {

namespace {

constexpr const char* kUndo = "undo";

}

ApiDesk::ApiDesk(AssistantHost& host) : host_(host), tools_(host) { tools_.answerAiClients(); }

ApiDesk::~ApiDesk() {
    *alive_ = false;
    stopTimer();
    if (openTransaction_) host_.endTransaction();
}

void ApiDesk::submit(std::string operation, json::Value arguments, Done done, std::uint64_t ticket) {
    pending_.push_back({std::move(operation), std::move(arguments), std::move(done), ticket});
    drain();
}

void ApiDesk::abandon(std::uint64_t ticket) {
    if (ticket == 0) return;
    pending_.erase(std::remove_if(pending_.begin(), pending_.end(), [ticket](const Pending& p) { return p.ticket == ticket; }),
                   pending_.end());
    if (busy_ && running_ == ticket) tools_.abandonJob();
}

void ApiDesk::drainSoon() {
    juce::MessageManager::callAsync([this, alive = alive_] {
        if (*alive) drain();
    });
}

void ApiDesk::timerCallback() { drain(); }

bool ApiDesk::changesThings(const std::string& operation) {
    return operation != kUndo && api::humusApi().changesThings(operation);
}

bool ApiDesk::waitsOnAProgram(const std::string& operation) {
    const auto* b = ToolRunner::binding(juce::String(operation));
    return b != nullptr && b->wait == ToolRunner::Wait::Program;
}

void ApiDesk::drain() {
    while (!busy_ && !pending_.empty()) {
        if (host_.inTransaction()) {
            startTimer(kWaitWhileBusyMs);
            return;
        }
        auto next = std::move(pending_.front());
        pending_.pop_front();
        if (waitsOnAProgram(next.operation)) runBeside(std::move(next));
        else runCall(std::move(next));
    }
    if (pending_.empty()) stopTimer();
}

void ApiDesk::runCall(Pending call) {
    busy_ = true;
    running_ = call.ticket;
    ToolCall c;
    c.name = juce::String(call.operation);
    c.input = juce::JSON::parse(juce::String(json::write(call.arguments)));
    openTransaction_ = changesThings(call.operation);
    if (openTransaction_) host_.beginTransaction();
    tools_.run(c, [this, alive = alive_, done = std::move(call.done)](juce::String text) {
        if (!*alive) return;
        if (openTransaction_) host_.endTransaction();
        openTransaction_ = false;
        busy_ = false;
        running_ = 0;
        if (tools_.edited() && onPatchEdited_) onPatchEdited_();
        tools_.clearEdited();
        if (done) done({text.toStdString(), text.startsWith(kErrorPrefix), tools_.takePicture()});
        drainSoon();
    });
}

void ApiDesk::runBeside(Pending call) {
    ToolCall c;
    c.name = juce::String(call.operation);
    c.input = juce::JSON::parse(juce::String(json::write(call.arguments)));
    tools_.run(c, [alive = alive_, done = std::move(call.done)](juce::String text) {
        if (*alive && done) done({text.toStdString(), text.startsWith(kErrorPrefix), {}});
    });
}

}
