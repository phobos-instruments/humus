// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <juce_gui_basics/juce_gui_basics.h>

#include "gui/style/Colours.h"
#include "gui/style/LookAndFeel.h"

namespace hum {

class FoldHeader : public juce::Button {
public:
    static constexpr float kTitleFont = 13.5f;
    static constexpr float kWordsFont = 11.5f;
    static constexpr int kChevronW = 18;

    explicit FoldHeader(const juce::String& title) : juce::Button(title), title_(title) {
        setMouseCursor(juce::MouseCursor::PointingHandCursor);
    }

    void show(bool open, const juce::String& words, bool warns) {
        open_ = open;
        words_ = words;
        warns_ = warns;
        setTitle(title_ + ", " + words_);
        repaint();
    }
    bool open() const { return open_; }
    const juce::String& wordsForTest() const { return words_; }

    void paintButton(juce::Graphics& g, bool over, bool) override {
        const bool lit = over || hasKeyboardFocus(false);
        auto r = getLocalBounds();
        const auto c = r.removeFromLeft(kChevronW).toFloat().withTrimmedRight(6.0f).getCentre();
        juce::Path v;
        v.startNewSubPath(-2.2f, -4.2f);
        v.lineTo(2.2f, 0.0f);
        v.lineTo(-2.2f, 4.2f);
        v.applyTransform(juce::AffineTransform::rotation(open_ ? juce::MathConstants<float>::halfPi : 0.0f).translated(c));
        g.setColour(lit ? Palette::text : Palette::textDim);
        g.strokePath(v, juce::PathStrokeType(1.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour(Palette::text);
        g.setFont(juce::FontOptions(kTitleFont));
        g.drawText(title_, r.removeFromLeft(r.getWidth() / 3), juce::Justification::centredLeft, true);
        g.setColour(warns_ ? Palette::warnAmber() : Palette::textDim);
        g.setFont(juce::FontOptions(kWordsFont));
        g.drawText(words_, r, juce::Justification::centredRight, true);
    }

private:
    juce::String title_, words_;
    bool open_ = false, warns_ = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(FoldHeader)
};

}
