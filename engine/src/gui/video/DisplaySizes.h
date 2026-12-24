// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <vector>

#include <juce_gui_basics/juce_gui_basics.h>

#include "gui/video/WindowFloat.h"

namespace hum {

inline windowfloat::DisplaySize displaySizeOf(const juce::Displays::Display& display) {
    return {display.totalArea.getWidth(), display.totalArea.getHeight(), display.scale};
}

inline std::vector<windowfloat::DisplaySize> connectedDisplaySizes() {
    std::vector<windowfloat::DisplaySize> sizes;
    for (const auto& display : juce::Desktop::getInstance().getDisplays().displays)
        sizes.push_back(displaySizeOf(display));
    return sizes;
}

}
