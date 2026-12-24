// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/bricks/LaunchGridBrick.h"

#include <algorithm>
#include <cmath>

#include "gui/common/Localisation.h"
#include "gui/style/Colours.h"
#include "gui/style/DropBadge.h"
#include "gui/style/LitPad.h"
#include "gui/style/LookAndFeel.h"

namespace hum {

namespace {

constexpr float kCorner = 3.0f;
constexpr float kSmallFont = 10.0f;
constexpr float kLabelFont = 11.0f;
constexpr float kRowFont = 12.0f;
constexpr float kTextInset = 5.0f;
constexpr float kMarkShare = 0.3f;
constexpr float kMarkMax = 8.0f;
constexpr float kDot = 7.0f;
constexpr float kStopMark = 7.0f;
constexpr float kTempoWidth = 90.0f;
constexpr float kNoteWidth = 170.0f;
constexpr float kBarInset = 7.0f;
constexpr float kComingEdge = 2.0f;
constexpr float kCapRound = 4.0f;
constexpr float kWellDepth = 0.35f;
constexpr float kWellFloor = 0.12f;
constexpr float kDash[] = {3.0f, 3.0f};

juce::Colour fitColour(LaunchGrid::Fit fit) {
    switch (fit) {
        case LaunchGrid::Fit::Smooth: return ink::state::ok;
        case LaunchGrid::Fit::Close: return ink::state::caution;
        case LaunchGrid::Fit::Far: return ink::state::danger;
        case LaunchGrid::Fit::Leading: return Palette::text;
        case LaunchGrid::Fit::Unknown: return juce::Colours::transparentBlack;
    }
    return juce::Colours::transparentBlack;
}

void paintWell(juce::Graphics& g, juce::Rectangle<float> b) {
    const auto base = Palette::panel;
    g.setGradientFill(juce::ColourGradient(base.darker(kWellDepth), b.getX(), b.getY(), base.darker(kWellFloor), b.getX(),
                                           b.getBottom(), false));
    g.fillRoundedRectangle(b, kCorner);
}

juce::Colour cellLamp() { return LitPad::lamp(ink::state::ok); }
juce::Colour cellCap() { return LitPad::unlit(ink::state::ok); }
juce::Colour songLamp() { return LitPad::lamp(Palette::accent); }
juce::Colour songCap() { return LitPad::unlit(Palette::accent); }

void dashedOutline(juce::Graphics& g, juce::Rectangle<float> b) {
    juce::Path outline, dashed;
    outline.addRoundedRectangle(b.reduced(0.5f), kCorner);
    juce::PathStrokeType(1.0f).createDashedStroke(dashed, outline, kDash, 2);
    g.fillPath(dashed);
}

juce::Rectangle<float> playMark(juce::Graphics& g, juce::Rectangle<float> line) {
    const float side = std::min(kMarkMax, line.getHeight() * kMarkShare * 2.0f);
    const auto mark = juce::Rectangle<float>(line.getX(), line.getCentreY() - side * 0.5f, side * 0.85f, side);
    juce::Path play;
    play.addTriangle(mark.getTopLeft(), mark.getBottomLeft(), {mark.getRight(), mark.getCentreY()});
    g.fillPath(play);
    return line.withTrimmedLeft(side + kTextInset);
}

juce::String bpmText(double bpm) { return juce::String(juce::roundToInt(bpm)); }

}

void LaunchGridBrick::paint(juce::Graphics& g) {
    const auto* grid = model_.grid();
    paintStrip(g, grid);
    for (int r = 0; r < model_.rows(); ++r) {
        for (int c = 0; c < model_.columns(); ++c) {
            auto state = grid != nullptr ? grid->launchCell(r, c) : LaunchGrid::Cell::Empty;
            if (state == LaunchGrid::Cell::Empty && !model_.file(r, c).empty()) state = LaunchGrid::Cell::Loaded;
            if (state == LaunchGrid::Cell::Empty) paintEmptyCell(g, r, c);
            else paintCell(g, r, c, state);
        }
        paintRow(g, r, grid != nullptr ? grid->launchRow(r) : LaunchGrid::Row{});
        paintRowStop(g, r, grid);
    }
    paintStops(g, grid);
    if (hover_.valid())
        drop::paintOutline(g, hover_.rowButton ? rowBounds(hover_.row) : cellBounds(hover_.row, hover_.col), kCorner);
    if (carry_.moving) paintCarried(g);
}

void LaunchGridBrick::paintCarried(juce::Graphics& g) {
    g.setColour(Palette::panel.withAlpha(alpha::mid));
    g.fillRoundedRectangle(cellBounds(carry_.from.row, carry_.from.col), kCorner);
    juce::Graphics::ScopedSaveState keep(g);
    g.addTransform(juce::AffineTransform::translation((carry_.at - carry_.grab).toFloat()));
    g.beginTransparencyLayer(alpha::strong);
    paintCell(g, carry_.from.row, carry_.from.col, LaunchGrid::Cell::Loaded);
    g.endTransparencyLayer();
}

void LaunchGridBrick::paintStrip(juce::Graphics& g, const LaunchGrid* grid) {
    auto strip = getLocalBounds().toFloat().removeFromTop((float) kStrip);
    const double tempo = grid != nullptr && grid->launchTempo() > 0.0 ? grid->launchTempo() : host_.tempo();
    const double glide = grid != nullptr ? grid->launchGlide() : 1.0;
    g.setColour(Palette::text);
    g.setFont(juce::FontOptions(kRowFont, juce::Font::bold));
    g.drawText(tr("launch-grid.tempo", "{bpm} BPM", {{"bpm", juce::String(tempo, 1)}}), strip.removeFromLeft(kTempoWidth),
               juce::Justification::centredLeft);
    const auto noteArea = strip.removeFromRight(kNoteWidth);
    const auto bar = strip.reduced(kTextInset, kBarInset);
    g.setColour(Palette::panel.darker());
    g.fillRoundedRectangle(bar, kCorner);
    if (glide < 1.0) {
        g.setColour(Palette::accent);
        g.fillRoundedRectangle(bar.withWidth(bar.getWidth() * (float) glide), kCorner);
    }
    if (grid == nullptr) return;
    const auto note = launch::stripNote(*grid);
    juce::String words;
    if (note.kind == launch::StripNote::Kind::Moving && note.bpm > 0.0)
        words = tr("launch-grid.moving", "Moving to {bpm} BPM", {{"bpm", bpmText(note.bpm)}});
    else if (note.kind != launch::StripNote::Kind::None)
        words = tr("launch-grid.row-coming", "Row {n} comes in next", {{"n", juce::String(note.song + 1)}});
    g.setColour(Palette::textDim);
    g.setFont(juce::FontOptions(kLabelFont));
    g.drawText(words, noteArea, juce::Justification::centredRight);
}

void LaunchGridBrick::paintEmptyCell(juce::Graphics& g, int row, int col) {
    const auto b = cellBounds(row, col);
    const bool pointed = pointer_ == Hit{row, col, false};
    paintWell(g, b);
    g.setColour(pointed ? Palette::accent : Palette::border.withAlpha(alpha::mid));
    dashedOutline(g, b);
    const auto hint = tr("launch-grid.drop-or-click", "+ Drop or click");
    juce::FontOptions font(kSmallFont);
    const bool roomy = juce::GlyphArrangement::getStringWidth(juce::Font(font), hint) < b.getWidth() - 2.0f * kTextInset;
    g.setColour(pointed ? Palette::text : Palette::textDim);
    g.setFont(font);
    g.drawText(roomy && (pointed || (row == 0 && model_.empty())) ? hint : juce::String("+"), b,
               juce::Justification::centred);
}

void LaunchGridBrick::paintCell(juce::Graphics& g, int row, int col, LaunchGrid::Cell state) {
    using Cell = LaunchGrid::Cell;
    const auto b = cellBounds(row, col).reduced(0.5f);
    const bool lit = state == Cell::Playing || state == Cell::Leaving;
    LitPad::paintFace(g, b, kCapRound, lit, pointer_ == Hit{row, col, false}, cellLamp(), cellCap(),
                      state == Cell::Coming && blink_);
    if (state == Cell::Leaving && blink_) {
        g.setColour(Palette::recordRed());
        g.drawRoundedRectangle(b.expanded(1.5f), kCorner + 1.5f, kComingEdge);
    }
    g.setColour(LitPad::inkOn(lit ? cellLamp() : cellCap(), cellLamp()));
    const auto words = playMark(g, b.reduced(kTextInset, 0.0f));
    g.setFont(juce::FontOptions(kLabelFont, state == Cell::Playing ? juce::Font::bold : juce::Font::plain));
    g.drawFittedText(juce::String(model_.label(row, col)), words.toNearestInt(), juce::Justification::centredLeft,
                     b.getHeight() >= (float) kTwoLineRow ? 2 : 1);
}

void LaunchGridBrick::paintRow(juce::Graphics& g, int row, const LaunchGrid::Row& info) {
    const auto b = rowBounds(row);
    const bool pointed = pointer_ == Hit{row, 0, true};
    if (!model_.rowLoaded(row)) {
        paintWell(g, b);
        g.setColour(pointed ? Palette::accent : Palette::border.withAlpha(alpha::mid));
        dashedOutline(g, b);
        g.setColour(pointed ? Palette::text : Palette::textDim);
        paintRowWords(g, b, row, info, pointed ? Palette::text : Palette::textDim);
        return;
    }
    const bool leading = info.fit == LaunchGrid::Fit::Leading;
    LitPad::paintFace(g, b.reduced(0.5f), kCapRound, leading, pointed, songLamp(), songCap(), info.coming && blink_);
    paintRowWords(g, b, row, info, LitPad::inkOn(leading ? songLamp() : songCap(), songLamp()));
}

void LaunchGridBrick::paintRowWords(juce::Graphics& g, juce::Rectangle<float> b, int row,
                                    const LaunchGrid::Row& info, juce::Colour ink) {
    const bool loaded = model_.rowLoaded(row);
    juce::String facts;
    if (!loaded) facts = {};
    else if (info.loading) facts = tr("launch-grid.loading", "loading");
    else if (info.bpm > 0.0) facts = tr("launch-grid.tempo", "{bpm} BPM", {{"bpm", bpmText(info.bpm)}});
    if (loaded && !info.key.empty()) facts << juce::String::fromUTF8("  \xc2\xb7  ") << juce::String(info.key);
    const auto name = tr("launch-grid.row", "Row {n}", {{"n", juce::String(row + 1)}});
    const bool twoLines = b.getHeight() >= (float) kTwoLineRow;
    auto inner = b.reduced(kTextInset, 0.0f);
    const auto top = twoLines ? inner.removeFromTop(inner.getHeight() * 0.5f) : inner;
    g.setColour(ink);
    const auto nameArea = playMark(g, top);
    g.setFont(juce::FontOptions(kLabelFont, juce::Font::bold));
    const auto dotColour = fitColour(info.fit);
    const bool dot = loaded && info.fit != LaunchGrid::Fit::Leading && !dotColour.isTransparent();
    if (!twoLines && !loaded) {
        g.drawText(name, nameArea, juce::Justification::centredLeft);
        return;
    }
    if (!twoLines) {
        auto line = nameArea;
        g.drawText(name, line.removeFromLeft(line.getWidth() * 0.45f), juce::Justification::centredLeft);
        g.setFont(juce::FontOptions(kSmallFont));
        g.drawText(facts, line.withTrimmedRight(dot ? kDot + kTextInset : 0.0f), juce::Justification::centredRight);
        if (dot) {
            g.setColour(dotColour);
            g.fillEllipse(juce::Rectangle<float>(kDot, kDot).withCentre({line.getRight() - kDot * 0.5f, line.getCentreY()}));
        }
        return;
    }
    g.drawText(name, nameArea, juce::Justification::centredLeft);
    auto low = inner;
    if (dot) {
        g.setColour(dotColour);
        g.fillEllipse(juce::Rectangle<float>(kDot, kDot).withCentre({low.getX() + kDot * 0.5f, low.getCentreY()}));
        low.removeFromLeft(kDot + kTextInset);
    }
    g.setColour(ink.withAlpha(alpha::strong));
    g.setFont(juce::FontOptions(kSmallFont));
    g.drawText(facts, low, juce::Justification::centredLeft);
}

void LaunchGridBrick::paintRowStop(juce::Graphics& g, int row, const LaunchGrid* grid) {
    if (!model_.rowsStop()) return;
    const auto b = rowStopBounds(row);
    bool live = false;
    for (int c = 0; grid != nullptr && c < model_.columns() && !live; ++c)
        live = grid->launchCell(row, c) == LaunchGrid::Cell::Playing;
    const bool pointed = pointer_ == Hit{row, 0, false, false, true};
    const auto cap = LitPad::unlit(Palette::textDim);
    LitPad::paintFace(g, b.reduced(0.5f), kCapRound, false, pointed, cap, cap);
    g.setColour(live || pointed ? LitPad::inkOn(cap, Palette::text) : Palette::textDim.withAlpha(alpha::mid));
    g.fillRoundedRectangle(juce::Rectangle<float>(kStopMark, kStopMark).withCentre(b.getCentre()), 1.0f);
}

void LaunchGridBrick::paintStops(juce::Graphics& g, const LaunchGrid* grid) {
    for (int c = 0; c < model_.columns(); ++c) {
        const auto b = stopBounds(c);
        const bool live = grid != nullptr && launch::playingRowIn(*grid, c) >= 0;
        const bool pointed = pointer_.stop && pointer_.col == c;
        const auto cap = LitPad::unlit(Palette::textDim);
        LitPad::paintFace(g, b.reduced(0.5f), kCapRound, false, pointed, cap, cap);
        g.setColour(live || pointed ? LitPad::inkOn(cap, Palette::text) : Palette::textDim.withAlpha(alpha::mid));
        g.fillRoundedRectangle(juce::Rectangle<float>(kStopMark, kStopMark).withCentre(b.getCentre()), 1.0f);
    }
}

}
