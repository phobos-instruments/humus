// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: GPL-3.0-only
#include "Repeater/Repeater.h"

#include <algorithm>
#include <cmath>

#include "hum/dsp/DspMath.h"

namespace hum {

namespace {
constexpr double kLengthBars[] = {1.0 / 16, 1.0 / 8, 1.0 / 4, 1.0 / 2, 1.0, 2.0, 4.0};
constexpr int kLengths = (int) (sizeof(kLengthBars) / sizeof(kLengthBars[0]));
constexpr double kFeelScale[] = {1.0, 2.0 / 3.0, 1.5};
constexpr int kFeels = (int) (sizeof(kFeelScale) / sizeof(kFeelScale[0]));
constexpr double kRingSeconds = 32.0;
constexpr long long kStepSlots = 8;
constexpr long long kStepPlays = 2;
constexpr long long kStepLag = (kStepSlots - 1) - (kStepSlots - 1) / kStepPlays;
}

void Repeater::prepare(double sampleRate, int) {
    sampleRate_ = sampleRate;
    ring_ = (long long) (kRingSeconds * sampleRate);
    for (auto& b : buf_) b.assign((size_t) ring_, 0.0f);
    pos_ = 0;
    xfN_ = std::max(32, (int) (0.005 * sampleRate));
    reset();
}

void Repeater::reset() {
    engaged_ = false;
    w_ = 0.0;
    in_ = pos_;
    len_ = 2 * xfN_;
    keep_ = 0;
    lastIdx_ = pos_;
    fadeLeft_ = 0;
    pads_.release();
    lit_.store(-1, std::memory_order_relaxed);
}

void Repeater::readPads() {
    const bool latch = params.get(RollPads::kLatchParam, 0.0) >= 0.5;
    for (int k = 0; k < RollPads::kCount; ++k)
        pads_.press(k, params.get(RollPads::kParams[k], 0.0) >= 0.5, latch);
    pads_.setLatch(latch);
    lit_.store(latch ? pads_.active() : -1, std::memory_order_relaxed);
}

long long Repeater::longest(bool steps) const {
    return (steps ? ring_ / (kStepLag + 1) : ring_ / 2) - 2 * xfN_;
}

long long Repeater::samplesOf(double beats, double samplesPerBeat, bool steps) const {
    return std::clamp((long long) std::llround(beats * samplesPerBeat), (long long) (2 * xfN_), longest(steps));
}

long long Repeater::gridStart(const Transport& transport, double beats, double samplesPerBeat) const {
    if (!transport.playing()) return pos_;
    const double now = transport.beats();
    const double grid = std::min(beats, std::max(1.0, transport.beatsPerBar()));
    const double bar = transport.barStartBefore(now);
    const double line = beats < 1.0 ? std::round(now) : bar + std::floor((now - bar) / grid + 1.0e-9) * grid;
    return pos_ + (long long) std::llround((line - now) * samplesPerBeat);
}

void Repeater::follow(bool engage, long long len, long long start, bool steps) {
    const bool restarts = engage && (!engaged_ || steps != steps_);
    const bool jumps = restarts || (engage && len != len_);
    if (jumps && w_ > 1.0e-4) {
        fadeIdx_ = lastIdx_ + 1;
        fadeLeft_ = xfN_;
    }
    if (restarts) in_ = start;
    if (engage) len_ = len;
    steps_ = steps;
    engaged_ = engage;
}

bool Repeater::sliceKeepsSlot(long long at) const {
    if (steps_) return false;
    const long long ahead = at - (in_ - xfN_);
    return ahead >= ring_ && ahead % ring_ < keep_;
}

float Repeater::rd(int c, long long idx) const {
    long long r = idx % ring_;
    if (r < 0) r += ring_;
    return buf_[(size_t) c][(size_t) r];
}

long long Repeater::slotSource(long long slot) const {
    if (!steps_) return in_;
    const long long phrase = slot / kStepSlots * kStepSlots;
    return in_ + (phrase + slot % kStepSlots / kStepPlays) * len_;
}

long long Repeater::loopIndex(long long now) const {
    return now < in_ ? now : slotSource((now - in_) / len_) + (now - in_) % len_;
}

float Repeater::loopAt(int c, long long now) const {
    const long long idx = loopIndex(now);
    float loop = rd(c, idx);
    const long long p = now < in_ ? -1 : (now - in_) % len_;
    if (p >= len_ - xfN_) {
        const long long next = slotSource((now - in_) / len_ + 1) - (len_ - p);
        if (next != idx) {
            const float x = (float) (p - (len_ - xfN_)) / (float) xfN_;
            loop = loop * (1.0f - x) + rd(c, next) * x;
        }
    }
    if (fadeLeft_ > 0) {
        const float f = (float) fadeLeft_ / (float) xfN_;
        loop = loop * (1.0f - f) + rd(c, fadeIdx_) * f;
    }
    return loop;
}

void Repeater::process(const float* const* in, int numIn, float* const* out, int numOut,
                       int numSamples, const Transport& transport) {
    auto tap = [&](int c, int n) -> float { return (c < numIn && in[c]) ? in[c][n] : 0.0f; };
    readPads();
    const double mix = std::clamp(params.get("Mix", 1.0), 0.0, 1.0);
    const double bar = std::max(1.0, transport.beatsPerBar());
    const int li = std::clamp((int) params.get("Length", 4.0), 0, kLengths - 1);
    const bool padRolls = pads_.active() >= 0;
    const int feel = std::clamp((int) std::lround(params.get("Feel", 0.0)), 0, kFeels - 1);
    const double beats = padRolls ? pads_.beats() * kFeelScale[feel] : kLengthBars[li] * bar;
    const double spb = kSecondsPerMinute / std::max(1.0, transport.tempo()) * sampleRate_;
    const bool engage = padRolls || params.get("Repeat", 0.0) >= 0.5;
    const bool steps = params.get("Mode", 0.0) >= 0.5;
    follow(engage, samplesOf(beats, spb, steps), gridStart(transport, beats, spb), steps);
    keep_ = std::max({len_, samplesOf(RollPads::kBeats[RollPads::kCount - 1], spb, false),
                      samplesOf(kLengthBars[li] * bar, spb, false)}) + 2 * xfN_;
    const double wc = smoothCoeff(2.0, sampleRate_);
    const double wTarget = engaged_ ? 1.0 : 0.0;
    for (int n = 0; n < numSamples; ++n) {
        const bool holding = engaged_ || w_ > 1.0e-4;
        if (!holding || !sliceKeepsSlot(pos_)) {
            const long long w = pos_ % ring_;
            buf_[0][(size_t) w] = tap(0, n);
            buf_[1][(size_t) w] = tap(1, n);
        }
        const long long now = pos_++;
        w_ = wc * w_ + (1.0 - wc) * wTarget;
        const double g = mix * w_;
        for (int c = 0; c < numOut && c < 2; ++c) {
            const float loop = g > 1.0e-4 ? loopAt(c, now) : 0.0f;
            out[c][n] = (float) (tap(c, n) * (1.0 - g) + loop * g);
        }
        lastIdx_ = loopIndex(now);
        if (fadeLeft_ > 0) {
            ++fadeIdx_;
            --fadeLeft_;
        }
    }
}

}
