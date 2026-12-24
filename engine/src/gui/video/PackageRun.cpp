// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/video/PackageRun.h"

#include <cstddef>

namespace hum {

namespace {

void pushValue(visual::Step& s, const std::string& name, const SceneScript::Value& value) {
    visual::UniformValue u;
    juce::String(name).copyToUTF8(u.name, sizeof(u.name));
    u.comps = value.comps;
    for (int i = 0; i < 4; ++i) u.v[i] = value.v[(std::size_t) i];
    s.extra.push_back(u);
}

SceneScript::Value single(float v) { return {{v, 0.0f, 0.0f, 0.0f}, 1}; }

}

void PackageRun::reset(std::shared_ptr<SceneScript> script, const std::vector<ssf::Control>& controls,
                       std::vector<ssf::Transition> transitions) {
    script_ = std::move(script);
    transitions_ = std::move(transitions);
    scriptValues_.clear();
    controls_.clear();
    hits_ = {};
    for (const auto& c : controls) {
        SceneScript::Value v;
        v.comps = c.comps;
        for (int i = 0; i < 4; ++i) v.v[(std::size_t) i] = c.def[i];
        controls_[c.name.toStdString()] = v;
    }
}

void PackageRun::moveControl(const std::string& name, const std::array<float, 4>& value) {
    if (auto known = controls_.find(name); known != controls_.end()) known->second.v = value;
}

void PackageRun::runScript(std::map<std::string, SceneScript::Value> inputs, float dt) {
    for (const auto& [name, value] : controls_) inputs[name] = value;
    const auto frame = script_->frame(inputs, dt);
    for (const auto& [name, value] : frame.controls)
        if (auto known = controls_.find(name); known != controls_.end()) {
            const int comps = known->second.comps;
            known->second = value;
            known->second.comps = comps;
        }
    for (const auto& [name, value] : frame.uniforms) scriptValues_[name] = value;
}

bool PackageRun::fill(visual::Step& s, float dt) {
    std::map<std::string, SceneScript::Value> inputs;
    for (const auto& [name, value] : packageInputs(s, hits_, dt)) {
        pushValue(s, name, single(value));
        inputs[name] = single(value);
    }
    for (const auto& t : transitions_) pushValue(s, t.name, single(ssf::transitionValue(t, s.beat, s.bpm)));
    inputs["TIME"] = single(s.time);
    const bool wasRunning = script_ != nullptr && script_->running();
    if (wasRunning) runScript(std::move(inputs), dt);
    for (const auto& [name, value] : controls_) pushValue(s, name, value);
    for (const auto& [name, value] : scriptValues_)
        if (controls_.count(name) == 0) pushValue(s, name, value);
    return wasRunning && !script_->running();
}

}
