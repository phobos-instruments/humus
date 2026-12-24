// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "core/cords/CordPath.h"

#include <algorithm>
#include <cmath>
#include <cstddef>

namespace hum::cords {

namespace {

constexpr float kLead = 30.0f;
constexpr float kCorner = 6.0f;
constexpr float kDropRoom = 24.0f;
constexpr float kEndRoom = 8.0f;
constexpr float kDetourRoom = 64.0f;
constexpr int kCurveSamples = 24;
constexpr int kCornerSamples = 4;

Spot operator+(Spot a, Spot b) { return {a.x + b.x, a.y + b.y}; }
Spot operator-(Spot a, Spot b) { return {a.x - b.x, a.y - b.y}; }
Spot operator*(Spot a, float k) { return {a.x * k, a.y * k}; }
float lengthOf(Spot a) { return std::hypot(a.x, a.y); }
Spot unit(Spot a) {
    const float n = lengthOf(a);
    return n > 0.0f ? a * (1.0f / n) : Spot{};
}
Spot spotOf(const CordBend& b) { return {(float) b.x, (float) b.y}; }

std::vector<Spot> stopsOf(Spot a, Spot b, const CordShape& shape) {
    std::vector<Spot> stops{a};
    for (const auto& bend : shape.bends) stops.push_back(spotOf(bend));
    stops.push_back(b);
    return stops;
}

float swingAt(Spot before, Spot at, Spot after, float len) {
    const float walked = lengthOf(at - before) + lengthOf(after - at);
    const float openness = walked > 0.0f ? lengthOf(after - before) / walked : 0.0f;
    return std::max(std::min(kLead, len / 3.0f), len / 3.0f * openness);
}

Path curved(Spot a, Spot b, const CordShape& shape) {
    if (shape.bends.empty()) return {a, {{Step::Kind::Cubic, {a.x, a.y + kLead}, {b.x, b.y - kLead}, b, 0}}};
    const auto stops = stopsOf(a, b, shape);
    const std::size_t last = stops.size() - 2;
    Path out{a, {}};
    for (std::size_t i = 0; i <= last; ++i) {
        const Spot p = stops[i], q = stops[i + 1];
        const float len = lengthOf(q - p);
        const float lead = std::min(kLead, len / 2.0f);
        const Spot c1 = i == 0 ? p + Spot{0.0f, lead} : p + unit(q - stops[i - 1]) * swingAt(stops[i - 1], p, q, len);
        const Spot c2 = i == last ? q - Spot{0.0f, lead} : q - unit(stops[i + 2] - p) * swingAt(p, q, stops[i + 2], len);
        out.steps.push_back({Step::Kind::Cubic, c1, c2, q, i});
    }
    return out;
}

Path straight(Spot a, Spot b, const CordShape& shape) {
    const auto stops = stopsOf(a, b, shape);
    Path out{a, {}};
    for (std::size_t i = 1; i < stops.size(); ++i) out.steps.push_back({Step::Kind::Line, {}, {}, stops[i], i - 1});
    return out;
}

struct Corner {
    Spot at;
    std::size_t slot = 0;
};

std::vector<Corner> turnsOf(Spot a, Spot b, const CordShape& shape, float lift) {
    std::vector<Corner> corners{{a, 0}};
    auto add = [&](Spot p, std::size_t slot) {
        if (lengthOf(p - corners.back().at) > 0.01f) corners.push_back({p, slot});
    };
    Spot cur = a;
    std::size_t slot = 0;
    for (const auto& bend : shape.bends) {
        const Spot q = spotOf(bend);
        add({cur.x, q.y}, slot);
        add(q, slot);
        cur = q;
        ++slot;
    }
    const float level = levelRoom(a, b, shape).level + lift;
    add({cur.x, level}, slot);
    add({b.x, level}, slot);
    add(b, slot);
    return corners;
}

Path square(Spot a, Spot b, const CordShape& shape, float lift) {
    const auto corners = turnsOf(a, b, shape, lift);
    Path out{a, {}};
    for (std::size_t i = 1; i < corners.size(); ++i) {
        const auto& c = corners[i];
        if (i + 1 == corners.size()) {
            out.steps.push_back({Step::Kind::Line, {}, {}, c.at, c.slot});
            break;
        }
        const Spot in = c.at - corners[i - 1].at, on = corners[i + 1].at - c.at;
        const bool turns = std::abs(in.x * on.y - in.y * on.x) > 0.01f;
        const float r = turns ? std::min({kCorner, lengthOf(in) / 2.0f, lengthOf(on) / 2.0f}) : 0.0f;
        out.steps.push_back({Step::Kind::Line, {}, {}, c.at - unit(in) * r, c.slot});
        if (turns)
            out.steps.push_back({Step::Kind::Quadratic, c.at, {}, c.at + unit(on) * r, c.slot});
    }
    return out;
}

Spot along(Spot from, const Step& s, float t) {
    const float u = 1.0f - t;
    if (s.kind == Step::Kind::Cubic)
        return from * (u * u * u) + s.c1 * (3 * u * u * t) + s.c2 * (3 * u * t * t) + s.to * (t * t * t);
    if (s.kind == Step::Kind::Quadratic) return from * (u * u) + s.c1 * (2 * u * t) + s.to * (t * t);
    return from * u + s.to * t;
}

int samplesIn(Step::Kind kind) {
    if (kind == Step::Kind::Cubic) return kCurveSamples;
    return kind == Step::Kind::Quadratic ? kCornerSamples : 1;
}

}

LevelRoom levelRoom(Spot a, Spot b, const CordShape& shape) {
    const Spot cur = shape.bends.empty() ? a : spotOf(shape.bends.back());
    const bool crosses = std::abs(b.x - cur.x) > 0.5f;
    if (b.y - cur.y > kDropRoom) return {(cur.y + b.y) / 2.0f, cur.y + kEndRoom, b.y - kEndRoom, crosses};
    const float level = cur.y + kDropRoom / 2.0f;
    return {level, cur.y + kEndRoom, level + kDetourRoom, crosses};
}

std::vector<Spot> cornersOf(Spot a, Spot b, const CordShape& shape, float lift) {
    std::vector<Spot> out;
    for (const auto& turn : turnsOf(a, b, shape, lift)) out.push_back(turn.at);
    return out;
}

Path pathOf(Spot a, Spot b, const CordShape& shape, float lift) {
    if (shape.square()) return square(a, b, shape, lift);
    return shape.style == CordStyle::Straight ? straight(a, b, shape) : curved(a, b, shape);
}

std::vector<Sample> samplesOf(const Path& path) {
    std::vector<Sample> out{{path.from, 0}};
    Spot from = path.from;
    for (const auto& step : path.steps) {
        const int n = samplesIn(step.kind);
        for (int i = 1; i <= n; ++i) out.push_back({along(from, step, (float) i / (float) n), step.slot});
        from = step.to;
    }
    return out;
}

Nearest nearestOn(const std::vector<Sample>& samples, Spot p) {
    Nearest best;
    bool found = false;
    for (std::size_t i = 1; i < samples.size(); ++i) {
        const Spot a = samples[i - 1].at, run = samples[i].at - a, off = p - a;
        const float len2 = run.x * run.x + run.y * run.y;
        const float t = len2 > 0.0f ? std::clamp((off.x * run.x + off.y * run.y) / len2, 0.0f, 1.0f) : 0.0f;
        const Spot at = a + run * t;
        const float d = lengthOf(p - at);
        if (found && d >= best.distance) continue;
        best = {at, d, samples[i].slot, std::abs(run.x) > std::abs(run.y)};
        found = true;
    }
    return best;
}

Pull pullBend(const CordShape& shape, std::size_t index) {
    return {index, false, false, false, shape.bends[index]};
}

Pull pullFrom(Spot b, const CordShape& shape, const Nearest& grabbed) {
    const std::size_t slot = std::min(grabbed.slot, shape.bends.size());
    const CordBend here{(int) std::lround(grabbed.at.x), (int) std::lround(grabbed.at.y)};
    if (!shape.square()) return {slot, true, false, false, here};
    if (grabbed.across) {
        if (slot < shape.bends.size()) return {slot, false, true, false, shape.bends[slot]};
        return {slot, true, true, false, {(int) std::lround(b.x), here.y}};
    }
    if (slot > 0 && std::abs(grabbed.at.x - (float) shape.bends[slot - 1].x) < 1.0f)
        return {slot - 1, false, false, true, shape.bends[slot - 1]};
    return {slot, true, false, false, here};
}

CordShape pulled(CordShape shape, const Pull& pull, int dx, int dy) {
    CordBend to = pull.from;
    if (!pull.holdX) to.x = std::max(0, to.x + dx);
    if (!pull.holdY) to.y = std::max(0, to.y + dy);
    if (pull.fresh) {
        if (shape.bends.size() < CordShape::kMostBends)
            shape.bends.insert(shape.bends.begin() + (std::ptrdiff_t) std::min(pull.index, shape.bends.size()), to);
    } else if (pull.index < shape.bends.size()) {
        shape.bends[pull.index] = to;
    }
    return shape;
}

CordShape withoutBend(CordShape shape, std::size_t index) {
    if (index < shape.bends.size()) shape.bends.erase(shape.bends.begin() + (std::ptrdiff_t) index);
    return shape;
}

}
