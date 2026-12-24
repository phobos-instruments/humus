// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once

#include <juce_graphics/juce_graphics.h>

#include "core/annotations/Annotation.h"

namespace hum::blurring {

inline constexpr int kSide = 480;

int radiusFor(PictureBlur level, int longSide);
juce::Image blurred(const juce::Image& source, PictureBlur level);

}
