// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "core/assistant/IntegrationTools.h"

#include <algorithm>
#include <cctype>
#include <cstddef>
#include <map>
#include <utility>

#include "core/api/HumusApi.h"

namespace hum::harness {

namespace {

using V = json::Value;

struct Kind {
    const char* kind;
    const char* plural;
    const char* words;
};

const std::vector<Kind>& kinds() {
    static const std::vector<Kind> all{{"sound", "sounds", "sound sample audio generate"},
                                       {"picture", "pictures", "picture image photo artwork cover drawing"},
                                       {"video", "video", "video clip film"},
                                       {"transcript", "words from a sound", "transcribe lyrics words"}};
    return all;
}

std::string snake(const std::string& s) {
    std::string out;
    for (const char c : s) out += std::isalnum((unsigned char) c) != 0 ? (char) std::tolower((unsigned char) c) : '_';
    return out;
}

V schemaFor(const integrations::ClientCommand& c) {
    V schema = c.command.input.isObject() ? c.command.input : V::fromMembers({{"type", V::fromString("object")}});
    if (!schema.has("properties")) schema.set("properties", V::fromMembers({}));
    if (c.runsOn(integrations::kOnBox)) {
        auto properties = schema["properties"];
        properties.set(kBoxKey, V::fromMembers({{"type", V::fromString("string")},
                                                {"description", V::fromString("The box to run it on, as Patch now names it")}}));
        schema.set("properties", std::move(properties));
    }
    return schema;
}

std::string wordsFor(const std::vector<std::string>& makes) {
    std::string out;
    for (const auto& m : makes)
        for (const auto& k : kinds())
            if (m == k.kind) out += std::string(" ") + k.words;
    return out;
}

}

std::string toolNameOf(const std::string& command, const std::string& integration, const ToolRegistry& taken) {
    const auto plain = snake(command);
    return taken.find(plain) == nullptr ? plain : snake(integration) + "_" + plain;
}

void addIntegrationTools(ToolRegistry& registry, const std::vector<integrations::ClientCommand>& commands) {
    for (const auto& c : commands) {
        ToolEntry e;
        e.name = toolNameOf(c.command.id, c.integration, registry);
        e.group = kMakers;
        const auto about = c.command.description.empty() ? c.command.title : c.command.description;
        e.brief = about + " (" + c.integrationName + ")";
        e.makes = c.makes;
        e.keywords = c.command.title + " " + c.integrationName + wordsFor(c.makes);
        e.source = c.integration;
        e.schema = schemaFor(c);
        e.integration = c.integration;
        e.command = c.command.id;
        e.label = c.command.title + " with " + c.integrationName;
        registry.add(std::move(e));
    }
}

ToolRegistry assistantRegistry(const std::vector<std::string>& skills, const std::vector<integrations::ClientCommand>& commands, bool makeSound) {
    ToolRegistry registry;
    addApiTools(registry, api::humusApi(), inAppOperations());
    if (makeSound) {
        addApiTools(registry, api::humusApi(), {kMakeSound});
        if (const auto* found = registry.find(kMakeSound)) {
            auto e = *found;
            e.makes = {"sound"};
            e.keywords += wordsFor(e.makes);
            registry.add(std::move(e));
        }
    }
    addIntegrationTools(registry, commands);
    addHarnessTools(registry, skills);
    return registry;
}

std::string makersLine(const ToolRegistry& registry) {
    std::map<std::string, std::vector<std::string>> by;
    for (const auto& t : registry.all())
        for (const auto& m : t.makes) by[m].push_back(t.name);
    std::string can;
    std::vector<std::string> cannot;
    for (const auto& k : kinds()) {
        const auto found = by.find(k.kind);
        if (found == by.end()) {
            cannot.push_back(k.plural);
            continue;
        }
        can += std::string(can.empty() ? "" : ", ") + k.plural + " (";
        for (std::size_t i = 0; i < found->second.size(); ++i) can += (i == 0 ? "" : ", ") + found->second[i];
        can += ")";
    }
    std::string out = can.empty() ? std::string() : "Makes now: " + can + ". ";
    if (cannot.empty()) return out;
    out += "Nothing switched on makes ";
    for (std::size_t i = 0; i < cannot.size(); ++i)
        out += (i == 0 ? "" : (i + 1 == cannot.size() ? " or " : ", ")) + cannot[i];
    return out + ": for those call cannot_do with reason needs_integration.";
}

V commandCallInput(const ToolEntry& entry, const V& input) {
    V inner = V::fromMembers({});
    for (const auto& [key, value] : input.members())
        if (key != kBoxKey) inner.set(key, value);
    auto out = V::fromMembers({{"integration", V::fromString(entry.integration)},
                               {"command", V::fromString(entry.command)},
                               {"input", std::move(inner)}});
    if (input.has(kBoxKey)) out.set(kBoxKey, input[kBoxKey]);
    return out;
}

}
