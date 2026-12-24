// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <cstddef>
#include <functional>
#include <map>
#include <string>
#include <vector>

#include <juce_core/juce_core.h>

#include "core/video/SceneControls.h"
#include "gui/video/PackageRun.h"
#include "gui/video/VisualPlan.h"

namespace hum {

class SceneControlFeed {
public:
    using ParamValue = std::function<double(const std::string&)>;

    void reset(std::vector<scenecontrols::Control> controls) {
        controls_ = std::move(controls);
        presses_.clear();
        down_.clear();
        pushed_.clear();
    }

    const std::vector<scenecontrols::Control>& controls() const { return controls_; }

    void fill(visual::Step& s, PackageRun* package, scenecontrols::Source source, const ParamValue& read) {
        using namespace scenecontrols;
        for (const auto& c : controls_) {
            if (!c.param.empty()) continue;
            const auto units = unitsFrom(c, source, read);
            const bool down = units[0] >= 0.5;
            if (c.kind == Kind::Counter && down && !down_[c.name]) ++presses_[c.name];
            down_[c.name] = down;
            const auto u = valueOf(c, units.data(), presses_[c.name]);
            const auto was = pushed_.find(c.name);
            const bool moved = was == pushed_.end() || was->second.v != u.v;
            pushed_[c.name] = u;
            if (package != nullptr && package->owns(c.name)) {
                if (moved) package->moveControl(c.name, u.v);
                continue;
            }
            visual::UniformValue out;
            juce::String(c.name).copyToUTF8(out.name, sizeof(out.name));
            out.comps = u.comps;
            out.isInt = u.whole;
            for (std::size_t i = 0; i < 4; ++i) out.v[i] = u.v[i];
            s.extra.push_back(out);
        }
    }

private:
    std::vector<scenecontrols::Control> controls_;
    std::map<std::string, int> presses_;
    std::map<std::string, bool> down_;
    std::map<std::string, scenecontrols::Uniform> pushed_;
};

}
