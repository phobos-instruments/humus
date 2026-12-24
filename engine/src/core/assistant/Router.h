// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <cstddef>
#include <string>
#include <utility>
#include <vector>

#include "core/assistant/Skill.h"
#include "core/assistant/ToolRegistry.h"

namespace hum::harness {

struct RouteAsk {
    std::string request;
    std::vector<std::string> before;
    bool playing = false;
    bool emptyPatch = false;
};

struct Pick {
    std::string name;
    double score = 0.0;
    std::string why;
};

struct Route {
    std::vector<Pick> groups;
    std::vector<std::string> names() const;
};

struct Document {
    std::string name;
    std::vector<std::string> words;
};

struct SkillPick {
    const Skill* skill = nullptr;
    double score = 0.0;
};

inline constexpr std::size_t kMostGroups = 2;
inline constexpr double kSkillLead = 1.5;

std::vector<std::string> termsOf(const std::string& text);
bool isQuestion(const std::string& request);
std::vector<std::pair<std::string, double>> bm25(const std::vector<std::string>& query, const std::vector<Document>& documents);
std::vector<Document> groupDocuments(const ToolRegistry& tools);
Route route(const RouteAsk& ask, const ToolRegistry& tools, std::size_t most = kMostGroups);
std::vector<Document> skillDocuments(const SkillCatalogue& skills);
SkillPick routeSkill(const RouteAsk& ask, const SkillCatalogue& skills);

}
