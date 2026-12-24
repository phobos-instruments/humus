// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

#include "core/params/ParamSchema.h"
#include "gui/editor/Geometry.h"
#include "gui/editor/LiveControls.h"
#include "gui/host/BrickHost.h"
#include "hum/Chord.h"
#include "hum/PatternMatrix.h"
#include "hum/StepChance.h"
#include "hum/caps/Midi.h"

namespace hum::input {

class StepStripModel {
public:
    static constexpr int kDefaultSteps = 16;
    static constexpr int kChanceStep = 5;

    StepStripModel(BrickHost& host, std::string organism, std::string muteParam, std::string chancePrefix = {})
        : host_(host), organism_(std::move(organism)), muteParam_(std::move(muteParam)),
          chancePrefix_(std::move(chancePrefix)) {}

    int steps() const;

    using Mask = std::uint32_t;

    Mask mask() const {
        const double v = host_.liveParamValue(organism_, muteParam_);
        return v <= 0.0 ? 0u : (Mask) std::min<std::int64_t>((std::int64_t) std::llround(v), 0xFFFFFFFFll);
    }
    bool silenced(int step) const { return ((mask() >> step) & 1u) != 0; }

    int cellAt(float x, int width) const;
    void press(int step);
    bool sweep(int step);

    bool hasChances() const { return !chancePrefix_.empty(); }
    std::string chanceParam(int step) const { return chancePrefix_ + std::to_string(step + 1); }
    int chance(int step) const;
    void setChance(int step, int value);

    void playEvery() { setMask(0); }
    void invert() { setMask(~mask()); }
    void silenceOffBeats() { setMask(0xAAAAAAAAu); }

    std::int64_t absoluteStep() const;
    bool rests(std::int64_t absolute) const;
    bool poll();

private:
    StepStrip* source() const { return live::source<StepStrip>(host_, organism_); }
    Mask allSteps() const { return steps() >= 32 ? 0xFFFFFFFFu : (Mask(1) << steps()) - 1u; }
    void setMask(Mask m) { host_.editParam(organism_, muteParam_, (double) (m & allSteps())); }

    Mask restsOfLap(std::int64_t absolute) const;

    BrickHost& host_;
    std::string organism_, muteParam_, chancePrefix_;
    unsigned lastChances_ = 0;
    std::int64_t lastStep_ = -2;
    std::int64_t lastRests_ = -1;
    std::int64_t lastMute_ = -1;
    bool silencing_ = false;
};

class IntervalRowsModel {
public:
    static constexpr int kKeys = 13;
    static constexpr int kLabelW = 18;

    struct Row {
        std::string param, label;
    };

    IntervalRowsModel(ModelHost& host, std::string organism, const std::string& className, const std::string& rowPrefix, std::string chordParam);

    const std::vector<Row>& rows() const { return rows_; }

    int overrideOf(int row) const;
    int effectiveOf(int row) const;
    std::pair<int, int> cellAt(float x, float y, const Rect& area) const;
    void press(int row, int key);
    bool poll();

private:
    ModelHost& host_;
    std::string organism_, chordParam_;
    std::vector<Row> rows_;
    std::vector<int> lastSig_;
};

}
