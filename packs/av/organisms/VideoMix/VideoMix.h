// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <string>

#include "hum/caps/Video.h"
#include "hum/Organism.h"

namespace hum {

inline constexpr int kVideoMixMostChannels = 8;

class VideoMix : public Organism, public VideoNode, public VideoPortNames {
public:
    explicit VideoMix(int channels) : channels_(channels) {}
    int numAudioInputs() const override { return 0; }
    int numAudioOutputs() const override { return 0; }
    void prepare(double, int) override {}
    void reset() override {}
    void process(const float* const*, int, float* const*, int, int,
                 const Transport&) override {}

    int numVideoInputs() const override { return channels_; }
    int numVideoOutputs() const override { return 2; }
    std::string videoOutletName(int index) const override { return index == 0 ? "Mix" : index == 1 ? "Cue" : ""; }

private:
    const int channels_;
};

}
