// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/editor/SoundSlots.h"

#include <algorithm>
#include <cstddef>

#include <juce_core/juce_core.h>

#include "core/library/BankLibrary.h"
#include "core/packs/Catalogue.h"
#include "core/params/ParamSchema.h"
#include "gui/editor/BrickBindings.h"
#include "gui/editor/LayoutFor.h"
#include "hum/ParamBanks.h"

namespace hum::soundslots {

namespace {

using CT = LayoutSpec::ControlType;

constexpr const char* kSoundSuffix = "*.wav";

bool takesSound(const LayoutSpec::Control& c) {
    if (c.type != CT::SoundFile && c.type != CT::FileBox) return false;
    if (c.param.empty() || c.extraOr("pick") == "save") return false;
    if (const auto filter = c.extraOr("filter"); !filter.empty()) return juce::String(filter).containsIgnoreCase(kSoundSuffix);
    return c.extraOr("kind", banks::kSamplesKind) == banks::kSamplesKind;
}

std::string soundPrefix(const LayoutSpec::Control& c) {
    if (c.type != CT::PatternGrid && c.type != CT::SoundMap) return {};
    return c.extraOr(std::string(bind::kFilePrefix));
}

}

std::vector<std::string> paramsOf(const std::string& cls) {
    std::vector<std::string> out;
    const auto add = [&out](const std::string& param) {
        if (std::find(out.begin(), out.end(), param) == out.end()) out.push_back(param);
    };
    for (const auto& c : layoutSpecFor(cls).controls) {
        if (takesSound(c)) add(c.param);
        if (const auto prefix = soundPrefix(c); !prefix.empty())
            for (const auto& d : schemaFor(cls))
                if (d.isText && numberedSlot(d.name, prefix) >= 0) add(d.name);
    }
    return out;
}

std::vector<std::string> shippedSounds(std::size_t most) {
    const auto mine = assetKindDir(userContentRoot(), banks::kSamplesKind);
    std::vector<std::string> out;
    for (const auto& e : catalogue::scan(*catalogue::find(banks::kSamplesKind))) {
        if (out.size() >= most) break;
        if (mine == juce::File() || !e.file.isAChildOf(mine)) out.push_back(e.ref);
    }
    return out;
}

}
