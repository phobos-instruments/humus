// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/api/ToolRunner.h"

#include <set>
#include <string>
#include <vector>

#include "gui/api/CordWalk.h"

namespace hum {

std::set<std::string> ToolRunner::boxes() const {
    std::set<std::string> names;
    for (const auto& cm : host_.model().organisms) names.insert(cm.name);
    return names;
}

juce::String ToolRunner::outputName() const {
    const auto master = masterNode();
    return juce::String(master.empty() ? classWithRole(role::kMasterOut) : master);
}

juce::StringArray ToolRunner::unheardSince(const std::set<std::string>& before) const {
    const auto& model = host_.model();
    const auto heard = cordwalk::leadingTo(model.connections, masterNode());
    std::set<std::string> working;
    for (const auto& c : model.midiConnections) working.insert(c.src);
    for (const auto& c : model.videoConnections) working.insert(c.src);
    for (const auto& r : host_.controlRoutes()) working.insert(r.source);
    juce::StringArray out;
    for (const auto& cm : model.organisms)
        if (before.count(cm.name) == 0 && heard.count(cm.name) == 0 && working.count(cm.name) == 0 && host_.outletsOf(cm.name) > 0)
            out.add(juce::String(cm.name));
    return out;
}

}
