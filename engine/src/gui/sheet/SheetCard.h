// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <juce_gui_basics/juce_gui_basics.h>

#include "gui/style/Colours.h"
#include "gui/style/LookAndFeel.h"

namespace hum::sheet {

inline constexpr float kCardCorner = 8.0f;
inline constexpr int kCardInset = 14;
inline constexpr int kCardPad = 4;
inline constexpr int kCardGap = 10;
inline constexpr int kRowH = 40;
inline constexpr int kControlH = 28;
inline constexpr int kLabelW = 150;
inline constexpr int kWideLabelW = 200;
inline constexpr int kNoteLineH = 17;
inline constexpr int kNoteMoreLineH = 15;
inline constexpr float kLabelFont = 13.5f;
inline constexpr float kHeadFont = 13.0f;
inline constexpr float kTitleFont = 14.0f;
inline constexpr int kTitleH = 24;
inline constexpr int kPageMargin = 16;
inline constexpr float kNoteFont = 12.5f;
inline constexpr int kTextX = 8;

inline void paintCard(juce::Graphics& g, juce::Rectangle<int> card) {
    g.setColour(Palette::panel);
    g.fillRoundedRectangle(card.toFloat(), kCardCorner);
}

inline void paintRule(juce::Graphics& g, juce::Rectangle<int> rule) {
    g.setColour(Palette::border.withAlpha(alpha::dim));
    g.fillRect(rule.withHeight(1));
}

inline constexpr const char* kRole = "sheetRole";

inline void colourByRole(juce::Label& l) {
    const auto role = l.getProperties()[kRole].toString();
    if (role.isNotEmpty()) l.setColour(juce::Label::textColourId, role == "note" ? Palette::textDim : Palette::text);
}

inline void colourByRole(juce::TextEditor& e) {
    if (e.getProperties()[kRole].toString() != "field") return;
    e.setColour(juce::TextEditor::backgroundColourId, Palette::background);
    e.setColour(juce::TextEditor::outlineColourId, Palette::border);
    e.setColour(juce::TextEditor::textColourId, Palette::text);
    e.applyColourToAllText(Palette::text);
}

inline void styleAs(juce::Label& l, const char* role, juce::FontOptions font) {
    l.getProperties().set(kRole, role);
    l.setFont(font);
    l.setBorderSize({});
    colourByRole(l);
}

inline void styleTitle(juce::Label& l) { styleAs(l, "title", juce::FontOptions(kTitleFont).withStyle("Bold")); }

inline void styleHead(juce::Label& l) { styleAs(l, "head", juce::FontOptions(kHeadFont).withStyle("Bold")); }

inline void styleLabel(juce::Label& l) { styleAs(l, "label", juce::FontOptions(kLabelFont)); }

inline void styleNote(juce::Label& l) {
    styleAs(l, "note", juce::FontOptions(kNoteFont));
    l.setMinimumHorizontalScale(1.0f);
}

inline void styleField(juce::TextEditor& e) {
    e.getProperties().set(kRole, "field");
    e.setJustification(juce::Justification::centredLeft);
    e.setIndents(kTextX, 0);
    colourByRole(e);
}

inline void recolour(juce::Component& root) {
    for (auto* kid : root.getChildren()) {
        if (auto* l = dynamic_cast<juce::Label*>(kid)) colourByRole(*l);
        if (auto* e = dynamic_cast<juce::TextEditor*>(kid)) colourByRole(*e);
        recolour(*kid);
    }
}

}
