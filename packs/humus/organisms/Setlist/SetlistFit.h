// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <initializer_list>

#include "hum/dsp/KeyEstimate.h"

namespace hum::setlist {

enum class Fit { Unknown, Smooth, Close, Far };

struct SongFacts {
    double bpm = 0.0;
    int pitchClass = -1;
    bool major = true;
};

inline constexpr double kNearTempo = 1.06;
inline constexpr double kCloseTempo = 1.15;
inline constexpr int kCamelotHours = 12;
inline constexpr double kTrustedKey = 0.5;

inline double tempoDistance(double from, double to) {
    if (from <= 0.0 || to <= 0.0) return 1.0e9;
    double best = 1.0e9;
    for (double half : {0.5, 1.0, 2.0}) best = std::min(best, std::abs(std::log2(to * half / from)));
    return best;
}

inline int keyDistance(const SongFacts& a, const SongFacts& b) {
    if (a.pitchClass < 0 || b.pitchClass < 0) return kCamelotHours;
    const int na = camelotNumber(a.pitchClass, a.major), nb = camelotNumber(b.pitchClass, b.major);
    const int apart = std::abs(na - nb);
    const int hours = std::min(apart, kCamelotHours - apart);
    return hours + (a.major == b.major ? 0 : 1);
}

inline Fit fitBetween(const SongFacts& from, const SongFacts& to) {
    if (from.bpm <= 0.0 || to.bpm <= 0.0) return Fit::Unknown;
    const double tempo = tempoDistance(from.bpm, to.bpm);
    const bool tempoNear = tempo <= std::log2(kNearTempo);
    const bool tempoClose = tempo <= std::log2(kCloseTempo);
    const bool keyNear = keyDistance(from, to) <= 1;
    if (tempoNear && keyNear) return Fit::Smooth;
    if (tempoClose || keyNear) return Fit::Close;
    return Fit::Far;
}

}
