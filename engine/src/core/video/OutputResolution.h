// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <utility>

namespace hum::outputres {

inline constexpr std::array<int, 6> kLines = {0, 2160, 1440, 1080, 720, 540};

inline int linesFor(double choice) {
    const long at = std::lround(choice);
    return at >= 0 && at < (long) kLines.size() ? kLines[(std::size_t) at] : 0;
}

inline std::pair<int, int> renderSize(int viewW, int viewH, int lines) {
    if (lines <= 0 || viewW <= 0 || viewH <= 0) return {viewW, viewH};
    const double width = (double) lines * (double) viewW / (double) viewH;
    return {std::max(1, (int) std::lround(width)), lines};
}

}
