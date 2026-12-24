// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <cstddef>
#include <functional>
#include <string>
#include <vector>

#include "core/integrations/IntegrationManifest.h"
#include "core/json/Json.h"

namespace hum::integrations {

inline constexpr std::size_t kMostOptions = 500;

enum class SettingFault { None, Needed, NotANumber, OutOfRange, NotALink, NotAnOption };

using StoredSetting = std::function<std::string(const SettingSpec&)>;

std::string settingText(const SettingSpec& s, const std::string& stored);
json::Value settingValue(const SettingSpec& s, const std::string& stored);
bool settingShown(const SettingSpec& s, const std::vector<SettingSpec>& all, const StoredSetting& stored);
bool paidNow(const json::Value& paid, const std::vector<SettingSpec>& all, const StoredSetting& stored);
bool offerCosts(const ToolOfferSpec& offer, const std::vector<SettingSpec>& all, const StoredSetting& stored);
bool anythingCosts(const Manifest& m, const StoredSetting& stored);
bool settingRequired(const Manifest& m, const SettingSpec& s);
SettingFault settingFault(const SettingSpec& s, const std::string& typed);
std::vector<const SettingSpec*> missingSettings(const Manifest& m, const StoredSetting& stored);
json::Value settingsObject(const Manifest& m, const StoredSetting& stored);
std::vector<Option> optionsFromAnswer(const json::Value& structured, const std::string& text);

}
