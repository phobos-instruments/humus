// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <algorithm>
#include <memory>

#include <juce_gui_basics/juce_gui_basics.h>

#include "gui/style/LookAndFeel.h"

namespace hum {

inline juce::Path heartPath(juce::Rectangle<float> r) {
    const float s = std::min(r.getWidth(), r.getHeight()) * 0.55f;
    const auto c = r.getCentre();
    juce::Path heart;
    heart.startNewSubPath(c.x, c.y + s * 0.45f);
    heart.cubicTo(c.x - s * 0.9f, c.y - s * 0.1f, c.x - s * 0.45f, c.y - s * 0.75f, c.x, c.y - s * 0.3f);
    heart.cubicTo(c.x + s * 0.45f, c.y - s * 0.75f, c.x + s * 0.9f, c.y - s * 0.1f, c.x, c.y + s * 0.45f);
    heart.closeSubPath();
    return heart;
}

inline std::unique_ptr<juce::Drawable> heartDrawable(bool filled) {
    auto d = std::make_unique<juce::DrawablePath>();
    d->setPath(heartPath({0.0f, 0.0f, 16.0f, 16.0f}));
    if (filled) {
        d->setFill(Palette::accent);
    } else {
        d->setFill(juce::Colours::transparentBlack);
        d->setStrokeFill(Palette::textDim);
        d->setStrokeType(juce::PathStrokeType(1.2f));
    }
    return d;
}

}
