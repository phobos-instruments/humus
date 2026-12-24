// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <atomic>
#include <string>
#include <vector>

#include "hum/Organism.h"
#include "hum/RollPads.h"
#include "hum/caps/Layout.h"

namespace hum {

class Repeater : public Organism, public ButtonLamps {
public:
    int numAudioInputs() const override { return 2; }
    int numAudioOutputs() const override { return 2; }
    void prepare(double sampleRate, int) override;
    void reset() override;
    void process(const float* const* in, int numIn, float* const* out, int numOut,
                 int numSamples, const Transport&) override;

    bool buttonLit(const std::string& param) const override {
        const int pad = RollPads::padOf(param);
        return pad >= 0 && pad == lit_.load(std::memory_order_relaxed);
    }

private:
    void readPads();
    void follow(bool engage, long long len, long long start, bool steps);
    long long longest(bool steps) const;
    long long samplesOf(double beats, double samplesPerBeat, bool steps) const;
    long long gridStart(const Transport& transport, double beats, double samplesPerBeat) const;
    bool sliceKeepsSlot(long long at) const;
    float rd(int c, long long idx) const;
    long long slotSource(long long slot) const;
    long long loopIndex(long long now) const;
    float loopAt(int c, long long now) const;

    std::vector<float> buf_[2];
    long long ring_ = 0;
    long long pos_ = 0;
    long long in_ = 0;
    long long len_ = 0;
    long long keep_ = 0;
    long long lastIdx_ = 0;
    long long fadeIdx_ = 0;
    int fadeLeft_ = 0;
    int xfN_ = 240;
    bool engaged_ = false;
    bool steps_ = false;
    double w_ = 0.0;
    RollPads pads_;
    std::atomic<int> lit_{-1};
};

}
