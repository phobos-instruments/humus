// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/api/ControlRoutesJson.h"

#include "gui/api/ToolInput.h"

namespace hum::controlroutes {

namespace {

using toolinput::object;

juce::var rangeOf(const AssistantHost::ControlRoute& r) { return juce::Array<juce::var>{r.min, r.max}; }

}

juce::var connectionsJson(AssistantHost& host) {
    juce::Array<juce::var> routes;
    for (const auto& r : host.controlRoutes())
        routes.add(object({{"src", juce::String(r.source)},
                           {"output", juce::String(r.output)},
                           {"dst", juce::String(r.target)},
                           {"param", juce::String(r.param)},
                           {"range", rangeOf(r)}}));
    return routes;
}

void addTo(juce::DynamicObject& root, AssistantHost& host, const std::string& node) {
    juce::Array<juce::var> outputs, drives, drivenBy;
    for (const auto& name : host.controlOutputNames(node)) outputs.add(juce::String(name));
    for (const auto& r : host.controlRoutes()) {
        if (r.source == node)
            drives.add(object({{"output", juce::String(r.output)}, {"dst", juce::String(r.target)},
                               {"param", juce::String(r.param)}, {"range", rangeOf(r)}}));
        if (r.target == node)
            drivenBy.add(object({{"src", juce::String(r.source)}, {"output", juce::String(r.output)},
                                 {"param", juce::String(r.param)}, {"range", rangeOf(r)}}));
    }
    if (!outputs.isEmpty()) {
        root.setProperty("control_outputs", outputs);
        root.setProperty("drives", drives);
    }
    if (!drivenBy.isEmpty()) root.setProperty("driven_by", drivenBy);
}

}
