// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <functional>
#include <string>
#include <vector>

namespace hum {

class McpSwitch {
public:
    static constexpr int kDefaultPort = 9178;
    static constexpr const char* kEnabledSetting = "mcp.enabled";
    static constexpr const char* kPortSetting = "mcp.port";

    virtual ~McpSwitch() = default;
    virtual bool listenOn(int port) = 0;
    virtual void stopListening() = 0;
    virtual bool listening() const = 0;
    virtual int port() const = 0;
    virtual void setOnPatchEdited(std::function<void()> refresh) = 0;
    virtual void allowOnly(std::vector<std::string> permissions) = 0;
    virtual void setGranted(std::function<bool(const std::string& permission)> granted) = 0;
};

}
