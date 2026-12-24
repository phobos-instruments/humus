// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/api/ToolRunner.h"

#include <algorithm>
#include <cstddef>
#include <cstdlib>
#include <string>
#include <vector>

#include "core/assistant/SongUnits.h"
#include "core/assistant/StepFit.h"
#include "core/pattern/StepBanks.h"
#include "core/packs/Categories.h"
#include "core/packs/PackRegistry.h"
#include "core/params/Randomize.h"
#include "gui/api/ToolInput.h"
#include "gui/editor/BrickModel.h"
#include "gui/editor/LayoutFor.h"
#include "gui/editor/grids/StepShape.h"
#include "gui/editor/grids/SequenceGridModel.h"
#include "gui/host/NodeRandomize.h"
#include "hum/PatternMatrix.h"
#include "hum/Swing.h"

namespace hum {

namespace {

using toolinput::number;
using toolinput::object;
using toolinput::wrong;

constexpr char kHit = 'x';
constexpr char kRest = '.';
constexpr const char* kLaneNote = "Note_";

bool isHit(char c) { return c == 'x' || c == 'X'; }
bool isRest(char c) { return c == '.' || c == '-'; }

std::vector<const PatternChannel*> shownLanes(std::vector<const PatternChannel*> lanes, const std::string& cls) {
    for (const auto& c : layoutSpecFor(cls).controls) {
        if (c.type != LayoutSpec::ControlType::SequenceGrid) continue;
        const int rows = std::max(1, std::atoi(c.extraOr("rows", "8").c_str()));
        if ((int) lanes.size() > rows) lanes.resize((std::size_t) rows);
        break;
    }
    return lanes;
}

int patternGridLanes(const std::string& cls) {
    for (const auto& c : layoutSpecFor(cls).controls)
        if (c.type == LayoutSpec::ControlType::PatternGrid) return std::max(1, std::atoi(c.extraOr("lanes", "8").c_str()));
    return 0;
}

void ensurePanelGrid(AssistantHost& host, const std::string& name, const std::string& cls) {
    if (const int lanes = patternGridLanes(cls); lanes > 0) {
        host.patterns().ensure(name, lanes);
        return;
    }
    for (const auto& c : layoutSpecFor(cls).controls) {
        if (c.type == LayoutSpec::ControlType::StepGrid) {
            const auto grid = brick::stepGridSetupFor(c);
            host.patterns().ensureMatrix(name, grid.matrixId, grid.steps, grid.seed);
            return;
        }
        if (c.type == LayoutSpec::ControlType::SequenceGrid) {
            host.patterns().ensureBanks(name, grids::SequenceGridModel::kRows, kPatternBanks);
            return;
        }
    }
}

juce::String rateLabels() {
    juce::StringArray out;
    for (int i = 0; i < grids::stepshape::rateCount(); ++i) out.add(juce::String(grids::stepshape::rateLabel(i)));
    return out.joinIntoString(", ");
}

int rateChoiceNamed(const juce::String& label) {
    for (int i = 0; i < grids::stepshape::rateCount(); ++i)
        if (label.equalsIgnoreCase(juce::String(grids::stepshape::rateLabel(i)))) return i;
    return -1;
}

juce::String gridOf(const PatternChannel& lane, int stepTicks, int steps) {
    std::string out((std::size_t) steps, kRest);
    for (const int t : lane.triggers)
        if (t >= 0 && t / stepTicks < steps) out[(std::size_t) (t / stepTicks)] = kHit;
    return juce::String(out);
}

}


bool ToolRunner::hasStepGrid(const std::string& node) {
    const auto* cm = host_.model().byName(node);
    if (cm == nullptr) return false;
    if (patternRollOf(*cm) == roll::kDrumRows)
        host_.patterns().ensureBanks(node, grids::SequenceGridModel::kRows, kPatternBanks);
    else if (const int lanes = patternGridLanes(cm->classRaw); lanes > 0)
        host_.patterns().ensure(node, lanes);
    return !host_.patterns().triggerLanes(node).empty();
}

bool ToolRunner::playsOwnGrid(const std::string& node) const {
    const auto* cm = host_.model().byName(node);
    return cm != nullptr && (patternRollOf(*cm) == roll::kDrumRows || patternGridLanes(cm->classRaw) > 0
                             || !host_.patterns().triggerLanes(node).empty());
}

ToolRunner::OwnGrid ToolRunner::ownGridOf(const std::string& node) const {
    if (hasMelodicGrid(node)) return OwnGrid::Melodic;
    if (hasTriggerGrid(node)) return OwnGrid::Trigger;
    return playsOwnGrid(node) ? OwnGrid::Drum : OwnGrid::None;
}

bool ToolRunner::ownGridPlays(const std::string& node) const {
    switch (ownGridOf(node)) {
        case OwnGrid::None: return false;
        case OwnGrid::Melodic: return melodicGridPlays(node);
        case OwnGrid::Trigger: return triggerGridPlays(node);
        case OwnGrid::Drum: break;
    }
    const auto lanes = host_.patterns().triggerLanes(node);
    return std::any_of(lanes.begin(), lanes.end(), [](const PatternChannel* lane) { return !lane->triggers.empty(); });
}

juce::String ToolRunner::stepGridClasses() {
    juce::StringArray out;
    for (const auto& cls : Registry::instance().classNames()) {
        if (!PackRegistry::instance().isClassEnabled(cls) || categoryOf(cls).empty()) continue;
        const auto* m = PackRegistry::instance().classManifest(cls);
        if ((m != nullptr && m->roll == roll::kDrumRows) || patternGridLanes(cls) > 0) out.add(juce::String(cls));
    }
    return out.joinIntoString(", ");
}

juce::String ToolRunner::noStepGrid(const std::string& node) {
    return "error: '" + juce::String(node) + "' keeps no step grid - an instrument plays timeline clips "
           "(read_notes, write_notes) or whatever is corded into it. These classes keep a drum grid: "
           + stepGridClasses() + "; these a melodic one: " + melodicGridClasses()
           + "; these one row of hits: " + triggerGridClasses();
}

juce::String ToolRunner::readSteps(const juce::var& in) {
    const auto name = toolinput::text(in, "name");
    if (host_.model().byName(name) == nullptr) return unknownNode(in["name"]);
    if (hasMelodicGrid(name)) return readMelodicSteps(name);
    if (hasTriggerGrid(name)) return readTriggerSteps(name);
    if (!hasStepGrid(name)) return noStepGrid(name);
    const auto& pattern = host_.model().byName(name)->pattern;
    const int stepTicks = stepbanks::stepTicksOf(pattern);
    const int steps = stepbanks::laneSteps(pattern);
    juce::Array<juce::var> lanes;
    int k = 0;
    for (const auto* lane : shownLanes(host_.patterns().triggerLanes(name), host_.model().byName(name)->classRaw)) {
        ++k;
        auto entry = object({{"lane", k}, {"steps", gridOf(*lane, stepTicks, steps)}});
        const auto noteParam = kLaneNote + std::to_string(k);
        if (!paramNamed(host_.model().byName(name)->classRaw, noteParam).empty()) {
            const int pitch = (int) host_.liveParamValue(name, noteParam);
            entry.getDynamicObject()->setProperty("note", pitch);
            entry.getDynamicObject()->setProperty("note_name", juce::String(songunits::nameOfPitch(pitch)));
        }
        if (k <= laneOutlets(name)) entry.getDynamicObject()->setProperty("midi_outlet", k - 1);
        lanes.add(entry);
    }
    return toolinput::jsonText(object({{"name", juce::String(name)},
                                        {"steps_per_beat", Pattern::kTicksPerBeat / stepTicks},
                                        {"rate", juce::String(swing::gridLabelAt(swing::gridIndexOf(stepTicks)))},
                                        {"length_steps", steps},
                                        {"bank", host_.patterns().bank(name) + 1},
                                        {"lanes", lanes},
                                        {"legend", "x is a hit and . a rest, one character a step from the loop's start"}}));
}

juce::String ToolRunner::writeSteps(const juce::var& in) {
    const auto name = toolinput::text(in, "name");
    if (host_.model().byName(name) == nullptr) return unknownNode(in["name"]);
    if (hasMelodicGrid(name)) return writeMelodicSteps(name, in);
    if (hasTriggerGrid(name)) return writeTriggerSteps(name, in);
    if (!hasStepGrid(name)) return noStepGrid(name);
    const int laneCount = (int) shownLanes(host_.patterns().triggerLanes(name), host_.model().byName(name)->classRaw).size();
    const auto lane = number(in, "lane");
    if (!lane || *lane < 1 || *lane > laneCount || *lane != (int) *lane)
        return wrong("lane", "must be a lane from 1 to " + juce::String(laneCount));
    const auto& pattern = host_.model().byName(name)->pattern;
    const int stepTicks = stepbanks::stepTicksOf(pattern);
    const int steps = stepbanks::laneSteps(pattern);
    const auto fitted = harness::fitRow(toolinput::text(in, "steps"), (std::size_t) steps, kRest);
    if (!fitted) return wrong("steps", "must be " + juce::String(steps) + " characters, x for a hit and . for a rest");
    const auto& grid = fitted->row;
    std::vector<int> triggers;
    for (int i = 0; i < steps; ++i) {
        if (isHit(grid[(std::size_t) i])) triggers.push_back(i * stepTicks);
        else if (!isRest(grid[(std::size_t) i])) return wrong("steps", "may hold only x for a hit and . for a rest");
    }
    host_.pushUndo();
    host_.patterns().setLaneTriggers(name, host_.patterns().bank(name), (int) *lane - 1, triggers);
    edited_ = true;
    const auto heardFrom = (int) *lane <= laneOutlets(name) ? "; it plays from MIDI outlet " + juce::String((int) *lane - 1)
                                                            : juce::String();
    return "lane " + juce::String((int) *lane) + " of '" + juce::String(name) + "' now hits " + juce::String((int) triggers.size())
           + " of its " + juce::String(steps) + " steps" + heardFrom + toolinput::alsoSaid(fitted->said);
}

juce::String ToolRunner::stepLengthClasses() {
    juce::StringArray out;
    for (const auto& cls : Registry::instance().classNames())
        if (PackRegistry::instance().isClassEnabled(cls) && !categoryOf(cls).empty() && grids::stepshape::hasRow(cls))
            out.add(juce::String(cls));
    return out.joinIntoString(", ");
}

juce::String ToolRunner::setStepLength(const juce::var& in) {
    const auto name = toolinput::text(in, "name");
    const auto* cm = host_.model().byName(name);
    if (cm == nullptr) return unknownNode(in["name"]);
    if (!grids::stepshape::hasRow(cm->classRaw))
        return "error: '" + juce::String(name) + "' has no Steps and Rate row. These classes have one: " + stepLengthClasses();
    const auto steps = number(in, "steps");
    const auto rateText = juce::String(toolinput::text(in, "rate"));
    if (!steps && rateText.isEmpty()) return wrong("steps", "give steps, rate or both");
    if (steps && (*steps < 1 || *steps > kMaxPatternSteps || *steps != (int) *steps))
        return wrong("steps", "must be a whole number from 1 to " + juce::String(kMaxPatternSteps));
    const int rate = rateText.isEmpty() ? -1 : rateChoiceNamed(rateText);
    if (rateText.isNotEmpty() && rate < 0) return wrong("rate", "must be one of " + rateLabels());
    ensurePanelGrid(host_, name, cm->classRaw);
    if (grids::stepshape::stepCount(host_, name) == 0)
        return "error: '" + juce::String(name) + "' has no steps yet in this bank - write one with set_steps first";
    host_.beginUndoGroup();
    if (steps) grids::stepshape::setStepCount(host_, name, (int) *steps);
    if (rate >= 0) grids::stepshape::setRate(host_, name, rate);
    host_.endUndoGroup();
    edited_ = true;
    return "'" + juce::String(name) + "' now plays " + juce::String(grids::stepshape::stepCount(host_, name))
           + " steps of " + juce::String(grids::stepshape::rateLabel(grids::stepshape::rateChoice(host_, name)));
}

}
