// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <cstddef>
#include <string>
#include <vector>

#include "hum/LayoutSpec.h"

namespace hum::lists {

struct ControlGroup {
    std::string title;
    std::vector<std::string> params;
};

inline std::vector<ControlGroup> groupBySection(const LayoutSpec& spec, const std::vector<std::string>& params) {
    using CT = LayoutSpec::ControlType;
    std::vector<const LayoutSpec::Control*> sections;
    for (const auto& c : spec.controls)
        if (c.type == CT::Label && c.extraOr("style") == "section" && !c.label.empty()) sections.push_back(&c);
    auto sectionOf = [&](const std::string& param) -> int {
        for (const auto& c : spec.controls) {
            if (c.type == CT::Label || (c.param != param && c.param2 != param)) continue;
            const int cx = c.x + c.w / 2, cy = c.y + c.h / 2;
            for (std::size_t i = 0; i < sections.size(); ++i) {
                const auto& s = *sections[i];
                if (cx >= s.x && cx < s.x + s.w && cy >= s.y && cy < s.y + s.h) return (int) i;
            }
        }
        return -1;
    };
    std::vector<ControlGroup> groups;
    for (const auto* s : sections) groups.push_back({s->label, {}});
    ControlGroup rest;
    for (const auto& p : params) {
        const int at = sectionOf(p);
        (at >= 0 ? groups[(std::size_t) at] : rest).params.push_back(p);
    }
    std::vector<ControlGroup> out;
    for (auto& g : groups)
        if (!g.params.empty()) out.push_back(std::move(g));
    if (!rest.params.empty()) out.push_back(std::move(rest));
    return out;
}

}
