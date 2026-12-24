// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/api/ToolRunner.h"

#include <set>
#include <string>

#include "core/packs/Categories.h"
#include "gui/api/CordWalk.h"
#include "gui/patcher/OrganismBlurb.h"

namespace hum {

namespace {

harness::Plays playsOf(bool hasGrid, bool gridPlays, bool takesNotes, bool holdsNotes) {
    if (hasGrid) return gridPlays ? harness::Plays::Steps : harness::Plays::EmptySteps;
    if (takesNotes) return holdsNotes ? harness::Plays::Notes : harness::Plays::Nothing;
    return harness::Plays::NotAnInstrument;
}

}

harness::PatchFacts ToolRunner::patchFacts() {
    harness::PatchFacts facts;
    const auto& model = host_.model();
    facts.tempo = host_.tempo();
    facts.beatsPerBar = (int) host_.automation().meterMap().at(0.0).beats;
    facts.playing = host_.isPlaying();
    const auto master = masterNode();
    const auto heard = cordwalk::leadingTo(model.connections, master);
    for (const auto& cm : model.organisms) {
        harness::BoxFact b;
        b.name = cm.name;
        b.className = cm.displayClass.empty() ? cm.classRaw : cm.displayClass;
        b.category = categoryOf(cm.classRaw);
        b.kind = harness::kindOf(englishOrganismBlurb(cm.classRaw));
        b.isOutput = cm.name == master;
        b.heard = heard.count(cm.name) > 0;
        b.soundFrom = cordwalk::sourcesOf(model.connections, cm.name);
        b.playedBy = cordwalk::sourcesOf(model.midiConnections, cm.name);
        b.plays = playsOf(ownGridOf(cm.name) != OwnGrid::None, ownGridPlays(cm.name), takesNotes(cm.name), holdsNotes(cm.name));
        facts.boxes.push_back(std::move(b));
    }
    return facts;
}

}
