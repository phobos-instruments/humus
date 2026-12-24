// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: GPL-3.0-only
#include "common/TapeStretch.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>

namespace hum {

namespace {

double wrapPos(double x, std::int64_t len) {
    const double n = (double) len;
    if (x >= 0.0 && x < n) return x;
    x = std::fmod(x, n);
    if (x < 0.0) x += n;
    return x >= n ? 0.0 : x;
}

double wrapDelta(double d, std::int64_t len) {
    const double n = (double) len;
    d = std::fmod(d, n);
    if (d >= 0.5 * n) d -= n;
    else if (d < -0.5 * n) d += n;
    return d;
}

}

float TapeStretch::tapeAt(const std::vector<float>& ch, std::int64_t len, double p) const {
    const auto i0 = std::min((std::int64_t) p, len - 1);
    const auto i1 = i0 + 1 >= len ? 0 : i0 + 1;
    const float fr = (float) (p - (double) i0);
    const auto size = (std::int64_t) ch.size();
    const auto at = [&](std::int64_t i) { return from_ + i < size ? ch[(size_t) (from_ + i)] : 0.0f; };
    return (at(i0) * (1.0f - fr) + at(i1) * fr) * seamGain(p, len, seamIn_, seamOut_);
}

TapeStretch::TapeStretch(long seed) : play_(seed) {}

void TapeStretch::prepare(double sampleRate) {
    play_.prepare(sampleRate, 2, kMaxIn);
    const auto preroll = (size_t) std::max(1, play_.prerollSamples());
    for (size_t c = 0; c < 2; ++c) {
        in_[c].assign((size_t) kMaxIn, 0.0f);
        out_[c].assign((size_t) kChunk, 0.0f);
        pre_[c].assign(preroll, 0.0f);
    }
    reset();
}

void TapeStretch::reset() {
    play_.reset();
    primed_ = false;
    mix_ = 0.0f;
    warm_ = 0;
    outIdx_ = kChunk;
    inFrac_ = 0.0;
}

double TapeStretch::leadFor(double ratio) const {
    return step_ * ((double) play_.inputLatency() + (double) play_.outputLatency() * ratio);
}

void TapeStretch::prime(const Tape& tape, std::int64_t len, double pos, int dir, double step,
                        double ratio) {
    dir_ = dir;
    step_ = step;
    feed_ = wrapPos(pos + dir * leadFor(ratio), len);
    const int n = (int) pre_[0].size();
    for (int i = 0; i < n; ++i) {
        const double p = wrapPos(feed_ - dir * step * (double) (n - i), len);
        pre_[0][(size_t) i] = tapeAt(tape[0], len, p);
        pre_[1][(size_t) i] = tapeAt(tape[1], len, p);
    }
    play_.reset();
    const float* pp[2] = { pre_[0].data(), pre_[1].data() };
    play_.preroll(pp, n, ratio);
    outIdx_ = kChunk;
    inFrac_ = 0.0;
    warm_ = (std::int64_t) play_.outputLatency() + kChunk;
    mix_ = 0.0f;
    primed_ = true;
}

void TapeStretch::render(const Tape& tape, std::int64_t len, double pos, double ratio) {
    const double ideal = wrapPos(pos + dir_ * leadFor(ratio), len);
    const double err = wrapDelta(ideal - feed_, len) * dir_ / step_;
    const double base = kChunk * ratio;
    const double pull = std::clamp(err * kPull, -kPullLimit * base, kPullLimit * base);
    const double want = base + pull + inFrac_;
    const int inN = std::clamp((int) want, 0, kMaxIn);
    inFrac_ = std::clamp(want - (double) inN, 0.0, 1.0);
    const double n = (double) len;
    for (int i = 0; i < inN; ++i) {
        in_[0][(size_t) i] = tapeAt(tape[0], len, feed_);
        in_[1][(size_t) i] = tapeAt(tape[1], len, feed_);
        feed_ += dir_ * step_;
        if (feed_ >= n) feed_ -= n;
        else if (feed_ < 0.0) feed_ += n;
        feed_ = wrapPos(feed_, len);
    }
    const float* ip[2] = { in_[0].data(), in_[1].data() };
    float* op[2] = { out_[0].data(), out_[1].data() };
    play_.process(ip, inN, op, kChunk, (double) inN / kChunk);
    outIdx_ = 0;
}

void TapeStretch::play(const Tape& tape, std::int64_t from, std::int64_t len, double pos, int dir, double step,
                       double ratio, bool engaged, float& l, float& r) {
    if (!available() || len <= 0 || from < 0) return;
    const bool continuous = primed_ && dir == dir_ && step == step_ && from == from_
                            && std::abs(wrapDelta(pos - expect_, len)) < kContinuity;
    from_ = from;
    expect_ = wrapPos(pos + dir * step * ratio, len);
    if (!continuous) {
        primed_ = false;
        mix_ = 0.0f;
        if (!engaged) return;
        prime(tape, len, pos, dir, step, ratio);
    }
    if (outIdx_ >= kChunk) render(tape, len, pos, ratio);
    const float wl = out_[0][(size_t) outIdx_];
    const float wr = out_[1][(size_t) outIdx_];
    ++outIdx_;
    const float target = engaged && warm_ <= 0 ? 1.0f : 0.0f;
    if (warm_ > 0) --warm_;
    mix_ += std::clamp(target - mix_, -kFade, kFade);
    l += (wl - l) * mix_;
    r += (wr - r) * mix_;
    if (!engaged && mix_ <= 0.0f) primed_ = false;
}

}
