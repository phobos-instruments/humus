// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/api/DescribeOptions.h"

#include <cstddef>

#include "gui/editor/BrickBindings.h"
#include "gui/editor/ChoiceModel.h"
#include "gui/editor/LayoutFor.h"
#include "hum/Meter.h"

namespace hum::describeoptions {

namespace {

bool listsChoices(LayoutSpec::ControlType type) {
    return choice::handles(type) || type == LayoutSpec::ControlType::RotarySwitch;
}

void addMeterOptions(const LayoutSpec& spec, std::map<std::string, juce::var>& found) {
    for (const auto& c : spec.controls)
        for (const auto& declared : brickBindings(c.type)) {
            if (declared.key != bind::kMeter) continue;
            const auto param = boundParam(spec, c, bind::kMeter);
            if (param.empty() || found.count(param) != 0) continue;
            auto* names = new juce::DynamicObject();
            names->setProperty("0", "Song");
            for (int i = 0; i < meter::kChoiceCount; ++i)
                names->setProperty(juce::String(i + 1), juce::String(meterText(meter::kChoices[i])));
            found[param] = juce::var(names);
        }
}

}

std::map<std::string, juce::var> of(const std::string& cls) {
    std::map<std::string, juce::var> found;
    const auto spec = layoutSpecFor(cls);
    for (const auto& c : spec.controls) {
        if (!listsChoices(c.type) || c.param.empty() || c.options.empty() || found.count(c.param) != 0) continue;
        const auto setup = choice::setupFor(c, cls);
        if (setup.idsAreValues) continue;
        auto* names = new juce::DynamicObject();
        for (int i = 0; i < (int) setup.options.size(); ++i)
            names->setProperty(juce::String(choice::valueForIndex(setup, i)), juce::String(setup.options[(std::size_t) i].name));
        found[c.param] = juce::var(names);
    }
    addMeterOptions(spec, found);
    return found;
}

}
