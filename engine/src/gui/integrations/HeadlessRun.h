// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <functional>
#include <ostream>
#include <string>
#include <utility>
#include <vector>

namespace hum::integrations {

inline constexpr double kHeadlessRunSeconds = 600.0;

struct HeadlessRun {
    std::string folder;
    std::string command;
    std::string input;
    std::vector<std::pair<std::string, std::string>> settings;
    std::string box;
    std::string patch;
    double seconds = kHeadlessRunSeconds;
};

using Pump = std::function<void(const std::function<bool()>& done)>;

int runHeadless(const HeadlessRun& run, std::ostream& out, const Pump& pump);

}
