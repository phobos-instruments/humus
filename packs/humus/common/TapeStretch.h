// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <algorithm>
#include <array>
#include <cstdint>
#include <vector>

#include "common/TimeStretcher.h"

namespace hum {

inline float seamGain(double pos, std::int64_t len, double inFrames, double outFrames) {
    double g = 1.0;
    if (inFrames > 0.0) g = std::min(g, (pos + 1.0) / (inFrames + 1.0));
    if (outFrames > 0.0) g = std::min(g, ((double) len - pos) / outFrames);
    return (float) std::clamp(g, 0.0, 1.0);
}

class TapeStretch {
public:
    using Tape = std::array<std::vector<float>, 2>;
    static constexpr double kMaxSpeedUp = 8.0;
    static constexpr int kChunk = 64;

    explicit TapeStretch(long seed);

    bool available() const { return play_.available(); }
    bool active() const { return primed_; }
    void prepare(double sampleRate);
    void reset();

    void play(const Tape& tape, std::int64_t len, double pos, int dir, double step, double ratio,
              bool engaged, float& l, float& r) {
        play(tape, 0, len, pos, dir, step, ratio, engaged, l, r);
    }
    void play(const Tape& tape, std::int64_t from, std::int64_t len, double pos, int dir, double step,
              double ratio, bool engaged, float& l, float& r);

    void setSeam(double inFrames, double outFrames) {
        seamIn_ = inFrames;
        seamOut_ = outFrames;
    }
    double leadFor(double ratio) const;
    double feedPosition() const { return feed_; }

private:
    static constexpr int kMaxIn = kChunk * 11;
    static constexpr double kPull = 0.02;
    static constexpr double kPullLimit = 0.25;
    static constexpr float kFade = 1.0f / 256.0f;
    static constexpr double kContinuity = 2.0;
    static_assert(kMaxIn >= kChunk * kMaxSpeedUp * (1.0 + kPullLimit) + 1.0);

    void prime(const Tape& tape, std::int64_t len, double pos, int dir, double step, double ratio);
    void render(const Tape& tape, std::int64_t len, double pos, double ratio);

    TimeStretcher play_;
    Tape in_, out_, pre_;
    float tapeAt(const std::vector<float>& ch, std::int64_t len, double p) const;

    double feed_ = 0.0, expect_ = 0.0, step_ = 1.0, inFrac_ = 0.0;
    double seamIn_ = 0.0, seamOut_ = 0.0;
    int dir_ = 1, outIdx_ = kChunk;
    std::int64_t warm_ = 0, from_ = 0;
    float mix_ = 0.0f;
    bool primed_ = false;
};

}
