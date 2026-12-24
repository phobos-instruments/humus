// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "core/integrations/Wire.h"

#include <cstdint>
#include <utility>

namespace hum::integrations::wire {

namespace {

using json::Value;

Value envelope() { return Value::fromMembers({{"jsonrpc", Value::fromString("2.0")}}); }

std::string line(const Value& v) { return json::write(v) + "\n"; }

Message broken(std::string why) {
    Message m;
    m.why = std::move(why);
    return m;
}

bool goodId(const Value& id) { return id.kind() == Value::Kind::Int || id.isString(); }

}

Message read(std::string_view text) {
    if (text.size() > kLongestMessage) return broken("a message is longer than 1 MB");
    const auto v = json::parse(text);
    if (!v.isObject()) return broken("not a JSON object");
    if (v["jsonrpc"].text() != "2.0") return broken("not JSON-RPC 2.0");
    Message m;
    m.id = v["id"];
    if (v.has("method")) {
        if (!v["method"].isString() || v["method"].text().empty()) return broken("method must be text");
        m.method = v["method"].text();
        m.params = v["params"];
        if (!m.params.isNull() && !m.params.isObject()) return broken("params must be an object");
        if (m.id.isNull()) {
            m.kind = Message::Kind::Notification;
            return m;
        }
        if (!goodId(m.id)) return broken("id must be a whole number or text");
        m.kind = Message::Kind::Request;
        return m;
    }
    if (!goodId(m.id)) return broken("a reply needs the id it answers");
    if (v.has("result") == v.has("error")) return broken("a reply carries a result or an error, one of the two");
    m.result = v["result"];
    m.error = v["error"];
    m.kind = Message::Kind::Response;
    return m;
}

std::string request(std::int64_t id, std::string_view method, Value params) {
    auto v = envelope();
    v.set("id", Value::fromInt(id));
    v.set("method", Value::fromString(std::string(method)));
    v.set("params", params.isNull() ? Value::fromMembers({}) : std::move(params));
    return line(v);
}

std::string notification(std::string_view method, Value params) {
    auto v = envelope();
    v.set("method", Value::fromString(std::string(method)));
    v.set("params", params.isNull() ? Value::fromMembers({}) : std::move(params));
    return line(v);
}

std::string reply(const Value& id, Value result) {
    auto v = envelope();
    v.set("id", id);
    v.set("result", result.isNull() ? Value::fromMembers({}) : std::move(result));
    return line(v);
}

std::string failure(const Value& id, int code, const std::string& message) {
    auto v = envelope();
    v.set("id", id);
    v.set("error", Value::fromMembers({{"code", Value::fromInt(code)}, {"message", Value::fromString(message)}}));
    return line(v);
}

Value textResult(const std::string& text, bool isError) {
    Value item = Value::fromMembers({{"type", Value::fromString("text")}, {"text", Value::fromString(text)}});
    return Value::fromMembers({{"content", Value::fromItems({std::move(item)})}, {"isError", Value::fromBool(isError)}});
}

std::string resultText(const Value& result) {
    std::string out;
    for (const auto& item : result["content"].items())
        if (item["type"].text() == "text") out += (out.empty() ? "" : "\n") + item["text"].text();
    return out;
}

}
