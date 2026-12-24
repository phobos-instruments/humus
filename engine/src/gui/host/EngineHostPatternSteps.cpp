// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/host/EngineHost.h"

#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

#include "core/pattern/StepBanks.h"

namespace hum {

namespace {
std::vector<ArpStep> stepsOfBank(const Pattern& p, int bank) {
    if (auto* ch = matrixChannel(p, "trigger-tie-matrix", bank)) return decodeArp(ch->matrix);
    return {};
}
}

int PatternHost::bank(const std::string& name) const {
    const double v = host_.liveParamValue(name, "Bank");
    return std::clamp((int) std::lround(v), 0, kPatternBanks - 1);
}

std::vector<BasslineStep> PatternHost::basslineSteps(const std::string& name) const {
    return basslineSteps(name, bank(name));
}

std::vector<BasslineStep> PatternHost::basslineSteps(const std::string& name, int bank) const {
    if (auto* cm = doc_.document().byName(name))
        if (auto* ch = matrixChannel(cm->pattern, "bassline-pattern-matrix", bank))
            return decodeBassline(ch->matrix);
    return {};
}

void PatternHost::setBasslineStep(const std::string& name, int index, const BasslineStep& s) {
    if (index < 0) return;
    auto steps = basslineSteps(name);
    if (index >= (int) steps.size()) steps.resize((size_t) index + 1);
    steps[(size_t) index] = s;
    setBasslineSteps(name, bank(name), steps);
}

void PatternHost::setBasslineSteps(const std::string& name, int bank,
                                   const std::vector<BasslineStep>& steps) {
    patternSync_.recordPatternRevert(name);
    auto* cm = doc_.mutableByName(name);
    if (!cm) return;
    auto* ch = stepbanks::channelOf(cm->pattern, "bassline-pattern-matrix", bank);
    if (!ch) return;
    ch->matrix = encodeBassline(steps);
    patternSync_.markPatternEdited();
    patternSync_.syncPattern(name);
}

std::vector<ArpStep> PatternHost::arpSteps(const std::string& name) const {
    if (auto* cm = doc_.document().byName(name)) return stepsOfBank(cm->pattern, bank(name));
    return {};
}

void PatternHost::setArpStep(const std::string& name, int index, const ArpStep& s) {
    patternSync_.recordPatternRevert(name);
    auto* cm = doc_.mutableByName(name);
    if (!cm || index < 0) return;
    auto* ch = stepbanks::channelOf(cm->pattern, "trigger-tie-matrix", bank(name));
    if (!ch) return;
    auto steps = decodeArp(ch->matrix);
    if (index >= (int) steps.size()) steps.resize((size_t) index + 1);
    steps[(size_t) index] = s;
    ch->matrix = encodeArp(steps);
    patternSync_.markPatternEdited();
    patternSync_.syncPattern(name);
}

std::vector<bool> PatternHost::arpUps(const std::string& name) const {
    if (auto* cm = doc_.document().byName(name)) {
        const int b = bank(name);
        if (auto* ch = matrixChannel(cm->pattern, "octave-row", b)) return decodeOctaveRow(ch->matrix);
        return std::vector<bool>(stepsOfBank(cm->pattern, b).size(), false);
    }
    return {};
}

void PatternHost::setArpUp(const std::string& name, int index, bool up) {
    patternSync_.recordPatternRevert(name);
    auto* cm = doc_.mutableByName(name);
    if (!cm || index < 0) return;
    const int b = bank(name);
    if (!matrixChannel(cm->pattern, "trigger-tie-matrix", b)) return;
    while (matrixChannelCount(cm->pattern, "octave-row") <= b) {
        PatternChannel oc; oc.type = "octave-row";
        const int row = matrixChannelCount(cm->pattern, "octave-row");
        oc.matrix = encodeOctaveRow(std::vector<bool>(stepsOfBank(cm->pattern, row).size(), false));
        cm->pattern.channels.push_back(oc);
    }
    auto* ch = stepbanks::channelOf(cm->pattern, "octave-row", b);
    auto ups = decodeOctaveRow(ch->matrix);
    if (index >= (int) ups.size()) ups.resize((size_t) index + 1, false);
    ups[(size_t) index] = up;
    ch->matrix = encodeOctaveRow(ups);
    patternSync_.markPatternEdited();
    patternSync_.syncPattern(name);
}

void PatternHost::setBankSteps(const std::string& name, int bank, int steps) {
    patternSync_.recordPatternRevert(name);
    auto* cm = doc_.mutableByName(name);
    if (!cm || !stepbanks::resize(cm->pattern, bank, steps)) return;
    patternSync_.markPatternEdited();
    patternSync_.syncPattern(name);
}

void PatternHost::setStepRate(const std::string& name, const std::string& resolution) {
    patternSync_.recordPatternRevert(name);
    auto* cm = doc_.mutableByName(name);
    if (!cm || !stepbanks::setRate(cm->pattern, resolution)) return;
    patternSync_.markPatternEdited();
    patternSync_.syncPattern(name);
}

}
