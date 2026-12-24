// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/style/Colours.h"
#include "gui/style/LookAndFeel.h"

#include "gui/style/Contrast.h"

namespace hum {

namespace {
float textFieldRadius(int height) { return juce::jmin(6.0f, (float) height * 0.3f); }

constexpr float kWellFont = 14.0f;
constexpr int kWellInset = 3;

float controlRadius(float height) { return juce::jmin(5.0f, height * 0.3f); }

juce::Path pillPath(juce::Rectangle<float> r, float rad, int connectedEdges) {
    const bool l = (connectedEdges & juce::Button::ConnectedOnLeft) != 0;
    const bool rr = (connectedEdges & juce::Button::ConnectedOnRight) != 0;
    const bool t = (connectedEdges & juce::Button::ConnectedOnTop) != 0;
    const bool b = (connectedEdges & juce::Button::ConnectedOnBottom) != 0;
    juce::Path p;
    p.addRoundedRectangle(r.getX(), r.getY(), r.getWidth(), r.getHeight(), rad, rad,
                          !(l || t), !(rr || t), !(l || b), !(rr || b));
    return p;
}
}

void HumLookAndFeel::drawButtonBackground(juce::Graphics& g, juce::Button& b,
                                          const juce::Colour& backgroundColour,
                                          bool highlighted, bool down) {
    const auto r = b.getLocalBounds().toFloat().reduced(0.5f);
    const float rad = controlRadius(r.getHeight());
    const bool lit = b.isEnabled() && (highlighted || down);
    juce::Colour fill = down ? backgroundColour.darker(0.15f) : lit ? backgroundColour.brighter(0.08f) : backgroundColour;
    juce::Colour outline = b.getToggleState() ? Palette::accent : lit ? Palette::textDim : Palette::border;

    if (b.getProperties()["flatPill"]) {
        if (b.getToggleState()) {
            foxfire::bloom(g, r, Palette::accent);
            return;
        }
        outline = juce::Colours::transparentBlack;
        if (!lit) fill = juce::Colours::transparentBlack;
    }

    const juce::Path p = pillPath(r, rad, b.getConnectedEdgeFlags());
    g.setColour(fill);
    g.fillPath(p);
    g.setColour(outline);
    g.strokePath(p, juce::PathStrokeType(1.0f));
}

void HumLookAndFeel::drawTickBox(juce::Graphics& g, juce::Component&, float x, float y,
                                 float w, float h, bool ticked, bool enabled,
                                 bool highlighted, bool down) {
    const float side = juce::jmin(w, h, 16.0f);
    juce::Rectangle<float> r(x + (w - side) * 0.5f, y + (h - side) * 0.5f, side, side);
    r = r.reduced(1.5f);
    const float rad = juce::jmax(1.5f, r.getWidth() * 0.18f);

    juce::Colour fill = ticked ? Palette::accent : Palette::background;
    juce::Colour edge = ticked ? Palette::accent : Palette::border;
    if (down) fill = fill.darker(0.15f);
    else if (highlighted) {
        fill = fill.brighter(0.10f);
        if (!ticked) edge = Palette::textDim;
    }
    if (!enabled) {
        fill = fill.withMultipliedAlpha(alpha::dim);
        edge = edge.withMultipliedAlpha(alpha::dim);
    }
    g.setColour(fill);
    g.fillRoundedRectangle(r, rad);
    g.setColour(edge);
    g.drawRoundedRectangle(r.reduced(0.5f), rad, 1.0f);

    if (!ticked) return;
    juce::Path tick;
    tick.startNewSubPath(r.getRelativePoint(0.24f, 0.53f));
    tick.lineTo(r.getRelativePoint(0.42f, 0.71f));
    tick.lineTo(r.getRelativePoint(0.77f, 0.31f));
    g.setColour(contrast::readable(fill, Palette::background, Palette::text).withMultipliedAlpha(enabled ? 1.0f : alpha::dim));
    g.strokePath(tick, juce::PathStrokeType(juce::jmax(1.6f, r.getWidth() * 0.14f), juce::PathStrokeType::curved,
                                            juce::PathStrokeType::rounded));
}

void HumLookAndFeel::drawComboBox(juce::Graphics& g, int width, int height, bool isDown,
                                  int, int, int, int, juce::ComboBox& box) {
    const auto r = juce::Rectangle<float>(0.0f, 0.0f, (float) width, (float) height).reduced(0.5f);
    const float rad = textFieldRadius(height);
    const bool lit = box.isEnabled() && (isDown || box.isMouseOver(true) || box.hasKeyboardFocus(true));
    g.setColour(Palette::background);
    g.fillRoundedRectangle(r, rad);
    g.setColour(box.hasKeyboardFocus(true) ? Palette::accent : lit ? Palette::textDim : Palette::border);
    g.drawRoundedRectangle(r, rad, 1.0f);
    const float cx = r.getRight() - r.getHeight() * 0.55f, cy = r.getCentreY();
    const float s = juce::jmin(5.0f, r.getHeight() * 0.22f);
    juce::Path v;
    v.startNewSubPath(cx - s, cy - s * 0.5f);
    v.lineTo(cx, cy + s * 0.5f);
    v.lineTo(cx + s, cy - s * 0.5f);
    g.setColour(Palette::textDim);
    g.strokePath(v, juce::PathStrokeType(2.0f, juce::PathStrokeType::curved,
                                         juce::PathStrokeType::rounded));
}

void HumLookAndFeel::positionComboBoxText(juce::ComboBox& box, juce::Label& label) {
    label.setBounds(kWellInset, 1, box.getWidth() - kWellInset - (int) (box.getHeight() * 0.9f), box.getHeight() - 2);
    label.setFont(juce::Font(juce::FontOptions(juce::jmin(kWellFont, getComboBoxFont(box).getHeight()))));
}

void HumLookAndFeel::fillTextEditorBackground(juce::Graphics& g, int width, int height, juce::TextEditor& editor) {
    const auto fill = editor.findColour(juce::TextEditor::backgroundColourId);
    if (fill.isTransparent()) return;
    g.setColour(fill);
    g.fillRoundedRectangle(juce::Rectangle<float>(0.0f, 0.0f, (float) width, (float) height), textFieldRadius(height));
}

void HumLookAndFeel::drawTextEditorOutline(juce::Graphics& g, int width, int height, juce::TextEditor& editor) {
    if (!editor.isEnabled()) return;
    const bool focused = editor.hasKeyboardFocus(true) && !editor.isReadOnly();
    const auto colour = editor.findColour(focused ? juce::TextEditor::focusedOutlineColourId
                                                  : juce::TextEditor::outlineColourId);
    if (colour.isTransparent()) return;
    const float stroke = focused ? 1.5f : 1.0f;
    g.setColour(colour);
    g.drawRoundedRectangle(juce::Rectangle<float>(0.0f, 0.0f, (float) width, (float) height).reduced(stroke * 0.5f),
                           textFieldRadius(height), stroke);
}

void HumLookAndFeel::drawPopupMenuBackground(juce::Graphics& g, int width, int height) {
    if (!juce::Desktop::canUseSemiTransparentWindows()) g.fillAll(Palette::background);
    const juce::Rectangle<float> r(0.5f, 0.5f, (float) width - 1.0f, (float) height - 1.0f);
    g.setColour(Palette::panel);
    g.fillRoundedRectangle(r, 6.0f);
    g.setColour(Palette::border);
    g.drawRoundedRectangle(r, 6.0f, 1.0f);
}

void HumLookAndFeel::drawCallOutBoxBackground(juce::CallOutBox&, juce::Graphics& g,
                                              const juce::Path& path, juce::Image&) {
    g.setColour(Palette::panel);
    g.fillPath(path);
    g.setColour(Palette::border);
    g.strokePath(path, juce::PathStrokeType(1.2f));
}

void HumLookAndFeel::drawProgressBar(juce::Graphics& g, juce::ProgressBar& bar, int width,
                                     int height, double progress,
                                     const juce::String& textToShow) {
    const auto bounds = juce::Rectangle<float>(0.0f, 0.0f, (float) width, (float) height);
    const float radius = (float) height * 0.5f;
    g.setColour(bar.findColour(juce::ProgressBar::backgroundColourId));
    g.fillRoundedRectangle(bounds, radius);

    auto filled = bounds.withWidth(0.0f);
    if (progress >= 0.0 && progress <= 1.0) {
        filled = bounds.withWidth(bounds.getWidth() * (float) progress);
        juce::Graphics::ScopedSaveState clip(g);
        juce::Path rounded;
        rounded.addRoundedRectangle(bounds, radius);
        g.reduceClipRegion(rounded);
        g.setColour(bar.findColour(juce::ProgressBar::foregroundColourId));
        g.fillRoundedRectangle(filled, radius);
    } else {
        LookAndFeel_V4::drawProgressBar(g, bar, width, height, progress, {});
    }

    if (textToShow.isEmpty()) return;
    g.setFont(juce::FontOptions((float) height * 0.62f, juce::Font::bold));
    const auto whole = bounds.toNearestInt();
    {
        juce::Graphics::ScopedSaveState overFill(g);
        g.reduceClipRegion(filled.toNearestInt());
        g.setColour(Palette::background);
        g.drawText(textToShow, whole, juce::Justification::centred, false);
    }
    juce::Graphics::ScopedSaveState overTrack(g);
    g.excludeClipRegion(filled.toNearestInt());
    g.setColour(Palette::text);
    g.drawText(textToShow, whole, juce::Justification::centred, false);
}

void HumLookAndFeel::drawScrollbar(juce::Graphics& g, juce::ScrollBar& bar, int x, int y,
                                   int w, int h, bool vertical, int thumbStart, int thumbSize,
                                   bool over, bool down) {
    if (thumbSize <= 0) return;
    const juce::Rectangle<float> thumb = vertical
        ? juce::Rectangle<float>((float) x + 2.0f, (float) thumbStart, (float) w - 4.0f, (float) thumbSize)
        : juce::Rectangle<float>((float) thumbStart, (float) y + 2.0f, (float) thumbSize, (float) h - 4.0f);
    auto c = bar.findColour(juce::ScrollBar::thumbColourId);
    if (over || down) c = c.brighter(0.2f);
    g.setColour(c);
    g.fillRoundedRectangle(thumb, juce::jmin(thumb.getWidth(), thumb.getHeight()) * 0.5f);
}

}
