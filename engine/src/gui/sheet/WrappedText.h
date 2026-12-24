// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <algorithm>

#include <juce_gui_basics/juce_gui_basics.h>

namespace hum {

inline int wrappedHeight(const juce::Label& l, int width, int lineHeight, int moreLineHeight) {
    juce::AttributedString text;
    text.append(l.getText(), l.getFont());
    juce::TextLayout layout;
    layout.createLayout(text, (float) std::max(1, width - l.getBorderSize().getLeftAndRight()));
    return lineHeight + std::max(0, layout.getNumLines() - 1) * moreLineHeight;
}

inline bool showsAllOf(const juce::Label& l, int lineHeight, int moreLineHeight) {
    return l.getHeight() >= wrappedHeight(l, l.getWidth(), lineHeight, moreLineHeight);
}

}
