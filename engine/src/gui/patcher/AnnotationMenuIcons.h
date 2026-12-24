// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once

#include <memory>

#include <juce_gui_basics/juce_gui_basics.h>

namespace hum {

namespace menuicons {

constexpr int kSide = 32;

std::unique_ptr<juce::Drawable> swatch(juce::Colour colour, bool ticked);
juce::Image rendered(const juce::Drawable& icon);

}

}
