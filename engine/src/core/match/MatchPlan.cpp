// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "core/match/MatchPlan.h"

#include <algorithm>
#include <cmath>
#include <cstddef>

namespace hum::match {

namespace {

constexpr double kLevelLowHz = 100.0;
constexpr double kLevelHighHz = 8000.0;
constexpr double kEmptyBelowLevelDb = 60.0;
constexpr double kTargetLimitDb = 12.0;
constexpr double kCrestToleranceDb = 1.0;
constexpr double kThresholdAboveLoudnessDb = 3.0;
constexpr double kMonoWidthDb = -40.0;
constexpr double kMaxWidth = 2.0;
constexpr double kMonoBassBelowDb = -15.0;
constexpr double kMonoBassGapDb = 6.0;
constexpr double kMonoBassHz = 120.0;
constexpr double kMaxBoostDb = 12.0;
constexpr double kMaxCutDb = -24.0;

double levelOf(const BandSpectrum& s) {
    double sum = 0.0;
    int n = 0;
    for (std::size_t b = 0; b < s.centersHz.size(); ++b) {
        if (s.centersHz[b] < kLevelLowHz || s.centersHz[b] > kLevelHighHz || s.midDb[b] <= kQuietBandDb) continue;
        sum += s.midDb[b];
        ++n;
    }
    return n > 0 ? sum / n : kQuietBandDb;
}

double medianOf(std::vector<double> values) {
    if (values.empty()) return 0.0;
    std::sort(values.begin(), values.end());
    const std::size_t mid = values.size() / 2;
    return values.size() % 2 == 1 ? values[mid] : 0.5 * (values[mid - 1] + values[mid]);
}

bool hasLoudness(const MixFingerprint& f) { return f.loudness.integratedLufs > kSilentLufs; }

CompressorMove compressorFor(const MixFingerprint& reference, const MixFingerprint& mix, double& crestGap) {
    CompressorMove move;
    crestGap = mix.crestDb - reference.crestDb;
    if (!hasLoudness(reference) || !hasLoudness(mix) || crestGap <= kCrestToleranceDb) return move;
    const double peak = mix.loudness.peakDb;
    move.thresholdDb = std::clamp(mix.loudness.integratedLufs + kThresholdAboveLoudnessDb, peak - 30.0, peak - 1.0);
    const double headroom = peak - move.thresholdDb;
    const double reduce = std::min(crestGap, 0.9 * headroom);
    move.ratio = std::clamp(1.0 / (1.0 - reduce / headroom), 1.2, 8.0);
    move.active = true;
    return move;
}

LimiterMove limiterFor(const MixFingerprint& reference, const MixFingerprint& mix, double ceilingLufs) {
    LimiterMove move;
    if (!hasLoudness(reference) || !hasLoudness(mix)) return move;
    const double target = std::min(reference.loudness.integratedLufs, ceilingLufs);
    move.gainDb = std::clamp(target - mix.loudness.integratedLufs, kMaxCutDb, kMaxBoostDb);
    return move;
}

WidthMove widthFor(const MixFingerprint& reference, const MixFingerprint& mix, double& gap, bool& mono) {
    WidthMove move;
    mono = mix.widthDb <= kMonoWidthDb;
    gap = reference.widthDb - mix.widthDb;
    if (!mono) move.width = std::clamp(std::pow(10.0, gap / 20.0), 0.0, kMaxWidth);
    if (reference.lowWidthDb < kMonoBassBelowDb && mix.lowWidthDb > reference.lowWidthDb + kMonoBassGapDb)
        move.monoBassHz = kMonoBassHz;
    return move;
}

}

std::vector<double> toneDifference(const BandSpectrum& reference, const BandSpectrum& mix) {
    const std::size_t n = std::min(reference.centersHz.size(), mix.centersHz.size());
    const double refLevel = levelOf(reference), mixLevel = levelOf(mix);
    std::vector<double> raw(n, 0.0);
    std::vector<bool> heard(n, false);
    std::vector<double> levelBands;
    for (std::size_t b = 0; b < n; ++b) {
        const bool refEmpty = reference.midDb[b] < refLevel - kEmptyBelowLevelDb;
        const bool mixEmpty = mix.midDb[b] < mixLevel - kEmptyBelowLevelDb;
        if (refEmpty || mixEmpty) continue;
        heard[b] = true;
        raw[b] = reference.midDb[b] - mix.midDb[b];
        if (reference.centersHz[b] >= kLevelLowHz && reference.centersHz[b] <= kLevelHighHz) levelBands.push_back(raw[b]);
    }
    const double offset = medianOf(levelBands);
    for (std::size_t b = 0; b < n; ++b) raw[b] = heard[b] ? raw[b] - offset : 0.0;
    std::vector<double> out(n, 0.0);
    for (std::size_t b = 0; b < n; ++b) {
        const double before = raw[b > 0 ? b - 1 : b], after = raw[b + 1 < n ? b + 1 : b];
        out[b] = std::clamp((before + 6.0 * raw[b] + after) / 8.0, -kTargetLimitDb, kTargetLimitDb);
    }
    return out;
}

MatchPlan planMatch(const MixFingerprint& reference, const MixFingerprint& mix, const MatchOptions& options) {
    MatchPlan plan;
    plan.toneTargetDb = toneDifference(reference.spectrum, mix.spectrum);
    plan.eq = fitEq(reference.spectrum.centersHz, plan.toneTargetDb, options.maxEqDb);
    plan.compressor = compressorFor(reference, mix, plan.crestGapDb);
    plan.limiter = limiterFor(reference, mix, options.ceilingLufs);
    plan.width = widthFor(reference, mix, plan.widthGapDb, plan.mixIsMono);
    return plan;
}

MatchPlan atAmount(const MatchPlan& plan, double amount) {
    const double a = std::clamp(amount, 0.0, 1.0);
    MatchPlan out = plan;
    out.eq.lowDb *= a;
    out.eq.bell1Db *= a;
    out.eq.bell2Db *= a;
    out.eq.highDb *= a;
    out.compressor.active = plan.compressor.active && a > 0.0;
    out.compressor.ratio = 1.0 + (plan.compressor.ratio - 1.0) * a;
    out.limiter.gainDb *= a;
    out.width.width = 1.0 + (plan.width.width - 1.0) * a;
    out.width.monoBassHz = a >= 0.5 ? plan.width.monoBassHz : 0.0;
    return out;
}

}
