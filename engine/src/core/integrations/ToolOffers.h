// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <string>
#include <vector>

#include "core/integrations/Services.h"
#include "core/integrations/SettingFields.h"
#include "core/json/Json.h"

namespace hum::integrations {

struct ToolOfferSpec {
    Service service = Service::TextToText;
    std::string tool;
    std::vector<std::string> hints;
    std::string check;
    std::string model;
    json::Value paid;

    bool mayCost() const { return paid.truthy() || paid.isObject(); }
};

enum class AnsweredBy { Tool, App };

bool providesTools(const json::Value& provides);
ToolOfferSpec toolOfferFrom(const json::Value& entry, Service service, AnsweredBy by = AnsweredBy::Tool);
void checkOfferSettings(const ToolOfferSpec& offer, const std::vector<SettingSpec>& settings);

}
