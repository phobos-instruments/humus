// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <string>
#include <string_view>
#include <vector>

namespace hum::pluginroll {

struct ParamFacts {
    std::string name;
    bool automatable = true;
    bool meta = false;
    bool generic = true;
    bool bypass = false;
};

std::vector<std::string> words(std::string_view name);
bool namesSomethingKept(std::string_view name);
bool rolls(const ParamFacts& param);

}
