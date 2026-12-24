// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <algorithm>
#include <cmath>

#include "hum/Pattern.h"
#include "hum/dsp/DspMath.h"

namespace hum::audiodrop {

struct Placement {
    int lengthTicks = 1;
    double sourceBpm = 0.0;
    int warpMode = (int) PatternChannel::Warp::Off;
};

inline Placement place(double seconds, double songBpm, double heardBpm) {
    Placement p;
    const bool heard = heardBpm > 0.0;
    const double beatsPerMinute = heard ? heardBpm : songBpm;
    p.lengthTicks = std::max(1, (int) std::llround(seconds * beatsPerMinute / kSecondsPerMinute * Pattern::kTicksPerBeat));
    if (heard) {
        p.sourceBpm = heardBpm;
        p.warpMode = (int) PatternChannel::Warp::Tone;
    }
    return p;
}

}
