// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <vector>

#include "core/cords/CordPath.h"

namespace hum::cords {

struct Snap {
    int dx = 0, dy = 0;
    int guideX = -1, guideY = -1;
};

Snap snapped(Spot a, Spot b, const CordShape& shape, const Pull& pull, int dx, int dy,
             const std::vector<CordBend>& others);

struct Beside {
    Spot b;
    float gap = 0.0f;
};

bool inStep(const CordShape& lead, const CordShape& twin, float gap);
CordShape besideOf(Spot a, Spot b, const CordShape& lead, const Beside& twin);

}
