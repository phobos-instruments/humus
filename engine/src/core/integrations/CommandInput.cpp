// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "core/integrations/CommandInput.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdlib>

#include "core/api/SchemaCheck.h"

namespace hum::integrations {

namespace {

constexpr const char* kString = "string";
constexpr const char* kInteger = "integer";
constexpr const char* kNumber = "number";

bool listed(const json::Value& list, const std::string& key) {
    const auto& items = list.items();
    return std::any_of(items.begin(), items.end(), [&key](const json::Value& v) { return v.text() == key; });
}

bool wholeNumber(const std::string& text, double& out) {
    char* end = nullptr;
    out = std::strtod(text.c_str(), &end);
    return end != text.c_str() && *end == '\0' && std::isfinite(out);
}

}

bool asksForInput(const json::Value& schema) { return !schema["properties"].members().empty(); }

std::vector<InputField> inputFields(const json::Value& schema) {
    std::vector<InputField> out;
    for (const auto& [key, v] : schema["properties"].members()) {
        InputField f;
        f.key = key;
        f.type = v["type"].text();
        f.title = v.has("title") ? v["title"].text() : key;
        f.description = v["description"].text();
        for (const auto& c : v["enum"].items()) f.choices.push_back(c.text());
        f.fallback = v["default"];
        f.hasMinimum = v.has("minimum");
        f.hasMaximum = v.has("maximum");
        f.minimum = v["minimum"].number();
        f.maximum = v["maximum"].number();
        f.required = listed(schema["required"], key);
        out.push_back(std::move(f));
    }
    return out;
}

json::Value inputDefaults(const json::Value& schema) {
    auto out = json::Value::fromMembers({});
    for (const auto& [key, field] : schema["properties"].members())
        if (field.has("default")) out.set(key, field["default"]);
    return out;
}

json::Value filledInput(const json::Value& schema, const json::Value& given) {
    auto input = inputDefaults(schema);
    for (const auto& [key, value] : given.members()) input.set(key, value);
    return input;
}

json::Value fieldValue(const InputField& field, const std::string& typed) {
    if (field.type == kString) return typed.empty() ? json::Value() : json::Value::fromString(typed);
    if (field.type != kInteger && field.type != kNumber) return json::Value::fromBool(typed == "true");
    double n = 0.0;
    if (!wholeNumber(typed, n)) return typed.empty() ? json::Value() : json::Value::fromString(typed);
    if (field.type == kInteger && n == std::floor(n)) return json::Value::fromInt((std::int64_t) n);
    return json::Value::fromDouble(n);
}

std::vector<std::string> inputProblems(const json::Value& schema, const json::Value& input) {
    if (schema.isNull()) return {};
    return api::schemaProblems(schema, input);
}

}
