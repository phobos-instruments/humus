// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "core/graph/SongTracks.h"

#include "hum/NoteSchedule.h"
#include "hum/caps/Files.h"
#include "hum/caps/Midi.h"

namespace hum {

void primeNoteTracks(AudioGraph& g, const PatchDocumentModel& model) {
    for (const auto& cm : model.organisms) {
        const int ni = g.indexOf(cm.name);
        if (ni < 0) continue;
        bool noteTrack = false;
        for (const auto& ch : cm.pattern.channels)
            if (ch.type == "note-events") noteTrack = true;
        if (!noteTrack) continue;
        auto* mn = dynamic_cast<MidiNode*>(g.find(cm.name));
        if (mn == nullptr || mn->numMidiInputs() <= 0) continue;
        if (dynamic_cast<ClipArrangement*>(g.find(cm.name)) != nullptr) continue;
        g.setNodeTrack(ni, noteschedule::prepare(cm.pattern, 4 * 4 * Pattern::kTicksPerBeat));
    }
}

}
