// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <string>
#include <string_view>
#include <vector>

#include "core/json/Json.h"

namespace hum::api {

struct Permission {
    std::string name;
    bool changes = false;
    std::string description;
};

struct Operation {
    std::string name;
    std::string since;
    std::string permission;
    std::string description;
    json::Value input;
    json::Value output;
    std::string brief;
    std::string group;
    bool core = false;
    std::string keywords;
};

struct Spec {
    std::string version;
    std::string instructions;
    std::vector<Permission> permissions;
    std::vector<Operation> operations;

    const Operation* find(std::string_view name) const;
    const Permission* permission(std::string_view name) const;
    bool changesThings(std::string_view operation) const;
};

Spec parseSpec(std::string_view text);
const Spec& humusApi();

json::Value anthropicTools(const Spec& spec);
std::vector<std::string> readOnlyNames(const Spec& spec);

}
