// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/api/ToolRunner.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <optional>
#include <string>
#include <vector>

#include "core/app/AppPaths.h"
#include "core/assistant/SongUnits.h"
#include "gui/api/ToolInput.h"
#include "hum/PatternMatrix.h"

namespace hum {

namespace {

using toolinput::number;
using toolinput::object;
using toolinput::rounded;
using toolinput::wrong;

constexpr double kDefaultNoteBeats = 0.25;
constexpr int kDefaultVelocity = 100;
constexpr int kLeastVelocity = 1;
constexpr int kMostVelocity = kMidiMax;
constexpr double kLeastBars = 1.0 / 64.0;
constexpr juce::int64 kLargestNotesFile = 4 * 1024 * 1024;

enum RowField { kRowBeat, kRowPitch, kRowLength, kRowVelocity };

juce::var field(const juce::var& note, RowField index, const char* key) {
    if (!note.isArray()) return note[key];
    return (int) index < note.size() ? note[(int) index] : juce::var();
}

std::optional<double> numberIn(const juce::var& v) {
    if (v.isInt() || v.isInt64() || v.isDouble()) return (double) v;
    return std::nullopt;
}

std::optional<int> pitchFrom(const juce::var& v) {
    if (v.isInt() || v.isInt64() || v.isDouble()) {
        const int p = (int) std::lround((double) v);
        if (p < 0 || p > songunits::kHighestPitch) return std::nullopt;
        return p;
    }
    return songunits::pitchOf(v.toString().trim().toStdString());
}

juce::String noteError(int index, const juce::String& what) {
    return "error: note " + juce::String(index) + " " + what + " - nothing was written";
}

bool notesFrom(const juce::var& list, int clipTicks, std::vector<NoteEvent>& out, juce::String& error) {
    if (!list.isArray()) { error = wrong("notes", "must be a list of notes"); return false; }
    int index = 0;
    for (const auto& n : *list.getArray()) {
        const auto beat = numberIn(field(n, kRowBeat, "beat"));
        if (!beat || *beat < 0.0) { error = noteError(index, "needs a `beat` from 0"); return false; }
        const int tick = songunits::ticksOfBeats(*beat);
        if (tick >= clipTicks) { error = noteError(index, "starts after the clip ends"); return false; }
        const auto pitch = pitchFrom(field(n, kRowPitch, "pitch"));
        if (!pitch) { error = noteError(index, "has a `pitch` that is not a MIDI number 0-127 or a name like C4"); return false; }
        const double beats = numberIn(field(n, kRowLength, "length")).value_or(kDefaultNoteBeats);
        if (beats <= 0.0) { error = noteError(index, "needs a `length` above 0"); return false; }
        NoteEvent e;
        e.tick = tick;
        e.pitch = *pitch;
        e.lengthTicks = std::clamp(songunits::ticksOfBeats(beats), 1, clipTicks - tick);
        e.velocity = std::clamp((int) numberIn(field(n, kRowVelocity, "velocity")).value_or(kDefaultVelocity),
                                kLeastVelocity, kMostVelocity);
        out.push_back(e);
        ++index;
    }
    return true;
}

juce::var notesGiven(const juce::var& in, juce::String& error) {
    if (!in.hasProperty("notes_file")) return in["notes"];
    const auto path = in["notes_file"].toString();
    const auto file = fileAt(path.toStdString());
    if (!juce::File::isAbsolutePath(path) || !file.existsAsFile())
        error = wrong("notes_file", "must be the full path of a JSON file holding the list of notes");
    else if (file.getSize() > kLargestNotesFile)
        error = wrong("notes_file", "must be a file under 4 MB");
    juce::var parsed;
    if (error.isEmpty() && (juce::JSON::parse(file.loadFileAsString(), parsed).failed() || !parsed.isArray()))
        error = wrong("notes_file", "must hold a JSON list of notes, each [beat, pitch, length, velocity]");
    return error.isEmpty() ? parsed : juce::var();
}

struct Placement {
    double bar = 0.0;
    int atTick = 0;
    int lengthTicks = 0;
    int target = -1;
};

std::optional<juce::String> placeClips(AssistantHost& host, const std::string& name, const MeterMap& meter,
                                       std::vector<Placement>& places) {
    const auto barAt = [&meter](int tick) { return juce::String(rounded(songunits::barOfBeat(meter, songunits::beatsOfTicks(tick)))); };
    for (std::size_t i = 0; i < places.size(); ++i) {
        auto& p = places[i];
        for (std::size_t j = 0; j < i; ++j)
            if (places[j].atTick < p.atTick + p.lengthTicks && places[j].atTick + places[j].lengthTicks > p.atTick)
                return wrong("repeat_at", "has bar " + juce::String(p.bar) + ", which overlaps the copy at bar "
                                          + juce::String(places[j].bar));
        for (const auto& ci : host.clips().list(name)) {
            if (ci.hasMedia()) continue;
            if (ci.startTick == p.atTick) { p.target = ci.index; continue; }
            if (ci.startTick < p.atTick + p.lengthTicks && ci.startTick + ci.lengthTicks > p.atTick)
                return "error: a clip at bar " + barAt(ci.startTick) + " overlaps bar " + juce::String(p.bar)
                       + " - remove_clips first, or write where it starts";
        }
    }
    return std::nullopt;
}

juce::var notesJson(const std::vector<NoteEvent>& notes) {
    juce::Array<juce::var> out;
    for (const auto& e : notes)
        out.add(object({{"beat", rounded(songunits::beatsOfTicks(e.tick))},
                        {"length", rounded(songunits::beatsOfTicks(e.lengthTicks))},
                        {"pitch", e.pitch},
                        {"name", juce::String(songunits::nameOfPitch(e.pitch))},
                        {"velocity", e.velocity}}));
    return out;
}

}


juce::String ToolRunner::writeNotes(const juce::var& in) {
    const auto name = toolinput::text(in, "name");
    if (host_.model().byName(name) == nullptr) return unknownNode(in["name"]);
    if (host_.nodeRecordsAudio(name) || !host_.clips().accepts(name, false))
        return "error: '" + juce::String(name) + "' does not play notes - write them for an instrument";
    if (!playsClips(name))
        return "error: '" + juce::String(name) + "' plays no notes written for it - "
               + (ownGridOf(name) != OwnGrid::None ? "it plays its own step grid: " + howToStep(name)
                                                   : juce::String("write them for an instrument"));
    const auto bar = number(in, "bar");
    if (!bar || *bar < songunits::kFirstBar) return wrong("bar", "must be a bar from 1");
    const auto bars = number(in, "bars");
    if (!bars || *bars < kLeastBars) return wrong("bars", "must be a number of bars above 0");
    const auto meter = host_.automation().meterMap();
    std::vector<Placement> places{{*bar}};
    if (in.hasProperty("repeat_at")) {
        if (!in["repeat_at"].isArray()) return wrong("repeat_at", "must be a list of bars");
        for (const auto& b : *in["repeat_at"].getArray()) {
            const auto at = numberIn(b);
            if (!at || *at < songunits::kFirstBar) return wrong("repeat_at", "must hold bars from 1");
            places.push_back({*at});
        }
    }
    for (auto& p : places) {
        const double fromBeat = songunits::beatOfBar(meter, p.bar);
        p.atTick = songunits::ticksOfBeats(fromBeat);
        p.lengthTicks = songunits::ticksOfBeats(songunits::beatOfBar(meter, p.bar + *bars) - fromBeat);
        if (p.lengthTicks != places.front().lengthTicks)
            return wrong("repeat_at", "has bar " + juce::String(p.bar) + ", where a meter change makes the clip a different "
                                      "length - write that one on its own");
    }
    juce::String error;
    const auto given = notesGiven(in, error);
    if (error.isNotEmpty()) return error;
    std::vector<NoteEvent> notes;
    if (!notesFrom(given, places.front().lengthTicks, notes, error)) return error;
    if (auto clash = placeClips(host_, name, meter, places)) return *clash;

    host_.pushUndo();
    const bool looped = (bool) in["loop"];
    for (auto& p : places) {
        if (p.target < 0) p.target = host_.clips().add(name, p.atTick, p.lengthTicks);
        if (p.target < 0) return "error: could not make a clip on '" + juce::String(name) + "'";
        host_.clips().setNotes(name, p.target, notes, p.lengthTicks);
        if (looped) host_.clips().setLooped(name, p.target, true);
    }
    edited_ = true;
    juce::StringArray copies;
    for (std::size_t i = 1; i < places.size(); ++i) copies.add(juce::String(places[i].bar));
    return "wrote " + juce::String((int) notes.size()) + " notes in a clip at bar " + juce::String(*bar) + " lasting "
           + juce::String(*bars) + " bars on '" + juce::String(name) + "'"
           + (copies.isEmpty() ? juce::String() : ", and the same clip at bars " + copies.joinIntoString(", "))
           + (looped ? juce::String(", looping until the next clip on its row") : juce::String());
}

juce::String ToolRunner::readNotes(const juce::var& in) {
    const auto name = toolinput::text(in, "name");
    if (host_.model().byName(name) == nullptr) return unknownNode(in["name"]);
    const auto meter = host_.automation().meterMap();
    const auto bar = number(in, "bar");
    const int atTick = bar ? songunits::ticksOfBeats(songunits::beatOfBar(meter, *bar)) : -1;
    juce::Array<juce::var> clips;
    for (const auto& ci : host_.clips().list(name)) {
        if (ci.hasMedia()) continue;
        if (bar && (atTick < ci.startTick || atTick >= ci.startTick + ci.lengthTicks)) continue;
        const double from = songunits::barOfBeat(meter, songunits::beatsOfTicks(ci.startTick));
        const double to = songunits::barOfBeat(meter, songunits::beatsOfTicks(ci.startTick + ci.lengthTicks));
        clips.add(object({{"bar", rounded(from)},
                          {"bars", rounded(to - from)},
                          {"notes", notesJson(host_.clips().notes(name, ci.index))}}));
    }
    if (clips.isEmpty() && !bar && hasStepGrid(name))
        return "error: '" + juce::String(name) + "' has no note clips - it plays its own step grid, read it with steps";
    if (clips.isEmpty())
        return bar ? "error: '" + juce::String(name) + "' has no note clip at bar " + juce::String(*bar)
                   : "error: '" + juce::String(name) + "' has no note clips";
    return toolinput::jsonText(object({{"name", juce::String(name)}, {"clips", clips}}));
}

juce::String ToolRunner::removeClips(const juce::var& in) {
    const auto name = toolinput::text(in, "name");
    if (host_.model().byName(name) == nullptr) return unknownNode(in["name"]);
    const auto from = number(in, "from_bar");
    if (!from || *from < songunits::kFirstBar) return wrong("from_bar", "must be a bar from 1");
    const auto bars = number(in, "bars");
    if (!bars || *bars < kLeastBars) return wrong("bars", "must be a number of bars above 0");
    const auto meter = host_.automation().meterMap();
    const int fromTick = songunits::ticksOfBeats(songunits::beatOfBar(meter, *from));
    const int toTick = songunits::ticksOfBeats(songunits::beatOfBar(meter, *from + *bars));
    std::vector<int> ids;
    for (const auto& ci : host_.clips().list(name))
        if (ci.startTick >= fromTick && ci.startTick < toTick) ids.push_back(ci.id);
    if (ids.empty() && playsOwnGrid(name))
        return "error: '" + juce::String(name) + "' plays its own step grid and has no clips; to quiet it over "
               "some bars, automate its parameters there (describe), such as a lane's enable or its bank";
    if (ids.empty()) return "error: no clip starts in those bars on '" + juce::String(name) + "'";
    host_.pushUndo();
    for (const int id : ids)
        for (const auto& ci : host_.clips().list(name))
            if (ci.id == id) { host_.clips().remove(name, ci.index); break; }
    edited_ = true;
    return "removed " + juce::String((int) ids.size()) + " clips";
}

}
