// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/sheet/SegmentedChoice.h"

#include <cstddef>
#include <utility>

#include "gui/style/Colours.h"
#include "gui/style/LookAndFeel.h"

namespace hum {

namespace {

constexpr float kCorner = 6.0f;
constexpr float kFont = 13.0f;
constexpr int kInset = 3;
constexpr int kPad = 12;

juce::Font font() { return juce::FontOptions(kFont); }

}

class SegmentedChoice::Segment : public juce::Button {
public:
    explicit Segment(const juce::String& text) : juce::Button(text) {
        setButtonText(text);
        setClickingTogglesState(false);
    }

    void paintButton(juce::Graphics& g, bool over, bool) override {
        const auto r = getLocalBounds().toFloat().reduced(0.5f);
        if (getToggleState()) {
            g.setColour(Palette::panelLight.brighter(0.10f));
            g.fillRoundedRectangle(r, kCorner - 2.0f);
            g.setColour(Palette::border.brighter(0.15f));
            g.drawRoundedRectangle(r, kCorner - 2.0f, 1.0f);
        }
        if (hasKeyboardFocus(false)) {
            g.setColour(Palette::accentDim);
            g.drawRoundedRectangle(r, kCorner - 2.0f, 1.2f);
        }
        const auto ink = getToggleState() || over ? Palette::text : Palette::textDim;
        g.setColour(isEnabled() ? ink : ink.withAlpha(alpha::mid));
        g.setFont(font());
        g.drawText(getButtonText(), getLocalBounds(), juce::Justification::centred, true);
    }
};

bool SegmentedChoice::suits(const juce::StringArray& titles, int width) {
    if (titles.size() < 2 || titles.size() > kMost) return false;
    const float each = (float) (width - 2 * kInset) / (float) titles.size() - 2.0f * (float) kPad;
    for (const auto& title : titles)
        if (juce::GlyphArrangement::getStringWidth(font(), title) > each) return false;
    return true;
}

SegmentedChoice::SegmentedChoice(const juce::StringArray& titles) {
    for (const auto& title : titles) {
        auto s = std::make_unique<Segment>(title);
        s->onClick = [this, i = (int) segments_.size()] {
            if (onPick) onPick(i);
        };
        addAndMakeVisible(*s);
        segments_.push_back(std::move(s));
    }
}

SegmentedChoice::~SegmentedChoice() = default;

void SegmentedChoice::setChosen(int index) {
    for (std::size_t i = 0; i < segments_.size(); ++i) segments_[i]->setToggleState((int) i == index, juce::dontSendNotification);
}

int SegmentedChoice::chosen() const {
    for (std::size_t i = 0; i < segments_.size(); ++i)
        if (segments_[i]->getToggleState()) return (int) i;
    return -1;
}

void SegmentedChoice::paint(juce::Graphics& g) {
    const auto r = getLocalBounds().toFloat().reduced(0.5f);
    g.setColour(Palette::background);
    g.fillRoundedRectangle(r, kCorner);
    g.setColour(Palette::border);
    g.drawRoundedRectangle(r, kCorner, 1.0f);
}

void SegmentedChoice::resized() {
    auto r = getLocalBounds().reduced(kInset);
    const int n = (int) segments_.size();
    for (int i = 0; i < n; ++i) segments_[(std::size_t) i]->setBounds(r.removeFromLeft(r.getWidth() / (n - i)));
}

}
