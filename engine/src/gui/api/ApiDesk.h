// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <cstddef>
#include <cstdint>
#include <deque>
#include <functional>
#include <memory>
#include <string>

#include <juce_events/juce_events.h>

#include "core/json/Json.h"
#include "core/mcp/McpProtocol.h"
#include "gui/api/ToolRunner.h"
#include "gui/host/AssistantHost.h"

namespace hum {

class ApiDesk final : private juce::Timer {
public:
    using Done = std::function<void(mcp::ToolAnswer)>;

    static constexpr int kWaitWhileBusyMs = 100;
    static constexpr const char* kErrorPrefix = "error";

    explicit ApiDesk(AssistantHost& host);
    ~ApiDesk() override;

    void submit(std::string operation, json::Value arguments, Done done, std::uint64_t ticket = 0);
    void abandon(std::uint64_t ticket);
    void setOnPatchEdited(std::function<void()> refresh) { onPatchEdited_ = std::move(refresh); }
    std::size_t waiting() const { return pending_.size() + (busy_ ? 1 : 0); }

private:
    struct Pending {
        std::string operation;
        json::Value arguments;
        Done done;
        std::uint64_t ticket = 0;
    };

    void timerCallback() override;
    void drain();
    void drainSoon();
    void runCall(Pending call);
    void runBeside(Pending call);
    static bool changesThings(const std::string& operation);
    static bool waitsOnAProgram(const std::string& operation);

    AssistantHost& host_;
    ToolRunner tools_;
    std::shared_ptr<bool> alive_ = std::make_shared<bool>(true);
    std::deque<Pending> pending_;
    bool busy_ = false;
    std::uint64_t running_ = 0;
    bool openTransaction_ = false;
    std::function<void()> onPatchEdited_;
};

}
