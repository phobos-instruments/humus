// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>

#include "hum/dsp/DspMath.h"

namespace hum::setlist {

inline constexpr std::array<int, 6> kGlideBars{0, 1, 2, 4, 8, 16};
inline constexpr std::array<int, 4> kLaunchBars{0, 1, 2, 4};
inline constexpr double kOnTheGrid = 1.0e-6;
inline constexpr std::array<int, 7> kLoopBeats{1, 2, 4, 8, 16, 32, 64};
inline constexpr double kSlowestLoop = 70.0;
inline constexpr double kFastestLoop = 180.0;
inline constexpr double kUnheardBpm = 120.0;
inline constexpr double kShortLoopSeconds = 8.0;
inline constexpr double kLoopTolerance = 0.02;

struct LoopRegion {
    std::int64_t from = 0, len = 0;
};

inline LoopRegion loopRegion(double startBeats, double beats, double bpm, double rate, std::int64_t frames) {
    if (frames <= 0) return {};
    if (bpm <= 0.0 || rate <= 0.0) return {0, frames};
    const double perBeat = rate * kSecondsPerMinute / bpm;
    const auto from = std::clamp((std::int64_t) std::llround(std::max(0.0, startBeats) * perBeat), (std::int64_t) 0,
                                 frames - 1);
    if (beats <= 0.0) return {from, frames - from};
    return {from, std::max((std::int64_t) 1, (std::int64_t) std::llround(beats * perBeat))};
}

inline double loopBpm(double seconds, double heard) {
    if (seconds <= 0.0) return heard;
    const double near = heard > 0.0 ? heard : kUnheardBpm;
    double best = 0.0;
    for (const int beats : kLoopBeats) {
        const double bpm = beats * kSecondsPerMinute / seconds;
        if (bpm < kSlowestLoop || bpm >= kFastestLoop) continue;
        if (best <= 0.0 || std::abs(std::log(bpm / near)) < std::abs(std::log(best / near))) best = bpm;
    }
    if (best <= 0.0) return heard;
    const bool trusted = heard > 0.0 && seconds > kShortLoopSeconds;
    if (trusted && std::abs(std::log(best / heard)) > std::log1p(kLoopTolerance)) return heard;
    return best;
}

inline int glideBarsAt(int choice) {
    return kGlideBars[(std::size_t) std::clamp(choice, 0, (int) kGlideBars.size() - 1)];
}

inline double launchGridBeats(int choice, double beatsPerBar) {
    const int bars = kLaunchBars[(std::size_t) std::clamp(choice, 0, (int) kLaunchBars.size() - 1)];
    return bars == 0 ? 1.0 : bars * beatsPerBar;
}

inline double nextGridBeat(double beat, double grid) {
    if (grid <= 0.0) return beat;
    const double cells = beat / grid;
    const double up = std::ceil(cells - kOnTheGrid);
    return up * grid;
}

struct Glide {
    double from = 0.0, to = 0.0, startBeat = 0.0, beats = 0.0;

    bool gliding(double beat) const { return beats > 0.0 && beat < startBeat + beats; }
    double endBeat() const { return startBeat + beats; }

    double progress(double beat) const {
        if (beats <= 0.0) return 1.0;
        return std::clamp((beat - startBeat) / beats, 0.0, 1.0);
    }

    double tempoAt(double beat) const {
        if (beat < startBeat) return from;
        return from + (to - from) * progress(beat);
    }
};

inline Glide glideBetween(double from, double to, double startBeat, int bars, double beatsPerBar) {
    Glide g;
    g.from = from > 0.0 ? from : to;
    g.to = to;
    g.startBeat = startBeat;
    g.beats = std::max(0, bars) * beatsPerBar;
    return g;
}

}
