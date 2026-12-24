// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: GPL-3.0-only
#include "Helix/HelixStretch.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>

namespace hum {

namespace {
constexpr long kPlaySeed = 0x4E11C5L;
constexpr long kDubSeed = 0x4E11C6L;
}

StrandStretch::StrandStretch() : play_(kPlaySeed), dub_(kDubSeed) {}

void StrandStretch::prepare(double sampleRate) {
    play_.prepare(sampleRate);
    dub_.prepare(sampleRate, 2, kChunk);
    for (size_t c = 0; c < 2; ++c) {
        dubIn_[c].assign((size_t) kChunk, 0.0f);
        dubOut_[c].assign((size_t) kChunk, 0.0f);
    }
    dubLatency_ = (std::int64_t) dub_.inputLatency() + dub_.outputLatency() + kChunk;
    reset();
}

void StrandStretch::reset() {
    play_.reset();
    restartDub();
}

void StrandStretch::restartDub() {
    dub_.reset();
    dubIdx_ = 0;
    for (auto& ch : dubOut_) std::fill(ch.begin(), ch.end(), 0.0f);
}

void StrandStretch::correctDub(float inL, float inR, double transpose, float& outL, float& outR) {
    const auto i = (size_t) dubIdx_;
    dubIn_[0][i] = inL;
    dubIn_[1][i] = inR;
    outL = dubOut_[0][i];
    outR = dubOut_[1][i];
    if (++dubIdx_ < kChunk) return;
    dubIdx_ = 0;
    dub_.setTranspose(transpose);
    const float* ip[2] = { dubIn_[0].data(), dubIn_[1].data() };
    float* op[2] = { dubOut_[0].data(), dubOut_[1].data() };
    dub_.process(ip, kChunk, op, kChunk, 1.0);
}

}
