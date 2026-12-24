// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "core/cords/CordCompany.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdlib>

#include "core/cords/CordLanes.h"

namespace hum::cords {

namespace {

constexpr int kSnapReach = 6;
constexpr float kStepReach = 2.25f;

struct Nearby {
    int best = kSnapReach + 1;
    int at = 0;
    void offer(int value, int wanted) {
        if (std::abs(value - wanted) >= best) return;
        best = std::abs(value - wanted);
        at = value;
    }
    bool found() const { return best <= kSnapReach; }
};

float signOf(float v) { return v > 0.5f ? 1.0f : v < -0.5f ? -1.0f : 0.0f; }

}

Snap snapped(Spot a, Spot b, const CordShape& shape, const Pull& pull, int dx, int dy,
             const std::vector<CordBend>& others) {
    const CordBend to{pull.from.x + dx, pull.from.y + dy};
    Nearby x, y;
    x.offer((int) std::lround(a.x), to.x);
    x.offer((int) std::lround(b.x), to.x);
    for (std::size_t i = 0; i < shape.bends.size(); ++i) {
        if (!pull.fresh && i == pull.index) continue;
        x.offer(shape.bends[i].x, to.x);
        y.offer(shape.bends[i].y, to.y);
    }
    const int lane = shape.square() ? (int) kLane : 0;
    for (const auto& o : others)
        for (const int side : {-lane, lane}) {
            x.offer(o.x + side, to.x);
            y.offer(o.y + side, to.y);
        }
    Snap out{dx, dy};
    if (!pull.holdX && x.found()) {
        out.dx = x.at - pull.from.x;
        out.guideX = x.at;
    }
    if (!pull.holdY && y.found()) {
        out.dy = y.at - pull.from.y;
        out.guideY = y.at;
    }
    return out;
}

bool inStep(const CordShape& lead, const CordShape& twin, float gap) {
    if (lead.style != twin.style || lead.bends.size() != twin.bends.size()) return false;
    for (std::size_t i = 0; i < lead.bends.size(); ++i)
        if (std::hypot((float) (lead.bends[i].x - twin.bends[i].x), (float) (lead.bends[i].y - twin.bends[i].y))
            > kStepReach * std::abs(gap))
            return false;
    return true;
}

CordShape besideOf(Spot a, Spot b, const CordShape& lead, const Beside& twin) {
    CordShape out = lead;
    std::vector<Spot> stops{a};
    for (const auto& bend : lead.bends) stops.push_back({(float) bend.x, (float) bend.y});
    stops.push_back(b);
    for (std::size_t i = 0; i < lead.bends.size(); ++i) {
        const Spot before = stops[i], at = stops[i + 1], after = stops[i + 2];
        const bool last = i + 1 == lead.bends.size();
        Spot flow{after.x - before.x, after.y - before.y};
        if (lead.square()) {
            flow = {signOf(at.x - before.x), last || after.y >= at.y ? 1.0f : -1.0f};
        } else if (const float n = std::hypot(flow.x, flow.y); n > 0.0f) {
            flow = {flow.x / n, flow.y / n};
        }
        const bool overInlet = lead.square() && last && std::abs(at.x - b.x) < 1.0f;
        out.bends[i].x = std::max(0, (int) std::lround(overInlet ? twin.b.x : at.x + twin.gap * flow.y));
        out.bends[i].y = std::max(0, (int) std::lround(at.y - twin.gap * flow.x));
    }
    return out;
}

}
