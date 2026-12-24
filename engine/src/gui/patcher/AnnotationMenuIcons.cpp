// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/patcher/AnnotationMenuIcons.h"

#include "gui/style/Contrast.h"
#include "gui/style/LookAndFeel.h"

namespace hum::menuicons {

namespace {

constexpr float kInset = 0.1f;
constexpr float kCorner = 0.2f;

juce::Rectangle<float> face() {
    const auto side = (float) kSide;
    return juce::Rectangle<float>(side, side).reduced(side * kInset);
}

std::unique_ptr<juce::Drawable> drawableOf(juce::Image img) {
    auto d = std::make_unique<juce::DrawableImage>();
    d->setImage(std::move(img));
    return d;
}

void paintSwatch(juce::Graphics& g, juce::Colour colour) {
    const auto r = face();
    g.setColour(colour);
    g.fillRoundedRectangle(r, r.getWidth() * kCorner);
    g.setColour(Palette::textDim);
    g.drawRoundedRectangle(r.reduced(0.5f), r.getWidth() * kCorner, 1.0f);
}

void paintTick(juce::Graphics& g, juce::Colour over) {
    const auto r = face();
    juce::Path tick;
    tick.startNewSubPath(r.getRelativePoint(0.24f, 0.52f));
    tick.lineTo(r.getRelativePoint(0.43f, 0.7f));
    tick.lineTo(r.getRelativePoint(0.76f, 0.3f));
    g.setColour(contrast::readable(over, juce::Colours::black, juce::Colours::white));
    g.strokePath(tick, juce::PathStrokeType(r.getWidth() * 0.12f, juce::PathStrokeType::curved,
                                            juce::PathStrokeType::rounded));
}

}

std::unique_ptr<juce::Drawable> swatch(juce::Colour colour, bool ticked) {
    juce::Image img(juce::Image::ARGB, kSide, kSide, true);
    {
        juce::Graphics g(img);
        paintSwatch(g, colour);
        if (ticked) paintTick(g, colour);
    }
    return drawableOf(std::move(img));
}

juce::Image rendered(const juce::Drawable& icon) {
    juce::Image img(juce::Image::ARGB, kSide, kSide, true);
    juce::Graphics g(img);
    icon.draw(g, 1.0f);
    return img;
}

}
