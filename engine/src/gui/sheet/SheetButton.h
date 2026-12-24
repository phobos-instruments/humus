// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <juce_gui_basics/juce_gui_basics.h>

#include "gui/style/Colours.h"
#include "gui/style/Contrast.h"
#include "gui/style/LookAndFeel.h"

namespace hum {

class SheetButton : public juce::TextButton {
public:
    enum class Weight { Framed, Quiet, Lead };

    static constexpr float kCorner = 5.0f;
    static constexpr float kFont = 12.5f;
    static constexpr int kPad = 10;

    explicit SheetButton(const juce::String& text, Weight weight = Weight::Framed) : juce::TextButton(text), weight_(weight) {
        setMouseCursor(juce::MouseCursor::PointingHandCursor);
    }

    int bestWidth() const {
        return juce::roundToInt(juce::GlyphArrangement::getStringWidth(font(), getButtonText())) + 2 * kPad;
    }

    void paintButton(juce::Graphics& g, bool over, bool down) override {
        const auto r = getLocalBounds().toFloat().reduced(0.5f);
        const bool lit = isEnabled() && (over || down || hasKeyboardFocus(false));
        if (weight_ == Weight::Lead && isEnabled()) {
            const auto ground = down ? Palette::accent.darker(0.15f) : lit ? Palette::accent.brighter(0.10f) : Palette::accent;
            g.setColour(ground);
            g.fillRoundedRectangle(r, kCorner);
            g.setColour(contrast::readable(ground, Palette::background, Palette::text));
            g.setFont(font().boldened());
            g.drawText(getButtonText(), getLocalBounds(), juce::Justification::centred, true);
            return;
        }
        if (weight_ != Weight::Quiet || lit) {
            g.setColour(down ? Palette::panel : lit ? Palette::panelLight.brighter(0.08f) : Palette::panelLight);
            g.fillRoundedRectangle(r, kCorner);
        }
        if (weight_ != Weight::Quiet) {
            g.setColour(lit ? Palette::textDim : Palette::border);
            g.drawRoundedRectangle(r, kCorner, 1.0f);
        }
        g.setColour(!isEnabled()                       ? Palette::textDim.withAlpha(alpha::mid)
                    : lit || weight_ != Weight::Quiet ? Palette::text
                                                       : Palette::textDim);
        g.setFont(font());
        g.drawText(getButtonText(), getLocalBounds(), juce::Justification::centred, true);
    }

private:
    static juce::Font font() { return juce::FontOptions(kFont); }

    Weight weight_;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SheetButton)
};

class SheetTick : public juce::ToggleButton {
public:
    static constexpr float kBox = 16.0f;
    static constexpr float kFont = 13.5f;
    static constexpr int kTextX = 24;

    using juce::ToggleButton::ToggleButton;

    void paintButton(juce::Graphics& g, bool over, bool down) override {
        getLookAndFeel().drawTickBox(g, *this, 0.0f, ((float) getHeight() - kBox) * 0.5f, kBox, kBox, getToggleState(), isEnabled(), over, down);
        g.setColour(isEnabled() ? Palette::text : Palette::textDim);
        g.setFont(juce::FontOptions(kFont));
        g.drawText(getButtonText(), getLocalBounds().withTrimmedLeft(kTextX), juce::Justification::centredLeft, true);
    }

private:
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SheetTick)
};

}
