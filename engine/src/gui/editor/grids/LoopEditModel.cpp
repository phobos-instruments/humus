// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/editor/grids/LoopEditModel.h"

#include <algorithm>
#include <cmath>

#include "hum/Organism.h"
#include "hum/caps/Launch.h"
#include "hum/dsp/DspMath.h"

namespace hum::launch {

namespace {
constexpr double kSameBeat = 1.0e-6;
constexpr double kCommonBeatsPerBar = 4.0;
}

double snapTo(double beat, double step) { return step > 0.0 ? std::round(beat / step) * step : beat; }

LoopSpan clampSpan(LoopSpan span, double fileBeats, double step) {
    if (fileBeats <= 0.0) return {};
    const double least = std::min(step > 0.0 ? step : kFineSnap, fileBeats);
    span.start = std::clamp(span.start, 0.0, fileBeats - least);
    span.beats = std::clamp(span.beats, least, fileBeats - span.start);
    return span;
}

double LoopEditModel::bpm() const {
    if (const auto* loops = dynamic_cast<LaunchLoops*>(host_.liveOrganism(slot_.organism)); loops != nullptr)
        if (const auto f = loops->foundLoop(slot_.row, slot_.col); f.bpm > 0.0) return f.bpm;
    const double typed = slot_.tempo.empty() ? 0.0 : value(slot_.tempo);
    if (typed > 0.0) return typed;
    const auto* grid = dynamic_cast<LaunchGrid*>(host_.liveOrganism(slot_.organism));
    return grid != nullptr ? grid->launchRow(slot_.row).bpm : 0.0;
}

double LoopEditModel::beatsPerBar() const {
    const double quarters = host_.automation().timeSig().quarterNotesPerBar();
    return quarters > 0.0 ? quarters : kCommonBeatsPerBar;
}

double LoopEditModel::fileBeats(double seconds) const {
    return seconds > 0.0 ? seconds * bpm() / kSecondsPerMinute : 0.0;
}

LoopSpan LoopEditModel::foundSpan(double total) const {
    const auto* loops = dynamic_cast<LaunchLoops*>(host_.liveOrganism(slot_.organism));
    const auto f = loops != nullptr ? loops->foundLoop(slot_.row, slot_.col) : LaunchLoops::Found{};
    const double start = std::clamp(f.startSeconds * bpm() / kSecondsPerMinute, 0.0, total);
    return {start, f.beats > 0.0 ? f.beats : total - start};
}

LoopSpan LoopEditModel::span(double seconds) const {
    const double total = fileBeats(seconds);
    if (total <= 0.0) return {};
    if (found()) return foundSpan(total);
    const LoopSpan s{std::clamp(value(slot_.start), 0.0, total), value(slot_.beats)};
    return {s.start, std::min(s.beats, total - s.start)};
}

bool LoopEditModel::found() const { return value(slot_.beats) <= 0.0; }

bool LoopEditModel::wholeFile(double seconds) const {
    const double total = fileBeats(seconds);
    const auto s = span(seconds);
    return total > 0.0 && s.start <= kSameBeat && s.end() >= total - kSameBeat;
}

void LoopEditModel::beginEdit() { host_.pushUndo(); }

void LoopEditModel::setSpan(LoopSpan span, double seconds) {
    const double total = fileBeats(seconds);
    if (total <= 0.0) return;
    const auto s = clampSpan(span, total, kFineSnap);
    host_.setParam(slot_.organism, slot_.start, s.start);
    host_.setParam(slot_.organism, slot_.beats, s.beats);
}

void LoopEditModel::useFound() {
    if (found()) return;
    host_.pushUndo();
    host_.setParam(slot_.organism, slot_.start, 0.0);
    host_.setParam(slot_.organism, slot_.beats, 0.0);
}

int LoopEditModel::loopBars(double seconds) const {
    const double beats = found() ? span(seconds).beats : value(slot_.beats);
    for (const int bars : kLoopBars)
        if (std::abs(beats - bars * beatsPerBar()) < kSameBeat) return bars;
    return 0;
}

bool LoopEditModel::canSetLoopBars(int bars, double seconds) const {
    const double total = fileBeats(seconds);
    return total > 0.0 && span(seconds).start + bars * beatsPerBar() <= total * (1.0 + kPastTheEnd);
}

void LoopEditModel::setLoopBars(int bars, double seconds) {
    if (!canSetLoopBars(bars, seconds)) return;
    const double start = span(seconds).start;
    host_.pushUndo();
    host_.setParam(slot_.organism, slot_.start, start);
    host_.setParam(slot_.organism, slot_.beats, bars * beatsPerBar());
}

}
