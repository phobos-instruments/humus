// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "hum/dsp/DspMath.h"

namespace hum::ssf {

inline constexpr double kBeatsPerTransition = 16.0;
inline constexpr double kSmoothSecondsWhenUnsaid = 4.0;

struct Transition {
    std::string name;
    bool smooth = false;
    std::vector<float> values;
    double seconds = kSmoothSecondsWhenUnsaid;
};

inline std::uint32_t mixedBits(const std::string& name, std::int64_t round) {
    std::uint32_t h = 2166136261u;
    for (const char c : name) h = (h ^ (std::uint8_t) c) * 16777619u;
    h ^= (std::uint32_t) (round * 2654435761LL);
    h ^= h >> 16;
    h *= 2246822519u;
    h ^= h >> 13;
    h *= 3266489917u;
    h ^= h >> 16;
    return h;
}

inline float landingPoint(const std::string& name, std::int64_t round) {
    return (float) (mixedBits(name, round) & 0xffffffu) / (float) 0xffffffu;
}

inline float transitionValue(const Transition& t, double beat, double bpm) {
    const double round = std::floor(std::max(0.0, beat) / kBeatsPerTransition);
    const auto at = (std::int64_t) round;
    if (!t.smooth) {
        if (t.values.empty()) return 0.0f;
        return t.values[(std::size_t) (at % (std::int64_t) t.values.size())];
    }
    const double secondsIn = (std::max(0.0, beat) - round * kBeatsPerTransition) * kSecondsPerMinute / std::max(bpm, 1.0);
    const double along = std::clamp(secondsIn / std::max(t.seconds, 1.0e-3), 0.0, 1.0);
    const double eased = along * along * (3.0 - 2.0 * along);
    const float from = landingPoint(t.name, at - 1), to = landingPoint(t.name, at);
    return (float) (from + (to - from) * eased);
}

}
