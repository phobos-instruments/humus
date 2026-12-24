// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: GPL-3.0-only
#include "Deck/Deck.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>

#include "hum/dsp/Interpolation.h"
#include "hum/dsp/SoundFileBuffer.h"

namespace hum {

namespace {
constexpr double kSlowestTempo = 0.05;
constexpr int kMostInputPerOutput = 4;
}

float Deck::sourceFrame(double pos, int c, int64_t ready) const {
    const int channels = file_ ? file_->getNumChannels() : 0;
    if (channels == 0 || ready == 0) return 0.0f;
    return sampleAt(file_->getReadPointer(std::min(c, channels - 1)), ready, pos, Interp::Sinc);
}

bool Deck::keylockReadable(double& pos, const KeylockSpan& s) const {
    if (s.haveLoop && pos >= (double) s.loopOut) pos = (double) s.loopIn;
    if (pos < (double) s.len) return true;
    if (!s.loop) return false;
    pos = s.haveLoop ? (double) s.loopIn : 0.0;
    return true;
}

int Deck::keylockInputFor(int outN) {
    const double want = outN * std::max(kSlowestTempo, tempo_) + stretchInFrac_;
    const int inN = (int) want;
    stretchInFrac_ = want - inN;
    return std::clamp(inN, 1, maxBlock_ * kMostInputPerOutput);
}

void Deck::feedStretcher(int inN, const KeylockSpan& s) {
    stInL_.resize((size_t) inN);
    stInR_.resize((size_t) inN);
    for (int i = 0; i < inN; ++i) {
        float l = 0.0f, r = 0.0f;
        if (keylockReadable(feedPos_, s)) {
            l = sourceFrame(feedPos_, 0, s.ready);
            r = sourceFrame(feedPos_, 1, s.ready);
            feedPos_ += s.baseRate;
        }
        stInL_[(size_t) i] = l;
        stInR_[(size_t) i] = r;
    }
}

void Deck::hearKeylocked(int inN, const KeylockSpan& s) {
    for (int i = 0; i < inN && keylockReadable(readPos_, s); ++i) {
        readPos_ += s.baseRate;
        travel_ += s.baseRate;
        if (rollActive_) rollPhantom_ += s.baseRate;
    }
}

void Deck::startKeylock(const KeylockSpan& s) {
    stretch_.reset();
    stretchInFrac_ = 0.0;
    feedPos_ = readPos_;
    for (int i = stretch_.inputLatency(); i > 0 && keylockReadable(feedPos_, s); --i) feedPos_ += s.baseRate;

    const int history = std::min((int) stHistL_.size(), stretch_.prerollSamples());
    for (int i = 0; i < history; ++i) {
        const double at = feedPos_ - (double) (history - i) * s.baseRate;
        stHistL_[(size_t) i] = at < 0.0 ? 0.0f : sourceFrame(at, 0, s.ready);
        stHistR_[(size_t) i] = at < 0.0 ? 0.0f : sourceFrame(at, 1, s.ready);
    }
    if (history > 0) {
        const float* h[2] = {stHistL_.data(), stHistR_.data()};
        stretch_.preroll(h, history, tempo_);
    }

    for (int left = stretch_.outputLatency(); left > 0;) {
        const int n = std::min(left, maxBlock_);
        const int inN = keylockInputFor(n);
        feedStretcher(inN, s);
        stOutL_.resize((size_t) n);
        stOutR_.resize((size_t) n);
        const float* in[2] = {stInL_.data(), stInR_.data()};
        float* o[2] = {stOutL_.data(), stOutR_.data()};
        stretch_.process(in, inN, o, n, tempo_);
        left -= n;
    }
    keylockLooping_ = s.haveLoop;
    keylockLoopIn_ = s.loopIn;
    keylockLoopOut_ = s.loopOut;
}

void Deck::renderKeylocked(float* const* out, int numOut, int numSamples, const KeylockSpan& s,
                           bool continuing) {
    const bool sameLoop = s.haveLoop == keylockLooping_
                          && (!s.haveLoop || (s.loopIn == keylockLoopIn_ && s.loopOut == keylockLoopOut_));
    if (!continuing || readPos_ != keylockHeard_ || !sameLoop) startKeylock(s);

    const int inN = keylockInputFor(numSamples);
    feedStretcher(inN, s);
    stOutL_.resize((size_t) numSamples);
    stOutR_.resize((size_t) numSamples);
    const float* in[2] = {stInL_.data(), stInR_.data()};
    float* o[2] = {stOutL_.data(), stOutR_.data()};
    stretch_.process(in, inN, o, numSamples, tempo_);
    for (int n = 0; n < numSamples; ++n) {
        declick_ = std::min(1.0, declick_ + s.declickStep);
        const auto g = (float) (s.gain * declick_);
        out[0][n] = stOutL_[(size_t) n] * g;
        if (numOut > 1) out[1][n] = stOutR_[(size_t) n] * g;
    }

    hearKeylocked(inN, s);
    keylockHeard_ = readPos_;
    keylockRunning_ = true;
}

}
