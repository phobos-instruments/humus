// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <string>
#include <vector>

#include "hum/LayoutSpec.h"

namespace hum::outputmenu {

struct Choice {
    std::string param;
    std::vector<std::string> options;
};

struct Pick {
    std::string param;
    int index = 0;
};

inline std::vector<Choice> choicesOn(const LayoutSpec& face) {
    std::vector<Choice> out;
    for (const auto& c : face.controls)
        if (c.type == LayoutSpec::ControlType::Combo && !c.param.empty() && !c.options.empty()
            && c.extra.count("reclass") == 0)
            out.push_back({c.param, c.options});
    return out;
}

}
