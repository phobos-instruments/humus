// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <string>

#include <juce_gui_basics/juce_gui_basics.h>

namespace hum {

struct Strands {
    juce::int64 seed = 0;
    juce::Colour ink;
    float startsAt = 0.0f;
    bool fadesIn = false;

    static juce::int64 seedOf(const std::string& id) { return juce::String(id).hashCode64(); }

    void paint(juce::Graphics& g, juce::Rectangle<int> area) const;
};

}
