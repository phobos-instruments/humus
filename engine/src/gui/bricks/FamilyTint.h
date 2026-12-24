// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <string>

#include <juce_graphics/juce_graphics.h>

#include "core/packs/Categories.h"
#include "gui/host/BrickHost.h"
#include "gui/style/LookAndFeel.h"

namespace hum {

inline juce::Colour familyTint(BrickHost& host, const std::string& organism) {
    if (const auto* cm = host.model().byName(organism)) return Palette::familyAccent(familyOf(cm->displayClass));
    return Palette::accent;
}

}
