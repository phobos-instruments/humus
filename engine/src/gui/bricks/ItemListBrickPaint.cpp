// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/bricks/ItemListBrick.h"

#include "gui/bricks/FamilyTint.h"

#include "core/packs/Categories.h"
#include "gui/common/Localisation.h"
#include "gui/style/Colours.h"
#include "gui/style/IconGlyph.h"
#include "gui/style/LitPad.h"
#include "gui/style/LookAndFeel.h"

namespace hum {

namespace {

constexpr float kCardCorner = 6.0f, kRowCorner = 5.0f, kTitleFont = 10.5f, kRowFont = 13.0f, kSmallFont = 11.5f,
                kGoIcon = 0.7f;
constexpr float kFlashMix = 0.22f, kSelectedEdge = 1.4f, kNextEdge = 2.0f;
constexpr int kMarker = 12, kNumber = 20, kGoHeight = 22, kProgress = 3, kRowPad = 6;

juce::Colour rowFill(bool flashing) {
    return flashing ? Palette::panelLight.interpolatedWith(ink::state::ok, kFlashMix) : Palette::panelLight;
}

void paintGoCap(juce::Graphics& g, juce::Rectangle<float> r, juce::Colour accent) {
    const auto lit = LitPad::lamp(accent);
    g.setGradientFill(juce::ColourGradient(lit.brighter(0.3f), r.getX(), r.getY(), lit.darker(0.1f), r.getX(), r.getBottom(), false));
    g.fillRoundedRectangle(r, 4.0f);
    g.setColour(ink::lit::shadow.withAlpha(alpha::dim));
    g.drawRoundedRectangle(r, 4.0f, 1.0f);
    const auto ink = LitPad::inkOn(lit, lit);
    g.setColour(ink);
    const float side = r.getHeight() * kGoIcon;
    drawIconGlyph(g, IconGlyph::Play, r.withSizeKeepingCentre(side, side), ink, true);
}

}

void ItemListBrick::paintCard(juce::Graphics& g, juce::Rectangle<int> card, const juce::String& title) const {
    const auto frame = card.toFloat().reduced(0.5f).withTrimmedTop(kTitle * 0.5f);
    g.setColour(Palette::border.withAlpha(alpha::mid));
    g.drawRoundedRectangle(frame, kCardCorner, 1.0f);
    if (title.isEmpty()) return;
    const juce::Font font{juce::FontOptions(kTitleFont)};
    const float w = juce::TextLayout::getStringWidth(font, title) + 8.0f;
    const juce::Rectangle<float> notch(frame.getX() + 10.0f, (float) card.getY(), w, (float) kTitle);
    g.setColour(Palette::panel);
    g.fillRect(notch);
    g.setColour(Palette::textDim);
    g.setFont(font);
    g.drawText(title, notch, juce::Justification::centred, false);
}

void ItemListBrick::paintSegments(juce::Graphics& g) const {
    if (!model_.hasView()) return;
    const auto tint = familyTint(host_, name_);
    const auto lit = LitPad::lamp(tint);
    const auto unlit = LitPad::unlit(tint);
    for (const bool pads : {false, true}) {
        const bool on = model_.padsShown() == pads;
        const auto r = segment(pads).toFloat().reduced(0.0f, 1.0f);
        const auto face = on ? lit : unlit;
        g.setGradientFill(juce::ColourGradient(face.brighter(on ? 0.3f : 0.1f), r.getX(), r.getY(), face.darker(0.1f), r.getX(), r.getBottom(), false));
        juce::Path p;
        p.addRoundedRectangle(r.getX(), r.getY(), r.getWidth(), r.getHeight(), 4.0f, 4.0f, !pads, pads, !pads, pads);
        g.fillPath(p);
        g.setColour(ink::lit::shadow.withAlpha(alpha::dim));
        g.strokePath(p, juce::PathStrokeType(1.0f));
        g.setColour(on ? LitPad::inkOn(lit, lit) : lit.brighter(0.2f));
        g.setFont(juce::FontOptions(kSmallFont, on ? juce::Font::bold : juce::Font::plain));
        g.drawText(pads ? tr("item-list.pads", "Pads") : tr("item-list.list", "List"), r, juce::Justification::centred, false);
    }
}

void ItemListBrick::paint(juce::Graphics& g) {
    paintCard(g, listCard(), label_);
    paintSegments(g);
    const int n = model_.count();
    if (n == 0) {
        g.setColour(Palette::textDim);
        g.setFont(juce::FontOptions(kRowFont));
        g.drawText(tr("item-list.empty-press", "Nothing here yet. Press {add}.", {{"add", addButton_.getButtonText()}}),
                   body(), juce::Justification::centred, true);
    } else {
        juce::Graphics::ScopedSaveState clip(g);
        g.reduceClipRegion(body());
        for (int i = 0; i < n; ++i) {
            const auto r = itemBounds(i);
            if (!r.intersects(body())) continue;
            if (model_.padsShown()) paintPad(g, i, r);
            else paintRow(g, i, r);
        }
    }
    if (detail_ == nullptr) return;
    paintCard(g, selectedCard(), itemTitle(model_.selected()));
    paintSelectedHeader(g);
}

void ItemListBrick::paintChip(juce::Graphics& g, int item, juce::Rectangle<float> r) const {
    const bool learning = model_.isLearning(item);
    const bool mapped = model_.note(item) >= 0 || !mappedBy(item).empty();
    const auto amber = ink::state::caution;
    const float radius = r.getHeight() * 0.5f;
    if (learning) {
        g.setColour(amber.withAlpha(alpha::muted));
        g.fillRoundedRectangle(r, radius);
    }
    g.setColour(learning || mapped ? amber.withAlpha(alpha::mid) : Palette::border);
    g.drawRoundedRectangle(r, radius, 1.0f);
    g.setColour(learning || mapped ? amber : Palette::textDim);
    g.setFont(juce::FontOptions(kSmallFont - 0.5f));
    g.drawFittedText(chipText(item), r.toNearestInt(), juce::Justification::centred, 1, 0.8f);
}

void ItemListBrick::paintRow(juce::Graphics& g, int item, juce::Rectangle<int> r) const {
    const auto f = r.toFloat().reduced(0.5f);
    g.setColour(rowFill(model_.isFlashing(item)));
    g.fillRoundedRectangle(f, kRowCorner);
    const bool selected = item == model_.selected();
    const auto tint = familyTint(host_, name_);
    g.setColour(selected ? tint : Palette::border.withAlpha(alpha::mid));
    g.drawRoundedRectangle(f, kRowCorner, selected ? kSelectedEdge : 1.0f);
    auto row = r.reduced(kRowPad, 0);
    const auto marker = row.removeFromLeft(kMarker).toFloat();
    if (model_.isNext(item)) {
        const auto m = marker.withSizeKeepingCentre(7.0f, 9.0f);
        juce::Path arrow;
        arrow.addTriangle(m.getTopLeft(), m.getBottomLeft(), {m.getRight(), m.getCentreY()});
        g.setColour(tint);
        g.fillPath(arrow);
    }
    g.setColour(Palette::textDim);
    g.setFont(juce::FontOptions(kSmallFont));
    g.drawText(juce::String(item + 1), row.removeFromLeft(kNumber), juce::Justification::centredLeft, false);
    if (model_.runner() != nullptr) {
        paintGoCap(g, row.removeFromRight(kGo).withSizeKeepingCentre(kGo, kGoHeight).toFloat(), tint);
        row.removeFromRight(kGap);
        paintChip(g, item, row.removeFromRight(kChip).withSizeKeepingCentre(kChip, kChipHeight).toFloat());
        row.removeFromRight(kGap);
    }
    if (detail_ != nullptr) {
        g.setColour(Palette::textDim);
        g.setFont(juce::FontOptions(kSmallFont));
        g.drawText(juce::String(detail_->summary(item)), row.removeFromRight(kSummary), juce::Justification::centredRight, true);
        row.removeFromRight(kGap);
    }
    g.setColour(Palette::text);
    g.setFont(juce::FontOptions(kRowFont, juce::Font::bold));
    g.drawText(juce::String(model_.name(item)), row, juce::Justification::centredLeft, true);
    paintProgress(g, item, r);
}

void ItemListBrick::paintPad(juce::Graphics& g, int item, juce::Rectangle<int> r) const {
    const auto f = r.toFloat().reduced(1.0f);
    g.setColour(rowFill(model_.isFlashing(item)));
    g.fillRoundedRectangle(f, kCardCorner);
    const bool next = model_.isNext(item);
    g.setColour(next ? familyTint(host_, name_) : Palette::border.withAlpha(alpha::mid));
    g.drawRoundedRectangle(f, kCardCorner, next ? kNextEdge : 1.0f);
    if (item == model_.selected()) {
        g.setColour(Palette::text.withAlpha(alpha::mid));
        g.drawRoundedRectangle(f.reduced(3.0f), kCardCorner - 2.0f, kSelectedEdge);
    }
    auto inner = r.reduced(kRowPad + 2, kRowPad);
    auto top = inner.removeFromTop(kChipHeight);
    g.setColour(Palette::textDim);
    g.setFont(juce::FontOptions(kSmallFont));
    g.drawText(juce::String(item + 1), top, juce::Justification::centredLeft, false);
    if (model_.runner() != nullptr) paintChip(g, item, top.removeFromRight(kChip).toFloat());
    g.setColour(Palette::text);
    g.setFont(juce::FontOptions(kRowFont, juce::Font::bold));
    g.drawFittedText(juce::String(model_.name(item)), inner.withTrimmedTop(2), juce::Justification::centredLeft, 2, 0.9f);
    paintProgress(g, item, r);
}

void ItemListBrick::paintProgress(juce::Graphics& g, int item, juce::Rectangle<int> r) const {
    const double p = model_.progress(item);
    if (p < 0.0) return;
    const auto bar = r.reduced(2, 0).removeFromBottom(kProgress + 1).removeFromTop(kProgress);
    g.setColour(Palette::familyAccent(Family::Time));
    g.fillRect(bar.withWidth(juce::roundToInt(bar.getWidth() * juce::jlimit(0.0, 1.0, p))));
}

void ItemListBrick::paintSelectedHeader(juce::Graphics& g) const {
    const int item = model_.selected();
    if (item < 0 || model_.runner() == nullptr) return;
    paintChip(g, item, selectedChip().toFloat());
}

}
