// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <cstdint>
#include <vector>

#include "hum/dsp/Biquad.h"

namespace hum::sectionmeter {

inline constexpr double kSilenceDb = -120.0;
inline constexpr double kLowTopHz = 200.0;
inline constexpr double kHighFloorHz = 5000.0;

struct Section {
    std::int64_t fromSample = 0;
    std::int64_t toSample = 0;
};

struct Stats {
    double peakDb = kSilenceDb;
    double rmsDb = kSilenceDb;
    double lowDb = kSilenceDb;
    double midDb = kSilenceDb;
    double highDb = kSilenceDb;
    std::int64_t overs = 0;
};

class SectionMeter {
public:
    SectionMeter(double sampleRate, int channels, std::vector<Section> sections, std::int64_t firstSample);

    void add(const float* const* in, int channels, int n);
    std::vector<Stats> results() const;

private:
    struct Bands {
        Biquad low, midHigh, midLow, high;
    };
    struct Sums {
        double peak = 0.0, all = 0.0, low = 0.0, mid = 0.0, high = 0.0;
        std::int64_t count = 0, overs = 0;
    };

    int sectionAt(std::int64_t sample);

    std::vector<Section> sections_;
    std::vector<Sums> sums_;
    std::vector<Bands> bands_;
    std::int64_t at_ = 0;
    int cursor_ = 0;
};

}
