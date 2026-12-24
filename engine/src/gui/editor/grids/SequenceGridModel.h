// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <algorithm>
#include <cmath>
#include <string>
#include <utility>
#include <vector>

#include "core/params/PatternRolls.h"
#include "core/pattern/StepBanks.h"
#include "core/params/RollScope.h"
#include "gui/host/BrickHost.h"
#include "gui/editor/Words.h"
#include "gui/host/PatternEdits.h"
#include "hum/Pattern.h"
#include "hum/PatternMatrix.h"
#include "hum/StepChance.h"
#include "hum/dsp/DspMath.h"
#include "io/PatchDocument.h"

namespace hum::grids {

inline constexpr Words kUnwiredRow{"sequence-grid.unwired-row", "(row {n})"};

class SequenceGridModel {
public:
    static constexpr int kRows = 8;
    static constexpr int kStepTicks = Pattern::kTicksPerBeat / 4;

    struct Params {
        std::string enablePrefix, notePrefix, velocityPrefix;
    };

    SequenceGridModel(BrickHost& host, PatternEdits& patterns, std::string organism, Params params,
                      int rows = kRows)
        : host_(host), patterns_(patterns), organism_(std::move(organism)), p_(std::move(params)),
          rows_(std::clamp(rows, 1, kRows)) {
        patterns_.ensureBanks(organism_, kRows, kPatternBanks);
    }

    int rows() const { return rows_; }

    int stepTicks() const {
        const auto* cm = host_.model().byName(organism_);
        return cm != nullptr && cm->pattern.present ? stepbanks::stepTicksOf(cm->pattern) : kStepTicks;
    }
    int steps() const {
        const auto* cm = host_.model().byName(organism_);
        if (cm == nullptr || !cm->pattern.present) return Pattern::kTicksPerBeat * 4 / kStepTicks;
        return std::min(stepbanks::laneSteps(cm->pattern), kMaxPatternSteps);
    }
    int stepsPerBeat() const { return std::max(1, Pattern::kTicksPerBeat / stepTicks()); }

    static std::string param(const std::string& prefix, int row) { return prefix + std::to_string(row + 1); }

    bool enabled(int row) const { return host_.liveParamValue(organism_, param(p_.enablePrefix, row)) >= 0.5; }
    void toggleEnabled(int row) {
        host_.editParam(organism_, param(p_.enablePrefix, row), enabled(row) ? 0.0 : 1.0);
    }

    int note(int row) const { return (int) host_.liveParamValue(organism_, param(p_.notePrefix, row)); }
    std::string noteParam(int row) const { return param(p_.notePrefix, row); }
    bool stepNote(int row, int direction) {
        const int n = note(row);
        const int next = std::clamp(n + direction, 0, kMidiMax);
        if (next != n) host_.editParam(organism_, noteParam(row), (double) next);
        return true;
    }

    double velocity(int row) const { return host_.liveParamValue(organism_, param(p_.velocityPrefix, row)); }
    void setVelocity(int row, double v) { host_.editParam(organism_, param(p_.velocityPrefix, row), v); }
    std::string velocityParam(int row) const { return param(p_.velocityPrefix, row); }

    bool rowLocked(int row) const { return host_.rollLocked(organism_, rollscope::laneKey(row)); }
    void setRowLocked(int row, bool locked) {
        host_.beginUndoGroup();
        host_.setRollLocked(organism_, rollscope::laneKey(row), locked);
        host_.setRollLocked(organism_, velocityParam(row), locked);
        host_.endUndoGroup();
    }

    std::vector<int> triggers(int row) const {
        const auto lanes = patterns_.triggerLanes(organism_);
        return row < (int) lanes.size() ? lanes[(size_t) row]->triggers : std::vector<int>{};
    }

    bool on(int row, int step) const {
        const auto t = triggers(row);
        return std::find(t.begin(), t.end(), step * stepTicks()) != t.end();
    }

    void beginPaint(int row, int step) {
        host_.pushUndo();
        painting_ = true;
        paintOn_ = !on(row, step);
        paintAt(row, step);
    }

    bool paintAt(int row, int step) {
        if (!painting_) return false;
        const int tick = step * stepTicks();
        const bool has = on(row, step);
        if (paintOn_ && !has) patterns_.addTrigger(organism_, row, tick);
        else if (!paintOn_ && has) patterns_.removeTrigger(organism_, row, tick);
        else return false;
        return true;
    }

    void endPaint() { painting_ = false; }

    int bank() const { return patterns_.bank(organism_); }

    enum class BankAction { Random, Clear, CopyTo };

    void bankAction(BankAction action, int targetBank, Dice& dice) {
        const int cur = bank();
        host_.pushUndo();
        PatternSyncHold batch(host_);
        for (int row = 0; row < rows_; ++row) {
            if (action == BankAction::Random && rowLocked(row)) continue;
            std::vector<int> ticks;
            if (action == BankAction::Random) {
                const int n = steps(), at = stepTicks();
                const auto cells = randomTriggerRow(n, 0.10 + dice.nextDouble() * 0.35, dice);
                for (int s = 0; s < n && s < (int) cells.size(); ++s)
                    if (cells[(size_t) s]) ticks.push_back(s * at);
            } else if (action == BankAction::CopyTo) {
                ticks = triggers(row);
            }
            patterns_.setLaneTriggers(organism_, action == BankAction::CopyTo ? targetBank : cur, row, ticks);
            if (action == BankAction::CopyTo)
                patterns_.setStepChances(organism_, chanceOrdinal(targetBank, row), chances(row));
            if (action == BankAction::Clear) patterns_.setStepChances(organism_, chanceOrdinal(cur, row), {});
        }
    }

    static int chanceOrdinal(int bank, int row) { return bank * kRows + row; }
    std::vector<int> chances(int row) const { return patterns_.stepChances(organism_, chanceOrdinal(bank(), row)); }
    int chance(int row, int step) const { return chanceAt(chances(row), step); }

    bool setChance(int row, int step, int percent) {
        auto updated = chances(row);
        const int n = steps();
        if ((int) updated.size() < n) updated.resize((size_t) n, kFullChance);
        const int value = std::clamp(percent, 0, kFullChance);
        if (step < 0 || step >= n || updated[(size_t) step] == value) return false;
        updated[(size_t) step] = value;
        patterns_.setStepChances(organism_, chanceOrdinal(bank(), row), updated);
        return true;
    }

    std::string targetName(int row) const {
        std::string name;
        for (const auto& c : host_.model().midiConnections)
            if (c.src == organism_ && c.srcOutlet == row) {
                if (name.empty()) name = c.dst;
                else name += " +";
            }
        return name.empty() ? say(host_, kUnwiredRow, {{"n", std::to_string(row + 1)}}) : name;
    }

    int playStep() const { return playStep_; }

    bool followPlayhead() {
        int step = -1;
        if (host_.isPlaying()) {
            const auto* cm = host_.model().byName(organism_);
            const int dur = cm && cm->pattern.present ? cm->pattern.duration : 0;
            if (dur > 0) {
                const double tick = std::fmod(host_.positionBeats() * Pattern::kTicksPerBeat, (double) dur);
                step = (int) (tick / stepTicks()) % steps();
            }
        }
        const int b = bank();
        if (step == playStep_ && b == bank_) return false;
        playStep_ = step;
        bank_ = b;
        return true;
    }

private:
    BrickHost& host_;
    PatternEdits& patterns_;
    std::string organism_;
    Params p_;
    int rows_ = kRows;
    bool painting_ = false;
    bool paintOn_ = true;
    int playStep_ = -1;
    int bank_ = -1;
};

}
