// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/api/ToolRunner.h"

#include <algorithm>
#include <cstddef>
#include <string>
#include <utility>
#include <vector>

#include "core/plugins/PluginHost.h"
#include "gui/api/CordWalk.h"
#include "gui/editor/SoundSlots.h"
#include "hum/caps/Files.h"

namespace hum {

namespace {

constexpr std::size_t kSoundsOffered = 12;
constexpr const char* kHowToNote = "write_notes for it at bar 1 with loop true, or connect a sequencer to it with midi true";

std::string textOf(const OrganismModel& cm, const std::string& param) {
    for (const auto& p : cm.properties)
        if (p.name == param) return p.text;
    return {};
}

juce::String listed(const std::vector<std::string>& names) {
    juce::StringArray out;
    for (const auto& n : names) out.add(juce::String(n));
    return out.joinIntoString(", ");
}

juce::String whereSoundsAre() {
    juce::String where = "a path from find_files";
    if (const auto shipped = soundslots::shippedSounds(kSoundsOffered); !shipped.empty())
        where << " or one that comes with Humus (" << listed(shipped) << ")";
    return where;
}

juce::String howToLoad(const std::string& cls, bool ownLanes) {
    const auto slots = soundslots::paramsOf(cls);
    juce::String how = "set_param_text " + juce::String(slots.front());
    if (slots.size() > 1) how << " to " << juce::String(slots.back()) << (ownLanes ? ", one for each lane," : ", as many as needed,");
    return how + " to " + whereSoundsAre();
}

juce::String inWords(const juce::StringArray& items) {
    if (items.size() < 2) return items.joinIntoString("");
    juce::StringArray head(items);
    head.remove(head.size() - 1);
    return head.joinIntoString(", ") + " and " + items[items.size() - 1];
}

bool asksForSteps(const juce::String& param) {
    static const juce::StringArray kWords{"steps", "step", "pattern", "grid", "notes", "sequence", "triggers", "melody", "lane", "lanes"};
    return kWords.contains(param.trim().toLowerCase());
}

}

bool ToolRunner::holdsNoSound(const std::string& node) const {
    const auto* cm = host_.model().byName(node);
    if (cm == nullptr) return false;
    const auto slots = soundslots::paramsOf(cm->classRaw);
    return !slots.empty() && std::all_of(slots.begin(), slots.end(), [cm](const std::string& p) { return textOf(*cm, p).empty(); });
}

bool ToolRunner::playsClips(const std::string& node) {
    return host_.midiInletsOf(node) > 0 || dynamic_cast<ClipArrangement*>(host_.liveOrganism(node)) != nullptr;
}

bool ToolRunner::takesNotes(const std::string& node) {
    const auto* cm = host_.model().byName(node);
    return cm != nullptr && host_.midiInletsOf(node) > 0 && host_.outletsOf(node) > 0
           && (host_.inletsOf(node) == 0 || !soundslots::paramsOf(cm->classRaw).empty());
}

juce::String ToolRunner::howToStep(const std::string& node) const {
    switch (ownGridOf(node)) {
        case OwnGrid::Melodic: return "set_steps with notes, a list as long as steps shows, each a note name or . for a rest";
        case OwnGrid::Trigger: return "set_steps with steps, such as x...x...x...x..., as long as steps shows";
        case OwnGrid::Drum: return "set_steps once for each lane, with lane and steps, such as x...x...x...x..., as long as steps shows";
        case OwnGrid::None: break;
    }
    return {};
}

juce::String ToolRunner::playedBy(const std::string& node) {
    const auto* cm = host_.model().byName(node);
    if (cm == nullptr || PluginHost::instance().isPluginClass(cm->classRaw)) return {};
    const bool grid = ownGridOf(node) != OwnGrid::None;
    juce::StringArray says;
    if (host_.outletsOf(node) == 0 && host_.midiOutletsOf(node) > 0)
        says.add("it sends notes and makes no sound itself: connect it with midi true to a box that makes one");
    if (holdsNoSound(node)) says.add("it plays sound files and holds none yet: " + howToLoad(cm->classRaw, grid));
    if (grid)
        says.add(ownGridPlays(node) ? "it already plays its own step grid: to change it, " + howToStep(node)
                                    : "it plays its own step grid, which is empty: " + howToStep(node));
    else if (takesNotes(node))
        says.add(juce::String("notes play it: ") + kHowToNote);
    return says.joinIntoString("; ");
}

std::vector<std::pair<int, std::string>> ToolRunner::lanesWithoutSound(const std::string& node) const {
    std::vector<std::pair<int, std::string>> bare;
    const auto* cm = host_.model().byName(node);
    if (cm == nullptr || ownGridOf(node) != OwnGrid::Drum) return bare;
    const auto slots = soundslots::paramsOf(cm->classRaw);
    const auto lanes = host_.patterns().triggerLanes(node);
    for (std::size_t i = 0; i < std::min(slots.size(), lanes.size()); ++i)
        if (!lanes[i]->triggers.empty() && textOf(*cm, slots[i]).empty()) bare.emplace_back((int) i + 1, slots[i]);
    return bare;
}

juce::String ToolRunner::bareLanesReason(const std::vector<std::pair<int, std::string>>& bare) {
    juce::StringArray lanes, slots;
    for (const auto& [lane, slot] : bare) {
        lanes.add(juce::String(lane));
        slots.add(juce::String(slot));
    }
    const bool one = bare.size() == 1;
    return (one ? "lane " : "lanes ") + inWords(lanes) + (one ? " has" : " have") + " hits but " + inWords(slots)
           + (one ? " holds" : " hold") + " no sound file: set_param_text " + (one ? "it" : "each of them") + " to " + whereSoundsAre();
}

ToolRunner::SilentBox ToolRunner::whySilent(const std::string& node) {
    const auto& cm = *host_.model().byName(node);
    const auto& midi = host_.model().midiConnections;
    const bool grid = ownGridOf(node) != OwnGrid::None;
    SilentBox box{node, {}, Silence::Other};
    juce::StringArray why;
    const auto because = [&box, &why](Silence cause, const juce::String& text) {
        if (why.isEmpty()) box.cause = cause;
        why.add(text);
    };
    if (host_.outletsOf(node) == 0 && !cordwalk::leaves(midi, node))
        because(Silence::NotesGoNowhere, "its notes go nowhere: connect it with midi true to a box that makes a sound");
    if (holdsNoSound(node)) because(Silence::NoSoundFile, "it holds no sound file: " + howToLoad(cm.classRaw, grid));
    else if (const auto bare = lanesWithoutSound(node); !bare.empty()) because(Silence::LanesWithoutSound, bareLanesReason(bare));
    if (grid && !ownGridPlays(node)) because(Silence::EmptySteps, "its step grid is empty: " + howToStep(node));
    if (!grid && takesNotes(node) && !holdsNotes(node)) {
        const auto feeders = cordwalk::sourcesOf(midi, node);
        because(Silence::NoNotes, feeders.empty() ? juce::String("nothing plays it: ") + kHowToNote
                                                  : "no notes reach it from " + listed(feeders) + ": give that something to play, or "
                                                        "write_notes for " + juce::String(node) + " itself at bar 1 with loop true");
    }
    if (why.isEmpty()) why.add("it makes no sound as it is set: load_preset, or describe it and change what keeps it quiet");
    box.why = why.joinIntoString("; and ");
    return box;
}

bool ToolRunner::holdsNotes(const std::string& node) {
    for (const auto& clip : host_.clips().list(node))
        if (!clip.hasMedia() && !host_.clips().notes(node, clip.index).empty()) return true;
    return false;
}

juce::String ToolRunner::notAParam(const OrganismModel& cm, const juce::String& asked) {
    if (asksForSteps(asked)) {
        const juce::String lead = "error: what " + juce::String(cm.name) + " plays is not a parameter - ";
        if (ownGridOf(cm.name) != OwnGrid::None) return lead + "call steps to see its grid, then " + howToStep(cm.name);
        if (playsClips(cm.name)) return lead + kHowToNote;
    }
    return unknownParam(cm.classRaw, juce::String(cm.displayClass), asked);
}

juce::String ToolRunner::cordRefusal(const std::string& src, const std::string& dst, bool midi) {
    const auto plugged = [this](const std::string& box) {
        return host_.liveOrganism(box) == nullptr || PluginHost::instance().isPluginClass(host_.model().byName(box)->classRaw);
    };
    if (src == dst || plugged(src) || plugged(dst)) return {};
    const juce::String from(src), to(dst);
    if (midi) {
        if (host_.midiOutletsOf(src) == 0) return "error: " + from + " sends no notes, so there is no MIDI to cord from it";
        if (host_.midiInletsOf(dst) == 0)
            return "error: " + to + " takes no notes - cord the MIDI of " + from + " into a box that makes a sound from notes";
        return {};
    }
    if (host_.outletsOf(src) == 0)
        return "error: " + from + " makes no sound, so it has no audio to cord"
               + (host_.midiOutletsOf(src) > 0 ? juce::String(" - it sends notes: connect it with midi true to a box that makes a "
                                                              "sound, and cord that box's audio onwards")
                                               : juce::String());
    if (host_.inletsOf(dst) == 0)
        return "error: " + to + " takes no sound in"
               + (host_.midiInletsOf(dst) > 0 ? juce::String(" - it plays notes: connect a sequencer to it with midi true, or write_notes")
                                              : juce::String());
    return {};
}

}
