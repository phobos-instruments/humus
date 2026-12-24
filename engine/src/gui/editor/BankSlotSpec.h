// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <algorithm>
#include <string>
#include <vector>

#include "core/library/BankLibrary.h"
#include "core/packs/PackRegistry.h"
#include "hum/LayoutSpec.h"
#include "hum/Registry.h"
#include "gui/editor/LayoutFor.h"
#include "gui/editor/LayoutLoader.h"

namespace hum {

inline bool isSteppedBank(const LayoutSpec::Control& c) {
    return c.type == LayoutSpec::ControlType::BankFile || c.type == LayoutSpec::ControlType::ScaleFile;
}

inline banks::Slot steppedBankSlot(const LayoutSpec::Control& c) {
    const char* kind = c.type == LayoutSpec::ControlType::ScaleFile ? banks::kScalesKind : banks::kSamplesKind;
    return {c.extraOr("kind", kind), c.extraOr("filter"), c.extraOr("factory")};
}

inline std::vector<std::string> steppedBankParams(const std::string& cls) {
    std::vector<std::string> out;
    for (const auto& c : layoutSpecFor(cls).controls)
        if (isSteppedBank(c) && !c.param.empty() && std::find(out.begin(), out.end(), c.param) == out.end())
            out.push_back(c.param);
    return out;
}

inline banks::Slot bankSlotFor(const std::string& cls, const std::string& param = {}) {
    for (const auto& c : layoutSpecFor(cls).controls) {
        if (c.type != LayoutSpec::ControlType::BankFile
            && c.type != LayoutSpec::ControlType::SoundFile
            && c.type != LayoutSpec::ControlType::FileBox) continue;
        if (!param.empty() && c.param != param) continue;
        return {c.extraOr("kind", "Samples"), c.extraOr("filter"), c.extraOr("factory")};
    }
    return {"Samples", {}, {}};
}

}
