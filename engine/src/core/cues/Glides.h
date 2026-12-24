// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <functional>
#include <map>
#include <string>
#include <tuple>
#include <vector>

#include "core/cues/CueCommands.h"

namespace hum::cues {

inline constexpr double kHeldSeconds = 0.5;

struct Target {
    std::string box;
    std::string param;

    bool operator<(const Target& o) const { return std::tie(box, param) < std::tie(o.box, o.param); }
    bool operator==(const Target& o) const { return box == o.box && param == o.param; }
};

struct Write {
    Target target;
    double value = 0.0;
};

class Glides {
public:
    using Reader = std::function<double(const Target&)>;

    void start(const Target& target, double from, double to, double seconds, Curve curve, int cue, double now);
    std::vector<Write> tick(double now, const Reader& current);
    void settle(const Target& target, double stored);
    void stop(const Target& target);
    void stopAll() { live_.clear(); }

    bool gliding(const Target& target) const { return live_.count(target) > 0; }
    bool gliding(const Target& target, int cue) const {
        const auto it = live_.find(target);
        return it != live_.end() && it->second.cue == cue;
    }
    bool held(const Target& target) const { return taken_.count(target) > 0; }
    bool empty() const { return live_.empty(); }
    double cueProgress(int cue, double now) const;

private:
    struct Glide {
        double from = 0.0, to = 0.0, start = 0.0, seconds = 0.0;
        Curve curve = Curve::Smooth;
        int cue = -1;
        double written = 0.0;
    };
    struct Taken {
        double seen = 0.0;
        double at = 0.0;
    };
    static bool moved(double seen, double expected, const Glide& g);
    void watchTaken(double now, const Reader& current);

    std::map<Target, Glide> live_;
    std::map<Target, Taken> taken_;
};

}
