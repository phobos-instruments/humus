// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include <string>
#include <vector>

#include "gui/api/ToolInput.h"
#include "gui/api/ToolRunner.h"
#include "hum/Registry.h"

namespace hum {

namespace {

bool known(const std::string& cls) { return Registry::instance().isKnown(cls); }

std::string optionText(const juce::var& v) {
    if (v.isInt() || v.isInt64() || v.isDouble()) return juce::String((int) v).toStdString();
    return v.toString().trim().toStdString();
}

juce::String sizesLine(const std::string& cls) {
    juce::StringArray parts;
    for (const auto& c : sizes::choicesFor(cls, known))
        parts.add(juce::String(c.name) + " " + juce::String(c.current));
    return parts.joinIntoString(", ");
}

}

juce::var ToolRunner::sizesJson(const std::string& cls) {
    const auto choices = sizes::choicesFor(cls, known);
    if (choices.empty()) return {};
    juce::Array<juce::var> out;
    for (const auto& c : choices) {
        auto* one = new juce::DynamicObject();
        one->setProperty("name", juce::String(c.name));
        one->setProperty("current", juce::String(c.current));
        juce::Array<juce::var> options;
        for (const auto& o : c.options) options.add(juce::String(o));
        one->setProperty("options", options);
        out.add(juce::var(one));
    }
    return out;
}

sizes::Outcome ToolRunner::sizedClass(const std::string& cls, const juce::var& asked) {
    auto* fields = asked.getDynamicObject();
    if (fields == nullptr) return {{}, "sizes is an object of size names and choices, such as {\"Inputs\": 3}"};
    std::vector<sizes::Pick> picks;
    for (const auto& [name, value] : fields->getProperties())
        picks.push_back({name.toString().toStdString(), optionText(value)});
    return sizes::withSizes(cls, picks, known);
}

juce::String ToolRunner::resizeTool(const juce::var& in) {
    const auto name = in["name"].toString().toStdString();
    const auto* cm = host_.model().byName(name);
    if (cm == nullptr) return unknownNode(in["name"]);
    const std::string before = cm->classRaw;
    const auto sized = sizedClass(before, in["sizes"]);
    if (!sized.error.empty()) return "error: " + juce::String(sized.error);
    if (sized.cls == before) return "'" + juce::String(name) + "' is already " + sizesLine(before);
    const auto renamed = host_.replaceOrganism(name, sized.cls);
    if (renamed.empty()) return "error: could not resize";
    edited_ = true;
    return "resized '" + juce::String(renamed) + "' to " + sizesLine(sized.cls) + ": "
           + juce::String(host_.inletsOf(renamed)) + " audio inputs and " + juce::String(host_.outletsOf(renamed))
           + " audio outputs; cords and settings that still fit are kept";
}

}
