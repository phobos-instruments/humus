// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <functional>

#include <juce_gui_basics/juce_gui_basics.h>

#include "gui/style/Colours.h"
#include "gui/style/Contrast.h"
#include "gui/style/LookAndFeel.h"

namespace hum {

class SheetSwitch : public juce::ToggleButton {
public:
    static constexpr float kW = 34.0f;
    static constexpr float kH = 18.0f;
    static constexpr float kKnobInset = 3.0f;

    SheetSwitch() { setMouseCursor(juce::MouseCursor::PointingHandCursor); }

    std::function<void(bool on)> onFlipped;

    void buttonStateChanged() override {
        if (getToggleState() == shown_) return;
        shown_ = getToggleState();
        if (onFlipped) onFlipped(shown_);
    }

    void paintButton(juce::Graphics& g, bool over, bool) override {
        const auto pill = juce::Rectangle<float>(kW, kH).withCentre(getLocalBounds().toFloat().getCentre());
        const bool on = getToggleState();
        const float fade = isEnabled() ? 1.0f : alpha::dim;
        const auto ground = on ? Palette::accent : Palette::panelLight;
        g.setColour(ground.withMultipliedAlpha(fade));
        g.fillRoundedRectangle(pill, kH * 0.5f);
        const bool lit = isEnabled() && (over || hasKeyboardFocus(false));
        g.setColour((lit ? Palette::textDim : Palette::border).withMultipliedAlpha(fade));
        g.drawRoundedRectangle(pill.reduced(0.5f), kH * 0.5f, 1.0f);
        const float knob = kH - 2.0f * kKnobInset;
        const float x = on ? pill.getRight() - kKnobInset - knob : pill.getX() + kKnobInset;
        const auto face = on ? contrast::readable(ground, Palette::background, Palette::text) : Palette::textDim;
        g.setColour(face.withMultipliedAlpha(fade));
        g.fillEllipse(x, pill.getY() + kKnobInset, knob, knob);
    }

private:
    bool shown_ = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SheetSwitch)
};

}
