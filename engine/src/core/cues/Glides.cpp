// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "core/cues/Glides.h"

#include <algorithm>
#include <cmath>

namespace hum::cues {

namespace {
constexpr double kRelativeSlack = 1e-6;
constexpr double kAbsoluteSlack = 1e-9;
}

bool Glides::moved(double seen, double expected, const Glide& g) {
    const double span = std::max(1.0, std::abs(g.to - g.from));
    return std::abs(seen - expected) > span * kRelativeSlack + kAbsoluteSlack;
}

void Glides::start(const Target& target, double from, double to, double seconds, Curve curve, int cue, double now) {
    Glide g;
    g.from = from;
    g.to = to;
    g.start = now;
    g.seconds = std::max(0.0, seconds);
    g.curve = curve;
    g.cue = cue;
    g.written = from;
    live_[target] = g;
}

std::vector<Write> Glides::tick(double now, const Reader& current) {
    watchTaken(now, current);
    std::vector<Write> out;
    for (auto it = live_.begin(); it != live_.end();) {
        auto& g = it->second;
        const double seen = current(it->first);
        if (moved(seen, g.written, g)) {
            taken_[it->first] = {seen, now};
            it = live_.erase(it);
            continue;
        }
        const double t = g.seconds > 0.0 ? std::clamp((now - g.start) / g.seconds, 0.0, 1.0) : 1.0;
        const double value = g.from + (g.to - g.from) * eased(g.curve, t);
        g.written = value;
        out.push_back({it->first, value});
        if (t >= 1.0) it = live_.erase(it);
        else ++it;
    }
    return out;
}

void Glides::watchTaken(double now, const Reader& current) {
    for (auto it = taken_.begin(); it != taken_.end();) {
        const double seen = current(it->first);
        if (std::abs(seen - it->second.seen) > kAbsoluteSlack) it->second = {seen, now};
        if (now - it->second.at > kHeldSeconds) it = taken_.erase(it);
        else ++it;
    }
}

void Glides::settle(const Target& target, double stored) {
    if (auto it = live_.find(target); it != live_.end()) it->second.written = stored;
}

void Glides::stop(const Target& target) { live_.erase(target); }

double Glides::cueProgress(int cue, double now) const {
    double best = -1.0;
    for (const auto& [target, g] : live_) {
        if (g.cue != cue) continue;
        const double t = g.seconds > 0.0 ? std::clamp((now - g.start) / g.seconds, 0.0, 1.0) : 1.0;
        best = std::max(best, t);
    }
    return best;
}

}
