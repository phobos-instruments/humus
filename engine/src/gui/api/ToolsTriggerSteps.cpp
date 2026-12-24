// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/api/ToolRunner.h"

#include <algorithm>
#include <cstddef>
#include <optional>
#include <string>
#include <vector>

#include "core/assistant/SongUnits.h"
#include "core/assistant/StepFit.h"
#include "gui/api/ToolInput.h"
#include "gui/editor/BrickModel.h"
#include "gui/editor/LayoutFor.h"
#include "gui/editor/grids/StepShape.h"
#include "hum/PatternMatrix.h"

namespace hum {

namespace {

using toolinput::object;
using toolinput::wrong;

constexpr char kHit = 'x';
constexpr char kHighHit = '^';
constexpr char kHold = '-';
constexpr char kRest = '.';
constexpr const char* kLaneNote = "Note";
constexpr const char* kLegend = "one character a step from the loop's start: x is a hit, ^ a hit an octave up, - holds the "
                                "hit before it through the step, and . is a rest";

std::optional<brick::StepGridSetup> triggerGridOf(const std::string& cls) {
    for (const auto& c : layoutSpecFor(cls).controls) {
        if (c.type != LayoutSpec::ControlType::StepGrid) continue;
        const auto grid = brick::stepGridSetupFor(c);
        if (grid.arp) return grid;
    }
    return std::nullopt;
}

char letterOf(const ArpStep& step, bool up) {
    if (step.trigger) return up ? kHighHit : kHit;
    return step.tie ? kHold : kRest;
}

std::optional<ArpStep> stepOf(char letter) {
    switch (letter) {
        case kHit: case 'X': case kHighHit: return ArpStep{true, false};
        case kHold: return ArpStep{false, true};
        case kRest: return ArpStep{false, false};
        default: return std::nullopt;
    }
}

}

bool ToolRunner::hasTriggerGrid(const std::string& node) const {
    const auto* cm = host_.model().byName(node);
    return cm != nullptr && triggerGridOf(cm->classRaw).has_value();
}

bool ToolRunner::triggerGridPlays(const std::string& node) const {
    const auto steps = host_.patterns().arpSteps(node);
    if (steps.empty()) return !triggerGridOf(host_.model().byName(node)->classRaw)->seed.empty();
    return std::any_of(steps.begin(), steps.end(), [](const ArpStep& s) { return s.trigger; });
}

juce::String ToolRunner::triggerGridClasses() {
    juce::StringArray out;
    for (const auto& cls : Registry::instance().classNames())
        if (PackRegistry::instance().isClassEnabled(cls) && triggerGridOf(cls)) out.add(juce::String(cls));
    return out.joinIntoString(", ");
}

std::vector<ArpStep> ToolRunner::triggerSteps(const std::string& node) {
    const auto grid = triggerGridOf(host_.model().byName(node)->classRaw);
    host_.patterns().ensureMatrix(node, grid->matrixId, grid->steps, grid->seed);
    return host_.patterns().arpSteps(node);
}

juce::String ToolRunner::readTriggerSteps(const std::string& node) {
    const auto steps = triggerSteps(node);
    const auto ups = host_.patterns().arpUps(node);
    std::string row;
    for (std::size_t i = 0; i < steps.size(); ++i) row += letterOf(steps[i], i < ups.size() && ups[i]);
    auto lane = object({{"lane", 1}, {"steps", juce::String(row)}});
    if (!paramNamed(host_.model().byName(node)->classRaw, kLaneNote).empty()) {
        const int pitch = (int) host_.liveParamValue(node, kLaneNote);
        lane.getDynamicObject()->setProperty("note", pitch);
        lane.getDynamicObject()->setProperty("note_name", juce::String(songunits::nameOfPitch(pitch)));
    }
    return toolinput::jsonText(object({{"name", juce::String(node)},
                                        {"rate", juce::String(grids::stepshape::rateLabel(grids::stepshape::rateChoice(host_, node)))},
                                        {"length_steps", (int) steps.size()},
                                        {"bank", host_.patterns().bank(node) + 1},
                                        {"lanes", juce::Array<juce::var>{lane}},
                                        {"legend", kLegend}}));
}

juce::String ToolRunner::writeTriggerSteps(const std::string& node, const juce::var& in) {
    const auto held = triggerSteps(node);
    const auto count = juce::String((int) held.size());
    if (const auto lane = toolinput::number(in, "lane"); lane && *lane != 1.0) return wrong("lane", "must be 1: this box has one row");
    const auto fitted = harness::fitRow(toolinput::text(in, "steps"), held.size(), '.');
    if (!fitted)
        return wrong("steps", "must be " + count + " characters, " + kLegend + "; set_step_length changes how many steps there are");
    const auto& row = fitted->row;
    if (!std::all_of(row.begin(), row.end(), [](char c) { return stepOf(c).has_value(); }))
        return wrong("steps", juce::String("may hold only x, ^, - and . - ") + kLegend);
    const auto ups = host_.patterns().arpUps(node);
    int hits = 0;
    host_.pushUndo();
    for (std::size_t i = 0; i < row.size(); ++i) {
        const auto step = *stepOf(row[i]);
        const bool up = row[i] == kHighHit;
        host_.patterns().setArpStep(node, (int) i, step);
        if (up != (i < ups.size() && ups[i])) host_.patterns().setArpUp(node, (int) i, up);
        hits += step.trigger ? 1 : 0;
    }
    edited_ = true;
    return "'" + juce::String(node) + "' now hits " + juce::String(hits) + " of its " + count + " steps" + toolinput::alsoSaid(fitted->said);
}

}
