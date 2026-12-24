// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: GPL-3.0-only
#include "Binaural/Binaural.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>

#include "hum/dsp/DspMath.h"

namespace hum {

namespace {

constexpr double kSubsonicHz = 12.0;
constexpr double kButterworthQ = kSqrtHalf;
constexpr std::array<double, 4> kRangeHz{1.0, 10.0, 100.0, 1000.0};

}

void Binaural::prepare(double sampleRate, int) {
    sampleRate_ = sampleRate;
    oscillator_.prepare(sampleRate);
    for (auto& f : subsonic_) f.setHighpass(sampleRate, kSubsonicHz, kButterworthQ);
    reset();
}

void Binaural::reset() {
    for (auto& s : split_) s.reset();
    for (auto& f : subsonic_) f.reset();
    oscillator_.reset();
}

void Binaural::process(const float* const* in, int numIn, float* const* out, int numOut, int numSamples,
                       const Transport&) {
    const auto range = (std::size_t) std::clamp(std::lround(params.get("Range", 1.0)), 0L, (long) kRangeHz.size() - 1);
    const double spread = std::clamp(params.get("Spread", 6.0), -kRangeHz[range], kRangeHz[range]);
    const bool mono = params.get("Mono", 0.0) >= 0.5;
    const float own = mono ? 0.5f : 1.0f, other = mono ? 0.5f : 0.0f;
    const float* leftIn = numIn > 0 && in != nullptr ? in[0] : nullptr;
    const float* rightIn = numIn > 1 && in != nullptr ? in[1] : nullptr;
    if (leftIn == nullptr) leftIn = rightIn;
    if (rightIn == nullptr) rightIn = leftIn;
    for (int n = 0; n < numSamples; ++n) {
        const float left = leftIn != nullptr ? leftIn[n] : 0.0f, right = rightIn != nullptr ? rightIn[n] : 0.0f;
        const auto l = split_[0].process(subsonic_[0].process(left));
        const auto r = split_[1].process(subsonic_[1].process(right));
        const double cosine = oscillator_.cosine(), sine = oscillator_.sine();
        oscillator_.advance(0.5 * spread);
        const auto lowered = (float) shiftedDown(l, cosine, sine), raised = (float) shiftedUp(r, cosine, sine);
        if (numOut > 0 && out[0] != nullptr) out[0][n] = own * lowered + other * raised;
        if (numOut > 1 && out[1] != nullptr) out[1][n] = own * raised + other * lowered;
    }
}

}
