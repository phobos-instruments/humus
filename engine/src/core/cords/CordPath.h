// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <cstddef>
#include <vector>

#include "core/cords/CordShape.h"

namespace hum::cords {

struct Spot {
    float x = 0.0f;
    float y = 0.0f;
};

struct Step {
    enum class Kind { Line, Quadratic, Cubic };
    Kind kind = Kind::Line;
    Spot c1, c2, to;
    std::size_t slot = 0;
};

struct Path {
    Spot from;
    std::vector<Step> steps;
};

struct Sample {
    Spot at;
    std::size_t slot = 0;
};

struct Nearest {
    Spot at;
    float distance = 0.0f;
    std::size_t slot = 0;
    bool across = false;
};

struct Pull {
    std::size_t index = 0;
    bool fresh = false;
    bool holdX = false;
    bool holdY = false;
    CordBend from;
};

struct LevelRoom {
    float level = 0.0f;
    float top = 0.0f;
    float bottom = 0.0f;
    bool free = false;
};

LevelRoom levelRoom(Spot a, Spot b, const CordShape& shape);
std::vector<Spot> cornersOf(Spot a, Spot b, const CordShape& shape, float lift = 0.0f);
Path pathOf(Spot a, Spot b, const CordShape& shape, float lift = 0.0f);
std::vector<Sample> samplesOf(const Path& path);
Nearest nearestOn(const std::vector<Sample>& samples, Spot p);

Pull pullFrom(Spot b, const CordShape& shape, const Nearest& grabbed);
Pull pullBend(const CordShape& shape, std::size_t index);
CordShape pulled(CordShape shape, const Pull& pull, int dx, int dy);
CordShape withoutBend(CordShape shape, std::size_t index);

}
