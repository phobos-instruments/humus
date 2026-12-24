// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <set>
#include <string>
#include <vector>

#include "core/video/SceneControls.h"
#include "gui/host/BrickHost.h"
#include "gui/video/NodeScenes.h"

namespace hum {

inline std::set<std::string> sceneSlotsThatRoll(const std::vector<scenecontrols::Control>& controls) {
    using scenecontrols::Kind;
    std::set<std::string> out;
    for (const auto& c : controls) {
        if (c.slot < 0 || c.kind == Kind::Button || c.kind == Kind::Counter) continue;
        for (int i = 0; i < scenecontrols::slotsOf(c.kind) && c.slot + i < scenecontrols::kSlots; ++i)
            out.insert(scenecontrols::slotParam(c.slot + i));
    }
    return out;
}

inline std::set<std::string> sceneSlotsHeldFromRoll(const std::vector<scenecontrols::Control>& controls) {
    const auto rolled = sceneSlotsThatRoll(controls);
    std::set<std::string> held;
    for (int s = 0; s < scenecontrols::kSlots; ++s)
        if (rolled.count(scenecontrols::slotParam(s)) == 0) held.insert(scenecontrols::slotParam(s));
    return held;
}

inline std::set<std::string> rollHeldParams(const BrickHost& host, const std::string& node) {
    std::set<std::string> held;
    for (const auto& s : scenesOfNode(host, node))
        for (const auto& p : sceneSlotsHeldFromRoll(s.controls)) held.insert(p);
    return held;
}

}
