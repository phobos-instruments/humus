// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <juce_gui_basics/juce_gui_basics.h>

#include "gui/app/AppSettings.h"

namespace hum::scrolling {

enum class Direction { System = 0, Natural = 1, Standard = 2 };

inline constexpr const char* kSettingKey = "ui.scrollDirection";

inline Direction chosen() {
    return (Direction) juce::jlimit(0, 2, AppSettings::instance().getInt(kSettingKey, 0));
}

inline void choose(Direction d) { AppSettings::instance().set(kSettingKey, (int) d); }

inline juce::MouseWheelDetails oriented(juce::MouseWheelDetails w, Direction d) {
    const bool flip = (d == Direction::Natural && !w.isReversed) || (d == Direction::Standard && w.isReversed);
    if (!flip) return w;
    w.deltaX = -w.deltaX;
    w.deltaY = -w.deltaY;
    w.isReversed = !w.isReversed;
    return w;
}

inline juce::MouseWheelDetails oriented(const juce::MouseWheelDetails& w) { return oriented(w, chosen()); }

}
