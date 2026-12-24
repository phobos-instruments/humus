// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <array>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "core/integrations/SettingFields.h"
#include "core/json/Json.h"

namespace hum::integrations {

inline constexpr const char* kOnSlot = "slot";
inline constexpr const char* kOnBox = "box";
inline constexpr const char* kOnCanvas = "canvas";
inline constexpr const char* kOnSettings = "settings";
inline constexpr const char* kGenerateGroup = "generate";
inline constexpr const char* kNoResult = "none";
inline constexpr const char* kFileResult = "file";
inline constexpr const char* kTextResult = "text";
inline constexpr std::string_view kAudioPage = "audio";
inline constexpr std::string_view kGraphicsPage = "graphics";
inline constexpr std::string_view kMidiPage = "midi";
inline constexpr std::string_view kVideoPage = "video";
inline constexpr std::array<std::string_view, 4> kSectionPages{kAudioPage, kGraphicsPage, kMidiPage, kVideoPage};

struct CommandSpec {
    std::string id;
    std::string title;
    std::string description;
    json::Value input;
    std::string result = kNoResult;
    json::Value paid;

    bool mayCost() const { return paid.truthy() || paid.isObject(); }
};

struct MenuSpec {
    std::string command;
    std::string on;
    std::string group;
    std::vector<std::pair<std::string, std::vector<std::string>>> when;
};

struct ButtonSpec {
    std::string id;
    std::string title;
    std::string command;
};

struct SectionSpec {
    std::string page;
    std::string title;
    std::vector<std::string> settings;
};

struct Contributes {
    std::vector<CommandSpec> commands;
    std::vector<MenuSpec> menus;
    std::vector<ButtonSpec> buttons;
    std::vector<SectionSpec> sections;

    const CommandSpec* command(std::string_view id) const;
};

Contributes contributesFrom(const json::Value& v);
void checkSections(const std::vector<SectionSpec>& sections, const std::vector<SettingSpec>& settings);
void checkCommandsPaid(const std::vector<CommandSpec>& commands, const std::vector<SettingSpec>& settings);

}
