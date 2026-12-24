// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <algorithm>
#include <cmath>

#include "hum/dsp/DspMath.h"

namespace hum::dsp {

inline constexpr double kSpeedCutoffHz = 1.0;
inline constexpr double kMostQuickness = 20.0;
inline constexpr double kDefaultQuickness = 0.5;
inline constexpr float kCcDeadband = 0.85f;

inline double cutoffForSeconds(double seconds) { return 1.0 / (kTwoPi * std::max(1.0e-4, seconds)); }

class OneEuro {
public:
    void reset() { primed_ = false; }

    float step(float x, double dt, double restSeconds, double quickness) {
        if (!primed_ || !(dt > 0.0)) {
            primed_ = true;
            value_ = x;
            speed_ = 0.0;
            return x;
        }
        speed_ += blend(dt, kSpeedCutoffHz) * ((x - value_) / dt - speed_);
        const double cutoff = cutoffForSeconds(restSeconds) + quickness * kMostQuickness * std::abs(speed_);
        value_ += blend(dt, cutoff) * (x - value_);
        return (float) value_;
    }

    float value() const { return (float) value_; }

private:
    static double blend(double dt, double cutoffHz) { return 1.0 / (1.0 + 1.0 / (kTwoPi * cutoffHz * dt)); }

    bool primed_ = false;
    double value_ = 0.0;
    double speed_ = 0.0;
};

inline int steadyCc(float unit, int lastSent) {
    const float scaled = std::clamp(unit, 0.0f, 1.0f) * kMidiMaxF;
    const int nearest = std::clamp((int) std::lround(scaled), 0, kMidiMax);
    if (lastSent < 0 || lastSent > kMidiMax) return nearest;
    return std::abs(scaled - (float) lastSent) > kCcDeadband ? nearest : lastSent;
}

}
