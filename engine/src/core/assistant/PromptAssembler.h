// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <cstddef>
#include <set>
#include <string>
#include <vector>

#include "core/assistant/Skill.h"
#include "core/assistant/ToolRegistry.h"
#include "core/json/Json.h"

namespace hum::harness {

struct Assembled {
    std::string system;
    json::Value tools;
};

std::string toolIndex(const ToolRegistry& registry);
std::string skillIndex(const SkillCatalogue& skills);
Assembled assemble(const std::string& rules, const ToolRegistry& registry, const std::set<std::string>& groups, bool routed,
                   const SkillCatalogue* skills = nullptr);
std::string withSkill(const std::string& card, const Skill& skill);
std::string skillAnswer(const Skill& skill);
std::vector<std::string> skillNames(const SkillCatalogue& skills);
struct GroupLoad {
    std::vector<std::string> loaded;
    std::vector<std::string> already;
    std::vector<std::string> leftOut;
};

std::vector<std::string> knownGroups(const ToolRegistry& registry, const json::Value& asked);
GroupLoad groupsToLoad(const ToolRegistry& registry, const json::Value& asked, const std::set<std::string>& given,
                       std::size_t most);
std::string loadAnswer(const ToolRegistry& registry, const GroupLoad& load);

}
