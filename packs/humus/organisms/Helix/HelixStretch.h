// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <cstdint>

#include "common/TapeStretch.h"
#include "common/TimeStretcher.h"

namespace hum {

class StrandStretch {
public:
    using Tape = TapeStretch::Tape;
    static constexpr double kMaxSpeedUp = TapeStretch::kMaxSpeedUp;
    static constexpr int kChunk = TapeStretch::kChunk;

    StrandStretch();

    bool available() const { return play_.available(); }
    bool active() const { return play_.active(); }
    void prepare(double sampleRate);
    void reset();

    void play(const Tape& tape, std::int64_t len, double pos, int dir, double step, double ratio,
              bool engaged, float& l, float& r) {
        play_.play(tape, len, pos, dir, step, ratio, engaged, l, r);
    }

    std::int64_t dubLatency() const { return dubLatency_; }
    void restartDub();
    void correctDub(float inL, float inR, double transpose, float& outL, float& outR);

    double leadFor(double ratio) const { return play_.leadFor(ratio); }
    double feedPosition() const { return play_.feedPosition(); }

private:
    TapeStretch play_;
    TimeStretcher dub_;
    Tape dubIn_, dubOut_;
    int dubIdx_ = 0;
    std::int64_t dubLatency_ = 0;
};

}
