// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <string>
#include <vector>

#include "hum/Pattern.h"
#include "hum/PatternMatrix.h"

namespace hum::stepbanks {

inline constexpr const char* kBassline = "bassline-pattern-matrix";
inline constexpr const char* kTriggers = "trigger-tie-matrix";
inline constexpr const char* kOctaves = "octave-row";

inline PatternChannel* channelOf(Pattern& p, const char* type, int bank) {
    return const_cast<PatternChannel*>(matrixChannel(p, type, bank));
}

inline bool isLane(const PatternChannel& ch) { return ch.type == PatternChannel{}.type; }

inline bool hasLanes(const Pattern& p) {
    return p.present && std::any_of(p.channels.begin(), p.channels.end(), [](const auto& ch) { return isLane(ch); });
}

inline int stepTicksOf(const Pattern& p) {
    const int ticks = stepTicksFor(p.matrixResolution);
    return ticks > 0 ? ticks : Pattern::kTicksPerBeat / 4;
}

inline int laneSteps(const Pattern& p) { return std::max(1, p.duration / stepTicksOf(p)); }

inline int count(const Pattern& p, int bank) {
    if (const auto* ch = matrixChannel(p, kBassline, bank)) return (int) decodeBassline(ch->matrix).size();
    if (const auto* ch = matrixChannel(p, kTriggers, bank)) return (int) decodeArp(ch->matrix).size();
    return hasLanes(p) ? laneSteps(p) : 0;
}

inline void resizeBassline(PatternChannel& ch, int steps) {
    auto line = decodeBassline(ch.matrix);
    BasslineStep rest;
    if (!line.empty()) rest.note = line.back().note;
    line.resize((size_t) steps, rest);
    ch.matrix = encodeBassline(line);
}

inline void resizeTriggers(PatternChannel& ch, int steps) {
    auto row = decodeArp(ch.matrix);
    row.resize((size_t) steps);
    ch.matrix = encodeArp(row);
}

inline void resizeOctaves(PatternChannel& ch, int steps) {
    auto ups = decodeOctaveRow(ch.matrix);
    ups.resize((size_t) steps, false);
    ch.matrix = encodeOctaveRow(ups);
}

inline void resizeLanes(Pattern& p, int steps) {
    p.duration = steps * stepTicksOf(p);
    for (auto& ch : p.channels)
        if (isLane(ch))
            ch.triggers.erase(std::remove_if(ch.triggers.begin(), ch.triggers.end(),
                                             [&p](int t) { return t >= p.duration; }),
                              ch.triggers.end());
}

inline bool resize(Pattern& p, int bank, int steps) {
    const int want = std::clamp(steps, 1, kMaxPatternSteps);
    const int have = count(p, bank);
    if (have == 0 || have == want) return false;
    if (auto* ch = channelOf(p, kBassline, bank)) resizeBassline(*ch, want);
    else if (auto* ch = channelOf(p, kTriggers, bank)) resizeTriggers(*ch, want);
    else resizeLanes(p, want);
    if (auto* ch = channelOf(p, kOctaves, bank)) resizeOctaves(*ch, want);
    return true;
}

inline void retimeLanes(Pattern& p, int fromTicks, int toTicks) {
    const int steps = laneSteps(p);
    for (auto& ch : p.channels) {
        if (!isLane(ch)) continue;
        for (int& t : ch.triggers) t = (int) std::lround((double) t * toTicks / fromTicks);
        std::sort(ch.triggers.begin(), ch.triggers.end());
        ch.triggers.erase(std::unique(ch.triggers.begin(), ch.triggers.end()), ch.triggers.end());
    }
    p.duration = steps * toTicks;
}

inline bool setRate(Pattern& p, const std::string& resolution) {
    const int from = stepTicksOf(p), to = stepTicksFor(resolution);
    if (to <= 0 || (to == from && p.matrixResolution == resolution)) return false;
    if (hasLanes(p) && to != from) retimeLanes(p, from, to);
    p.matrixResolution = resolution;
    return true;
}

}
