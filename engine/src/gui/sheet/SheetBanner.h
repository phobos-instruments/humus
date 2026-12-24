// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <string>

#include <juce_gui_basics/juce_gui_basics.h>

namespace hum {

class SheetBanner : public juce::Component {
public:
    enum class Mood { Unsaid, On, Ready, Needs, Trouble, Off };

    static constexpr int kPad = 20;

    SheetBanner(const std::string& id, const juce::String& name, const juce::String& about);

    void setMood(Mood mood);
    void setMood(Mood mood, const juce::String& words);
    void setAbout(const juce::String& about);
    Mood mood() const { return mood_; }
    juce::String moodWordsForTest() const { return moodWords(); }
    juce::String aboutForTest() const { return about_.getText(); }
    int heightFor(int width) const;
    static int heightWith(int aboutLines) { return 2 * kPad - 4 + kNameH + aboutLines * kAboutLineH; }
    bool showsAllForTest() const;

    void paint(juce::Graphics& g) override;
    void resized() override;

private:
    static constexpr int kNameH = 28;
    static constexpr int kAboutLineH = 17;

    static int aboutWidth(int width) { return juce::roundToInt((float) (width - 2 * kPad) * 0.72f); }
    juce::String moodWords() const;
    juce::Colour moodTint() const;

    juce::int64 seed_;
    juce::String name_;
    juce::Label about_;
    juce::String words_;
    Mood mood_ = Mood::Unsaid;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SheetBanner)
};

}
