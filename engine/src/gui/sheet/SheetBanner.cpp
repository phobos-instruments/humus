// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/sheet/SheetBanner.h"

#include "gui/common/Localisation.h"
#include "gui/sheet/Strands.h"
#include "gui/sheet/WrappedText.h"
#include "gui/style/Colours.h"
#include "gui/style/LookAndFeel.h"

namespace hum {

namespace {

constexpr float kNameFont = 21.0f;
constexpr float kAboutFont = 12.5f;
constexpr float kMoodFont = 12.0f;
constexpr float kDot = 8.0f;
constexpr float kStrandsFrom = 0.40f;

}

SheetBanner::SheetBanner(const std::string& id, const juce::String& name, const juce::String& about)
    : seed_(Strands::seedOf(id)), name_(name) {
    about_.setText(about, juce::dontSendNotification);
    about_.setFont(juce::FontOptions(kAboutFont));
    about_.setBorderSize({});
    about_.setMinimumHorizontalScale(1.0f);
    about_.setJustificationType(juce::Justification::topLeft);
    about_.setColour(juce::Label::textColourId, Palette::textDim.interpolatedWith(Palette::text, alpha::muted));
    about_.setInterceptsMouseClicks(false, false);
    addAndMakeVisible(about_);
}

void SheetBanner::setMood(Mood mood) { setMood(mood, {}); }

void SheetBanner::setMood(Mood mood, const juce::String& words) {
    if (mood == mood_ && words == words_) return;
    mood_ = mood;
    words_ = words;
    repaint();
}

void SheetBanner::setAbout(const juce::String& about) {
    if (about == about_.getText()) return;
    about_.setText(about, juce::dontSendNotification);
}

juce::String SheetBanner::moodWords() const {
    if (words_.isNotEmpty()) return words_;
    switch (mood_) {
        case Mood::Unsaid: return {};
        case Mood::On: return tr("settings.switched-on", "Switched on");
        case Mood::Ready: return tr("integrations.ready", "Ready");
        case Mood::Trouble: return tr("settings.not-answering", "Not answering");
        case Mood::Needs: return tr("settings.needs-you", "Needs a setting");
        case Mood::Off: return tr("settings.switched-off", "Switched off");
    }
    return {};
}

juce::Colour SheetBanner::moodTint() const {
    if (mood_ == Mood::Needs || mood_ == Mood::Trouble) return Palette::warnAmber();
    return mood_ == Mood::Off ? Palette::textDim : Palette::accent;
}

int SheetBanner::heightFor(int width) const {
    const int about = about_.getText().isEmpty() ? 0 : wrappedHeight(about_, aboutWidth(width), kAboutLineH, kAboutLineH);
    return 2 * kPad - 4 + kNameH + about;
}

bool SheetBanner::showsAllForTest() const { return about_.getText().isEmpty() || showsAllOf(about_, kAboutLineH, kAboutLineH); }

void SheetBanner::paint(juce::Graphics& g) {
    g.setGradientFill(juce::ColourGradient(Palette::panelLight, 0.0f, 0.0f, Palette::panel, 0.0f, (float) getHeight(), false));
    g.fillAll();
    Strands{seed_, mood_ == Mood::Off ? Palette::textDim : Palette::accent, kStrandsFrom, true}.paint(g, getLocalBounds());
    g.setColour(Palette::border);
    g.fillRect(0, getHeight() - 1, getWidth(), 1);
    const auto name = juce::Font(juce::FontOptions(kNameFont).withStyle("Bold"));
    auto row = juce::Rectangle<int>(kPad, kPad - 6, getWidth() - 2 * kPad, kNameH);
    g.setFont(name);
    g.setColour(Palette::text);
    g.drawText(name_, row, juce::Justification::centredLeft, true);
    row.removeFromLeft(juce::roundToInt(juce::GlyphArrangement::getStringWidth(name, name_)) + 14);
    const auto words = moodWords();
    if (words.isEmpty()) return;
    g.setFont(juce::FontOptions(kMoodFont));
    g.setColour(moodTint());
    g.fillEllipse(juce::Rectangle<float>(kDot, kDot).withCentre({(float) row.getX() + kDot * 0.5f, (float) row.getCentreY() + 1.0f}));
    g.setColour(moodTint() == Palette::warnAmber() ? Palette::warnAmber() : Palette::text);
    g.drawText(words, row.withTrimmedLeft((int) kDot + 7).translated(0, 1), juce::Justification::centredLeft, true);
}

void SheetBanner::resized() {
    about_.setBounds(kPad, kPad - 4 + kNameH, aboutWidth(getWidth()), std::max(0, getHeight() - 2 * kPad + 4 - kNameH));
}

}
