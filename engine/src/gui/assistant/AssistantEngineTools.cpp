// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/assistant/AssistantEngine.h"

#include <algorithm>
#include <string>
#include <utility>
#include <vector>

#include "core/assistant/HarnessTools.h"
#include "core/assistant/IntegrationTools.h"
#include "core/assistant/ModelProfile.h"
#include "core/assistant/PromptAssembler.h"
#include "core/assistant/Router.h"
#include "core/assistant/Skill.h"
#include "gui/api/ToolInput.h"
#include "gui/assistant/SkillSources.h"
#include "gui/common/Localisation.h"

namespace hum {

void AssistantEngine::loadSkills() {
    skills_ = harness::overrides().skills == "off" ? harness::SkillCatalogue() : assistantSkills();
}

bool AssistantEngine::skillReady(const harness::SkillAsk& asked) {
    loadSkills();
    if (skills_.find(asked.name) != nullptr) return true;
    juce::StringArray names;
    for (const auto* s : skills_.sorted()) names.add("/" + juce::String(s->name));
    const auto list = names.joinIntoString(", ");
    if (names.isEmpty()) line("error", tr("assistant-engine.no-skills", "There are no skills here yet."));
    else if (asked.name.empty() || asked.name == "skills")
        line("tool", tr("assistant-engine.skills", "Skills to start a request with: {skills}", {{"skills", list}}));
    else
        line("error", tr("assistant-engine.no-such-skill", "No skill is called /{name}. Skills to start a request with: {skills}",
                         {{"name", juce::String(asked.name)}, {"skills", list}}));
    return false;
}

void AssistantEngine::chooseSkill(const std::string& name) {
    if (const auto* skill = skills_.find(name)) {
        skill_ = name;
        addSkillGroups(*skill);
    }
}

const harness::Skill* AssistantEngine::loadedSkill(const ToolCall& call) const {
    return call.name == harness::kLoad ? skills_.find(call.input["skill"].toString().toStdString()) : nullptr;
}

juce::String AssistantEngine::followingLine(const harness::Skill& skill) {
    return juce::String(skill.title());
}

void AssistantEngine::routeTools(const harness::PatchFacts& facts) {
    loadSkills();
    registry_ = harness::assistantRegistry(harness::skillNames(skills_), tools_.offeredCommands(), tools_.canMakeSound());
    const bool empty = std::none_of(facts.boxes.begin(), facts.boxes.end(), [](const harness::BoxFact& b) { return !b.isOutput; });
    const harness::RouteAsk ask{request_.toStdString(), lastGroups_, facts.playing, empty};
    const auto names = harness::route(ask, registry_).names();
    groups_ = {names.begin(), names.end()};
    skill_.clear();
    if (const auto pick = harness::routeSkill(ask, skills_); pick.skill != nullptr) {
        skill_ = pick.skill->name;
        addSkillGroups(*pick.skill);
    }
}

void AssistantEngine::addSkillGroups(const harness::Skill& skill) {
    const auto offered = registry_.groups();
    for (const auto& g : skill.groups)
        if (std::find(offered.begin(), offered.end(), g) != offered.end()) groups_.insert(g);
}

bool AssistantEngine::loadTools(const ToolCall& call, std::vector<std::pair<juce::String, juce::String>>& results) {
    if (call.name == harness::kLoad) {
        const auto input = toolinput::fromVar(call.input);
        const auto load = harness::groupsToLoad(registry_, input, groups_, harness::kMostGroups);
        groups_.insert(load.loaded.begin(), load.loaded.end());
        std::string answer;
        if (const auto* skill = skills_.find(input["skill"].text())) {
            addSkillGroups(*skill);
            answer = harness::skillAnswer(*skill);
            if (!load.loaded.empty() || !load.already.empty()) answer += "\n\n" + harness::loadAnswer(registry_, load);
        } else {
            answer = harness::loadAnswer(registry_, load);
        }
        results.emplace_back(call.id, juce::String(answer));
        return true;
    }
    if (const auto* tool = registry_.find(call.name.toStdString()); tool != nullptr && !tool->core) groups_.insert(tool->group);
    return false;
}

ToolCall AssistantEngine::commandCall(const ToolCall& asked, const harness::ToolEntry& entry) {
    groups_.insert(entry.group);
    ToolCall c;
    c.id = asked.id;
    c.name = harness::kRunCommand;
    c.input = toolinput::asVar(harness::commandCallInput(entry, toolinput::fromVar(asked.input)));
    return c;
}

}
