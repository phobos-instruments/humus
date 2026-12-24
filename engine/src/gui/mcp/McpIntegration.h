// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <juce_core/juce_core.h>

#include "gui/host/McpSwitch.h"
#include "gui/integrations/BuiltIn.h"

namespace hum {

class McpIntegration final : public integrations::BuiltIn {
public:
    static constexpr const char* kId = "mcp-server";
    static constexpr const char* kPortKey = "port";
    static constexpr const char* kCarriedSetting = "mcp.carried-to-integrations";
    static constexpr int kLowestPort = 1024;
    static constexpr int kHighestPort = 65535;

    explicit McpIntegration(McpSwitch& server);

    void apply(bool on) override;
    juce::String status() const override;
    bool working() const override { return server_.listening(); }
    juce::String address() const override;

    static int port();
    static void carryOverOldSettings();

private:
    McpSwitch& server_;
    bool wanted_ = false;
};

}
