// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/sheet/ListCard.h"

#include <algorithm>

#include "gui/sheet/Strands.h"
#include "gui/sheet/WrappedText.h"
#include "gui/style/Colours.h"
#include "gui/style/LookAndFeel.h"

namespace hum {

namespace {

constexpr int kPad = 14;
constexpr int kTile = 40;
constexpr int kTileGap = 14;
constexpr int kHeadH = 26;
constexpr int kLineH = 17;
constexpr int kMoreLineH = 14;
constexpr int kStateGap = 2;
constexpr int kSwitchW = 42;
constexpr int kActionGap = 6;
constexpr int kAsideGap = 10;
constexpr float kTitleFont = 15.0f;
constexpr float kAsideFont = 12.0f;
constexpr float kTextFont = 12.0f;
constexpr float kDot = 7.0f;
constexpr float kDotGap = 7.0f;
constexpr float kCorner = 8.0f;
constexpr float kTileCorner = 8.0f;
constexpr juce::int64 kFlipAcross = 1 << 3;
constexpr juce::int64 kFlipDown = 1 << 5;

void styleText(juce::Label& l) {
    l.setFont(juce::FontOptions(kTextFont));
    l.setBorderSize({});
    l.setMinimumHorizontalScale(1.0f);
    l.setJustificationType(juce::Justification::topLeft);
    l.setInterceptsMouseClicks(false, false);
}

juce::Font titleFont() { return juce::FontOptions(kTitleFont).withStyle("Bold"); }

}

ListCard::ListCard(const std::string& id) : seed_(Strands::seedOf(id)) {
    power_.onFlipped = [this](bool) { repaint(tile_); };
    addAndMakeVisible(power_);
    styleText(state_);
    addAndMakeVisible(state_);
    styleText(about_);
    about_.setColour(juce::Label::textColourId, Palette::textDim.interpolatedWith(Palette::text, alpha::muted));
    addAndMakeVisible(about_);
}

void ListCard::setHeading(const juce::String& title, const juce::String& aside) {
    title_ = title;
    aside_ = aside;
    setTitle(title);
    repaint();
}

void ListCard::setState(const juce::String& words, Tone tone) {
    tone_ = tone;
    state_.setText(words, juce::dontSendNotification);
    state_.setTooltip(words);
    state_.setColour(juce::Label::textColourId, tone == Tone::Warn   ? Palette::warnAmber()
                                                : tone == Tone::Good ? Palette::text
                                                                     : Palette::textDim);
    textChanged();
}

void ListCard::setAbout(const juce::String& about) {
    about_.setText(about, juce::dontSendNotification);
    setDescription(about);
    textChanged();
}

void ListCard::addAction(juce::Component& action, int width) {
    actions_.emplace_back(&action, width);
    if (!getLocalBounds().isEmpty()) resized();
}

int ListCard::textWidth(int width) const { return std::max(1, width - 2 * kPad - kTile - kTileGap); }

int ListCard::indent() const { return tone_ == Tone::None ? 0 : juce::roundToInt(kDot + kDotGap); }

const ListCard::Measured& ListCard::measure(int width) const {
    if (measured_.width == width) return measured_;
    measured_.width = width;
    measured_.state = state_.getText().isEmpty() ? 0 : wrappedHeight(state_, textWidth(width) - indent(), kLineH, kMoreLineH);
    measured_.about = about_.getText().isEmpty() ? 0 : wrappedHeight(about_, textWidth(width), kLineH, kMoreLineH);
    return measured_;
}

void ListCard::textChanged() {
    measured_.width = -1;
    if (!getLocalBounds().isEmpty()) resized();
    repaint();
}

int ListCard::heightFor(int width) const {
    const auto& m = measure(width);
    const int body = kHeadH + m.state + (m.about > 0 ? kStateGap + m.about : 0);
    return 2 * kPad + std::max(kTile, body) + kGap;
}

bool ListCard::showsAllForTest() const {
    const int state = state_.getText().isEmpty() ? 0 : wrappedHeight(state_, state_.getWidth(), kLineH, kMoreLineH);
    const int about = about_.getText().isEmpty() ? 0 : wrappedHeight(about_, about_.getWidth(), kLineH, kMoreLineH);
    return state_.getHeight() >= state && about_.getHeight() >= about;
}

void ListCard::paintTile(juce::Graphics& g) const {
    const auto tile = tile_.toFloat();
    juce::Path shape;
    shape.addRoundedRectangle(tile, kTileCorner);
    {
        juce::Graphics::ScopedSaveState keep(g);
        g.reduceClipRegion(shape);
        g.setColour(Palette::background);
        g.fillRect(tile);
        const bool lit = !power_.isVisible() || power_.getToggleState();
        const float across = (seed_ & kFlipAcross) != 0 ? -1.0f : 1.0f, down = (seed_ & kFlipDown) != 0 ? -1.0f : 1.0f;
        g.addTransform(juce::AffineTransform::scale(across, down, tile.getCentreX(), tile.getCentreY()));
        Strands{seed_, lit ? Palette::accent : Palette::textDim, 0.0f, false}.paint(g, tile_);
    }
    g.setColour(Palette::border.withAlpha(alpha::dim));
    g.drawRoundedRectangle(tile.reduced(0.5f), kTileCorner, 1.0f);
}

void ListCard::paintHeading(juce::Graphics& g) const {
    auto row = heading_;
    g.setFont(titleFont());
    g.setColour(Palette::text);
    g.drawText(title_, row, juce::Justification::centredLeft, true);
    row.removeFromLeft(juce::roundToInt(juce::GlyphArrangement::getStringWidth(titleFont(), title_)) + kAsideGap);
    if (aside_.isEmpty() || row.getWidth() <= 0) return;
    g.setFont(juce::FontOptions(kAsideFont));
    g.setColour(Palette::textDim);
    g.drawText(aside_, row.translated(0, 1), juce::Justification::centredLeft, true);
}

void ListCard::paint(juce::Graphics& g) {
    g.setColour(Palette::panel);
    g.fillRoundedRectangle(card().toFloat(), kCorner);
    paintTile(g);
    paintHeading(g);
    if (tone_ == Tone::None || state_.getText().isEmpty()) return;
    const auto colour = tone_ == Tone::Warn ? Palette::warnAmber() : tone_ == Tone::Good ? Palette::accent : Palette::textDim;
    g.setColour(colour);
    const float x = (float) (state_.getX() - indent()), y = (float) state_.getY() + (float) kLineH * 0.5f;
    g.fillEllipse(juce::Rectangle<float>(kDot, kDot).withCentre({x + kDot * 0.5f, y - 1.0f}));
}

void ListCard::resized() {
    auto r = card().reduced(kPad);
    tile_ = r.removeFromLeft(kTile).withHeight(kTile);
    r.removeFromLeft(kTileGap);
    auto head = r.removeFromTop(kHeadH);
    if (power_.isVisible()) {
        power_.setBounds(head.removeFromRight(kSwitchW));
        head.removeFromRight(kActionGap);
    }
    for (auto& [action, width] : actions_) {
        if (!action->isVisible()) continue;
        action->setBounds(head.removeFromRight(width).withSizeKeepingCentre(width, std::min(kActionH, kHeadH)));
        head.removeFromRight(kActionGap);
    }
    heading_ = head;
    const auto& m = measure(getWidth());
    state_.setBounds(r.removeFromTop(m.state).withTrimmedLeft(indent()));
    if (m.about > 0) r.removeFromTop(kStateGap);
    about_.setBounds(r.removeFromTop(m.about));
}

}
