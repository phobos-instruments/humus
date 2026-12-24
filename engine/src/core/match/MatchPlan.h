// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <vector>

#include "core/match/MixFingerprint.h"

namespace hum::match {

struct EqMove {
    double lowHz = 120.0, lowDb = 0.0;
    double bell1Hz = 500.0, bell1BandwidthHz = 350.0, bell1Db = 0.0;
    double bell2Hz = 3000.0, bell2BandwidthHz = 2000.0, bell2Db = 0.0;
    double highHz = 6000.0, highDb = 0.0;
};

struct CompressorMove {
    bool active = false;
    double thresholdDb = 0.0;
    double ratio = 1.0;
    double attackMs = 10.0;
    double releaseMs = 150.0;
    double kneeDb = 6.0;
    double mix = 1.0;
};

struct LimiterMove {
    double gainDb = 0.0;
    double ceilingDb = -1.0;
};

struct WidthMove {
    double width = 1.0;
    double monoBassHz = 0.0;
};

struct MatchOptions {
    double ceilingLufs = -14.0;
    double maxEqDb = 6.0;
};

struct MatchPlan {
    EqMove eq;
    CompressorMove compressor;
    LimiterMove limiter;
    WidthMove width;
    std::vector<double> toneTargetDb;
    double crestGapDb = 0.0;
    double widthGapDb = 0.0;
    bool mixIsMono = false;
};

MatchPlan planMatch(const MixFingerprint& reference, const MixFingerprint& mix, const MatchOptions& options = {});

MatchPlan atAmount(const MatchPlan& plan, double amount);

std::vector<double> toneDifference(const BandSpectrum& reference, const BandSpectrum& mix);

EqMove fitEq(const std::vector<double>& centersHz, const std::vector<double>& targetDb, double maxDb);

double eqResponseDb(const EqMove& eq, double hz);

}
