// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <vector>

#include "core/xml/Xml.h"
#include "io/PatchDocument.h"

namespace hum::modifierxml {

inline void write(xml::Element& root, const std::vector<MidiModifierModel>& modifiers) {
    if (auto* old = root.child("midi-modifiers")) root.removeChild(old);
    if (modifiers.empty()) return;
    auto* mods = root.addChild("midi-modifiers");
    for (const auto& m : modifiers) {
        auto* me = mods->addChild("modifier");
        me->setAttribute("number", m.source);
        me->setAttribute("latching", m.latching ? 1 : 0);
        me->setAttribute("own-action", m.ownAction ? 1 : 0);
    }
}

inline std::vector<MidiModifierModel> read(const xml::Element& root) {
    std::vector<MidiModifierModel> out;
    if (auto* mods = root.child("midi-modifiers"))
        for (auto* me : mods->children()) {
            if (!me->hasTag("modifier")) continue;
            MidiModifierModel m;
            m.source = me->intAttribute("number", -1);
            m.latching = me->intAttribute("latching", 0) != 0;
            m.ownAction = me->intAttribute("own-action", 0) != 0;
            if (m.source >= 0) out.push_back(m);
        }
    return out;
}

}
