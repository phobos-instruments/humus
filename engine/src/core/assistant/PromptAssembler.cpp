// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "core/assistant/PromptAssembler.h"

#include <algorithm>
#include <cstddef>
#include <string>
#include <vector>

#include "core/assistant/HarnessTools.h"
#include "core/assistant/IntegrationTools.h"

namespace hum::harness {

std::string toolIndex(const ToolRegistry& registry) {
    std::string out = "More tools, by group: call load with a group to get its tools.";
    for (const auto& group : registry.groups()) {
        out += "\n- " + group + ": " + groupAbout(group) + " (";
        const auto members = registry.membersOf(group);
        for (std::size_t i = 0; i < members.size(); ++i) out += (i == 0 ? "" : ", ") + members[i];
        out += ")";
    }
    return out;
}

std::string skillIndex(const SkillCatalogue& skills) {
    std::string out = "Skills, steps for the requests they fit: call load with a skill to read one.";
    for (const auto* s : skills.sorted()) out += "\n- " + s->name + ": " + s->firstSentence();
    return out;
}

std::string withSkill(const std::string& card, const Skill& skill) {
    return card + "\n\nSkill for this request, " + skill.name + ":\n" + skill.body;
}

std::string skillAnswer(const Skill& skill) { return "Skill " + skill.name + ":\n" + skill.body; }

std::vector<std::string> skillNames(const SkillCatalogue& skills) {
    std::vector<std::string> out;
    for (const auto* s : skills.sorted()) out.push_back(s->name);
    return out;
}

Assembled assemble(const std::string& rules, const ToolRegistry& registry, const std::set<std::string>& groups, bool routed,
                   const SkillCatalogue* skills) {
    Assembled a;
    a.tools = json::Value::fromItems({});
    const auto makers = makersLine(registry);
    if (!routed) {
        a.system = makers.empty() ? rules : rules + "\n\n" + makers;
        for (const auto& t : registry.all())
            if (t.name != kLoad) a.tools.append(t.asTool());
        return a;
    }
    a.system = rules + "\n\n" + toolIndex(registry);
    if (!makers.empty()) a.system += "\n\n" + makers;
    if (skills != nullptr && !skills->empty()) a.system += "\n\n" + skillIndex(*skills);
    for (const auto* t : registry.chosen(groups)) a.tools.append(t->asTool());
    return a;
}

std::vector<std::string> knownGroups(const ToolRegistry& registry, const json::Value& asked) {
    const auto all = registry.groups();
    std::vector<std::string> named;
    if (asked["groups"].isString()) named.push_back(asked["groups"].text());
    for (const auto& g : asked["groups"].items()) named.push_back(g.text());
    std::vector<std::string> out;
    for (const auto& g : named)
        if (std::find(all.begin(), all.end(), g) != all.end() && std::find(out.begin(), out.end(), g) == out.end()) out.push_back(g);
    return out;
}

GroupLoad groupsToLoad(const ToolRegistry& registry, const json::Value& asked, const std::set<std::string>& given,
                       std::size_t most) {
    GroupLoad load;
    for (const auto& g : knownGroups(registry, asked)) {
        if (given.count(g) > 0) load.already.push_back(g);
        else if (load.loaded.size() < most) load.loaded.push_back(g);
        else load.leftOut.push_back(g);
    }
    return load;
}

namespace {

std::string joined(const std::vector<std::string>& names) {
    std::string out;
    for (std::size_t i = 0; i < names.size(); ++i) out += (i == 0 ? "" : ", ") + names[i];
    return out;
}

}

std::string loadAnswer(const ToolRegistry& registry, const GroupLoad& load) {
    if (load.loaded.empty() && load.already.empty()) {
        std::string out = "error: no such group. The groups are:";
        for (const auto& g : registry.groups()) out += " " + g;
        return out + ".";
    }
    std::string out;
    if (!load.loaded.empty()) {
        out = "Loaded";
        for (const auto& g : load.loaded) out += " " + g + " (" + joined(registry.membersOf(g)) + ")";
        out += ".";
    }
    if (!load.already.empty()) out += (out.empty() ? "" : " ") + std::string("You have ") + joined(load.already) + " already.";
    if (!load.leftOut.empty())
        out += " Not loaded: " + joined(load.leftOut) + ". Load at most " + std::to_string(load.loaded.size())
               + " groups at a time, only for a step you are about to take.";
    return out + " Call the tools in your next reply.";
}

}
