// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/api/ToolRunner.h"

#include <algorithm>
#include <cstddef>
#include <string>
#include <vector>

#include <juce_core/juce_core.h>

#include "core/graph/ModControl.h"
#include "core/packs/PackRegistry.h"
#include "core/packs/Roles.h"

namespace hum {

int ToolRunner::laneOutlets(const std::string& node) {
    const auto* cm = host_.model().byName(node);
    if (cm == nullptr || !classHasRole(cm->classRaw, role::kNoteLanes)) return 0;
    const auto* manifest = PackRegistry::instance().classManifest(cm->classRaw);
    const int tail = manifest == nullptr ? 0 : std::max(0, manifest->fixedTailOutlets);
    return std::max(0, host_.midiOutletsOf(node) - tail);
}

bool ToolRunner::sendsControlValues(const std::string& node) {
    for (const auto& [source, value] : host_.mod().availableSources())
        if (source == node && !isParamSource(value)) return true;
    return false;
}

bool ToolRunner::meantNoteCord(const std::string& src, const std::string& dst) {
    return host_.midiOutletsOf(src) > 0 && host_.midiInletsOf(dst) > 0 && !sendsControlValues(src);
}

juce::String ToolRunner::laneCordNote(const std::string& src, int outlet) {
    const int lanes = laneOutlets(src);
    if (lanes <= 0 || outlet < 0) return {};
    if (outlet >= lanes) return "; MIDI outlet " + juce::String(outlet) + " of '" + juce::String(src) + "' carries every lane";
    const auto all = host_.patterns().triggerLanes(src);
    const auto hits = [&](int lane) { return lane < (int) all.size() && !all[(std::size_t) lane]->triggers.empty(); };
    juce::String said = "; MIDI outlet " + juce::String(outlet) + " of '" + juce::String(src) + "' carries its lane "
                        + juce::String(outlet + 1);
    if (hits(outlet)) return said;
    juce::StringArray full;
    for (int lane = 0; lane < std::min(lanes, (int) all.size()); ++lane)
        if (hits(lane)) full.add("lane " + juce::String(lane + 1) + " on outlet " + juce::String(lane));
    said << ", which has no hits yet";
    if (full.isEmpty()) return said + " - write them with set_steps lane " + juce::String(outlet + 1);
    return said + ". The hits are in " + full.joinIntoString(", ") + ": cord that outlet instead, or set_steps lane "
           + juce::String(outlet + 1);
}

}
