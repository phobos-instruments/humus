// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <set>
#include <string>
#include <vector>

#include "io/PatchDocument.h"

namespace hum::cordwalk {

inline std::set<std::string> leadingTo(const std::vector<ConnectionModel>& cords, const std::string& end) {
    std::set<std::string> reached{end};
    std::vector<std::string> open{end};
    while (!open.empty()) {
        const auto at = open.back();
        open.pop_back();
        for (const auto& c : cords)
            if (c.dst == at && reached.insert(c.src).second) open.push_back(c.src);
    }
    return reached;
}

inline std::vector<std::string> sourcesOf(const std::vector<ConnectionModel>& cords, const std::string& box) {
    std::set<std::string> seen;
    std::vector<std::string> out;
    for (const auto& c : cords)
        if (c.dst == box && seen.insert(c.src).second) out.push_back(c.src);
    return out;
}

inline bool leaves(const std::vector<ConnectionModel>& cords, const std::string& box) {
    for (const auto& c : cords)
        if (c.src == box) return true;
    return false;
}

}
