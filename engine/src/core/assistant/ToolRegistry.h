// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <set>
#include <string>
#include <vector>

#include "core/api/HumusApi.h"
#include "core/json/Json.h"

namespace hum::harness {

struct ToolEntry {
    std::string name;
    std::string group;
    std::string brief;
    std::string keywords;
    std::string source;
    bool core = false;
    json::Value schema;
    std::string integration;
    std::string command;
    std::string label;
    std::vector<std::string> makes;

    json::Value asTool() const;
};

class ToolRegistry {
public:
    void add(ToolEntry entry);
    const std::vector<ToolEntry>& all() const { return tools_; }
    const ToolEntry* find(const std::string& name) const;
    std::vector<std::string> groups() const;
    std::vector<std::string> membersOf(const std::string& group) const;
    std::vector<const ToolEntry*> chosen(const std::set<std::string>& groups) const;

private:
    std::vector<ToolEntry> tools_;
};

inline constexpr const char* kFromApi = "api";
inline constexpr const char* kFromHarness = "harness";

const std::vector<std::string>& inAppOperations();
void addApiTools(ToolRegistry& registry, const api::Spec& spec, const std::vector<std::string>& names);
void addHarnessTools(ToolRegistry& registry, const std::vector<std::string>& skills = {});
ToolRegistry inAppRegistry(const std::vector<std::string>& skills = {});
std::string groupAbout(const std::string& group);
json::Value loadTool(const std::vector<std::string>& groups, const std::vector<std::string>& skills = {});

}
