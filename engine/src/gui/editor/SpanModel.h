// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdlib>
#include <string>
#include <vector>

#include "hum/LayoutSpec.h"

namespace hum::span {

struct Setup {
    std::string param;
    std::vector<double> spans;
    std::vector<double> steps;
    bool scales = false;
};

inline std::vector<double> spansFrom(const std::string& text) {
    std::vector<double> out;
    std::size_t at = 0;
    while (at < text.size()) {
        const auto comma = text.find(',', at);
        const auto piece = text.substr(at, comma == std::string::npos ? std::string::npos : comma - at);
        const double value = std::atof(piece.c_str());
        if (value > 0.0) out.push_back(value);
        if (comma == std::string::npos) break;
        at = comma + 1;
    }
    return out;
}

inline Setup setupFor(const LayoutSpec::Control& control) {
    const auto scales = control.extraOr("span-scales");
    return {control.extraOr("span-param"), spansFrom(control.extraOr("spans")), spansFrom(control.extraOr("steps")),
            scales == "1" || scales == "true"};
}

inline bool follows(const Setup& s) { return !s.param.empty() && !s.spans.empty(); }

inline double pick(const std::vector<double>& list, double choice) {
    if (list.empty()) return 0.0;
    const auto last = (long) list.size() - 1;
    return list[(std::size_t) std::clamp(std::lround(choice), 0L, last)];
}

inline double spanFor(const Setup& s, double choice) { return pick(s.spans, choice); }

inline double stepFor(const Setup& s, double choice) { return pick(s.steps, choice); }

inline double scaledValue(double value, double fromSpan, double toSpan, double step) {
    double scaled = fromSpan > 0.0 ? value * toSpan / fromSpan : value;
    if (step > 0.0) scaled = std::round(scaled / step) * step;
    return std::clamp(scaled, -toSpan, toSpan);
}

inline int decimalsFor(double step) {
    constexpr int kMostDecimals = 6;
    int d = 0;
    for (double scaled = step; d < kMostDecimals && std::abs(scaled - std::round(scaled)) > 1e-9; scaled *= 10.0) ++d;
    return d;
}

}
