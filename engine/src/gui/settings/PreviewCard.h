// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <functional>

#include <juce_gui_basics/juce_gui_basics.h>

#include "gui/style/Colours.h"
#include "gui/style/LookAndFeel.h"

namespace hum {

class PreviewCard : public juce::Component {
public:
    bool selected = false;
    std::function<void()> onSelect;

    void mouseDown(const juce::MouseEvent&) override {
        if (onSelect) onSelect();
    }

    void paint(juce::Graphics& g) override {
        auto r = getLocalBounds().toFloat().reduced(1.5f);
        g.setColour(Palette::panel);
        g.fillRoundedRectangle(r, 8.0f);
        g.setColour(selected ? Palette::accent : Palette::border);
        g.drawRoundedRectangle(r, 8.0f, selected ? 2.0f : 1.0f);

        auto area = getLocalBounds().reduced(12);
        auto caption = area.removeFromBottom(34);
        drawMock(g, area.toFloat().reduced(4.0f));

        g.setColour(Palette::text);
        g.setFont(juce::FontOptions(13.0f, juce::Font::bold));
        g.drawText(title(), caption.removeFromTop(17), juce::Justification::centredLeft);
        g.setColour(Palette::textDim);
        g.setFont(juce::FontOptions(11.0f));
        g.drawText(about(), caption, juce::Justification::centredLeft);
    }

protected:
    virtual juce::String title() const = 0;
    virtual juce::String about() const = 0;
    virtual void drawMock(juce::Graphics& g, juce::Rectangle<float> area) = 0;
};

}
