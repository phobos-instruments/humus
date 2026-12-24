// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/api/ToolRunner.h"

#include <cstddef>
#include <optional>
#include <string>
#include <vector>

#include "gui/api/ToolInput.h"
#include "gui/host/EngineHostPresets.h"
#include "gui/properties/PresetStack.h"

namespace hum {

namespace {

using presets::Entry;
using presets::Source;
using toolinput::object;
using toolinput::wrong;

constexpr int kMostNamedInError = 24;

juce::String sourceName(Source s) {
    switch (s) {
        case Source::Shipped: return "shipped";
        case Source::Library: return "library";
        case Source::Patch: return "patch";
    }
    return "patch";
}

std::optional<Source> sourceNamed(const juce::String& s) {
    for (const auto src : {Source::Shipped, Source::Library, Source::Patch})
        if (s.equalsIgnoreCase(sourceName(src))) return src;
    return std::nullopt;
}

juce::String listed(const Entry& e) { return e.group.empty() ? juce::String(e.name) : juce::String(e.name) + " [" + juce::String(e.group) + "]"; }

juce::String namesOf(const std::vector<Entry>& all) {
    juce::StringArray names;
    for (const auto& e : all)
        if (names.size() < kMostNamedInError) names.addIfNotAlreadyThere(juce::String(e.name));
    return names.joinIntoString(", ") + (all.size() > (std::size_t) kMostNamedInError ? ", ..." : "");
}

}

juce::String ToolRunner::presetsTool(const juce::var& in) {
    const std::string node = in["name"].toString().toStdString();
    const auto* cm = host_.model().byName(node);
    if (cm == nullptr) return unknownNode(in["name"]);
    const auto all = presets::stack(cm);
    const auto current = host_.presets().current(node);
    juce::Array<juce::var> shipped, library, patch;
    for (const auto& e : all) (e.ref.source == Source::Shipped ? shipped : e.ref.source == Source::Library ? library : patch).add(listed(e));
    return toolinput::jsonText(object({{"box", juce::String(node)},
                                        {"current", current.valid() ? juce::var(juce::String(current.name)) : juce::var()},
                                        {"shipped", shipped},
                                        {"library", library},
                                        {"patch", patch}}));
}

juce::String ToolRunner::loadPresetTool(const juce::var& in) {
    const std::string node = in["name"].toString().toStdString();
    const auto* cm = host_.model().byName(node);
    if (cm == nullptr) return unknownNode(in["name"]);
    const auto all = presets::stack(cm);
    const auto wanted = in["preset"].toString().trim();
    if (wanted.isEmpty()) return wrong("preset", "must be the name of one of the box's presets (see presets)");
    const auto from = in.hasProperty("from") ? sourceNamed(in["from"].toString()) : std::nullopt;
    if (in.hasProperty("from") && !from) return wrong("from", "must be shipped, library or patch");
    const Entry* found = nullptr;
    for (const auto& e : all)
        if (juce::String(e.name).equalsIgnoreCase(wanted) && (!from || e.ref.source == *from)) {
            found = &e;
            if (e.ref.source == Source::Patch || from) break;
        }
    if (found == nullptr) {
        if (all.empty()) return juce::String("error: '") + juce::String(node) + "' has no presets";
        return juce::String("error: '") + juce::String(node) + "' has no preset '" + wanted + "'; it has: " + namesOf(all);
    }
    const auto ref = found->ref;
    const auto name = juce::String(found->name);
    host_.presets().recall(node, ref);
    edited_ = true;
    if (host_.model().byName(node) == nullptr)
        return "loaded '" + name + "' (" + sourceName(ref.source) + "); the box was resized to fit it and has a new name - call list_patch";
    return "loaded '" + name + "' (" + sourceName(ref.source) + ") on '" + juce::String(node) + "'";
}

}
