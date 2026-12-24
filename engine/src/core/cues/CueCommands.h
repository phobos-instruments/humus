// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <string>
#include <string_view>
#include <vector>

#include "core/json/Json.h"

namespace hum::cues {

enum class Curve { Straight, Smooth, FastIn };

inline constexpr double kMaxSeconds = 600.0;
inline constexpr int kMaxCommands = 32;
inline constexpr std::string_view kCommandsKey = "commands";

struct Command {
    std::string box;
    std::string param;
    double to = 0.0;
    double seconds = 0.0;
    Curve curve = Curve::Smooth;

    bool operator==(const Command& o) const {
        return box == o.box && param == o.param && to == o.to && seconds == o.seconds && curve == o.curve;
    }
};

std::vector<Command> commandsOf(const json::Value& row);
std::vector<Command> commandsAt(std::string_view text, int index);
std::string withCommands(std::string_view text, int index, const std::vector<Command>& commands);
std::string renamedBox(std::string_view text, const std::string& from, const std::string& to);

double eased(Curve curve, double t);
std::string_view curveWord(Curve curve);
Curve curveOf(std::string_view word);

}
