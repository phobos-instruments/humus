// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include <algorithm>
#include <cstddef>
#include <initializer_list>

#include "gui/app/BounceWindow.h"
#include "gui/style/Colours.h"
#include "gui/style/LookAndFeel.h"

namespace hum {

namespace {

constexpr float kCardCorner = 8.0f;
constexpr int kAboutLines = 2;
constexpr int kInnerGap = 8;
constexpr int kRateW = 160;
constexpr int kSizeW = 150;
constexpr int kFpsW = 100;
constexpr int kRangeW = 220;
constexpr int kBarsW = 56;
constexpr int kExtensionPad = 10;

bool fitsOneLine(const juce::Label& l) {
    return juce::GlyphArrangement::getStringWidth(l.getFont(), l.getText()) <= (float) l.getWidth();
}

}

int BounceWindow::bannerHeight() const { return SheetBanner::heightWith(kAboutLines); }

std::vector<BounceWindow::Row> BounceWindow::shownRows() {
    std::vector<Row> rows{{&audio_, 0}, {&video_, 0}};
    if (pictureLabel_.isVisible()) {
        rows.push_back({&pictureLabel_, 0});
        rows.push_back({&qualityLabel_, 0});
    }
    rows.push_back({&midi_, 0});
    for (auto* head : std::initializer_list<juce::Component*>{&rangeLabel_, &folderLabel_, &nameLabel_})
        rows.push_back({head, 1});
    return rows;
}

int BounceWindow::preferredHeight() {
    const auto rows = shownRows();
    int height = bannerHeight() + kGap;
    for (int card = 0; card <= rows.back().card; ++card) {
        const auto inCard = std::count_if(rows.begin(), rows.end(), [card](const Row& r) { return r.card == card; });
        height += (int) inCard * kRowH + 2 * kCardPad + kBlockGap;
    }
    return height - kBlockGap + kGap + kButtonH + kMargin;
}

void BounceWindow::layOutControls(const Row& row, juce::Rectangle<int> c) {
    if (row.head == &audio_) {
        if (mp3_.isVisible()) {
            mp3_.setBounds(c.removeFromRight(kRateW));
            c.removeFromRight(kInnerGap);
        }
        sound_.setBounds(c);
        audioNote_.setBounds(c);
    } else if (row.head == &video_) {
        out_.setBounds(c);
        videoNote_.setBounds(c);
    } else if (row.head == &pictureLabel_) {
        size_.setBounds(c.removeFromLeft(kSizeW));
        c.removeFromLeft(kInnerGap);
        fps_.setBounds(c.removeFromLeft(kFpsW));
    } else if (row.head == &qualityLabel_) {
        quality_.setBounds(c);
    } else if (row.head == &midi_) {
        midiNote_.setBounds(c);
    } else if (row.head == &rangeLabel_) {
        range_.setBounds(c.removeFromLeft(kRangeW));
        c.removeFromLeft(kInnerGap);
        bars_.setBounds(c.removeFromLeft(kBarsW));
        c.removeFromLeft(kInnerGap);
        barsLabel_.setBounds(c);
    } else if (row.head == &folderLabel_) {
        folder_.setBounds(c);
        const int side = choose_.bestWidth();
        folder_.setBorder({1, 0, 1, side + 2});
        choose_.setBounds(c.removeFromRight(side + 2).reduced(2));
        folder_.moveCaretToEnd();
    } else if (row.head == &nameLabel_) {
        name_.setBounds(c);
        const int side = juce::roundToInt(juce::GlyphArrangement::getStringWidth(extension_.getFont(), extension_.getText()))
                         + 2 * kExtensionPad;
        name_.setBorder({1, 0, 1, side});
        extension_.setBounds(c.removeFromRight(side).withTrimmedRight(kExtensionPad));
    }
}

void BounceWindow::resized() {
    cards_.clear();
    rules_.clear();
    auto r = getLocalBounds();
    banner_.setBounds(r.removeFromTop(bannerHeight()));
    r = r.reduced(kMargin, 0);
    r.removeFromTop(kGap);
    const auto rows = shownRows();
    for (int card = 0; card <= rows.back().card; ++card) {
        const auto inCard = std::count_if(rows.begin(), rows.end(), [card](const Row& row) { return row.card == card; });
        const auto box = r.removeFromTop((int) inCard * kRowH + 2 * kCardPad);
        r.removeFromTop(kBlockGap);
        cards_.push_back(box);
        auto inner = box.reduced(kCardInset, kCardPad);
        bool first = true;
        for (const auto& row : rows) {
            if (row.card != card) continue;
            auto line = inner.removeFromTop(kRowH);
            if (!first) rules_.push_back(line.withHeight(1));
            first = false;
            auto controls = line.withSizeKeepingCentre(line.getWidth(), kControlH);
            auto head = controls.removeFromLeft(kLabelW);
            const bool sub = row.head == &pictureLabel_ || row.head == &qualityLabel_;
            row.head->setBounds(sub ? head.withTrimmedLeft(SheetTick::kTextX) : head);
            layOutControls(row, controls);
        }
    }
    r.removeFromTop(kGap - kBlockGap);
    auto buttons = r.removeFromTop(kButtonH);
    go_.setBounds(buttons.removeFromRight(std::max(kButtonW, go_.bestWidth())));
    buttons.removeFromRight(kInnerGap);
    stop_.setBounds(buttons.removeFromRight(std::max(kButtonW, stop_.bestWidth())));
}

void BounceWindow::paint(juce::Graphics& g) {
    g.fillAll(Palette::background);
    g.setColour(Palette::panel);
    for (const auto& card : cards_) g.fillRoundedRectangle(card.toFloat(), kCardCorner);
    g.setColour(Palette::border.withAlpha(alpha::dim));
    for (const auto& rule : rules_) g.fillRect(rule);
}

bool BounceWindow::showsAllForTest() const {
    if (!banner_.showsAllForTest()) return false;
    for (auto* kid : getChildren()) {
        if (!kid->isVisible() || kid == &banner_) continue;
        if (kid->getHeight() < kControlH - 4 || !getLocalBounds().contains(kid->getBounds())) return false;
        if (auto* l = dynamic_cast<juce::Label*>(kid); l != nullptr && !fitsOneLine(*l)) return false;
    }
    return true;
}

juce::String BounceWindow::noteForTest(int row) const {
    const juce::Label* notes[] = {&audioNote_, &videoNote_, &midiNote_};
    const auto* l = notes[juce::jlimit(0, 2, row)];
    return l->isVisible() ? l->getText() : juce::String();
}

void BounceWindow::chooseRateForTest(int step) {
    mp3_.setSelectedItemIndex(juce::jlimit(0, kMp3RateSteps - 1, step), juce::dontSendNotification);
    refresh();
}

void BounceWindow::chooseSoundForTest(const juce::String& extension) {
    const auto kinds = receipt::soundKinds();
    for (std::size_t i = 0; i < kinds.size(); ++i)
        if (extension == kinds[i].extension) sound_.setSelectedItemIndex((int) i, juce::dontSendNotification);
    refresh();
}

void BounceWindow::tickForTest(bool sound, bool picture, bool notes) {
    audio_.setToggleState(sound, juce::dontSendNotification);
    video_.setToggleState(picture, juce::dontSendNotification);
    midi_.setToggleState(notes, juce::dontSendNotification);
    refresh();
}

void BounceWindow::nameForTest(const juce::String& name) {
    name_.setText(name, juce::dontSendNotification);
    refresh();
}

}
