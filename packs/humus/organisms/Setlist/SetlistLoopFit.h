// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <vector>

#include "Setlist/SetlistTempo.h"
#include "hum/dsp/DspMath.h"

namespace hum::setlist {

inline constexpr double kFitSeconds = 16.0;
inline constexpr double kFitReach = 0.04;
inline constexpr double kFitStepBpm = 0.05;
inline constexpr double kHitSpread = 0.010;
inline constexpr int kSubdivisions = 2;
inline constexpr std::size_t kLeastHits = 4;
inline constexpr double kEarlyStart = 0.020;
inline constexpr double kExplained = 0.5;
inline constexpr double kSoundFloor = 0.05;
inline constexpr double kWholeFileFits = 0.9;

struct Hit {
    double at = 0.0;
    double strength = 0.0;
};

struct FoundLoop {
    double bpm = 0.0;
    double start = 0.0;
    double beats = 0.0;
};

inline double gridFit(const std::vector<Hit>& hits, double bpm, double anchor) {
    const double step = kSecondsPerMinute / bpm / kSubdivisions;
    double sum = 0.0;
    for (const auto& h : hits) {
        const double rel = (h.at - anchor) / step;
        const double miss = (rel - std::round(rel)) * step / kHitSpread;
        sum += h.strength * std::exp(-0.5 * miss * miss);
    }
    return sum;
}

struct Grid {
    double bpm = 0.0, anchor = 0.0, score = -1.0;
};

inline Grid gridAt(const std::vector<Hit>& hits, double bpm) {
    Grid best;
    for (const auto& a : hits) {
        const double score = gridFit(hits, bpm, a.at);
        if (score > best.score) best = {bpm, a.at, score};
    }
    return best;
}

inline Grid bestGrid(const std::vector<Hit>& hits, double near) {
    Grid best;
    for (double bpm = near * (1.0 - kFitReach); bpm <= near * (1.0 + kFitReach); bpm += kFitStepBpm)
        if (const auto g = gridAt(hits, bpm); g.score > best.score) best = g;
    return best;
}

inline Grid refined(const std::vector<Hit>& hits, const Grid& grid) {
    const double step = kSecondsPerMinute / grid.bpm / kSubdivisions;
    double sw = 0.0, sx = 0.0, sy = 0.0, sxx = 0.0, sxy = 0.0;
    for (const auto& h : hits) {
        const double n = std::round((h.at - grid.anchor) / step);
        if (std::abs(h.at - (grid.anchor + n * step)) > kHitSpread) continue;
        sw += h.strength;
        sx += h.strength * n;
        sy += h.strength * h.at;
        sxx += h.strength * n * n;
        sxy += h.strength * n * h.at;
    }
    const double den = sw * sxx - sx * sx;
    if (sw <= 0.0 || den <= 0.0) return grid;
    const double slope = (sw * sxy - sx * sy) / den;
    if (slope <= 0.0) return grid;
    return {kSecondsPerMinute / (slope * kSubdivisions), (sy - slope * sx) / sw, grid.score};
}

inline double startOnGrid(const Grid& grid, double firstSound) {
    const double step = kSecondsPerMinute / grid.bpm / kSubdivisions;
    const double line = grid.anchor + std::ceil((firstSound - kEarlyStart - grid.anchor) / step) * step;
    return line <= kEarlyStart ? 0.0 : line;
}

inline FoundLoop fitLoop(const std::vector<Hit>& hits, double firstSound, double seconds, double heard) {
    const FoundLoop wholeFile{loopBpm(seconds, heard), 0.0, 0.0};
    if (seconds <= 0.0 || seconds > kFitSeconds || hits.size() < kLeastHits) return wholeFile;
    double total = 0.0;
    for (const auto& h : hits) total += h.strength;
    const auto coarse = bestGrid(hits, heard > 0.0 ? heard : kUnheardBpm);
    if (coarse.score < kExplained * total) return wholeFile;
    if (gridAt(hits, wholeFile.bpm).score >= kWholeFileFits * coarse.score)
        return {wholeFile.bpm, 0.0, std::round(seconds * wholeFile.bpm / kSecondsPerMinute)};
    const auto grid = refined(hits, coarse);
    const double start = startOnGrid(grid, firstSound);
    const double room = seconds - start;
    const double beat = kSecondsPerMinute / grid.bpm;
    double beats = 0.0;
    for (const int b : kLoopBeats)
        if (b * beat <= room * (1.0 + kLoopTolerance)) beats = b;
    if (beats <= 0.0) return wholeFile;
    const bool exact = beats * beat >= room * (1.0 - kLoopTolerance);
    return {exact ? beats * kSecondsPerMinute / room : grid.bpm, start, beats};
}

inline LoopRegion foundRegion(double startSeconds, double beats, double bpm, double rate, std::int64_t frames) {
    if (frames <= 0) return {};
    const auto from = rate > 0.0 ? std::clamp((std::int64_t) std::llround(startSeconds * rate), (std::int64_t) 0,
                                              frames - 1)
                                 : (std::int64_t) 0;
    if (beats <= 0.0 || bpm <= 0.0 || rate <= 0.0) return {from, frames - from};
    return {from, std::max((std::int64_t) 1, (std::int64_t) std::llround(beats * rate * kSecondsPerMinute / bpm))};
}

}
