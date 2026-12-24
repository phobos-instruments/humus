// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "io/MappingFile.h"

#include <cstddef>
#include <utility>

#include "core/xml/Xml.h"
#include "io/MidiModifierXml.h"
#include "io/PatchParseInternal.h"
#include "io/PatchWriteInternal.h"

namespace hum {

namespace {

constexpr const char* kRootTag = "humus-mappings";
constexpr int kMappingFormat = 1;

}

std::size_t MappingSet::mappingCount() const {
    std::size_t n = 0;
    for (const auto& b : boxes) n += b.midi.size() + b.osc.size();
    return n;
}

MappingSet mappingsOf(const PatchDocumentModel& doc) {
    MappingSet set;
    for (const auto& c : doc.organisms)
        if (!c.midiSources.empty() || !c.oscSources.empty())
            set.boxes.push_back({c.name, c.classRaw, c.midiSources, c.oscSources});
    set.modifiers = doc.midiModifiers;
    return set;
}

std::string writeMappingFile(const MappingSet& set) {
    xml::Element root(kRootTag);
    root.setAttribute("version", kMappingFormat);
    for (const auto& b : set.boxes) {
        auto* el = root.addChild("organism");
        el->setAttribute("name", b.name);
        el->setAttribute("class", b.classRaw);
        OrganismModel c;
        c.midiSources = b.midi;
        c.oscSources = b.osc;
        writeMidiSources(*el, c);
        writeOscSources(*el, c);
    }
    modifierxml::write(root, set.modifiers);
    return xml::write(root);
}

bool readMappingFile(const std::string& text, MappingSet& out, std::string& error) {
    auto root = xml::parse(text);
    if (!root || !root->hasTag(kRootTag)) {
        error = "not a Humus mappings file";
        return false;
    }
    out = {};
    for (auto* el : root->children()) {
        if (!el->hasTag("organism")) continue;
        OrganismModel c;
        parseModulationSources(*el, c);
        if (c.midiSources.empty() && c.oscSources.empty()) continue;
        out.boxes.push_back({el->attribute("name", ""), el->attribute("class", ""),
                             std::move(c.midiSources), std::move(c.oscSources)});
    }
    out.modifiers = modifierxml::read(*root);
    return true;
}

MappingPlan placeMappings(const MappingSet& set, const PatchDocumentModel& target) {
    MappingPlan plan;
    const auto& boxes = target.organisms;
    std::vector<bool> taken(boxes.size(), false), placed(set.boxes.size(), false);
    auto claimFirst = [&](std::size_t b, bool byName) {
        for (std::size_t t = 0; t < boxes.size(); ++t) {
            if (taken[t] || boxes[t].classRaw != set.boxes[b].classRaw) continue;
            if (byName && boxes[t].name != set.boxes[b].name) continue;
            taken[t] = placed[b] = true;
            plan.placed.push_back({b, boxes[t].name});
            return;
        }
    };
    for (std::size_t b = 0; b < set.boxes.size(); ++b) claimFirst(b, true);
    for (std::size_t b = 0; b < set.boxes.size(); ++b) {
        if (!placed[b]) claimFirst(b, false);
        if (!placed[b]) plan.unplaced.push_back(set.boxes[b].name);
    }
    return plan;
}

}
