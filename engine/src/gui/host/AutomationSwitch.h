// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <cstddef>
#include <string>
#include <vector>

#include "io/PatchDocument.h"

namespace hum::autoswitch {

enum class Lanes { None, AllRunning, SomeOff, AllOff };

inline Lanes stateOf(const OrganismModel* cm) {
    if (cm == nullptr || cm->automation.empty()) return Lanes::None;
    std::size_t off = 0;
    for (const auto& lane : cm->automation)
        if (lane.mute) ++off;
    if (off == 0) return Lanes::AllRunning;
    return off == cm->automation.size() ? Lanes::AllOff : Lanes::SomeOff;
}

template <class Host>
Lanes stateOf(Host& host, const std::string& node) {
    return stateOf(host.model().byName(node));
}

template <class Host>
int switchAll(Host& host, const std::string& node, bool off) {
    const auto* cm = host.model().byName(node);
    if (cm == nullptr) return 0;
    std::vector<std::string> changing;
    for (const auto& lane : cm->automation)
        if (lane.mute != off) changing.push_back(lane.propertyName);
    for (const auto& param : changing) host.automation().setLaneMute(node, param, off);
    return (int) changing.size();
}

template <class Host>
bool switchLane(Host& host, const std::string& node, const std::string& param, bool off) {
    const auto* cm = host.model().byName(node);
    if (cm == nullptr) return false;
    for (const auto& lane : cm->automation)
        if (lane.propertyName == param) {
            host.automation().setLaneMute(node, param, off);
            return true;
        }
    return false;
}

}
