// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <chrono>
#include <condition_variable>
#include <cstdint>
#include <deque>
#include <functional>
#include <map>
#include <mutex>
#include <optional>
#include <string>
#include <vector>

#include "core/json/Json.h"
#include "core/mcp/McpProtocol.h"

namespace hum::mcp {

class CallQueue {
public:
    struct Call {
        std::uint64_t id = 0;
        std::string tool;
        json::Value arguments;
    };

    explicit CallQueue(std::function<void()> wake);

    static constexpr std::chrono::milliseconds kHangUpCheck{100};

    ToolAnswer call(const std::string& tool, const json::Value& arguments, std::chrono::milliseconds patience,
                    const std::function<bool()>& callerStillThere = {});
    std::optional<Call> next();
    std::vector<std::uint64_t> takeAbandoned();
    void answer(std::uint64_t id, ToolAnswer reply);
    void close(std::string reason);

private:
    std::function<void()> wake_;
    std::mutex lock_;
    std::condition_variable answered_;
    std::deque<Call> queue_;
    std::map<std::uint64_t, std::optional<ToolAnswer>> waiting_;
    std::vector<std::uint64_t> abandoned_;
    std::uint64_t nextId_ = 1;
    std::optional<std::string> closed_;
};

}
