// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/api/ToolRunner.h"

#include <algorithm>
#include <cmath>
#include <optional>
#include <string>

#include <juce_graphics/juce_graphics.h>

#include "core/assistant/SongUnits.h"
#include "core/graph/PodModel.h"
#include "io/DocumentChanges.h"
#include "gui/api/ToolInput.h"
#include "gui/host/RowMute.h"
#include "gui/host/TimelineRows.h"
#include "hum/caps/Files.h"

namespace hum {

namespace {

using toolinput::number;
using toolinput::object;
using toolinput::rounded;
using toolinput::wrong;

constexpr double kLeastBars = 1.0 / 64.0;

const char* warpName(int mode) {
    switch ((PatternChannel::Warp) mode) {
        case PatternChannel::Warp::Beats: return "beats";
        case PatternChannel::Warp::Tone: return "tone";
        case PatternChannel::Warp::Off: break;
    }
    return "off";
}

bool parseMeter(const juce::String& text, int& beats, int& unit) {
    const auto slash = text.indexOfChar('/');
    if (slash <= 0) return false;
    beats = text.substring(0, slash).trim().getIntValue();
    unit = text.substring(slash + 1).trim().getIntValue();
    return Meter{beats, unit}.valid();
}

}

juce::String ToolRunner::autoArrangeTool(const juce::var& in) {
    const juce::String noCanvas("error: no patcher is open, so there is no canvas to arrange");
    if (!in.hasProperty("pod")) {
        if (!host_.arrangeCanvas(std::nullopt)) return noCanvas;
        edited_ = true;
        return juce::String("arranged every box on the canvas the patcher shows along its cords");
    }
    const auto pod = in["pod"].toString().toStdString();
    if (!pod.empty() && !pods::isPod(host_.model(), pod))
        return "error: there is no pod named '" + juce::String(pod)
               + "' - list_patch shows a pod's name as the prefix of its boxes' names, as Drums in Drums/Kick";
    if (!host_.arrangeCanvas(pod)) return noCanvas;
    edited_ = true;
    return pod.empty() ? juce::String("arranged every box on the top canvas along its cords")
                       : "arranged every box inside pod '" + juce::String(pod) + "' along its cords";
}

namespace {

docchanges::Places placesOf(const AssistantHost& host) {
    docchanges::Places out;
    for (const auto& o : host.model().organisms)
        for (auto name = o.name; !name.empty() && out.count(name) == 0; name = pods::parentOf(name)) {
            const auto at = host.position(name);
            out[name] = {at.x, at.y};
        }
    return out;
}

}

juce::String ToolRunner::undoTool() {
    const PatchDocumentModel before = host_.model();
    const auto placedBefore = placesOf(host_);
    if (!host_.undo()) return juce::String("error: there is nothing to undo");
    edited_ = true;
    const auto changes = docchanges::describe(before, host_.model(), placedBefore, placesOf(host_));
    if (changes.empty())
        return juce::String("undone: the step changed nothing in the boxes, cords, parameters, automation, clips or layout");
    juce::String out("undone: ");
    for (size_t i = 0; i < changes.size(); ++i) out << (i == 0 ? "" : "; ") << juce::String(changes[i]);
    return out;
}

juce::var ToolRunner::rowJson(const std::string& row) {
    const auto meter = host_.automation().meterMap();
    const auto* cm = host_.model().byName(row);
    juce::Array<juce::var> clips;
    for (const auto& ci : host_.clips().list(row)) {
        const double from = songunits::barOfBeat(meter, songunits::beatsOfTicks(ci.startTick));
        const double to = songunits::barOfBeat(meter, songunits::beatsOfTicks(ci.startTick + ci.lengthTicks));
        auto clip = object({{"bar", rounded(from)}, {"bars", rounded(to - from)}});
        if (ci.isAudio && !ci.audioFile.empty()) {
            auto* c = clip.getDynamicObject();
            c->setProperty("file", juce::String(ci.audioFile));
            if (ci.sourceBpm > 0.0) c->setProperty("file_tempo", rounded(ci.sourceBpm));
            c->setProperty("warp", warpName(ci.warpMode));
        }
        clips.add(clip);
    }
    const char* kind = host_.nodeRecordsAudio(row) ? "audio"
                     : host_.nodeArrangesVideo(row) ? "video"
                     : isClipRow(row) ? "notes" : "automation";
    auto out = object({{"name", juce::String(row)},
                       {"class", juce::String(cm != nullptr ? cm->displayClass : std::string())},
                       {"kind", kind},
                       {"clips", clips}});
    auto* o = out.getDynamicObject();
    if (cm != nullptr && !cm->automation.empty()) {
        juce::Array<juce::var> lanes;
        for (const auto& lane : cm->automation)
            lanes.add(object({{"param", juce::String(lane.propertyName)}, {"on", !lane.mute}}));
        o->setProperty("automation", lanes);
    }
    if (const auto ch = mixChannelOf(row); ch && !ch->mute.empty() && !ch->solo.empty()) {
        o->setProperty("mixer", juce::String(ch->mixer));
        o->setProperty("channel", ch->channel);
        o->setProperty("muted", host_.liveParamValue(ch->mixer, ch->mute) >= 0.5);
        o->setProperty("soloed", host_.liveParamValue(ch->mixer, ch->solo) >= 0.5);
    } else {
        o->setProperty("muted", rowmute::muted(host_, row));
        o->setProperty("soloed", host_.soloed(row));
    }
    return out;
}

bool ToolRunner::isClipRow(const std::string& node) {
    const auto arrangeable = host_.arrangeableNodes();
    if (std::find(arrangeable.begin(), arrangeable.end(), node) != arrangeable.end()) return true;
    return dynamic_cast<ClipArrangement*>(host_.liveOrganism(node)) != nullptr;
}

std::vector<std::string> ToolRunner::songRows() {
    const auto arrangeable = host_.arrangeableNodes();
    auto rows = arrangeable;
    for (const auto& cm : host_.model().organisms) {
        if (std::find(rows.begin(), rows.end(), cm.name) != rows.end()) continue;
        auto* live = host_.liveOrganism(cm.name);
        const bool clipPlayer = dynamic_cast<ClipArrangement*>(live) != nullptr && dynamic_cast<ClipRecorder*>(live) == nullptr;
        if (clipPlayer || timelinerows::isSoundRow(host_, cm.name, arrangeable)) rows.push_back(cm.name);
    }
    return rows;
}

juce::String ToolRunner::songJson() {
    const auto meter = host_.automation().meterMap();
    const auto sig = host_.automation().timeSig();
    juce::Array<juce::var> rows;
    for (const auto& row : songRows()) rows.add(rowJson(row));
    const double loopFrom = songunits::barOfBeat(meter, host_.automation().loopStartBeat());
    const double loopTo = songunits::barOfBeat(meter, host_.automation().loopEndBeat());
    const auto root = object({
        {"tempo", host_.tempo()},
        {"meter", juce::String(sig.beats) + "/" + juce::String(sig.unit)},
        {"bars", rounded(songunits::barOfBeat(meter, host_.songEndBeat()) - songunits::kFirstBar)},
        {"playing", host_.isPlaying()},
        {"position_bar", rounded(songunits::barOfBeat(meter, host_.positionBeats()))},
        {"next_bar", std::floor(songunits::barOfBeat(meter, host_.positionBeats())) + 1.0},
        {"loop", object({{"on", host_.automation().loopEnabled()},
                         {"from_bar", rounded(loopFrom)},
                         {"bars", rounded(loopTo - loopFrom)}})},
        {"rows", rows}});
    if (const auto* lane = tempoLane(); lane != nullptr && !lane->points.empty()) {
        juce::Array<juce::var> points;
        for (const auto& p : lane->points) {
            auto point = object({{"bar", rounded(songunits::barOfBeat(meter, p.beat))}, {"bpm", rounded(p.value)}});
            if (p.curve != 0.0) point.getDynamicObject()->setProperty("curve", rounded(p.curve));
            points.add(point);
        }
        root.getDynamicObject()->setProperty(lane->mute ? "tempo_lane_muted" : "tempo_lane", points);
    }
    return toolinput::jsonText(root);
}

juce::String ToolRunner::setSong(const juce::var& in) {
    int beats = 0, unit = 0;
    const bool meterGiven = in.hasProperty("meter");
    if (meterGiven && !parseMeter(in["meter"].toString(), beats, unit))
        return wrong("meter", "must look like '4/4' or '6/8'");
    const auto bars = number(in, "bars");
    if (in.hasProperty("bars") && (!bars || *bars < kLeastBars)) return wrong("bars", "must be a number of bars above 0");
    const auto loopFrom = number(in, "loop_from_bar");
    if (in.hasProperty("loop_from_bar") && (!loopFrom || *loopFrom < songunits::kFirstBar))
        return wrong("loop_from_bar", "must be a bar from 1");
    const auto loopBars = number(in, "loop_bars");
    if (in.hasProperty("loop_bars") && (!loopBars || *loopBars < kLeastBars))
        return wrong("loop_bars", "must be a number of bars above 0");

    host_.pushUndo();
    edited_ = true;
    auto& automation = host_.automation();
    if (meterGiven) automation.setTimeSignature(beats, unit);
    const auto meter = automation.meterMap();
    if (bars) host_.setSongLengthBeats(songunits::beatOfBar(meter, songunits::kFirstBar + *bars));
    if (loopFrom || loopBars || in.hasProperty("loop")) {
        const double oldFrom = songunits::barOfBeat(meter, automation.loopStartBeat());
        const double oldBars = songunits::barOfBeat(meter, automation.loopEndBeat()) - oldFrom;
        const double from = loopFrom.value_or(oldFrom);
        const double length = loopBars.value_or(oldBars > 0.0 ? oldBars : 4.0);
        const bool on = in.hasProperty("loop") ? (bool) in["loop"] : automation.loopEnabled();
        automation.setLoop(songunits::beatOfBar(meter, from), songunits::beatOfBar(meter, from + length), on);
    }
    return songJson();
}

void ToolRunner::splitRowAt(const std::string& row, int atTick) {
    for (int guard = 0; guard < 64; ++guard) {
        const auto clips = host_.clips().list(row);
        const auto crossing = std::find_if(clips.begin(), clips.end(), [atTick](const auto& ci) {
            return ci.startTick < atTick && ci.startTick + ci.lengthTicks > atTick;
        });
        if (crossing == clips.end() || host_.clips().split(row, crossing->index, atTick) < 0) return;
    }
}

void ToolRunner::shiftRowFrom(const std::string& row, int atTick, int deltaTicks) {
    std::vector<std::pair<int, int>> later;
    for (const auto& ci : host_.clips().list(row))
        if (ci.startTick >= atTick) later.push_back({ci.startTick, ci.id});
    std::sort(later.rbegin(), later.rend());
    for (const auto& [start, id] : later)
        for (const auto& ci : host_.clips().list(row))
            if (ci.id == id) { host_.clips().move(row, ci.index, start + deltaTicks); break; }
}

juce::String ToolRunner::insertBars(const juce::var& in) {
    const auto at = number(in, "at_bar");
    if (!at || *at < songunits::kFirstBar) return wrong("at_bar", "must be a bar from 1");
    const auto bars = number(in, "bars");
    if (!bars || *bars < kLeastBars) return wrong("bars", "must be a number of bars above 0");
    auto& automation = host_.automation();
    const auto meter = automation.meterMap();
    const double atBeat = songunits::beatOfBar(meter, *at);
    const double amount = songunits::beatOfBar(meter, *at + *bars) - atBeat;
    const int atTick = songunits::ticksOfBeats(atBeat);
    const int deltaTicks = songunits::ticksOfBeats(amount);
    const double explicitLength = host_.model().clock.songLength;
    const double loopStart = automation.loopStartBeat(), loopEnd = automation.loopEndBeat();
    const bool loopOn = automation.loopEnabled();

    host_.pushUndo();
    edited_ = true;
    for (const auto& row : songRows()) {
        splitRowAt(row, atTick);
        shiftRowFrom(row, atTick, deltaTicks);
    }
    automation.insertTime(atBeat, amount);
    if (loopStart >= atBeat) automation.setLoop(loopStart + amount, loopEnd + amount, loopOn);
    else if (loopEnd > atBeat) automation.setLoop(loopStart, loopEnd + amount, loopOn);
    if (explicitLength > 0.0) host_.setSongLengthBeats(explicitLength + amount);
    juce::StringArray grids;
    for (const auto& cm : host_.model().organisms)
        if (playsOwnGrid(cm.name)) grids.add(juce::String(cm.name));
    const auto gridNote = grids.isEmpty() ? juce::String()
                                          : "; " + grids.joinIntoString(", ") + " play their own step grid and keep "
                                                "playing through the new bars - automate their parameters there to "
                                                "quiet them";
    return "opened " + juce::String(*bars) + " bars at bar " + juce::String(*at) + gridNote + "; " + songJson();
}

}
