// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "core/plugins/PluginRollRule.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

namespace hum::pluginroll {

namespace {

constexpr std::array<std::string_view, 19> kLevels = {
    "volume", "vol", "gain", "level", "levels", "lvl", "output", "out", "master", "main",
    "makeup", "loudness", "trim", "ceiling", "amp", "amplitude", "db", "headroom", "limiter"};

constexpr std::array<std::string_view, 5> kEnvelope = {"attack", "decay", "sustain", "release", "hold"};

constexpr std::array<std::string_view, 10> kSwitches = {
    "bypass", "mute", "solo", "power", "enable", "enabled", "active", "on", "off", "onoff"};

constexpr std::array<std::string_view, 12> kTuning = {
    "tune", "tuning", "transpose", "octave", "oct", "semi", "semis", "semitone", "semitones",
    "coarse", "key", "root"};

constexpr std::array<std::string_view, 10> kRouting = {
    "midi", "channel", "ch", "cc", "program", "prog", "preset", "bank", "sidechain", "input"};

constexpr std::array<std::string_view, 10> kMachinery = {
    "voices", "polyphony", "poly", "oversampling", "oversample", "quality", "hq", "latency",
    "lookahead", "bypassed"};

constexpr std::array<std::string_view, 9> kActions = {
    "panic", "reset", "learn", "init", "randomize", "randomise", "store", "save", "load"};

template <std::size_t N>
bool among(const std::array<std::string_view, N>& list, const std::string& word) {
    return std::find(list.begin(), list.end(), word) != list.end();
}

bool kept(const std::string& word) {
    return among(kLevels, word) || among(kEnvelope, word) || among(kSwitches, word)
           || among(kTuning, word) || among(kRouting, word) || among(kMachinery, word) || among(kActions, word);
}

bool letter(char c) { return std::isalpha(static_cast<unsigned char>(c)) != 0; }
bool digit(char c) { return std::isdigit(static_cast<unsigned char>(c)) != 0; }
bool upper(char c) { return std::isupper(static_cast<unsigned char>(c)) != 0; }

bool startsWord(std::string_view name, std::size_t i) {
    const char was = name[i - 1], now = name[i];
    if (letter(was) != letter(now) || digit(was) != digit(now)) return true;
    if (!upper(now)) return false;
    return !upper(was) || (i + 1 < name.size() && letter(name[i + 1]) && !upper(name[i + 1]));
}

}

std::vector<std::string> words(std::string_view name) {
    std::vector<std::string> out;
    std::string current;
    for (std::size_t i = 0; i < name.size(); ++i) {
        const char c = name[i];
        if (!letter(c) && !digit(c)) {
            if (!current.empty()) out.push_back(std::move(current));
            current.clear();
            continue;
        }
        if (!current.empty() && startsWord(name, i)) {
            out.push_back(std::move(current));
            current.clear();
        }
        current += static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    }
    if (!current.empty()) out.push_back(std::move(current));
    return out;
}

bool namesSomethingKept(std::string_view name) {
    const auto all = words(name);
    return all.empty() || std::any_of(all.begin(), all.end(), kept);
}

bool rolls(const ParamFacts& param) {
    return param.automatable && !param.meta && param.generic && !param.bypass
           && !namesSomethingKept(param.name);
}

}
