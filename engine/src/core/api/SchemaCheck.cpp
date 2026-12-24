// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "core/api/SchemaCheck.h"

#include <cmath>
#include <cstddef>
#include <string_view>

namespace hum::api {

namespace {

std::string fieldNames(const json::Value& props) {
    std::string names;
    for (const auto& [key, value] : props.members()) names += (names.empty() ? "" : ", ") + key;
    return names.empty() ? std::string("nothing") : names;
}

bool isA(const json::Value& v, std::string_view type) {
    if (type == "object") return v.isObject();
    if (type == "array") return v.isArray();
    if (type == "string") return v.isString();
    if (type == "boolean") return v.isBool();
    if (type == "null") return v.isNull();
    if (type == "number") return v.isNumber();
    if (type == "integer") return v.kind() == json::Value::Kind::Int || (v.isNumber() && std::floor(v.number()) == v.number());
    return false;
}

bool typeFits(const json::Value& type, const json::Value& v) {
    if (type.isNull()) return true;
    if (type.isString()) return isA(v, type.text());
    for (const auto& t : type.items())
        if (isA(v, t.text())) return true;
    return false;
}

void check(const json::Value& schema, const json::Value& v, const std::string& at, std::vector<std::string>& out) {
    if (!typeFits(schema["type"], v)) {
        out.push_back(at + ": not " + json::write(schema["type"]) + " but " + json::write(v).substr(0, 60));
        return;
    }
    if (schema.has("enum")) {
        bool listed = false;
        for (const auto& e : schema["enum"].items()) listed = listed || json::write(e) == json::write(v);
        if (!listed) out.push_back(at + ": " + json::write(v) + " is not one of " + json::write(schema["enum"]));
    }
    if (v.isNumber() && schema["minimum"].isNumber() && v.number() < schema["minimum"].number())
        out.push_back(at + ": " + json::write(v) + " is below " + json::write(schema["minimum"]));
    if (v.isNumber() && schema["maximum"].isNumber() && v.number() > schema["maximum"].number())
        out.push_back(at + ": " + json::write(v) + " is above " + json::write(schema["maximum"]));
    if (v.isObject()) {
        for (const auto& r : schema["required"].items())
            if (!v.has(r.text())) out.push_back(at + ": no " + r.text());
        const auto& props = schema["properties"];
        for (const auto& [key, value] : v.members()) {
            if (props.has(key)) check(props[key], value, at + "." + key, out);
            else if (schema["additionalProperties"].isObject()) check(schema["additionalProperties"], value, at + "." + key, out);
            else if (schema["additionalProperties"].isBool() && !schema["additionalProperties"].truthy())
                out.push_back(at + "." + key + ": not taken here; it takes " + fieldNames(props));
        }
    }
    if (v.isArray() && schema.has("items"))
        for (std::size_t i = 0; i < v.items().size(); ++i)
            check(schema["items"], v.items()[i], at + "[" + std::to_string(i) + "]", out);
}

}

std::vector<std::string> schemaProblems(const json::Value& schema, const json::Value& value) {
    std::vector<std::string> out;
    check(schema, value, "$", out);
    return out;
}

}
