// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/integrations/ModelServerChat.h"

#include <algorithm>
#include <map>
#include <mutex>
#include <string>
#include <vector>

#include "core/assistant/ModelProfile.h"
#include "core/assistant/OllamaWire.h"
#include "gui/common/Localisation.h"
#include "gui/integrations/CompletionsServer.h"
#include "gui/integrations/IntegrationsStore.h"

namespace hum::integrations {

namespace {

constexpr int kShowTimeoutMs = 5000;

juce::var thinkOf(const harness::ModelProfile& profile, const ChatLink& to) {
    if (profile.think == "on") return true;
    if (profile.think == "off") return false;
    if (!profile.think.empty()) return juce::String(profile.think);
    if (profile.thinkLeftToModel || !ModelServerChat::thinksAt(to)) return {};
    return to.think;
}

juce::var optionsOf(const harness::ModelProfile& profile, int contextTokens) {
    auto* options = new juce::DynamicObject();
    const juce::var out(options);
    if (contextTokens > 0) options->setProperty("num_ctx", contextTokens);
    if (profile.sampling.temperature >= 0.0) options->setProperty("temperature", profile.sampling.temperature);
    if (profile.sampling.topP >= 0.0) options->setProperty("top_p", profile.sampling.topP);
    if (profile.sampling.topK >= 0) options->setProperty("top_k", profile.sampling.topK);
    if (profile.replyTokens > 0) options->setProperty("num_predict", profile.replyTokens);
    return out;
}

juce::String settingOf(const char* key) { return juce::String(IntegrationsStore::builtInValue(ModelServerChat::kId, key)).trim(); }

bool usesTools(const juce::var& shown) {
    const auto* abilities = shown["capabilities"].getArray();
    return abilities == nullptr || abilities->contains(juce::var("tools"));
}

bool thinks(const juce::var& shown) {
    const auto* abilities = shown["capabilities"].getArray();
    return abilities != nullptr && abilities->contains(juce::var("thinking"));
}

std::mutex& thinkersLock() {
    static std::mutex lock;
    return lock;
}

std::map<std::string, bool>& thinkers() {
    static std::map<std::string, bool> known;
    return known;
}

std::string thinkerKey(const juce::String& address, const juce::String& model) { return (address + "|" + model).toStdString(); }

void rememberThinker(const juce::String& address, const juce::String& model, const juce::var& shown) {
    if (!shown["capabilities"].isArray()) return;
    const std::lock_guard<std::mutex> g(thinkersLock());
    thinkers()[thinkerKey(address, model)] = thinks(shown);
}

juce::var shownAt(const juce::String& address, const juce::String& model) {
    const auto ask = "{\"model\": " + juce::JSON::toString(model) + "}";
    return juce::JSON::parse(AiClient::post(address + "/api/show", ask, kShowTimeoutMs, nullptr).body);
}

const Option* named(const std::vector<Option>& installed, const std::string& model) {
    for (const auto& o : installed)
        if (o.value == model || o.value == model + ":latest") return &o;
    return nullptr;
}

}

State ModelServerChat::stateFor(const std::vector<Option>& installed, const ChatLink& to) {
    if (installed.empty() && to.server == kOtherServer)
        return {Readiness::NoModel, tr("ai-client.no-model-loaded", "no model is loaded on {address}: load one there", {{"address", to.address}}).toStdString()};
    const auto usable = std::count_if(installed.begin(), installed.end(), [](const Option& o) { return o.runs; });
    if (to.model.isEmpty())
        return usable > 0 ? State{Readiness::NoModel, trn("ai-client.choose-model", "one model on {address} can use tools: choose it",
                                                           "{n} models on {address} can use tools: choose one", (long long) usable,
                                                           {{"address", to.address}}).toStdString()}
                          : State{Readiness::NoModel, tr("ai-client.no-tool-model", "none on {address} can use tools: pull one there",
                                                         {{"address", to.address}}).toStdString()};
    const auto* chosen = named(installed, to.model.toStdString());
    if (chosen == nullptr)
        return {Readiness::NoModel, tr("ai-client.not-pulled", "{model} is not on {address}; pull it there, or choose another",
                                       {{"model", to.model}, {"address", to.address}}).toStdString()};
    if (!chosen->runs)
        return {Readiness::NoModel, tr("ai-client.cannot-use-tools", "{model} cannot use tools, which the Assistant needs; choose another",
                                       {{"model", to.model}}).toStdString()};
    return {Readiness::Ready, tr("ai-client.model-at", "{model} at {address}", {{"model", to.model}, {"address", to.address}}).toStdString()};
}

std::vector<Option> ModelServerChat::modelsIn(const juce::var& tags) {
    juce::StringArray names;
    if (const auto* models = tags["models"].getArray())
        for (const auto& m : *models)
            if (m["name"].isString()) names.addIfNotAlreadyThere(m["name"].toString());
    names.sortNatural();
    std::vector<Option> out;
    for (const auto& n : names) out.push_back({n.toStdString(), n.toStdString()});
    return out;
}

void ModelServerChat::markLoaded(std::vector<Option>& installed, const juce::var& running) {
    for (const auto& loaded : modelsIn(running))
        for (auto& o : installed)
            if (o.value == loaded.value) o.inMemory = true;
}

bool ModelServerChat::hasModel(const std::vector<Option>& installed, const std::string& model) { return named(installed, model) != nullptr; }

bool ModelServerChat::thinksAt(const ChatLink& to) {
    {
        const std::lock_guard<std::mutex> g(thinkersLock());
        if (const auto known = thinkers().find(thinkerKey(to.address, to.model)); known != thinkers().end()) return known->second;
    }
    const auto shown = shownAt(to.address, to.model);
    rememberThinker(to.address, to.model, shown);
    return thinks(shown);
}

void ModelServerChat::markAbilities(std::vector<Option>& installed, const juce::String& address) {
    for (auto& o : installed) {
        const auto shown = shownAt(address, juce::String(o.value));
        rememberThinker(address, juce::String(o.value), shown);
        if (usesTools(shown)) continue;
        o.runs = false;
        o.needs = tr("ai-client.no-tools", "cannot use tools").toStdString();
    }
}

juce::String ModelServerChat::address() {
    return settingOf(settingOf(kServerKey) == kOtherServer ? kServerAddressKey : kAddressKey).trimCharactersAtEnd("/");
}

ChatLink ModelServerChat::link() const {
    return {address(), settingOf(kModelKey), settingOf(kContextKey).getIntValue(), settingOf(kServerKey), settingOf(kThinkKey) == "true"};
}

ModelList ModelServerChat::modelsAt(const ChatLink& to) const {
    auto list = to.server == kOtherServer ? completions::modelsAt(to) : ollamaModelsAt(to);
    if (list.state.readiness == Readiness::NotAnswering) return list;
    list.state = stateFor(list.models, to);
    return list;
}

juce::var ModelServerChat::answer(const AiClient::ChatRequest& request, const ChatLink& to, juce::String& error, AiClient::Ticket* ticket) const {
    return to.server == kOtherServer ? completions::answer(request, to, error, ticket) : ollamaAnswer(request, to, error, ticket);
}

ModelList ModelServerChat::ollamaModelsAt(const ChatLink& to) {
    const auto reply = AiClient::get(to.address + "/api/tags");
    const auto tags = juce::JSON::parse(reply.body);
    if (reply.error.isNotEmpty() || !tags["models"].isArray())
        return {{}, {Readiness::NotAnswering, (reply.error.isNotEmpty() ? reply.error : to.address).toStdString()}};
    ModelList list{modelsIn(tags), {}};
    markLoaded(list.models, juce::JSON::parse(AiClient::get(to.address + "/api/ps").body));
    markAbilities(list.models, to.address);
    return list;
}

juce::var ModelServerChat::ollamaAnswer(const AiClient::ChatRequest& request, const ChatLink& to, juce::String& error, AiClient::Ticket* ticket) {
    auto* body = new juce::DynamicObject();
    const juce::var json(body);
    body->setProperty("model", to.model);
    body->setProperty("stream", false);
    const auto profile = harness::profileFor(to.model.toStdString(), to.contextTokens, to.think);
    if (const auto think = thinkOf(profile, to); !think.isVoid()) body->setProperty("think", think);
    if (const auto options = optionsOf(profile, to.contextTokens); options.getDynamicObject()->getProperties().size() > 0)
        body->setProperty("options", options);
    body->setProperty("messages", ollamaMessagesFromAnthropic(request.system, request.messages));
    if (!request.tools.isVoid()) body->setProperty("tools", ollamaToolsFromAnthropic(request.tools));
    const auto reply = AiClient::post(to.address + "/api/chat", juce::JSON::toString(json, true), kAnswerTimeoutMs, ticket);
    if (reply.error.isNotEmpty()) {
        error = tr("ai-client.error-at-ollama", "{error} (Ollama at {address})", {{"error", reply.error}, {"address", to.address}});
        return {};
    }
    const auto r = juce::JSON::parse(reply.body);
    if (r["error"].isString()) error = tr("ai-client.ollama-error", "Ollama: {message}", {{"message", r["error"].toString()}});
    else if (!r["message"].isObject())
        error = tr("ai-client.malformed-reply-from-ollama", "Malformed reply from Ollama at {address}", {{"address", to.address}});
    return error.isEmpty() ? anthropicResponseFromOllama(r) : juce::var();
}

}
