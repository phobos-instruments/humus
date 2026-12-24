// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <vector>

#include <juce_graphics/juce_graphics.h>

namespace hum::viewlevels {

struct VideoWindow {
    juce::Rectangle<int> bounds;
    bool onTop = false;
    bool fillsDisplay = false;
};

inline int displayOf(const std::vector<juce::Rectangle<int>>& displays, juce::Rectangle<int> r) {
    int best = -1;
    int bestArea = 0;
    for (int i = 0; i < (int) displays.size(); ++i) {
        if (displays[(size_t) i].contains(r.getCentre())) return i;
        const auto shared = displays[(size_t) i].getIntersection(r);
        if (shared.getWidth() * shared.getHeight() > bestArea) {
            bestArea = shared.getWidth() * shared.getHeight();
            best = i;
        }
    }
    return best;
}

inline bool onFilledDisplay(const std::vector<juce::Rectangle<int>>& displays, juce::Rectangle<int> view,
                            const std::vector<VideoWindow>& videos) {
    const int home = displayOf(displays, view);
    for (const auto& v : videos)
        if (v.fillsDisplay && home >= 0 && displayOf(displays, v.bounds) == home) return true;
    return false;
}

inline bool liftsOver(const std::vector<juce::Rectangle<int>>& displays, juce::Rectangle<int> view,
                      const std::vector<VideoWindow>& videos) {
    const int home = displayOf(displays, view);
    for (const auto& v : videos)
        if (v.onTop && !v.fillsDisplay && home >= 0 && displayOf(displays, v.bounds) == home) return true;
    return false;
}

}
