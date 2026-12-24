// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/sheet/CardFlow.h"

#include <algorithm>

#include "gui/sheet/SheetButton.h"
#include "gui/sheet/SheetCard.h"
#include "gui/sheet/WrappedText.h"

namespace hum::sheet {

namespace {

constexpr int kTitleGap = 10;
constexpr int kAboutGap = 4;
constexpr int kHeadH = 20;
constexpr int kHeadGap = 4;
constexpr int kNoteGap = 8;
constexpr int kLeastHeight = 16;

bool oneLineFits(const juce::Label& l) {
    return juce::GlyphArrangement::getStringWidth(l.getFont(), l.getText())
           <= (float) (l.getWidth() - l.getBorderSize().getLeftAndRight());
}

bool tickFits(const juce::ToggleButton& b) {
    return juce::GlyphArrangement::getStringWidth(juce::FontOptions(SheetTick::kFont), b.getButtonText()) + (float) SheetTick::kTextX
           <= (float) b.getWidth();
}

bool wrapped(const juce::Label& l) { return l.getJustificationType() == juce::Justification::topLeft; }

bool holdsOthers(const juce::Component& c) {
    return dynamic_cast<const juce::ComboBox*>(&c) == nullptr && dynamic_cast<const juce::Slider*>(&c) == nullptr
           && dynamic_cast<const juce::TextEditor*>(&c) == nullptr && dynamic_cast<const juce::Button*>(&c) == nullptr
           && dynamic_cast<const juce::ListBox*>(&c) == nullptr && dynamic_cast<const juce::Viewport*>(&c) == nullptr;
}

}

void CardShapes::paint(juce::Graphics& g) const {
    for (const auto& card : cards) paintCard(g, card);
    for (const auto& rule : rules) paintRule(g, rule);
}

CardFlow::CardFlow(int width, bool apply, CardShapes* shapes)
    : apply_(apply), shapes_(shapes), width_(width), x_(kPageMargin + kCardInset),
      inner_(width - 2 * (kPageMargin + kCardInset)) {
    if (apply_ && shapes_ != nullptr) {
        shapes_->cards.clear();
        shapes_->rules.clear();
    }
}

void CardFlow::put(juce::Component& c, juce::Rectangle<int> r) const {
    if (apply_) c.setBounds(r);
}

void CardFlow::title(juce::Label& title, juce::Label* about) {
    y_ += kTitleGap;
    put(title, {kPageMargin, y_, width_ - 2 * kPageMargin, kTitleH});
    y_ += kTitleH;
    if (about != nullptr) {
        y_ += kAboutGap;
        const int h = wrappedHeight(*about, width_ - 2 * kPageMargin, kNoteLineH, kNoteMoreLineH);
        put(*about, {kPageMargin, y_, width_ - 2 * kPageMargin, h});
        y_ += h;
    }
    y_ += kTitleGap;
}

void CardFlow::open() {
    top_ = y_;
    inCard_ = true;
    y_ += kCardPad;
}

void CardFlow::close() {
    y_ += kCardPad;
    if (apply_ && shapes_ != nullptr) shapes_->cards.push_back({kPageMargin, top_, width_ - 2 * kPageMargin, y_ - top_});
    inCard_ = false;
    y_ += kCardGap;
}

void CardFlow::rule() {
    if (apply_ && shapes_ != nullptr) shapes_->rules.push_back({x_, y_, inner_, 1});
}

void CardFlow::head(juce::Label& head) {
    y_ += kNoteGap;
    put(head, {x_, y_, inner_, kHeadH});
    y_ += kHeadH + kHeadGap;
}

void CardFlow::labelled(juce::Component& label, juce::Component& control, int controlW) {
    const int top = y_ + (kRowH - kControlH) / 2;
    const int room = inner_ - kWideLabelW;
    put(label, {x_, top, kWideLabelW, kControlH});
    put(control, {x_ + kWideLabelW, top, controlW > 0 ? std::min(controlW, room) : room, kControlH});
    y_ += kRowH;
}

void CardFlow::beside(juce::Component& label, juce::Component& control, int controlW, juce::Component& after, int afterW) {
    constexpr int kGap = 10;
    const int top = y_ + (kRowH - kControlH) / 2;
    const int room = inner_ - kWideLabelW - kGap - afterW;
    const int w = std::min(controlW, room);
    put(label, {x_, top, kWideLabelW, kControlH});
    put(control, {x_ + kWideLabelW, top, w, kControlH});
    put(after, {x_ + kWideLabelW + w + kGap, top, afterW, kControlH});
    y_ += kRowH;
}

void CardFlow::wide(juce::Component& c, int h) {
    put(c, {x_, y_, inner_, h});
    y_ += h;
}

void CardFlow::note(juce::Label& note) {
    y_ += kNoteGap;
    const int h = wrappedHeight(note, inner_, kNoteLineH, kNoteMoreLineH);
    put(note, {x_, y_, inner_, h});
    y_ += h + kNoteGap;
}

juce::Rectangle<int> CardFlow::take(int h) {
    const juce::Rectangle<int> r{x_, y_, inner_, h};
    y_ += h;
    return r;
}

int CardFlow::end() const { return (inCard_ ? y_ : y_ - kCardGap) + kPageMargin; }

juce::Rectangle<int> placePageHead(juce::Rectangle<int> page, juce::Label& title, juce::Label& about) {
    auto r = page.reduced(kPageMargin, 0);
    r.removeFromTop(kTitleGap);
    title.setBounds(r.removeFromTop(kTitleH));
    r.removeFromTop(kAboutGap);
    about.setBounds(r.removeFromTop(wrappedHeight(about, r.getWidth(), kNoteLineH, kNoteMoreLineH)));
    r.removeFromTop(kTitleGap);
    return r;
}

void stylePageHead(juce::Label& title, juce::Label& about) {
    styleTitle(title);
    styleNote(about);
    about.setJustificationType(juce::Justification::topLeft);
}

bool showsAllIn(const juce::Component& page) {
    for (auto* kid : page.getChildren()) {
        if (!kid->isVisible()) continue;
        if (!page.getLocalBounds().contains(kid->getBounds()) || kid->getHeight() < kLeastHeight) return false;
        if (auto* l = dynamic_cast<const juce::Label*>(kid); l != nullptr && !l->getProperties()["mayClip"]) {
            if (wrapped(*l) ? !showsAllOf(*l, kNoteLineH, kNoteMoreLineH) : !oneLineFits(*l)) return false;
        }
        if (auto* t = dynamic_cast<const SheetTick*>(kid); t != nullptr && !tickFits(*t)) return false;
        if (holdsOthers(*kid) && kid->getNumChildComponents() > 0 && !showsAllIn(*kid)) return false;
    }
    return true;
}

}
