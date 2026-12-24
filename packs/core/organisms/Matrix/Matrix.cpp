// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: GPL-3.0-only
#include "Matrix/Matrix.h"

#include <algorithm>

namespace hum {

namespace {

float toward(float from, float to, float step) {
    return from < to ? std::min(to, from + step) : std::max(to, from - step);
}

void mixCell(const float* x, float* y, int numSamples, float& gain, float target, float step) {
    if (gain == target) {
        if (gain != 0.0f)
            for (int n = 0; n < numSamples; ++n) y[n] += x[n] * gain;
        return;
    }
    for (int n = 0; n < numSamples; ++n) {
        gain = toward(gain, target, step);
        y[n] += x[n] * gain;
    }
}

}

void Matrix::prepare(double sampleRate, int) {
    sampleRate_ = sampleRate;
    gain_.assign((size_t) (ins_ * outs_), 0.0f);
    primed_ = false;
}

void Matrix::reset() {
    std::fill(gain_.begin(), gain_.end(), 0.0f);
    primed_ = false;
}

void Matrix::process(const float* const* in, int numIn,
                     float* const* out, int numOut,
                     int numSamples, const Transport&) {
    const double fadeSamples = std::max(1.0, std::max(0.0, fade_.get(params, 50.0)) * 0.001 * sampleRate_);
    const float step = (float) (1.0 / fadeSamples);

    for (int o = 0; o < numOut; ++o)
        if (out[o] != nullptr) std::fill(out[o], out[o] + numSamples, 0.0f);

    for (int i = 0; i < ins_; ++i) {
        const float* x = i < numIn ? in[i] : nullptr;
        for (int o = 0; o < outs_; ++o) {
            float& gain = gain_[cell(i, o)];
            const float target = gate_[cell(i, o)].on(params) ? 1.0f : 0.0f;
            if (!primed_) gain = target;
            if (x == nullptr || o >= numOut || out[o] == nullptr)
                gain = toward(gain, target, step * (float) numSamples);
            else
                mixCell(x, out[o], numSamples, gain, target, step);
        }
    }
    primed_ = true;
}

}
