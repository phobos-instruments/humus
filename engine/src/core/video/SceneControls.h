// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <functional>
#include <string>
#include <vector>

namespace hum::scenecontrols {

enum class Kind { Fader, Toggle, Button, Counter, XY, Colour, Menu };

struct Control {
    std::string name;
    std::string label;
    std::string group;
    Kind kind = Kind::Fader;
    double lo = 0.0, hi = 1.0;
    std::array<float, 4> def{0.0f, 0.0f, 0.0f, 1.0f};
    int comps = 1;
    bool whole = false;
    std::vector<std::string> labels;
    std::vector<double> values;
    std::string param;
    std::string formerParam;
    int slot = -1;
};

struct Uniform {
    std::array<float, 4> v{0.0f, 0.0f, 0.0f, 0.0f};
    int comps = 1;
    bool whole = false;
};

inline constexpr int kSlots = 32;
inline constexpr const char* kSlotPrefix = "Control";
inline constexpr const char* kOwnerParam = "ControlsOf";
inline constexpr const char* kBuiltinOwner = "<built-in>";
inline constexpr const char* kLayoutParam = "ControlSlots";

inline int slotsOf(Kind k) { return k == Kind::XY ? 2 : k == Kind::Colour ? 3 : 1; }

inline std::string slotParam(int slot) { return kSlotPrefix + std::to_string(slot + 1); }

inline bool isSceneStorage(const std::string& param) {
    if (param == kOwnerParam || param == kLayoutParam) return true;
    for (int s = 0; s < kSlots; ++s)
        if (param == slotParam(s)) return true;
    return false;
}

inline std::vector<std::string> paramsOf(const Control& c) {
    if (!c.param.empty()) return {c.param};
    std::vector<std::string> out;
    if (c.slot < 0) return out;
    for (int i = 0; i < slotsOf(c.kind); ++i) out.push_back(slotParam(c.slot + i));
    return out;
}

inline void assignSlots(std::vector<Control>& controls) {
    int next = 0;
    for (auto& c : controls) {
        c.slot = -1;
        if (!c.param.empty()) continue;
        const int need = slotsOf(c.kind);
        if (next + need > kSlots) continue;
        c.slot = next;
        next += need;
    }
}

inline std::vector<std::string> layoutOf(const std::vector<Control>& controls) {
    std::vector<std::string> out((std::size_t) kSlots);
    for (const auto& c : controls)
        if (c.param.empty() && c.slot >= 0)
            for (int i = 0; i < slotsOf(c.kind) && c.slot + i < kSlots; ++i) out[(std::size_t) (c.slot + i)] = c.name;
    return out;
}
inline std::string layoutText(const std::vector<std::string>& layout) {
    std::size_t used = layout.size();
    while (used > 0 && layout[used - 1].empty()) --used;
    std::string out;
    for (std::size_t i = 0; i < used; ++i) out += (i > 0 ? "\n" : "") + layout[i];
    return out;
}
inline std::vector<std::string> layoutFrom(const std::string& text) {
    if (text.empty()) return {};
    std::vector<std::string> out;
    std::size_t from = 0;
    while (out.size() < (std::size_t) kSlots) {
        const auto to = text.find('\n', from);
        out.push_back(text.substr(from, to == std::string::npos ? std::string::npos : to - from));
        if (to == std::string::npos) break;
        from = to + 1;
    }
    out.resize((std::size_t) kSlots);
    return out;
}
inline int savedStart(const std::vector<std::string>& saved, const std::string& name, int need) {
    for (int s = 0; s < (int) saved.size();) {
        if (saved[(std::size_t) s] != name) { ++s; continue; }
        int width = 0;
        while (s + width < (int) saved.size() && saved[(std::size_t) (s + width)] == name) ++width;
        if (width == need) return s;
        s += width;
    }
    return -1;
}
inline void keepSlots(std::vector<Control>& controls, const std::vector<std::string>& saved) {
    if (saved.size() != (std::size_t) kSlots) return;
    std::array<bool, kSlots> taken{};
    const auto free = [&](int at, int need, bool reuse) {
        for (int i = at; i < at + need; ++i)
            if (taken[(std::size_t) i] || (!reuse && !saved[(std::size_t) i].empty())) return false;
        return true;
    };
    const auto take = [&taken](Control& c, int at) {
        c.slot = at;
        for (int i = 0; i < slotsOf(c.kind); ++i) taken[(std::size_t) (at + i)] = true;
    };
    for (auto& c : controls) {
        c.slot = -1;
        if (!c.param.empty() || c.name.empty()) continue;
        const int at = savedStart(saved, c.name, slotsOf(c.kind));
        if (at >= 0 && free(at, slotsOf(c.kind), true)) take(c, at);
    }
    for (const bool reuse : {false, true})
        for (auto& c : controls) {
            if (c.slot >= 0 || !c.param.empty() || c.name.empty()) continue;
            const int need = slotsOf(c.kind);
            for (int at = 0; at + need <= kSlots; ++at)
                if (free(at, need, reuse)) { take(c, at); break; }
        }
}
inline std::vector<std::string> mergedLayout(const std::vector<std::string>& saved, const std::vector<Control>& controls) {
    auto out = layoutOf(controls);
    const auto current = [&controls](const std::string& name) {
        return std::any_of(controls.begin(), controls.end(), [&name](const Control& c) { return c.name == name; });
    };
    if (saved.size() == out.size())
        for (std::size_t i = 0; i < out.size(); ++i)
            if (out[i].empty() && !current(saved[i])) out[i] = saved[i];
    return out;
}
inline bool heldBefore(const std::vector<std::string>& saved, const Control& c) {
    return c.slot >= 0 && savedStart(saved, c.name, slotsOf(c.kind)) == c.slot;
}
inline std::vector<int> reusedSlots(const std::vector<std::string>& saved, const Control& c) {
    std::vector<int> out;
    if (c.slot < 0 || saved.size() != (std::size_t) kSlots || heldBefore(saved, c)) return out;
    for (int i = c.slot; i < c.slot + slotsOf(c.kind) && i < kSlots; ++i)
        if (!saved[(std::size_t) i].empty()) out.push_back(i);
    return out;
}
inline double unitOf(double lo, double hi, double v) {
    return hi == lo ? 0.0 : std::clamp((v - lo) / (hi - lo), 0.0, 1.0);
}

inline double spread(double lo, double hi, double unit) { return lo + std::clamp(unit, 0.0, 1.0) * (hi - lo); }

inline int menuCount(const Control& c) { return (int) std::max(c.labels.size(), c.values.size()); }

inline int menuIndex(const Control& c, double unit) {
    const int n = menuCount(c);
    return n <= 1 ? 0 : (int) std::lround(std::clamp(unit, 0.0, 1.0) * (n - 1));
}

inline double menuValue(const Control& c, int index) {
    return index < (int) c.values.size() ? c.values[(std::size_t) index] : (double) index;
}

inline double menuUnit(const Control& c, double value) {
    const int n = menuCount(c);
    if (n <= 1) return 0.0;
    int best = 0;
    for (int i = 1; i < n; ++i)
        if (std::abs(menuValue(c, i) - value) < std::abs(menuValue(c, best) - value)) best = i;
    return (double) best / (n - 1);
}

inline bool isOn(const Control& c, double v) { return v > (c.lo + c.hi) * 0.5; }

inline std::vector<double> startingUnits(const Control& c) {
    switch (c.kind) {
        case Kind::Fader: return {unitOf(c.lo, c.hi, c.def[0])};
        case Kind::Toggle: return {isOn(c, c.def[0]) ? 1.0 : 0.0};
        case Kind::Button:
        case Kind::Counter: return {0.0};
        case Kind::XY: return {unitOf(c.lo, c.hi, c.def[0]), unitOf(c.lo, c.hi, c.def[1])};
        case Kind::Colour: return {c.def[0], c.def[1], c.def[2]};
        case Kind::Menu: return {menuUnit(c, c.def[0])};
    }
    return {0.0};
}

enum class Source { Defaults, Slots, Knobs };

inline std::string ownerOf(const std::string& scene) { return scene.empty() ? std::string(kBuiltinOwner) : scene; }

inline Source sourceFor(bool hasOwner, const std::string& controlsOf, const std::string& scene) {
    if (!hasOwner) return Source::Knobs;
    return controlsOf == ownerOf(scene) ? Source::Slots : Source::Defaults;
}

inline std::vector<double> unitsFrom(const Control& c, Source source,
                                     const std::function<double(const std::string&)>& read) {
    auto units = startingUnits(c);
    if (source == Source::Slots && c.slot >= 0)
        for (std::size_t i = 0; i < units.size(); ++i) units[i] = read(slotParam(c.slot + (int) i));
    else if (source == Source::Knobs && !c.formerParam.empty())
        units[0] = read(c.formerParam);
    return units;
}

inline Uniform valueOf(const Control& c, const double* units, int presses) {
    Uniform u;
    u.comps = c.comps;
    u.whole = c.whole;
    const double first = units[0];
    switch (c.kind) {
        case Kind::Fader: {
            const double v = spread(c.lo, c.hi, first);
            u.v[0] = (float) (c.whole ? std::round(v) : v);
            break;
        }
        case Kind::Toggle:
        case Kind::Button: u.v[0] = (float) (first >= 0.5 ? c.hi : c.lo); break;
        case Kind::Counter: u.v[0] = (float) presses; break;
        case Kind::XY:
            u.v[0] = (float) spread(c.lo, c.hi, first);
            u.v[1] = (float) spread(c.lo, c.hi, units[1]);
            break;
        case Kind::Colour:
            for (int i = 0; i < 3; ++i) u.v[(std::size_t) i] = (float) std::clamp(units[i], 0.0, 1.0);
            u.v[3] = c.def[3];
            break;
        case Kind::Menu: u.v[0] = (float) menuValue(c, menuIndex(c, first)); break;
    }
    return u;
}

}
