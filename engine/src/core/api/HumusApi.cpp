// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "core/api/HumusApi.h"

#include <utility>

#include "core/api/HumusApiText.h"

namespace hum::api {

const Operation* Spec::find(std::string_view name) const {
    for (const auto& op : operations)
        if (op.name == name) return &op;
    return nullptr;
}

const Permission* Spec::permission(std::string_view name) const {
    for (const auto& p : permissions)
        if (p.name == name) return &p;
    return nullptr;
}

bool Spec::changesThings(std::string_view operation) const {
    const auto* op = find(operation);
    const auto* p = op != nullptr ? permission(op->permission) : nullptr;
    return p == nullptr || p->changes;
}

Spec parseSpec(std::string_view text) {
    const auto root = json::parse(text);
    Spec spec;
    spec.version = root["version"].text();
    spec.instructions = root["instructions"].text();
    for (const auto& [name, p] : root["permissions"].members())
        spec.permissions.push_back({name, p["changes"].truthy(), p["description"].text()});
    for (const auto& op : root["operations"].items())
        spec.operations.push_back({op["name"].text(), op["since"].text(), op["permission"].text(), op["description"].text(), op["input"],
                                   op["output"], op["brief"].text(), op["group"].text(), op["core"].truthy(), op["keywords"].text()});
    return spec;
}

const Spec& humusApi() {
    static const Spec spec = parseSpec(std::string_view(reinterpret_cast<const char*>(kHumusApiBytes), kHumusApiSize));
    return spec;
}

json::Value anthropicTools(const Spec& spec) {
    auto tools = json::Value::fromItems({});
    for (const auto& op : spec.operations)
        tools.append(json::Value::fromMembers({{"name", json::Value::fromString(op.name)},
                                               {"description", json::Value::fromString(op.description)},
                                               {"input_schema", op.input}}));
    return tools;
}

std::vector<std::string> readOnlyNames(const Spec& spec) {
    std::vector<std::string> names;
    for (const auto& op : spec.operations)
        if (!spec.changesThings(op.name)) names.push_back(op.name);
    return names;
}

}
