// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <array>
#include <string>
#include <utility>
#include "gui/host/BrickHost.h"

namespace hum::launch {

inline constexpr std::array<int, 5> kLoopBars{1, 2, 4, 8, 16};
inline constexpr double kBeatSnap = 1.0;
inline constexpr double kFineSnap = 0.25;
inline constexpr double kPastTheEnd = 0.02;

struct LoopSpan {
    double start = 0.0;
    double beats = 0.0;
    double end() const { return start + beats; }
};

double snapTo(double beat, double step);
LoopSpan clampSpan(LoopSpan span, double fileBeats, double step);

struct LoopSlot {
    std::string organism, file, start, beats, tempo;
    int row = 0, col = 0;
};

class LoopEditModel {
public:
    LoopEditModel(BrickHost& host, LoopSlot slot) : host_(host), slot_(std::move(slot)) {}
    const LoopSlot& slot() const { return slot_; }
    double bpm() const;
    double beatsPerBar() const;
    double fileBeats(double seconds) const;
    LoopSpan span(double seconds) const;
    bool found() const;
    bool wholeFile(double seconds) const;
    void beginEdit();
    void setSpan(LoopSpan span, double seconds);
    void useFound();
    int loopBars(double seconds) const;
    bool canSetLoopBars(int bars, double seconds) const;
    void setLoopBars(int bars, double seconds);

private:
    double value(const std::string& param) const { return host_.liveParamValue(slot_.organism, param); }
    LoopSpan foundSpan(double total) const;
    BrickHost& host_;
    LoopSlot slot_;
};

}
