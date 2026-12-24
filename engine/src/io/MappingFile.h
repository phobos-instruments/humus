// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <cstddef>
#include <string>
#include <vector>

#include "io/PatchDocument.h"

namespace hum {

struct MappedBox {
    std::string name;
    std::string classRaw;
    std::vector<MidiControllerSource> midi;
    std::vector<OscControllerSource> osc;
};

struct MappingSet {
    std::vector<MappedBox> boxes;
    std::vector<MidiModifierModel> modifiers;

    std::size_t mappingCount() const;
};

struct BoxPlace {
    std::size_t box = 0;
    std::string target;
};

struct MappingPlan {
    std::vector<BoxPlace> placed;
    std::vector<std::string> unplaced;
};

MappingSet mappingsOf(const PatchDocumentModel& doc);
std::string writeMappingFile(const MappingSet& set);
bool readMappingFile(const std::string& text, MappingSet& out, std::string& error);
MappingPlan placeMappings(const MappingSet& set, const PatchDocumentModel& target);

}
