// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "core/graph/SoundPath.h"

#include <map>
#include <vector>

namespace hum::soundpath {

namespace {

using Cords = std::multimap<std::string, std::string>;

void follow(const Cords& cords, const std::set<std::string>& from, std::set<std::string>& reached) {
    std::set<std::string> seen = from;
    std::vector<std::string> open(from.begin(), from.end());
    while (!open.empty()) {
        const auto box = open.back();
        open.pop_back();
        const auto [first, last] = cords.equal_range(box);
        for (auto it = first; it != last; ++it)
            if (seen.insert(it->second).second) open.push_back(it->second);
    }
    reached.insert(seen.begin(), seen.end());
}

}

std::set<std::string> through(const PatchDocumentModel& model, const std::set<std::string>& boxes) {
    std::set<std::string> present;
    for (const auto& cm : model.organisms)
        if (boxes.count(cm.name) != 0) present.insert(cm.name);
    Cords onward, back;
    for (const auto* cords : {&model.connections, &model.midiConnections, &model.videoConnections})
        for (const auto& c : *cords) {
            onward.emplace(c.src, c.dst);
            back.emplace(c.dst, c.src);
        }
    std::set<std::string> reached;
    follow(onward, present, reached);
    follow(back, present, reached);
    return reached;
}

}
