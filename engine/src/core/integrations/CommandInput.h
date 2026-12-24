// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <string>
#include <vector>

#include "core/json/Json.h"

namespace hum::integrations {

struct InputField {
    std::string key;
    std::string type;
    std::string title;
    std::string description;
    std::vector<std::string> choices;
    json::Value fallback;
    bool hasMinimum = false;
    bool hasMaximum = false;
    double minimum = 0.0;
    double maximum = 0.0;
    bool required = false;
};

bool asksForInput(const json::Value& schema);
std::vector<InputField> inputFields(const json::Value& schema);
json::Value inputDefaults(const json::Value& schema);
json::Value filledInput(const json::Value& schema, const json::Value& given);
json::Value fieldValue(const InputField& field, const std::string& typed);
std::vector<std::string> inputProblems(const json::Value& schema, const json::Value& input);

}
