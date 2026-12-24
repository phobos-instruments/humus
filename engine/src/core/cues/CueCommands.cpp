// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "core/cues/CueCommands.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <utility>

#include "core/lists/ItemList.h"

namespace hum::cues {

namespace {

constexpr std::string_view kBoxKey = "box";
constexpr std::string_view kParamKey = "param";
constexpr std::string_view kToKey = "to";
constexpr std::string_view kOverKey = "over";
constexpr std::string_view kCurveKey = "curve";

double finiteOr(double v, double fallback) { return std::isfinite(v) ? v : fallback; }

Command commandFrom(const json::Value& v) {
    Command c;
    c.box = v[kBoxKey].isString() ? v[kBoxKey].text() : std::string{};
    c.param = v[kParamKey].isString() ? v[kParamKey].text() : std::string{};
    c.to = v[kToKey].isNumber() ? finiteOr(v[kToKey].number(), 0.0) : 0.0;
    c.seconds = v[kOverKey].isNumber() ? std::clamp(finiteOr(v[kOverKey].number(), 0.0), 0.0, kMaxSeconds) : 0.0;
    c.curve = curveOf(v[kCurveKey].isString() ? v[kCurveKey].text() : std::string{});
    return c;
}

json::Value valueOf(const Command& c) {
    json::Value v = json::Value::fromMembers({});
    v.set(std::string(kBoxKey), json::Value::fromString(c.box));
    v.set(std::string(kParamKey), json::Value::fromString(c.param));
    v.set(std::string(kToKey), json::Value::fromDouble(finiteOr(c.to, 0.0)));
    v.set(std::string(kOverKey), json::Value::fromDouble(std::clamp(finiteOr(c.seconds, 0.0), 0.0, kMaxSeconds)));
    v.set(std::string(kCurveKey), json::Value::fromString(std::string(curveWord(c.curve))));
    return v;
}

}

std::vector<Command> commandsOf(const json::Value& row) {
    std::vector<Command> out;
    const auto& list = row[kCommandsKey];
    if (!list.isArray()) return out;
    for (const auto& item : list.items())
        if (item.isObject() && (int) out.size() < kMaxCommands) out.push_back(commandFrom(item));
    return out;
}

std::vector<Command> commandsAt(std::string_view text, int index) {
    const auto rows = items::read(text);
    if (index < 0 || index >= (int) rows.size()) return {};
    return commandsOf(rows[(std::size_t) index]);
}

std::string withCommands(std::string_view text, int index, const std::vector<Command>& commands) {
    json::Value::Items list;
    for (const auto& c : commands)
        if ((int) list.size() < kMaxCommands) list.push_back(valueOf(c));
    return items::withField(text, index, std::string(kCommandsKey), json::Value::fromItems(std::move(list)));
}

std::string renamedBox(std::string_view text, const std::string& from, const std::string& to) {
    auto rows = items::read(text);
    bool changed = false;
    for (std::size_t i = 0; i < rows.size(); ++i) {
        auto commands = commandsOf(rows[i]);
        bool mine = false;
        for (auto& c : commands)
            if (c.box == from) { c.box = to; mine = true; }
        if (!mine) continue;
        json::Value::Items list;
        for (const auto& c : commands) list.push_back(valueOf(c));
        rows[i].set(std::string(kCommandsKey), json::Value::fromItems(std::move(list)));
        changed = true;
    }
    return changed ? items::write(rows) : std::string(text);
}

double eased(Curve curve, double t) {
    const double x = std::clamp(t, 0.0, 1.0);
    switch (curve) {
        case Curve::Straight: return x;
        case Curve::FastIn: return 1.0 - (1.0 - x) * (1.0 - x) * (1.0 - x);
        case Curve::Smooth: break;
    }
    return x * x * (3.0 - 2.0 * x);
}

std::string_view curveWord(Curve curve) {
    switch (curve) {
        case Curve::Straight: return "straight";
        case Curve::FastIn: return "fast";
        case Curve::Smooth: break;
    }
    return "smooth";
}

Curve curveOf(std::string_view word) {
    if (word == "straight") return Curve::Straight;
    if (word == "fast") return Curve::FastIn;
    return Curve::Smooth;
}

}
