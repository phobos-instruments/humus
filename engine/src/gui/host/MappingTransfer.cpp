// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/host/MappingTransfer.h"

#include <algorithm>
#include <cstddef>

#include "gui/host/EngineHost.h"

namespace hum {

namespace {

MidiSource sourceOf(EngineHost& host, const MidiControllerSource& s) {
    return MidiSource(s.cc, s.held, host.midi().portForDevice(s.device), s.channel);
}

void syncToModel(EngineHost& host) {
    host.midi().syncMapToModel();
    host.osc().syncMapToModel();
}

bool midiTaken(EngineHost& host, const MidiControllerSource& s, const std::string& target) {
    return !host.midi().map().usersOf(sourceOf(host, s), target, s.propertyName).empty();
}

bool oscTaken(EngineHost& host, const OscControllerSource& s, const std::string& target) {
    return !host.osc().map().usersOf(s.address, target, s.propertyName).empty();
}

}

MappingSet patchMappings(EngineHost& host) {
    syncToModel(host);
    return mappingsOf(host.model());
}

std::size_t mappingConflicts(EngineHost& host, const MappingSet& set, const MappingPlan& plan) {
    std::size_t n = 0;
    for (const auto& place : plan.placed) {
        const auto& box = set.boxes[place.box];
        for (const auto& s : box.midi) n += midiTaken(host, s, place.target) ? 1 : 0;
        for (const auto& s : box.osc) n += oscTaken(host, s, place.target) ? 1 : 0;
    }
    return n;
}

MappingImport importMappings(EngineHost& host, const MappingSet& set, const MappingPlan& plan, bool replace) {
    MappingImport result;
    syncToModel(host);
    for (const auto& place : plan.placed) {
        const auto& box = set.boxes[place.box];
        for (const auto& s : box.midi) {
            if (!replace && midiTaken(host, s, place.target)) { ++result.kept; continue; }
            const auto src = sourceOf(host, s);
            host.midi().mapCC(src, place.target, s.propertyName, s.mapMin, s.mapMax, replace);
            host.midi().setShape(src, place.target, s.propertyName, s.shape);
            ++result.added;
        }
        for (const auto& s : box.osc) {
            if (!replace && oscTaken(host, s, place.target)) { ++result.kept; continue; }
            host.osc().mapAddress(s.address, place.target, s.propertyName, s.mapMin, s.mapMax, replace);
            host.osc().setShape(s.address, place.target, s.propertyName, s.shape);
            ++result.added;
        }
    }
    syncToModel(host);
    for (const auto& m : set.modifiers) {
        const auto& have = host.model().midiModifiers;
        const bool known = std::any_of(have.begin(), have.end(),
                                       [&](const MidiModifierModel& h) { return h.source == m.source; });
        if (!known) host.midi().setModifier(m.source, m.latching, m.ownAction);
    }
    syncToModel(host);
    host.midi().syncMapFromModel();
    host.osc().syncMapFromModel();
    return result;
}

}
