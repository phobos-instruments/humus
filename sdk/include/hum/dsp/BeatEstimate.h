// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <vector>

#include "hum/dsp/DspMath.h"
#include "hum/dsp/FftFrame.h"

namespace hum {

struct BeatEstimate {
    double  bpm = 120.0;
    int64_t offsetSamples = 0;
    double  confidence = 0.0;
};

namespace beatestimate {

inline constexpr int kFrame = 1024;
inline constexpr int kHop = 512;
inline constexpr double kPreferredLow = 90.0;
inline constexpr double kPreferredHigh = 150.0;
inline constexpr double kOutsidePreference = 0.85;

inline std::vector<float> onsetEnvelope(const float* mono, std::int64_t length) {
    const int frames = (int) ((length - kFrame) / kHop);
    std::vector<float> env;
    if (frames < 8) return env;
    env.assign((std::size_t) frames, 0.0f);
    FftFrame fft;
    fft.prepare(kFrame);
    std::vector<float> prev((std::size_t) fft.bins(), 0.0f);
    for (int f = 0; f < frames; ++f) {
        fft.measure(mono + (std::int64_t) f * kHop);
        const auto& mag = fft.magnitudes();
        float flux = 0.0f;
        for (int b = 1; b < kFrame / 2; ++b) {
            const float d = mag[(std::size_t) b] - prev[(std::size_t) b];
            if (d > 0.0f) flux += d;
            prev[(std::size_t) b] = mag[(std::size_t) b];
        }
        env[(std::size_t) f] = flux;
    }
    double mean = 0.0;
    for (float v : env) mean += v;
    mean /= (double) frames;
    for (auto& v : env) v = (float) std::max(0.0, (double) v - mean);
    return env;
}

inline double autocorrAt(const std::vector<float>& env, int lag) {
    double ac = 0.0;
    for (int f = lag; f < (int) env.size(); ++f) ac += (double) env[(std::size_t) f] * env[(std::size_t) (f - lag)];
    return ac;
}

inline constexpr int kBarMultiples[] = {1, 2, 4};
inline constexpr int kBeatsPerBar = 4;

inline double meanAutocorrAt(const std::vector<float>& env, int lag) {
    const int overlap = (int) env.size() - lag;
    return lag > 0 && overlap > 0 ? autocorrAt(env, lag) / overlap : 0.0;
}

inline int peakNear(const std::vector<float>& env, int lag, int reach) {
    int best = lag;
    for (int l = lag - reach; l <= lag + reach; ++l)
        if (meanAutocorrAt(env, l) > meanAutocorrAt(env, best)) best = l;
    return best;
}

inline double meterComb(const std::vector<float>& env, int lag) {
    double sum = 0.0;
    for (int k : kBarMultiples) sum += meanAutocorrAt(env, peakNear(env, lag * k, k / 2));
    return sum;
}

inline double refinedLag(const std::vector<float>& env, int lag) {
    const int bar = peakNear(env, lag * kBeatsPerBar, kBeatsPerBar / 2);
    if (bar + 1 >= (int) env.size()) return lag;
    const double before = meanAutocorrAt(env, bar - 1), at = meanAutocorrAt(env, bar), after = meanAutocorrAt(env, bar + 1);
    const double bend = before - 2.0 * at + after;
    const double shift = bend < 0.0 ? std::clamp(0.5 * (before - after) / bend, -0.5, 0.5) : 0.0;
    const double precise = (bar + shift) / kBeatsPerBar;
    return std::fabs(precise - lag) < 1.0 ? precise : lag;
}

struct Ratio {
    int over, under;
};

inline constexpr Ratio kNearRatios[] = {{3, 4}, {4, 3}, {4, 5}, {5, 4}};

}

inline BeatEstimate estimateBeat(const float* mono, std::int64_t length, double sampleRate,
                                 double minBpm = 70.0, double maxBpm = 180.0) {
    using namespace beatestimate;
    BeatEstimate est;
    if (mono == nullptr || sampleRate <= 0.0 || length < (std::int64_t) sampleRate) return est;
    const auto env = onsetEnvelope(mono, length);
    if (env.empty()) return est;
    const double framesPerSec = sampleRate / kHop;
    const int frames = (int) env.size();
    const int lagMin = std::max(1, (int) std::floor(kSecondsPerMinute / maxBpm * framesPerSec));
    const int lagMax = std::min(frames - 1, (int) std::ceil(kSecondsPerMinute / minBpm * framesPerSec));
    double best = -1.0;
    int bestLag = lagMin;
    for (int lag = lagMin; lag <= lagMax; ++lag) {
        const double ac = autocorrAt(env, lag);
        if (ac > best) {
            best = ac;
            bestLag = lag;
        }
    }
    if (best <= 0.0) return est;
    auto bpmOf = [&](double lag) { return kSecondsPerMinute * framesPerSec / lag; };
    auto score = [&](int lag) {
        if (lag < lagMin || lag > lagMax) return -1.0;
        const double b = bpmOf(lag);
        return autocorrAt(env, lag) * (b < kPreferredLow || b > kPreferredHigh ? kOutsidePreference : 1.0);
    };
    auto meterScore = [&](int lag) {
        if (lag < lagMin || lag > lagMax) return -1.0;
        const double b = bpmOf(lag);
        return meterComb(env, lag) * (b < kPreferredLow || b > kPreferredHigh ? kOutsidePreference : 1.0);
    };
    int pulse = bestLag;
    for (const auto& r : kNearRatios) {
        const int around = (int) std::lround((double) bestLag * r.over / r.under);
        for (int lag = around - 1; lag <= around + 1; ++lag)
            if (meterScore(lag) > meterScore(pulse)) pulse = lag;
    }
    int chosen = pulse;
    for (int alt : {pulse * 2, (pulse + 1) / 2})
        if (score(alt) > score(chosen)) chosen = alt;
    est.bpm = bpmOf(refinedLag(env, chosen));
    est.confidence = best;
    double bestPhaseScore = -1.0;
    int bestPhase = 0;
    for (int p = 0; p < chosen; ++p) {
        double sc = 0.0;
        for (int f = p; f < frames; f += chosen) sc += env[(std::size_t) f];
        if (sc > bestPhaseScore) {
            bestPhaseScore = sc;
            bestPhase = p;
        }
    }
    est.offsetSamples = (int64_t) bestPhase * kHop;
    return est;
}

}
