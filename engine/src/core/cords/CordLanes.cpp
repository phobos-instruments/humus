// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "core/cords/CordLanes.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>

namespace hum::cords {

namespace {

constexpr int kMostLanes = 16;
constexpr int kMostRounds = 4;
constexpr float kOverlapCost = 1000.0f;
constexpr float kCrossingCost = 12.0f;
constexpr float kSameColumn = 3.0f;
constexpr float kTouch = 1.0f;

struct Box {
    float left = 0.0f, top = 0.0f, right = 0.0f, bottom = 0.0f;
    bool meets(const Box& o) const {
        return left <= o.right && o.left <= right && top <= o.bottom && o.top <= bottom;
    }
};

struct Route {
    Spot a, b;
    std::vector<Spot> corners;
    Box box;
};

Route routeOf(const Laned& cord, float lift) {
    Route out{cord.a, cord.b, cornersOf(cord.a, cord.b, cord.shape, lift), {cord.a.x, cord.a.y, cord.a.x, cord.a.y}};
    for (const auto& c : out.corners) {
        out.box.left = std::min(out.box.left, c.x - kLane);
        out.box.right = std::max(out.box.right, c.x + kLane);
        out.box.top = std::min(out.box.top, c.y - kLane);
        out.box.bottom = std::max(out.box.bottom, c.y + kLane);
    }
    return out;
}

bool level(Spot p, Spot q) { return std::abs(q.x - p.x) > std::abs(q.y - p.y); }

float shared(float p1, float p2, float q1, float q2) {
    return std::min(std::max(p1, p2), std::max(q1, q2)) - std::max(std::min(p1, p2), std::min(q1, q2));
}

bool within(float v, float end1, float end2) {
    return v > std::min(end1, end2) + kTouch && v < std::max(end1, end2) - kTouch;
}

float costBetween(const Route& p, const Route& q) {
    if (!p.box.meets(q.box)) return 0.0f;
    const bool sameEnd = (p.a.x == q.a.x && p.a.y == q.a.y) || (p.b.x == q.b.x && p.b.y == q.b.y);
    float cost = 0.0f;
    for (std::size_t i = 1; i < p.corners.size(); ++i)
        for (std::size_t j = 1; j < q.corners.size(); ++j) {
            const Spot p1 = p.corners[i - 1], p2 = p.corners[i], q1 = q.corners[j - 1], q2 = q.corners[j];
            const bool pLevel = level(p1, p2), qLevel = level(q1, q2);
            if (pLevel && qLevel) {
                if (std::abs(p1.y - q1.y) < kLane - 0.5f && shared(p1.x, p2.x, q1.x, q2.x) > kTouch) cost += kOverlapCost;
            } else if (!pLevel && !qLevel) {
                if (!sameEnd && std::abs(p1.x - q1.x) < kSameColumn && shared(p1.y, p2.y, q1.y, q2.y) > kTouch)
                    cost += kOverlapCost;
            } else if (pLevel ? within(q1.x, p1.x, p2.x) && within(p1.y, q1.y, q2.y)
                              : within(p1.x, q1.x, q2.x) && within(q1.y, p1.y, p2.y)) {
                cost += kCrossingCost;
            }
        }
    return cost;
}

float costAmong(const Route& route, const std::vector<Route>& routes, std::size_t self, float limit) {
    float cost = 0.0f;
    for (std::size_t i = 0; i < routes.size() && cost < limit; ++i)
        if (i != self && !routes[i].corners.empty()) cost += costBetween(route, routes[i]);
    return cost;
}

float placeLift(const Laned& cord, std::vector<Route>& routes, std::size_t self) {
    const auto room = levelRoom(cord.a, cord.b, cord.shape);
    float best = std::numeric_limits<float>::max(), chosen = 0.0f;
    Route route;
    for (int step = 0; step <= 2 * kMostLanes; ++step) {
        const float lane = kLane * (float) ((step + 1) / 2);
        if (lane >= best) break;
        const float lift = step % 2 == 1 ? -lane : lane;
        if (step > 0 && (room.level + lift < room.top || room.level + lift > room.bottom)) continue;
        auto tried = routeOf(cord, lift);
        const float cost = lane + costAmong(tried, routes, self, best - lane);
        if (cost >= best) continue;
        best = cost;
        chosen = lift;
        route = std::move(tried);
    }
    routes[self] = std::move(route);
    return chosen;
}

}

std::vector<float> liftsFor(const std::vector<Laned>& cords) {
    std::vector<float> lifts(cords.size(), 0.0f);
    std::vector<Route> routes(cords.size());
    std::vector<std::size_t> movable;
    for (std::size_t i = 0; i < cords.size(); ++i) {
        if (!cords[i].shape.square()) continue;
        if (levelRoom(cords[i].a, cords[i].b, cords[i].shape).free) movable.push_back(i);
        else routes[i] = routeOf(cords[i], 0.0f);
    }
    for (int round = 0; round < kMostRounds; ++round) {
        bool moved = false;
        for (const auto i : movable) {
            const float lift = placeLift(cords[i], routes, i);
            moved = moved || lift != lifts[i];
            lifts[i] = lift;
        }
        if (round > 0 && !moved) break;
    }
    return lifts;
}

}
