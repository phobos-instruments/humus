// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "core/analysis/SectionMeter.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <utility>
#include <vector>

namespace hum::sectionmeter {

namespace {

constexpr double kDbPerDecade = 20.0;
constexpr double kPowerDbPerDecade = 10.0;

double amplitudeDb(double linear) { return linear > 0.0 ? std::max(kSilenceDb, kDbPerDecade * std::log10(linear)) : kSilenceDb; }

double meanPowerDb(double sum, std::int64_t count) {
    if (count <= 0 || sum <= 0.0) return kSilenceDb;
    return std::max(kSilenceDb, kPowerDbPerDecade * std::log10(sum / (double) count));
}

}

SectionMeter::SectionMeter(double sampleRate, int channels, std::vector<Section> sections, std::int64_t firstSample)
    : sections_(std::move(sections)), sums_(sections_.size()), bands_((std::size_t) std::max(1, channels)), at_(firstSample) {
    for (auto& b : bands_) {
        b.low.setLowpass(sampleRate, kLowTopHz, kSqrtHalf);
        b.midHigh.setHighpass(sampleRate, kLowTopHz, kSqrtHalf);
        b.midLow.setLowpass(sampleRate, kHighFloorHz, kSqrtHalf);
        b.high.setHighpass(sampleRate, kHighFloorHz, kSqrtHalf);
    }
}

int SectionMeter::sectionAt(std::int64_t sample) {
    while (cursor_ < (int) sections_.size() && sample >= sections_[(std::size_t) cursor_].toSample) ++cursor_;
    if (cursor_ >= (int) sections_.size() || sample < sections_[(std::size_t) cursor_].fromSample) return -1;
    return cursor_;
}

void SectionMeter::add(const float* const* in, int channels, int n) {
    const int used = std::min(channels, (int) bands_.size());
    for (int i = 0; i < n; ++i, ++at_) {
        const int s = sectionAt(at_);
        for (int c = 0; c < used; ++c) {
            const float x = in[c][i];
            auto& b = bands_[(std::size_t) c];
            const float low = b.low.process(x);
            const float mid = b.midLow.process(b.midHigh.process(x));
            const float high = b.high.process(x);
            if (s < 0) continue;
            auto& sum = sums_[(std::size_t) s];
            const double mag = std::fabs((double) x);
            sum.peak = std::max(sum.peak, mag);
            if (mag > 1.0) ++sum.overs;
            sum.all += (double) x * x;
            sum.low += (double) low * low;
            sum.mid += (double) mid * mid;
            sum.high += (double) high * high;
            ++sum.count;
        }
    }
}

std::vector<Stats> SectionMeter::results() const {
    std::vector<Stats> out;
    for (const auto& s : sums_)
        out.push_back({amplitudeDb(s.peak), meanPowerDb(s.all, s.count), meanPowerDb(s.low, s.count),
                       meanPowerDb(s.mid, s.count), meanPowerDb(s.high, s.count), s.overs});
    return out;
}

}
