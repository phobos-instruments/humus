// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/api/ToolRunner.h"

#include <algorithm>
#include <functional>
#include <limits>
#include <optional>
#include <utility>
#include <vector>

#include "core/assistant/SongUnits.h"
#include "gui/api/ToolInput.h"
#include "gui/host/AutomationSwitch.h"

namespace hum {

namespace {

using toolinput::number;
using toolinput::wrong;

constexpr const char* kRangeLane = "range";
constexpr const char* kTempoName = "tempo";
constexpr double kLeastBars = 1.0 / 64.0;

const ParamDesc* descriptorOf(const std::string& cls, const std::string& param) {
    for (const auto& d : schemaFor(cls))
        if (d.name == param) return &d;
    return nullptr;
}

juce::String pointError(int index, const juce::String& what) {
    return "error: point " + juce::String(index) + " " + what + " - nothing was drawn";
}

bool namesTempo(const std::string& name) { return juce::String(name).equalsIgnoreCase(kTempoName); }

struct Drawn {
    std::vector<AutomationBreakpoint> points;
    juce::String error;
};

Drawn drawnPoints(const juce::var& list, const MeterMap& meter, double lo, double hi,
                  const std::function<double(double)>& stored) {
    Drawn out;
    if (!list.isArray() || list.getArray()->isEmpty()) {
        out.error = wrong("points", "must be a list of at least one point");
        return out;
    }
    int index = 0;
    for (const auto& p : *list.getArray()) {
        const auto bar = number(p, "bar");
        if (!bar || *bar < songunits::kFirstBar) { out.error = pointError(index, "needs a `bar` from 1"); return out; }
        const auto value = number(p, "value");
        if (!value) { out.error = pointError(index, "needs a numeric `value`"); return out; }
        AutomationBreakpoint b;
        b.beat = songunits::beatOfBar(meter, *bar);
        b.value = std::clamp(stored ? stored(*value) : *value, lo, hi);
        b.curve = std::clamp(number(p, "curve").value_or(0.0), -1.0, 1.0);
        out.points.push_back(b);
        ++index;
    }
    std::sort(out.points.begin(), out.points.end(), [](const auto& a, const auto& b) { return a.beat < b.beat; });
    return out;
}

std::vector<AutomationBreakpoint> mergedInto(const AutomationLane* lane, const std::vector<AutomationBreakpoint>& drawn) {
    const double from = drawn.front().beat, to = drawn.back().beat;
    std::vector<AutomationBreakpoint> merged;
    if (lane != nullptr)
        for (const auto& b : lane->points)
            if (b.beat < from || b.beat > to) merged.push_back(b);
    merged.insert(merged.end(), drawn.begin(), drawn.end());
    std::sort(merged.begin(), merged.end(), [](const auto& a, const auto& b) { return a.beat < b.beat; });
    return merged;
}

const AutomationLane* laneNamed(const OrganismModel& cm, const std::string& param) {
    for (const auto& lane : cm.automation)
        if (lane.propertyName == param) return &lane;
    return nullptr;
}

const OrganismModel* clockOf(const PatchDocumentModel& model) {
    for (const auto& cm : model.organisms)
        if (isClockPseudo(cm.displayClass)) return &cm;
    return nullptr;
}

std::optional<std::pair<double, double>> clearSpan(const juce::var& in, const MeterMap& meter, juce::String& error) {
    if (!in.hasProperty("from_bar")) return std::make_pair(0.0, -1.0);
    const auto first = number(in, "from_bar");
    if (!first || *first < songunits::kFirstBar) { error = wrong("from_bar", "must be a bar from 1"); return std::nullopt; }
    double to = std::numeric_limits<double>::max();
    if (in.hasProperty("bars")) {
        const auto bars = number(in, "bars");
        if (!bars || *bars < kLeastBars) { error = wrong("bars", "must be a number of bars above 0"); return std::nullopt; }
        to = songunits::beatOfBar(meter, *first + *bars);
    }
    return std::make_pair(songunits::beatOfBar(meter, *first), to);
}

}


const AutomationLane* ToolRunner::tempoLane() const {
    const auto* clock = clockOf(host_.model());
    return clock != nullptr ? laneNamed(*clock, kTempoParam) : nullptr;
}

juce::String ToolRunner::automate(const juce::var& in) {
    const auto name = toolinput::text(in, "name");
    const auto* cm = host_.model().byName(name);
    if (cm == nullptr && namesTempo(name)) return automateTempo(in);
    if (cm == nullptr) return unknownNode(in["name"]);
    const auto target = laneTarget(name, in["param"].toString());
    if (target.error.isNotEmpty()) return target.error;
    const auto& param = target.param;
    const auto* d = descriptorOf(cm->classRaw, param);
    if (d == nullptr || d->isText) return "error: '" + juce::String(param) + "' is text and cannot be automated";
    auto& automation = host_.automation();
    if (automation.isAutomated(name, param) && automation.laneKind(name, param) == kRangeLane)
        return "error: '" + juce::String(param) + "' has a " + juce::String(automation.laneKind(name, param))
               + " lane, which only the timeline can draw";
    const auto drawn = drawnPoints(in["points"], automation.meterMap(), d->min, d->max, target.stored);
    if (drawn.error.isNotEmpty()) return drawn.error;
    const auto merged = mergedInto(laneNamed(*cm, param), drawn.points);
    host_.pushUndo();
    if (target.scene) adoptSceneOf(name);
    automation.setPoints(name, param, merged);
    edited_ = true;
    return "drew " + juce::String((int) drawn.points.size()) + " points on " + juce::String(name) + " " + juce::String(param);
}

juce::String ToolRunner::automateTempo(const juce::var& in) {
    auto& automation = host_.automation();
    const auto drawn = drawnPoints(in["points"], automation.meterMap(), kTempoLaneMin, kTempoLaneMax, {});
    if (drawn.error.isNotEmpty()) return drawn.error;
    if (automation.tempoAutomated()) host_.pushUndo();
    else automation.setTempoAutomated(true);
    const auto* clock = clockOf(host_.model());
    if (clock == nullptr) return "error: the song has no tempo lane to draw on";
    const auto merged = mergedInto(laneNamed(*clock, kTempoParam), drawn.points);
    automation.setPoints(clock->name, kTempoParam, merged);
    edited_ = true;
    return "drew " + juce::String((int) drawn.points.size())
           + " points on the song's tempo; the song follows them while it plays, and so does every warped sound file";
}

juce::String ToolRunner::clearAutomation(const juce::var& in) {
    const auto name = toolinput::text(in, "name");
    const auto* cm = host_.model().byName(name);
    if (cm == nullptr && namesTempo(name)) return clearTempo(in);
    if (cm == nullptr) return unknownNode(in["name"]);
    const auto target = laneTarget(name, in["param"].toString());
    if (target.error.isNotEmpty()) return target.error;
    const auto& param = target.param;
    auto& automation = host_.automation();
    if (!automation.isAutomated(name, param)) return "error: " + juce::String(name) + " " + juce::String(param) + " has no automation";
    juce::String error;
    const auto span = clearSpan(in, automation.meterMap(), error);
    if (!span) return error;
    host_.pushUndo();
    automation.clearLane(name, param, span->first, span->second);
    edited_ = true;
    return "cleared";
}

juce::String ToolRunner::switchAutomation(const juce::var& in) {
    if (!in.hasProperty("on")) return wrong("on", "must be true to let the automation run, or false to switch it off");
    const bool on = (bool) in["on"];
    const juce::String state = on ? "on" : "off";
    const juce::String after = on ? ": it drives its parameter again from where the song is"
                                  : ": the parameter keeps its value and set_param moves it";
    const auto name = toolinput::text(in, "name");
    const auto* cm = host_.model().byName(name);
    if (cm == nullptr && namesTempo(name)) {
        const auto* clock = clockOf(host_.model());
        if (clock == nullptr || tempoLane() == nullptr)
            return "error: the song's tempo has no automation";
        host_.pushUndo();
        autoswitch::switchLane(host_, clock->name, kTempoParam, !on);
        edited_ = true;
        return "the song's tempo automation is " + state
               + (on ? juce::String(": the song follows it again") : juce::String(": the song plays at its set tempo"));
    }
    if (cm == nullptr) return unknownNode(in["name"]);
    if (cm->automation.empty()) return "error: '" + juce::String(name) + "' has no automation";
    const auto asked = in["param"].toString();
    if (asked.isEmpty()) {
        const int lanes = (int) cm->automation.size();
        host_.pushUndo();
        autoswitch::switchAll(host_, name, !on);
        edited_ = true;
        return "the automation of '" + juce::String(name) + "' is " + state + ", "
               + (lanes == 1 ? juce::String("its one lane") : "all " + juce::String(lanes) + " lanes") + after;
    }
    const auto target = laneTarget(name, asked);
    if (target.error.isNotEmpty()) return target.error;
    if (!host_.automation().isAutomated(name, target.param))
        return "error: " + juce::String(name) + " " + juce::String(target.param) + " has no automation";
    host_.pushUndo();
    autoswitch::switchLane(host_, name, target.param, !on);
    edited_ = true;
    return "the automation of " + juce::String(name) + " " + juce::String(target.param) + " is " + state + after;
}

juce::String ToolRunner::clearTempo(const juce::var& in) {
    auto& automation = host_.automation();
    if (!automation.tempoAutomated()) return "error: the song's tempo has no automation";
    juce::String error;
    const auto span = clearSpan(in, automation.meterMap(), error);
    if (!span) return error;
    if (span->second < 0.0) {
        automation.setTempoAutomated(false);
        edited_ = true;
        return "cleared: the song plays at its set tempo again";
    }
    const auto* clock = clockOf(host_.model());
    if (clock == nullptr) return "error: the song's tempo has no automation";
    host_.pushUndo();
    automation.clearLane(clock->name, kTempoParam, span->first, span->second);
    edited_ = true;
    return "cleared";
}

}
