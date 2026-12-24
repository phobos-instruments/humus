// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <cstddef>
#include <string>
#include <vector>

#include "core/json/Json.h"

namespace hum::harness {

struct Step {
    std::string tool;
    json::Value input;
    std::string result;
};

enum class ChangeKind {
    Added, Removed, Renamed, Replaced, Resized, Connected, Disconnected, Set, Tempo, Notes, Steps, Mixed, Balanced,
    Preset, Muted, Automation, Song, Other
};

struct Change {
    ChangeKind kind = ChangeKind::Other;
    std::string box;
    std::string other;
    std::string detail;
};

inline constexpr std::size_t kMostChangesNamed = 6;

bool succeeded(const Step& step);
std::vector<Change> changesOf(const std::vector<Step>& steps);
std::vector<std::string> madeOf(const std::vector<Step>& steps);
std::string outcomeForModel(const std::vector<Change>& changes, const std::vector<std::string>& made = {});

}
