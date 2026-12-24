// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/api/ToolRunner.h"

#include <cmath>
#include <string>
#include <utility>
#include <vector>

#include <juce_core/juce_core.h>

#include "core/graph/ModControl.h"
#include "core/params/ParamSchema.h"

namespace hum {

namespace {

std::vector<std::string> controlOutputsOf(AssistantHost& host, const std::string& src) {
    std::vector<std::string> out;
    for (const auto& [source, value] : host.mod().availableSources())
        if (source == src && !isParamSource(value)) out.push_back(value);
    return out;
}

juce::String listed(const std::vector<std::string>& names) {
    juce::StringArray all;
    for (const auto& n : names) all.add(n);
    return all.joinIntoString(", ");
}

std::pair<double, double> paramBounds(const std::string& cls, const std::string& param) {
    for (const auto& d : schemaFor(cls))
        if (d.name == param && !d.isText && d.max > d.min) return {d.min, d.max};
    return {0.0, 1.0};
}

bool routeExists(AssistantHost& host, const std::string& src, const std::string& output, const std::string& dst,
                 const std::string& param) {
    for (const auto& r : host.controlRoutes())
        if (r.source == src && r.output == output && r.target == dst && r.param == param) return true;
    return false;
}

}

juce::String ToolRunner::controlCordTool(const ToolCall& c) {
    const auto& in = c.input;
    const std::string src = in["src"].toString().toStdString(), dst = in["dst"].toString().toStdString();
    if ((bool) in["midi"] || (bool) in["video"])
        return "error: a cord with `param` is a control cord - leave out `midi` and `video`";
    if (src == dst) return "error: a box cannot drive its own parameters - cord a modulator from another box";
    const auto* target = host_.model().byName(dst);
    const std::string param = paramOf(dst, in["param"].toString());
    if (param.empty()) return unknownParam(target->classRaw, juce::String(target->displayClass), in["param"].toString());
    const auto outputs = controlOutputsOf(host_, src);
    if (outputs.empty())
        return "error: " + juce::String(src) + " sends no control values - a modulator such as an LFO, a Follower, "
               "an RNG or Hands does";
    std::string output = outputs.front();
    if (in.hasProperty("output")) {
        output.clear();
        for (const auto& o : outputs)
            if (juce::String(o).equalsIgnoreCase(in["output"].toString())) output = o;
        if (output.empty())
            return "error: " + juce::String(src) + " has no control output '" + in["output"].toString()
                   + "' - its outputs are: " + listed(outputs);
    }
    if (c.name == "disconnect") {
        if (!routeExists(host_, src, output, dst, param))
            return "error: " + juce::String(src) + " " + juce::String(output) + " does not drive " + juce::String(dst)
                   + " " + juce::String(param) + " - list_patch gives the control_connections";
        host_.pushUndo();
        edited_ = true;
        host_.mod().clearRoute(src, output, dst, param);
        return "disconnected";
    }
    const auto [lo, hi] = paramBounds(target->classRaw, param);
    double from = lo, to = hi;
    if (in.hasProperty("range")) {
        const auto* r = in["range"].getArray();
        if (r == nullptr || r->size() != 2 || !std::isfinite((double) (*r)[0]) || !std::isfinite((double) (*r)[1]))
            return "error: `range` is two numbers in the parameter's own units, such as [300, 3000]";
        from = juce::jlimit(lo, hi, (double) (*r)[0]);
        to = juce::jlimit(lo, hi, (double) (*r)[1]);
    }
    host_.pushUndo();
    edited_ = true;
    host_.mod().mapRoute(src, output, dst, param, from, to);
    if (!routeExists(host_, src, output, dst, param)) return "error: Humus refused that control cord";
    return "connected: " + juce::String(src) + " " + juce::String(output) + " drives " + juce::String(dst) + " "
           + juce::String(param) + " from " + juce::String(from) + " to " + juce::String(to);
}

}
