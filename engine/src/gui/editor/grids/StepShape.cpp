// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/editor/grids/StepShape.h"

#include <algorithm>
#include <vector>

#include "core/pattern/StepBanks.h"
#include "gui/editor/LayoutFor.h"
#include "gui/host/PatternEdits.h"
#include "hum/PatternMatrix.h"
#include "hum/Swing.h"
#include "io/PatchDocument.h"

namespace hum::grids::stepshape {

namespace {

constexpr int kFirstGrid = 2;
constexpr int kRates = 5;
static_assert(swing::kGridDenominators[kFirstGrid] == 8);
static_assert(swing::kGridDenominators[kFirstGrid + kRates - 1] == 32);

int gridOf(int choice) { return kFirstGrid + std::clamp(choice, 0, kRates - 1); }

std::string resolutionOf(BrickHost& host, const std::string& name) {
    const auto* cm = host.model().byName(name);
    return cm != nullptr && cm->pattern.present ? cm->pattern.matrixResolution : std::string("1/16");
}

}

bool hasRow(const std::string& cls) {
    const auto spec = layoutSpecFor(cls);
    return std::any_of(spec.controls.begin(), spec.controls.end(),
                       [](const auto& c) { return c.type == LayoutSpec::ControlType::StepLength; });
}

int rateCount() { return kRates; }

std::string rateLabel(int choice) { return swing::gridLabelAt(gridOf(choice)); }

std::string rateUnit(int choice) { return swing::gridUnitAt(gridOf(choice)); }

int rateChoiceOf(const std::string& resolution) {
    return std::clamp(swing::gridIndexOf(stepTicksFor(resolution)) - kFirstGrid, 0, kRates - 1);
}

int stepCount(BrickHost& host, const std::string& name) {
    const auto* cm = host.model().byName(name);
    return cm != nullptr ? stepbanks::count(cm->pattern, host.patterns().bank(name)) : 0;
}

bool setStepCount(BrickHost& host, const std::string& name, int steps) {
    const int have = stepCount(host, name);
    const int want = std::clamp(steps, 1, kMaxPatternSteps);
    if (have == 0 || want == have) return false;
    host.pushUndo();
    host.patterns().setBankSteps(name, host.patterns().bank(name), want);
    return true;
}

bool stepBy(BrickHost& host, const std::string& name, int by) {
    return setStepCount(host, name, stepCount(host, name) + by);
}

int rateChoice(BrickHost& host, const std::string& name) { return rateChoiceOf(resolutionOf(host, name)); }

bool setRate(BrickHost& host, const std::string& name, int choice) {
    const auto unit = rateUnit(choice);
    if (stepTicksFor(unit) == stepTicksFor(resolutionOf(host, name))) return false;
    host.pushUndo();
    host.patterns().setStepRate(name, unit);
    return true;
}

}
