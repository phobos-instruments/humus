// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <functional>
#include <string>
#include <string_view>
#include <vector>

#include "core/json/Json.h"

namespace hum::mcp {

inline constexpr const char* kLatestVersion = "2025-11-25";

struct ToolAnswer {
    std::string text;
    bool isError = false;
    std::string pngBase64;
};

struct ServerFacts {
    std::string name;
    std::string version;
    std::string instructions;
    json::Value tools;
};

using ToolCaller = std::function<ToolAnswer(const std::string& name, const json::Value& arguments)>;

struct Reply {
    bool hasBody = false;
    std::string body;
};

const std::vector<std::string>& supportedVersions();
json::Value toolsFromAnthropicSpec(const json::Value& spec, const std::vector<std::string>& readOnly);
Reply handle(std::string_view body, const ServerFacts& facts, const ToolCaller& callTool);

}
