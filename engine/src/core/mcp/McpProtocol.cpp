// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "core/mcp/McpProtocol.h"

#include <algorithm>
#include <utility>
#include <vector>

namespace hum::mcp {

namespace {

constexpr int kParseError = -32700;
constexpr int kInvalidRequest = -32600;
constexpr int kMethodNotFound = -32601;
constexpr int kInvalidParams = -32602;
constexpr const char* kErrorPrefix = "error";

using json::Value;

Value member(std::string key, Value value) { return Value::fromMembers({{std::move(key), std::move(value)}}); }

Value envelope(const Value& id) {
    return Value::fromMembers({{"jsonrpc", Value::fromString("2.0")}, {"id", id}});
}

Value success(const Value& id, Value result) {
    auto out = envelope(id);
    out.set("result", std::move(result));
    return out;
}

Value failure(const Value& id, int code, std::string message) {
    auto out = envelope(id);
    out.set("error", Value::fromMembers({{"code", Value::fromInt(code)}, {"message", Value::fromString(std::move(message))}}));
    return out;
}

std::string negotiated(const Value& params) {
    const auto asked = params["protocolVersion"].text();
    const auto& known = supportedVersions();
    return std::find(known.begin(), known.end(), asked) != known.end() ? asked : kLatestVersion;
}

Value initializeResult(const Value& params, const ServerFacts& facts) {
    auto result = Value::fromMembers({
        {"protocolVersion", Value::fromString(negotiated(params))},
        {"capabilities", member("tools", member("listChanged", Value::fromBool(false)))},
        {"serverInfo", Value::fromMembers({{"name", Value::fromString(facts.name)},
                                           {"version", Value::fromString(facts.version)}})}});
    if (!facts.instructions.empty()) result.set("instructions", Value::fromString(facts.instructions));
    return result;
}

bool knownTool(const ServerFacts& facts, const std::string& name) {
    for (const auto& t : facts.tools.items())
        if (t["name"].text() == name) return true;
    return false;
}

Value callResult(const ToolAnswer& answer) {
    std::vector<Value> content{Value::fromMembers({{"type", Value::fromString("text")}, {"text", Value::fromString(answer.text)}})};
    if (!answer.pngBase64.empty())
        content.push_back(Value::fromMembers({{"type", Value::fromString("image")},
                                              {"data", Value::fromString(answer.pngBase64)},
                                              {"mimeType", Value::fromString("image/png")}}));
    return Value::fromMembers({{"content", Value::fromItems(std::move(content))}, {"isError", Value::fromBool(answer.isError)}});
}

Value answerOne(const Value& message, const ServerFacts& facts, const ToolCaller& callTool, bool& replies) {
    replies = message.isObject() && message.has("id");
    if (!message.isObject() || !message["method"].isString()) {
        replies = true;
        return failure(message["id"], kInvalidRequest, "not a JSON-RPC request");
    }
    const auto method = message["method"].text();
    const auto& id = message["id"];
    const auto& params = message["params"];
    if (!replies) return {};
    if (method == "initialize") return success(id, initializeResult(params, facts));
    if (method == "ping") return success(id, Value::fromMembers({}));
    if (method == "tools/list") return success(id, member("tools", facts.tools));
    if (method == "tools/call") {
        const auto name = params["name"].text();
        if (!knownTool(facts, name)) return failure(id, kInvalidParams, "unknown tool: " + name);
        const auto& args = params["arguments"];
        auto answer = callTool(name, args.isObject() ? args : Value::fromMembers({}));
        answer.isError = answer.isError || answer.text.rfind(kErrorPrefix, 0) == 0;
        return success(id, callResult(answer));
    }
    return failure(id, kMethodNotFound, "method not found: " + method);
}

}

const std::vector<std::string>& supportedVersions() {
    static const std::vector<std::string> versions{kLatestVersion, "2025-06-18", "2025-03-26", "2024-11-05"};
    return versions;
}

json::Value toolsFromAnthropicSpec(const json::Value& spec, const std::vector<std::string>& readOnly) {
    Value out = Value::fromItems({});
    for (const auto& t : spec.items()) {
        auto tool = Value::fromMembers({{"name", t["name"]}, {"description", t["description"]}, {"inputSchema", t["input_schema"]}});
        if (std::find(readOnly.begin(), readOnly.end(), t["name"].text()) != readOnly.end())
            tool.set("annotations", member("readOnlyHint", Value::fromBool(true)));
        out.append(std::move(tool));
    }
    return out;
}

Reply handle(std::string_view body, const ServerFacts& facts, const ToolCaller& callTool) {
    const auto message = json::parse(body);
    if (!message.isObject() && !message.isArray())
        return {true, json::write(failure(Value(), kParseError, "the body is not JSON"))};
    if (message.isObject()) {
        bool replies = false;
        auto answer = answerOne(message, facts, callTool, replies);
        return replies ? Reply{true, json::write(answer)} : Reply{};
    }
    Value batch = Value::fromItems({});
    for (const auto& m : message.items()) {
        bool replies = false;
        auto answer = answerOne(m, facts, callTool, replies);
        if (replies) batch.append(std::move(answer));
    }
    return batch.items().empty() ? Reply{} : Reply{true, json::write(batch)};
}

}
