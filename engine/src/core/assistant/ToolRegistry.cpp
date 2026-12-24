// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "core/assistant/ToolRegistry.h"

#include <algorithm>
#include <map>
#include <utility>

#include "core/assistant/HarnessTools.h"

namespace hum::harness {

namespace {

using V = json::Value;

V text(const std::string& s) { return V::fromString(s); }

const std::map<std::string, std::string>& abouts() {
    static const std::map<std::string, std::string> all{
        {"patch", "see the whole patch; remove, rename, replace and resize boxes; disconnect cords"},
        {"params", "text and file parameters, presets"},
        {"notes", "write notes for an instrument; read and write step grids"},
        {"song", "the song's length, loop and clips"},
        {"mix", "balance the whole mix by measuring each sound"},
        {"measure", "hear each box's level and spectrum while playing"},
        {"automation", "draw, clear and switch automation"},
        {"files", "find sound files in the Library and shared folders"},
        {"makers", "make sounds and pictures with integrations"},
        {"session", "look at video, notes on the canvas, undo, batch"},
    };
    return all;
}

}

V ToolEntry::asTool() const {
    return V::fromMembers({{"name", text(name)}, {"description", text(brief)}, {"input_schema", schema}});
}

void ToolRegistry::add(ToolEntry entry) {
    for (auto& t : tools_)
        if (t.name == entry.name) {
            t = std::move(entry);
            return;
        }
    tools_.push_back(std::move(entry));
}

const ToolEntry* ToolRegistry::find(const std::string& name) const {
    for (const auto& t : tools_)
        if (t.name == name) return &t;
    return nullptr;
}

std::vector<std::string> ToolRegistry::groups() const {
    std::vector<std::string> out;
    for (const auto& t : tools_)
        if (!t.core && std::find(out.begin(), out.end(), t.group) == out.end()) out.push_back(t.group);
    return out;
}

std::vector<std::string> ToolRegistry::membersOf(const std::string& group) const {
    std::vector<std::string> out;
    for (const auto& t : tools_)
        if (!t.core && t.group == group) out.push_back(t.name);
    return out;
}

std::vector<const ToolEntry*> ToolRegistry::chosen(const std::set<std::string>& groups) const {
    std::vector<const ToolEntry*> out;
    for (const auto& t : tools_)
        if (t.core || groups.count(t.group) > 0) out.push_back(&t);
    return out;
}

const std::vector<std::string>& inAppOperations() {
    static const std::vector<std::string> names{"list_patch", "list_classes", "describe", "levels", "spectrum", "automix",
                                                "add", "remove", "rename", "replace", "resize", "connect", "disconnect",
                                                "set_param", "set_param_text", "set_tempo", "transport", "add_to_mix",
                                                "presets", "load_preset", "steps", "set_steps", "write_notes", "find_files"};
    return names;
}

void addApiTools(ToolRegistry& registry, const api::Spec& spec, const std::vector<std::string>& names) {
    for (const auto& name : names)
        if (const auto* op = spec.find(name))
            registry.add({op->name, op->group, op->brief.empty() ? op->description : op->brief, op->keywords, kFromApi, op->core, op->input});
}

void addHarnessTools(ToolRegistry& registry, const std::vector<std::string>& skills) {
    const auto cannot = cannotDoTool();
    registry.add({kCannotDo, kFromHarness, cannot["description"].text(), {}, kFromHarness, true, cannot["input_schema"]});
    const auto groups = registry.groups();
    const auto load = loadTool(groups, skills);
    registry.add({kLoad, kFromHarness, load["description"].text(), {}, kFromHarness, true, load["input_schema"]});
}

ToolRegistry inAppRegistry(const std::vector<std::string>& skills) {
    ToolRegistry registry;
    addApiTools(registry, api::humusApi(), inAppOperations());
    addHarnessTools(registry, skills);
    return registry;
}

std::string groupAbout(const std::string& group) {
    const auto found = abouts().find(group);
    return found == abouts().end() ? group : found->second;
}

V loadTool(const std::vector<std::string>& groups, const std::vector<std::string>& skills) {
    V names = V::fromItems({});
    for (const auto& g : groups) names.append(text(g));
    auto items = V::fromMembers({{"type", text("string")}, {"enum", names}});
    auto properties = V::fromMembers({{"groups", V::fromMembers({{"type", text("array")}, {"items", std::move(items)}, {"description", text("The groups of tools to load")}})}});
    if (!skills.empty()) {
        V skillNames = V::fromItems({});
        for (const auto& s : skills) skillNames.append(text(s));
        properties.set("skill", V::fromMembers({{"type", text("string")}, {"enum", skillNames}, {"description", text("A skill whose steps to read")}}));
    }
    auto schema = V::fromMembers({{"type", text("object")}, {"properties", std::move(properties)}});
    const auto about = skills.empty() ? "Load more tools by group, from the list under More tools, when the ones you have are not enough."
                                      : "Load more tools by group, or a skill's steps by name, from the lists under More tools and Skills.";
    return V::fromMembers({{"name", text(kLoad)}, {"description", text(about)}, {"input_schema", std::move(schema)}});
}

}
