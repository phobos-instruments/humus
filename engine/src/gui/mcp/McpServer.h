// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include <juce_core/juce_core.h>
#include <juce_events/juce_events.h>

#include "core/mcp/CallQueue.h"
#include "gui/api/ApiDesk.h"
#include "gui/host/AssistantHost.h"
#include "gui/host/McpSwitch.h"

namespace hum {

struct McpServeState;

class McpServer final : public McpSwitch, private juce::Thread {
public:
    explicit McpServer(AssistantHost& host);
    ~McpServer() override;

    bool listenOn(int port) override;
    void stopListening() override;
    bool listening() const override { return listener_ != nullptr; }
    int port() const override { return port_; }
    void setOnPatchEdited(std::function<void()> refresh) override { desk_.setOnPatchEdited(std::move(refresh)); }
    void allowOnly(std::vector<std::string> permissions) override { allowed_ = std::move(permissions); }
    void setGranted(std::function<bool(const std::string&)> granted) override { granted_ = std::move(granted); }

private:
    static constexpr int kWorkers = 4;

    void run() override;
    void drain();
    void drainSoon();
    std::string refusal(const std::string& operation) const;

    ApiDesk desk_;
    std::shared_ptr<bool> alive_ = std::make_shared<bool>(true);
    std::shared_ptr<McpServeState> state_;
    std::unique_ptr<juce::StreamingSocket> listener_;
    juce::ThreadPool workers_{kWorkers};
    int port_ = 0;
    std::optional<std::vector<std::string>> allowed_;
    std::function<bool(const std::string&)> granted_;
};

}
