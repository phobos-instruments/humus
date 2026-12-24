// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <cstddef>
#include <atomic>
#include <string>
#include <thread>

#include <juce_core/juce_core.h>
#include <juce_events/juce_events.h>

#include "core/json/Json.h"

namespace hum::mcp {

class LoopbackCall {
public:
    static constexpr int kWaitMs = 3000;
    static constexpr int kPumpMs = 10;
    static constexpr int kRounds = 500;

    LoopbackCall(int port, std::string body) {
        worker_ = std::thread([this, port, body = std::move(body)] {
            reply_ = exchange(port, body);
            done_ = true;
        });
    }
    ~LoopbackCall() { if (worker_.joinable()) worker_.join(); }

    bool done() const { return done_; }

    std::string replyPumping() {
        for (int i = 0; i < kRounds && !done_; ++i) juce::MessageManager::getInstance()->runDispatchLoopUntil(kPumpMs);
        if (worker_.joinable()) worker_.join();
        return reply_;
    }

    std::string bodyPumping() {
        const auto reply = replyPumping();
        const auto split = reply.find("\r\n\r\n");
        return split == std::string::npos ? std::string() : reply.substr(split + 4);
    }

    std::string toolTextPumping() {
        const auto body = bodyPumping();
        const auto parsed = json::parse(body);
        const auto& content = parsed["result"]["content"].items();
        return content.empty() ? body : content[0]["text"].text();
    }

    static std::string toolCall(int id, const std::string& tool, const std::string& argumentsJson) {
        return R"({"jsonrpc": "2.0", "id": )" + std::to_string(id) + R"(, "method": "tools/call", "params": {"name": ")"
               + tool + R"(", "arguments": )" + argumentsJson + "}}";
    }

private:
    static std::string exchange(int port, const std::string& body) {
        juce::StreamingSocket socket;
        if (!socket.connect("127.0.0.1", port, kWaitMs)) return {};
        const std::string request = "POST /mcp HTTP/1.1\r\nHost: 127.0.0.1:" + std::to_string(port)
                                    + "\r\nContent-Type: application/json\r\nAccept: application/json, text/event-stream"
                                      "\r\nContent-Length: " + std::to_string(body.size()) + "\r\n\r\n" + body;
        socket.write(request.data(), (int) request.size());
        std::string reply;
        char chunk[4096];
        while (socket.waitUntilReady(true, kWaitMs) > 0) {
            const int got = socket.read(chunk, (int) sizeof(chunk), false);
            if (got <= 0) break;
            reply.append(chunk, (std::size_t) got);
        }
        return reply;
    }

    std::thread worker_;
    std::atomic<bool> done_{false};
    std::string reply_;
};

}
