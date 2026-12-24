// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once

namespace hum::picturefit {

enum class Mode { Stretch = 0, Fit = 1, Fill = 2 };
inline constexpr int kModes = 3;

struct Area {
    double x = 0.0, y = 0.0, w = 1.0, h = 1.0;
};

inline Mode modeOf(double value) {
    const int m = (int) (value + 0.5);
    return m <= 0 ? Mode::Stretch : m >= kModes - 1 ? Mode::Fill : Mode::Fit;
}

inline Area place(double pictureAspect, double screenAspect, Mode mode) {
    if (mode == Mode::Stretch || !(pictureAspect > 0.0) || !(screenAspect > 0.0)) return {};
    const double ratio = pictureAspect / screenAspect;
    const bool wider = ratio > 1.0;
    if ((mode == Mode::Fit) == wider) {
        const double h = 1.0 / ratio;
        return {0.0, (1.0 - h) * 0.5, 1.0, h};
    }
    return {(1.0 - ratio) * 0.5, 0.0, ratio, 1.0};
}

}
