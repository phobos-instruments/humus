// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <algorithm>
#include <cmath>
#include <string>

#include "gui/editor/readouts/MeterReadings.h"

namespace hum::trackmeter {

inline constexpr float kFallPerSecond = 0.6f;
inline constexpr double kClipHoldSeconds = 1.5;
inline constexpr float kClipPeak = 1.0f;
inline constexpr float kVisibleStep = 1.0f / 64.0f;
inline constexpr float kCautionFrom = 0.6f;
inline constexpr float kDangerFrom = 0.85f;

struct Source {
    std::string node;
    bool input = false;
};

inline Source sourceFor(const std::string& row, bool recordsMedia, bool recordOn, bool makesNoSound,
                        const std::string& midiDestination) {
    if (recordsMedia && recordOn) return {row, true};
    if (makesNoSound && !midiDestination.empty()) return {midiDestination, false};
    return {row, false};
}

class Ballistics {
public:
    bool take(float peak, double seconds) {
        fill_ = std::max(readout::LevelBars::fillFor(peak), fill_ - kFallPerSecond * (float) seconds);
        clipLeft_ = peak >= kClipPeak ? kClipHoldSeconds : std::max(0.0, clipLeft_ - seconds);
        const bool moved = std::abs(fill_ - drawnFill_) >= kVisibleStep || clipped() != drawnClip_;
        if (moved) {
            drawnFill_ = fill_;
            drawnClip_ = clipped();
        }
        return moved;
    }
    float fill() const { return fill_; }
    bool clipped() const { return clipLeft_ > 0.0; }

private:
    float fill_ = 0.0f, drawnFill_ = 0.0f;
    double clipLeft_ = 0.0;
    bool drawnClip_ = false;
};

}
