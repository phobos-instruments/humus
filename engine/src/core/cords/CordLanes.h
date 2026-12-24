// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <vector>

#include "core/cords/CordPath.h"

namespace hum::cords {

inline constexpr float kLane = 8.0f;

struct Laned {
    Spot a, b;
    CordShape shape;
    bool operator==(const Laned& o) const {
        return a.x == o.a.x && a.y == o.a.y && b.x == o.b.x && b.y == o.b.y && shape == o.shape;
    }
};

std::vector<float> liftsFor(const std::vector<Laned>& cords);

}
