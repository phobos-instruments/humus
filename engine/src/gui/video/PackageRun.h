// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <array>
#include <map>
#include <memory>
#include <string>
#include <vector>

#include "core/video/SsfShim.h"
#include "gui/video/PackageInputs.h"
#include "gui/video/SceneScript.h"
#include "gui/video/VisualPlan.h"

namespace hum {

class PackageRun {
public:
    void reset(std::shared_ptr<SceneScript> script, const std::vector<ssf::Control>& controls,
               std::vector<ssf::Transition> transitions);
    bool fill(visual::Step& s, float dt);
    bool owns(const std::string& name) const { return controls_.count(name) > 0; }
    void moveControl(const std::string& name, const std::array<float, 4>& value);
    juce::String scriptError() const { return script_ != nullptr ? script_->error() : juce::String(); }

private:
    void runScript(std::map<std::string, SceneScript::Value> inputs, float dt);

    std::shared_ptr<SceneScript> script_;
    std::vector<ssf::Transition> transitions_;
    std::map<std::string, SceneScript::Value> controls_, scriptValues_;
    PackageHits hits_;
};

}
