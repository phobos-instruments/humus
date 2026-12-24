// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace hum {

class AppTooltips : public juce::TooltipWindow {
public:
    static constexpr int kDelayMs = 600;

    AppTooltips() : juce::TooltipWindow(nullptr, kDelayMs) { setOpaque(false); }
};

}
