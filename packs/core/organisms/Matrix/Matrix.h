// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <cstddef>
#include <string>
#include <vector>

#include "hum/caps/Graph.h"
#include "hum/Organism.h"
#include "hum/ParamRef.h"
#include "hum/ParseInt.h"

namespace hum {

class Matrix : public Organism, public WantsNullInlets {
public:
    static constexpr int kMaxSide = 16;
    static constexpr const char* kFamily = "Matrix";

    struct Size {
        int ins = 0, outs = 0;
    };

    static std::string classFor(Size s) {
        return std::to_string(s.ins) + "x" + std::to_string(s.outs) + kFamily;
    }

    static Size sizeOf(const std::string& cls) {
        const std::string family = kFamily;
        if (cls.size() <= family.size() || cls.compare(cls.size() - family.size(), family.size(), family) != 0)
            return {};
        const std::string dims = cls.substr(0, cls.size() - family.size());
        const auto x = dims.find('x');
        if (x == std::string::npos) return {};
        const int ins = parseBoundedInt(dims.substr(0, x));
        const int outs = parseBoundedInt(dims.substr(x + 1));
        if (ins < 1 || outs < 1 || ins > kMaxSide || outs > kMaxSide) return {};
        return {ins, outs};
    }

    explicit Matrix(Size size) : ins_(size.ins), outs_(size.outs) {
        for (int i = 0; i < ins_; ++i)
            for (int o = 0; o < outs_; ++o) gate_.push_back(ParamRef::numbered("Gate_", i + 1, "_" + std::to_string(o + 1)));
    }

    int numAudioInputs() const override { return ins_; }
    int numAudioOutputs() const override { return outs_; }

    void prepare(double sampleRate, int maxBlock) override;
    void reset() override;
    void process(const float* const* in, int numIn,
                 float* const* out, int numOut,
                 int numSamples, const Transport& transport) override;

private:
    size_t cell(int in, int out) const { return (size_t) (in * outs_ + out); }

    int ins_;
    int outs_;
    std::vector<float> gain_;
    std::vector<ParamRef> gate_;
    ParamRef fade_{"FadeTime"};
    bool primed_ = false;
};

}
