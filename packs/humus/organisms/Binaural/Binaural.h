// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <array>

#include "hum/Organism.h"
#include "hum/caps/Graph.h"
#include "hum/dsp/Biquad.h"
#include "hum/dsp/Quadrature.h"

namespace hum {

class Binaural : public Organism, public WantsNullInlets {
public:
    int numAudioInputs() const override { return 2; }
    int numAudioOutputs() const override { return 2; }
    void prepare(double sampleRate, int) override;
    void reset() override;
    void process(const float* const* in, int numIn, float* const* out, int numOut, int numSamples,
                 const Transport&) override;

private:
    std::array<QuadraturePair, 2> split_;
    std::array<Biquad, 2> subsonic_;
    ShiftOscillator oscillator_;
};

}
