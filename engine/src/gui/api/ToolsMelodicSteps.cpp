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

constexpr char kAccentMark = '!';
constexpr char kSlideMark = '-';
constexpr const char* kRestMark = ".";
constexpr const char* kLegend = "one entry a step from the loop's start: a note name plays it (middle C is C4), ! after it "
                                "accents the step, - after it slides into the next step, and . is a rest";

std::optional<brick::StepGridSetup> melodicGridOf(const std::string& cls) {
    for (const auto& c : layoutSpecFor(cls).controls) {
        if (c.type != LayoutSpec::ControlType::StepGrid) continue;
        const auto grid = brick::stepGridSetupFor(c);
        if (!grid.arp) return grid;
    }
    return std::nullopt;
}

juce::String stepText(const BasslineStep& s) {
    if (!s.gate) return kRestMark;
    auto out = songunits::nameOfPitch(s.note);
    if (s.accent) out += kAccentMark;
    if (s.slide) out += kSlideMark;
    return juce::String(out);
}

juce::String noteRange() {
    return juce::String(songunits::nameOfPitch(kBasslineLowNote)) + " to " + juce::String(songunits::nameOfPitch(kBasslineHighNote));
}

juce::var listed(const juce::var& notes) {
    if (!notes.isString()) return notes;
    juce::Array<juce::var> out;
    for (const auto& one : juce::StringArray::fromTokens(notes.toString(), " ,\n", "")) if (one.isNotEmpty()) out.add(one);
    return out;
}

std::optional<BasslineStep> stepFrom(const juce::var& entry, BasslineStep step) {
    step.accent = false;
    step.slide = false;
    auto text = entry.toString().trim().toStdString();
    if (text == kRestMark) {
        step.gate = false;
        return step;
    }
    while (!text.empty() && (text.back() == kAccentMark || text.back() == kSlideMark)) {
        (text.back() == kAccentMark ? step.accent : step.slide) = true;
        text.pop_back();
    }
    const auto pitch = songunits::pitchOf(text);
    if (!pitch || *pitch < kBasslineLowNote || *pitch > kBasslineHighNote) return std::nullopt;
    step.note = *pitch;
    step.gate = true;
    return step;
}

}

bool ToolRunner::hasMelodicGrid(const std::string& node) const {
    const auto* cm = host_.model().byName(node);
    return cm != nullptr && melodicGridOf(cm->classRaw).has_value();
}

bool ToolRunner::melodicGridPlays(const std::string& node) const {
    const auto steps = host_.patterns().basslineSteps(node);
    return std::any_of(steps.begin(), steps.end(), [](const BasslineStep& s) { return s.gate; });
}

juce::String ToolRunner::melodicGridClasses() {
    juce::StringArray out;
    for (const auto& cls : Registry::instance().classNames())
        if (PackRegistry::instance().isClassEnabled(cls) && melodicGridOf(cls)) out.add(juce::String(cls));
    return out.joinIntoString(", ");
}

std::vector<BasslineStep> ToolRunner::melodicSteps(const std::string& node) {
    const auto grid = melodicGridOf(host_.model().byName(node)->classRaw);
    host_.patterns().ensureMatrix(node, grid->matrixId, grid->steps, grid->seed);
    return host_.patterns().basslineSteps(node, host_.patterns().bank(node));
}

juce::String ToolRunner::readMelodicSteps(const std::string& node) {
    juce::Array<juce::var> notes;
    for (const auto& s : melodicSteps(node)) notes.add(stepText(s));
    return toolinput::jsonText(object({{"name", juce::String(node)},
                                        {"rate", juce::String(grids::stepshape::rateLabel(grids::stepshape::rateChoice(host_, node)))},
                                        {"length_steps", notes.size()},
                                        {"bank", host_.patterns().bank(node) + 1},
                                        {"notes", notes},
                                        {"legend", kLegend}}));
}

juce::String ToolRunner::writeMelodicSteps(const std::string& node, const juce::var& in) {
    auto steps = melodicSteps(node);
    const auto asked = listed(in["notes"]);
    const auto count = juce::String((int) steps.size());
    const auto* list = asked.getArray();
    const auto fitted = list == nullptr ? std::nullopt
                                        : harness::fitRow(std::vector<juce::var>(list->begin(), list->end()), steps.size(), juce::var("."));
    if (!fitted)
        return wrong("notes", "must be a list of " + count + " entries, " + kLegend + "; set_step_length changes how many steps there are");
    const auto* given = &fitted->row;
    int plays = 0, accents = 0, slides = 0;
    for (int i = 0; i < (int) given->size(); ++i) {
        const auto step = stepFrom((*given)[(std::size_t) i], steps[(std::size_t) i]);
        if (!step)
            return wrong("notes", "entry " + juce::String(i + 1) + " ('" + (*given)[(std::size_t) i].toString() + "') must be a note from "
                                  + noteRange() + ", with ! or - after it, or . for a rest");
        steps[(std::size_t) i] = *step;
        plays += step->gate ? 1 : 0;
        accents += step->gate && step->accent ? 1 : 0;
        slides += step->gate && step->slide ? 1 : 0;
    }
    host_.pushUndo();
    host_.patterns().setBasslineSteps(node, host_.patterns().bank(node), steps);
    edited_ = true;
    return "'" + juce::String(node) + "' now plays " + juce::String(plays) + " of its " + count + " steps, "
           + juce::String(accents) + " accented and " + juce::String(slides) + " sliding" + toolinput::alsoSaid(fitted->said);
}

}
