// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <string>
#include <vector>

#include "core/json/Json.h"

namespace hum::integrations {

inline constexpr const char* kProgramType = "program";
inline constexpr const char* kTextType = "text";
inline constexpr const char* kUrlType = "url";
inline constexpr const char* kNumberType = "number";
inline constexpr const char* kBooleanType = "boolean";
inline constexpr const char* kChoiceType = "choice";
inline constexpr const char* kFileType = "file";
inline constexpr const char* kFolderType = "folder";
inline constexpr const char* kSecretType = "secret";

enum class Downloaded { Unknown, Yes, No };

struct Option {
    std::string value;
    std::string title;
    Downloaded downloaded = Downloaded::Unknown;
    double bytes = 0.0;
    bool inMemory = false;
    bool runs = true;
    bool canDownload = true;
    std::string page;
    std::string about;
    std::string needs;
};

struct SettingSpec {
    std::string key;
    std::string type;
    std::string title;
    std::string description;
    json::Value fallback;
    std::vector<std::string> look;
    std::vector<Option> options;
    std::vector<Option> known;
    std::string optionsFrom;
    std::string download;
    std::string test;
    std::string pattern;
    json::Value minimum;
    json::Value maximum;
    json::Value when;
    bool required = false;

    const std::string& asks() const { return test.empty() ? optionsFrom : test; }
    bool fillsArgs() const { return type == kTextType || type == kUrlType || type == kNumberType || type == kChoiceType; }
};

SettingSpec settingFrom(const json::Value& v);
std::vector<Option> described(const SettingSpec& s, std::vector<Option> options);
void checkWhen(const json::Value& when, const std::string& where, const std::vector<SettingSpec>& settings, const SettingSpec* self = nullptr);
void checkSettingWhens(const std::vector<SettingSpec>& settings);

}
