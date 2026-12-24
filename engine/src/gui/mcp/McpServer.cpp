// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/mcp/McpServer.h"

#include <cstddef>
#include <HumBuildId.h>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <functional>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#if defined(__APPLE__)
#include <sys/socket.h>
#endif

#include "core/api/HumusApi.h"
#include "core/integrations/ChildPipe.h"
#include "core/integrations/IntegrationManifest.h"
#include "core/mcp/HttpExchange.h"
#include "core/mcp/McpProtocol.h"

namespace hum {

struct McpServeState {
    explicit McpServeState(std::function<void()> wake) : queue(std::move(wake)) {}

    mcp::ServerFacts facts;
    std::atomic<int> port{0};
    std::atomic<bool> stopping{false};
    mcp::CallQueue queue;
};

namespace {

constexpr int kReadTimeoutMs = 5000;
constexpr int kPollMs = 200;
constexpr std::chrono::milliseconds kCallPatience{60000};
constexpr std::chrono::milliseconds kLongPatience{600000};
constexpr int kStopThreadMs = 3000;
constexpr int kStopWorkersMs = 4000;
constexpr int kReadChunk = 8192;
constexpr const char* kServerName = "humus";
constexpr const char* kClosing = "error: Humus is closing";

std::optional<mcp::HttpRequest> readRequest(McpServeState& state, juce::StreamingSocket& client, mcp::HttpResponse& refused) {
    mcp::RequestReader reader;
    std::vector<char> chunk(kReadChunk);
    for (int waited = 0; waited <= kReadTimeoutMs && !state.stopping;) {
        const int ready = client.waitUntilReady(true, kPollMs);
        if (ready < 0) return std::nullopt;
        if (ready == 0) { waited += kPollMs; continue; }
        const int got = client.read(chunk.data(), (int) chunk.size(), false);
        if (got <= 0) return std::nullopt;
        const auto now = reader.feed(std::string_view(chunk.data(), (std::size_t) got));
        if (now == mcp::RequestReader::State::Ready) return reader.request();
        if (now != mcp::RequestReader::State::NeedMore) {
            refused = mcp::refusal(now);
            return std::nullopt;
        }
    }
    return std::nullopt;
}

void writeWithoutBrokenPipeSignal(juce::StreamingSocket& client) {
#if defined(__APPLE__)
    const int on = 1;
    ::setsockopt(client.getRawSocketHandle(), SOL_SOCKET, SO_NOSIGPIPE, &on, sizeof(on));
#else
    integrations::ChildPipe::quietBrokenPipes();
#endif
}

bool stillConnected(juce::StreamingSocket& client) {
    const int ready = client.waitUntilReady(true, 0);
    if (ready == 0) return true;
    char byte = 0;
    return ready > 0 && client.read(&byte, 1, false) > 0;
}

void serve(McpServeState& state, juce::StreamingSocket& client) {
    writeWithoutBrokenPipeSignal(client);
    mcp::HttpResponse response{0, {}, {}, {}};
    if (const auto request = readRequest(state, client, response)) {
        response = mcp::route(*request, state.port, [&state, &client](std::string_view body) {
            const auto reply = mcp::handle(body, state.facts, [&state, &client](const std::string& name, const json::Value& args) {
                const auto* bound = ToolRunner::binding(juce::String(name));
                return state.queue.call(name, args, bound != nullptr && bound->wait != ToolRunner::Wait::Moment ? kLongPatience : kCallPatience,
                                        [&client] { return stillConnected(client); });
            });
            return std::pair<bool, std::string>{reply.hasBody, reply.body};
        });
    }
    if (response.status == 0) return;
    const auto bytes = response.bytes();
    client.write(bytes.data(), (int) bytes.size());
}

mcp::ServerFacts factsOfThisBuild() {
    const auto& spec = api::humusApi();
    return {kServerName, HUM_VERSION, spec.instructions, mcp::toolsFromAnthropicSpec(api::anthropicTools(spec), api::readOnlyNames(spec))};
}

}

McpServer::McpServer(AssistantHost& host) : juce::Thread("hum-mcp"), desk_(host) {
    state_ = std::make_shared<McpServeState>([this] { drainSoon(); });
    state_->facts = factsOfThisBuild();
}

void McpServer::drainSoon() {
    juce::MessageManager::callAsync([this, alive = alive_] {
        if (*alive) drain();
    });
}

McpServer::~McpServer() {
    *alive_ = false;
    state_->stopping = true;
    state_->queue.close(kClosing);
    stopListening();
    workers_.removeAllJobs(true, kStopWorkersMs);
}

bool McpServer::listenOn(int port) {
    stopListening();
    auto socket = std::make_unique<juce::StreamingSocket>();
    if (!socket->createListener(port, "127.0.0.1")) return false;
    port_ = socket->getBoundPort();
    state_->port = port_;
    listener_ = std::move(socket);
    startThread();
    return true;
}

void McpServer::stopListening() {
    if (listener_ == nullptr) return;
    signalThreadShouldExit();
    listener_->close();
    stopThread(kStopThreadMs);
    listener_.reset();
}

void McpServer::run() {
    while (!threadShouldExit()) {
        std::shared_ptr<juce::StreamingSocket> client(listener_->waitForNextConnection());
        if (threadShouldExit()) return;
        if (client == nullptr) {
            wait(kPollMs);
            continue;
        }
        workers_.addJob([state = state_, client] { serve(*state, *client); });
    }
}

std::string McpServer::refusal(const std::string& operation) const {
    const auto* op = api::humusApi().find(operation);
    if (op == nullptr) return {};
    if (allowed_ && std::find(allowed_->begin(), allowed_->end(), op->permission) == allowed_->end())
        return integrations::permissionRefusal(operation, op->permission);
    if (granted_ && !granted_(op->permission)) return integrations::permissionSwitchedOff(operation, op->permission);
    return {};
}

void McpServer::drain() {
    for (const auto id : state_->queue.takeAbandoned()) desk_.abandon(id);
    while (auto next = state_->queue.next()) {
        if (auto refused = refusal(next->tool); !refused.empty()) {
            state_->queue.answer(next->id, {std::move(refused), true, {}});
            continue;
        }
        desk_.submit(next->tool, next->arguments, [state = state_, id = next->id](mcp::ToolAnswer answer) {
            state->queue.answer(id, std::move(answer));
        }, next->id);
    }
}

}
