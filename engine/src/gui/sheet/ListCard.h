// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <string>
#include <utility>
#include <vector>

#include <juce_gui_basics/juce_gui_basics.h>

#include "gui/sheet/SheetSwitch.h"

namespace hum {

class ListCard : public juce::Component {
public:
    enum class Tone { None, Quiet, Good, Warn };

    static constexpr int kGap = 10;
    static constexpr int kActionH = 26;

    explicit ListCard(const std::string& id);

    SheetSwitch& power() { return power_; }
    const SheetSwitch& power() const { return power_; }

    void setHeading(const juce::String& title, const juce::String& aside);
    void setState(const juce::String& words, Tone tone);
    void setAbout(const juce::String& about);
    void addAction(juce::Component& action, int width);

    juce::String stateWords() const { return state_.getText(); }
    Tone tone() const { return tone_; }
    const juce::String& titleForTest() const { return title_; }
    const juce::String& asideForTest() const { return aside_; }
    int heightFor(int width) const;
    bool showsAllForTest() const;

    void paint(juce::Graphics& g) override;
    void resized() override;

private:
    struct Measured {
        int width = -1, state = 0, about = 0;
    };

    juce::Rectangle<int> card() const { return getLocalBounds().withTrimmedBottom(kGap); }
    int textWidth(int width) const;
    int indent() const;
    const Measured& measure(int width) const;
    void textChanged();
    void paintTile(juce::Graphics& g) const;
    void paintHeading(juce::Graphics& g) const;

    juce::int64 seed_;
    juce::String title_, aside_;
    Tone tone_ = Tone::None;
    SheetSwitch power_;
    juce::Label state_, about_;
    std::vector<std::pair<juce::Component*, int>> actions_;
    juce::Rectangle<int> tile_, heading_;
    mutable Measured measured_;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ListCard)
};

}
