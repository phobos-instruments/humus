// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/integrations/CompletionsServer.h"

#include "core/assistant/ModelProfile.h"
#include "core/assistant/OllamaWire.h"
#include "gui/common/Localisation.h"

namespace hum::integrations::completions {

namespace {

juce::var object() { return juce::var(new juce::DynamicObject()); }

void set(juce::var& v, const char* key, const juce::var& value) { v.getDynamicObject()->setProperty(key, value); }

juce::var message(const char* role, const juce::var& content) {
    auto m = object();
    set(m, "role", role);
    set(m, "content", content);
    return m;
}

juce::var assistantTurn(const juce::Array<juce::var>& blocks) {
    juce::String text;
    juce::Array<juce::var> calls;
    for (const auto& b : blocks) {
        const auto type = b["type"].toString();
        if (type == "text") text << b["text"].toString();
        if (type != "tool_use") continue;
        auto fn = object();
        set(fn, "name", b["name"]);
        set(fn, "arguments", juce::JSON::toString(b["input"], true));
        auto call = object();
        set(call, "id", b["id"]);
        set(call, "type", "function");
        set(call, "function", fn);
        calls.add(call);
    }
    auto m = message("assistant", text);
    if (!calls.isEmpty()) set(m, "tool_calls", calls);
    return m;
}

void personTurn(const juce::Array<juce::var>& blocks, juce::Array<juce::var>& out) {
    for (const auto& b : blocks) {
        const auto type = b["type"].toString();
        if (type == "text") out.add(message("user", b["text"].toString()));
        if (type != "tool_result") continue;
        auto m = message("tool", b["content"].toString());
        set(m, "tool_call_id", b["tool_use_id"]);
        out.add(m);
    }
}

juce::var toolUse(const juce::var& call, int index) {
    const auto fn = call["function"];
    auto input = fn["arguments"];
    if (input.isString()) input = juce::JSON::parse(input.toString());
    const auto id = call["id"].toString();
    auto b = object();
    set(b, "type", "tool_use");
    set(b, "id", id.isNotEmpty() ? id : "call_" + juce::String(index));
    set(b, "name", fn["name"]);
    set(b, "input", input.isObject() ? input : object());
    return b;
}

juce::var bodyOf(const AiClient::ChatRequest& request, const ChatLink& to) {
    const auto profile = harness::profileFor(to.model.toStdString(), to.contextTokens, to.think);
    auto body = object();
    set(body, "model", to.model);
    set(body, "stream", false);
    set(body, "messages", messagesFrom(request.system, request.messages));
    if (!request.tools.isVoid()) set(body, "tools", ollamaToolsFromAnthropic(request.tools));
    if (profile.replyTokens > 0) set(body, "max_tokens", profile.replyTokens);
    if (profile.sampling.temperature >= 0.0) set(body, "temperature", profile.sampling.temperature);
    if (profile.sampling.topP >= 0.0) set(body, "top_p", profile.sampling.topP);
    if (profile.sampling.topK >= 0) set(body, "top_k", profile.sampling.topK);
    return body;
}

juce::var firstMessage(const juce::var& reply) {
    const auto* choices = reply["choices"].getArray();
    return choices != nullptr && !choices->isEmpty() ? choices->getReference(0)["message"] : juce::var();
}

juce::String errorIn(const juce::var& reply) {
    const auto e = reply["error"];
    if (e.isString()) return e.toString();
    return e["message"].isString() ? e["message"].toString() : juce::String();
}

}

juce::var messagesFrom(const juce::String& system, const juce::var& messages) {
    juce::Array<juce::var> out;
    if (system.isNotEmpty()) out.add(message("system", system));
    if (const auto* all = messages.getArray())
        for (const auto& m : *all) {
            const auto role = m["role"].toString();
            const auto content = m["content"];
            if (!content.isArray()) out.add(message(role == "assistant" ? "assistant" : "user", content.toString()));
            else if (role == "assistant") out.add(assistantTurn(*content.getArray()));
            else personTurn(*content.getArray(), out);
        }
    return out;
}

juce::String withoutThinking(const juce::String& text) {
    const auto open = text.indexOf("<think>");
    const auto close = text.indexOf("</think>");
    if (open < 0 || close < open) return text;
    return (text.substring(0, open) + text.substring(close + 8)).trim();
}

juce::var responseFrom(const juce::var& reply) {
    const auto said = firstMessage(reply);
    juce::Array<juce::var> content;
    if (const auto text = withoutThinking(said["content"].toString()); text.isNotEmpty()) {
        auto b = object();
        set(b, "type", "text");
        set(b, "text", text);
        content.add(b);
    }
    int index = 0;
    if (const auto* calls = said["tool_calls"].getArray())
        for (const auto& c : *calls) content.add(toolUse(c, index++));
    auto r = object();
    set(r, "content", content);
    set(r, "stop_reason", index > 0 ? "tool_use" : "end_turn");
    return r;
}

std::vector<Option> modelsIn(const juce::var& listed) {
    juce::StringArray names;
    if (const auto* data = listed["data"].getArray())
        for (const auto& m : *data)
            if (m["id"].isString()) names.addIfNotAlreadyThere(m["id"].toString());
    names.sortNatural();
    std::vector<Option> out;
    for (const auto& n : names) out.push_back({n.toStdString(), n.toStdString()});
    return out;
}

ModelList modelsAt(const ChatLink& to) {
    const auto reply = AiClient::get(to.address + "/models");
    const auto listed = juce::JSON::parse(reply.body);
    if (reply.error.isNotEmpty() || !listed["data"].isArray())
        return {{}, {Readiness::NotAnswering, (reply.error.isNotEmpty() ? reply.error : to.address).toStdString()}};
    return {modelsIn(listed), {Readiness::Ready, {}}};
}

juce::var answer(const AiClient::ChatRequest& request, const ChatLink& to, juce::String& error, AiClient::Ticket* ticket) {
    const auto reply = AiClient::post(to.address + "/chat/completions", juce::JSON::toString(bodyOf(request, to), true), kAnswerTimeoutMs, ticket);
    if (reply.error.isNotEmpty()) {
        error = tr("ai-client.error-at-server", "{error} (model server at {address})", {{"error", reply.error}, {"address", to.address}});
        return {};
    }
    const auto r = juce::JSON::parse(reply.body);
    if (const auto said = errorIn(r); said.isNotEmpty())
        error = tr("ai-client.server-error", "Model server: {message}", {{"message", said}});
    else if (!firstMessage(r).isObject())
        error = tr("ai-client.malformed-reply-from-server", "Malformed reply from the model server at {address}", {{"address", to.address}});
    return error.isEmpty() ? responseFrom(r) : juce::var();
}

}
