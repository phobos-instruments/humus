// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <cstddef>
#include <string_view>
#include <vector>

namespace hum {

struct CordBend {
    int x = 0;
    int y = 0;
    bool operator==(const CordBend& o) const { return x == o.x && y == o.y; }
};

enum class CordStyle { Loose, Straight, RightAngles };

inline constexpr CordStyle kCordStyles[] = {CordStyle::Loose, CordStyle::Straight, CordStyle::RightAngles};

constexpr std::string_view nameOf(CordStyle style) {
    return style == CordStyle::Straight ? "straight" : style == CordStyle::RightAngles ? "right-angles" : "loose";
}

constexpr CordStyle cordStyleNamed(std::string_view name) {
    for (const auto style : kCordStyles)
        if (nameOf(style) == name) return style;
    return CordStyle::Loose;
}

struct CordShape {
    static constexpr std::size_t kMostBends = 64;

    CordStyle style = CordStyle::Loose;
    std::vector<CordBend> bends;

    bool operator==(const CordShape& o) const { return style == o.style && bends == o.bends; }
    bool square() const { return style == CordStyle::RightAngles; }

    void shift(int dx, int dy) {
        for (auto& b : bends) {
            b.x += dx;
            b.y += dy;
        }
    }
};

}
