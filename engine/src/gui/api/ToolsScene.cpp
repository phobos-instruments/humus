// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/api/ToolRunner.h"

#include <algorithm>
#include <cstddef>
#include <string>
#include <vector>

#include "core/video/SceneControls.h"
#include "gui/api/ToolInput.h"
#include "gui/video/NodeScenes.h"
#include "gui/video/SceneControlsAdopt.h"

namespace hum {

namespace {

using namespace scenecontrols;
using toolinput::object;

constexpr int kWhole = -1;

struct Target {
    const Control* control = nullptr;
    int part = kWhole;
};

struct Stored {
    std::string param;
    double unit = 0.0;
    juce::String error;
};

const char* kindName(Kind k) {
    switch (k) {
        case Kind::Fader: return "fader";
        case Kind::Toggle: return "toggle";
        case Kind::Button: return "button";
        case Kind::Counter: return "counter";
        case Kind::XY: return "xy";
        case Kind::Colour: return "colour";
        case Kind::Menu: return "menu";
    }
    return "fader";
}

juce::StringArray partsOf(Kind k) {
    if (k == Kind::XY) return {"x", "y"};
    if (k == Kind::Colour) return {"r", "g", "b"};
    return {};
}

bool named(const Control& c, const juce::String& asked) {
    return juce::String(c.name).equalsIgnoreCase(asked) || (!c.label.empty() && juce::String(c.label).equalsIgnoreCase(asked));
}

Target findControl(const std::vector<Control>& controls, const juce::String& asked) {
    for (const auto& c : controls)
        if (named(c, asked)) return {&c, kWhole};
    const int dot = asked.lastIndexOfChar('.');
    if (dot <= 0) return {};
    const auto base = asked.substring(0, dot), suffix = asked.substring(dot + 1).toLowerCase();
    for (const auto& c : controls)
        if (named(c, base) && partsOf(c.kind).contains(suffix)) return {&c, partsOf(c.kind).indexOf(suffix)};
    return {};
}

juce::String partList(const Control& c) {
    juce::StringArray out;
    for (const auto& p : partsOf(c.kind)) out.add(juce::String(c.name) + "." + p);
    return out.joinIntoString(", ");
}

Stored storedFor(const Control& c, int part, double value) {
    const auto params = paramsOf(c);
    const auto name = juce::String(c.name);
    if (c.kind == Kind::Button || c.kind == Kind::Counter)
        return {{}, 0.0, "error: '" + name + "' is a press button, played from its box in Humus; it holds no value to set"};
    if (part == kWhole && !partsOf(c.kind).isEmpty())
        return {{}, 0.0, "error: '" + name + "' is set part by part: " + partList(c)};
    if (params.empty()) return {{}, 0.0, "error: '" + name + "' did not fit in the box's " + juce::String(kSlots) + " control slots"};
    const auto index = (std::size_t) std::max(part, 0);
    if (index >= params.size()) return {{}, 0.0, "error: '" + name + "' has no such part"};
    double unit = 0.0;
    switch (c.kind) {
        case Kind::Fader:
        case Kind::XY: unit = unitOf(c.lo, c.hi, value); break;
        case Kind::Toggle: unit = isOn(c, value) ? 1.0 : 0.0; break;
        case Kind::Colour: unit = std::clamp(value, 0.0, 1.0); break;
        case Kind::Menu: unit = menuUnit(c, value); break;
        case Kind::Button:
        case Kind::Counter: break;
    }
    return {params[index], unit, {}};
}

std::vector<double> unitsNow(const Control& c, Source source, ModelHost& host, const std::string& node) {
    const auto read = [&host, &node](const std::string& param) { return host.liveParamValue(node, param); };
    if (!c.param.empty()) return {read(c.param)};
    return unitsFrom(c, source, read);
}

juce::var valueJson(const Control& c, const std::vector<double>& units) {
    const auto u = valueOf(c, units.data(), 0);
    switch (c.kind) {
        case Kind::XY: return juce::Array<juce::var>{u.v[0], u.v[1]};
        case Kind::Colour: return juce::Array<juce::var>{u.v[0], u.v[1], u.v[2]};
        case Kind::Button:
        case Kind::Counter: return {};
        default: return u.v[0];
    }
}

juce::var controlJson(const Control& c, const std::vector<double>& units) {
    auto entry = object({{"name", juce::String(c.name)}, {"kind", kindName(c.kind)}});
    auto* o = entry.getDynamicObject();
    if (!c.label.empty() && c.label != c.name) o->setProperty("label", juce::String(c.label));
    if (!c.group.empty()) o->setProperty("group", juce::String(c.group));
    if (c.kind == Kind::Fader || c.kind == Kind::XY || c.kind == Kind::Toggle) {
        o->setProperty("min", c.lo);
        o->setProperty("max", c.hi);
    }
    if (c.whole) o->setProperty("whole_numbers", true);
    if (c.kind == Kind::Menu) {
        juce::Array<juce::var> options;
        for (int i = 0; i < menuCount(c); ++i)
            options.add(object({{"label", i < (int) c.labels.size() ? juce::String(c.labels[(std::size_t) i]) : juce::String(i)},
                                {"value", menuValue(c, i)}}));
        o->setProperty("options", options);
    }
    if (!partsOf(c.kind).isEmpty()) o->setProperty("set_as", partList(c));
    const auto value = valueJson(c, units);
    if (!value.isVoid()) o->setProperty("value", value);
    juce::Array<juce::var> stored;
    for (const auto& p : paramsOf(c)) stored.add(juce::String(p));
    o->setProperty("stored_in", stored);
    return entry;
}

juce::String unknownSceneControl(const std::string& cls, const NodeScene& s, const juce::String& asked) {
    juce::StringArray params, controls;
    for (const auto& d : schemaFor(cls))
        if (!isSceneStorage(d.name)) params.add(d.name);
    for (const auto& c : s.controls) controls.add(c.name);
    return "error: '" + asked + "' is neither a parameter of this box (" + params.joinIntoString(", ")
           + ") nor a control of its scene (" + (controls.isEmpty() ? juce::String("it has none") : controls.joinIntoString(", "))
           + ") - describe shows their ranges";
}

}

juce::var ToolRunner::sceneControlsJson(const std::string& node) const {
    const auto scenes = scenesOfNode(host_, node);
    if (scenes.empty()) return {};
    const auto& s = scenes.front();
    const auto source = sceneSourceOf(host_, node, s.scene);
    juce::Array<juce::var> controls;
    for (const auto& c : s.controls) controls.add(controlJson(c, unitsNow(c, source, host_, node)));
    return object({{"scene", s.scene.empty() ? juce::String("built-in") : juce::String(s.scene)},
                   {"controls", controls},
                   {"how", "set_param, automate and clear_automation take these names and values in these units; "
                           "an xy or colour control is set part by part, as name.x or name.r"}});
}

void ToolRunner::adoptSceneOf(const std::string& node) {
    for (const auto& s : scenesOfNode(host_, node))
        adoptSceneControls(host_, node, s.controls, sceneSourceOf(host_, node, s.scene), s.scene);
}

std::optional<juce::String> ToolRunner::setSceneControl(const std::string& node, const juce::String& asked, double value) {
    const auto scenes = scenesOfNode(host_, node);
    if (scenes.empty()) return std::nullopt;
    const auto& cls = host_.model().byName(node)->classRaw;
    const auto target = findControl(scenes.front().controls, asked);
    if (target.control == nullptr) return unknownSceneControl(cls, scenes.front(), asked);
    const auto stored = storedFor(*target.control, target.part, value);
    if (stored.error.isNotEmpty()) return stored.error;
    host_.pushUndo();
    adoptSceneOf(node);
    host_.setParam(node, stored.param, stored.unit);
    edited_ = true;
    return "set " + asked + " to " + juce::String(value);
}

ToolRunner::LaneTarget ToolRunner::laneTarget(const std::string& node, const juce::String& asked) {
    const auto& cm = *host_.model().byName(node);
    if (auto param = paramOf(node, asked); !param.empty()) return {param, {}, false, {}};
    const auto scenes = scenesOfNode(host_, node);
    if (scenes.empty()) return {{}, {}, false, unknownParam(cm.classRaw, juce::String(cm.displayClass), asked)};
    const auto target = findControl(scenes.front().controls, asked);
    if (target.control == nullptr) return {{}, {}, false, unknownSceneControl(cm.classRaw, scenes.front(), asked)};
    const auto control = *target.control;
    const int part = target.part;
    const auto probe = storedFor(control, part, control.lo);
    if (probe.error.isNotEmpty()) return {{}, {}, false, probe.error};
    return {probe.param, [control, part](double v) { return storedFor(control, part, v).unit; }, true, {}};
}

}
