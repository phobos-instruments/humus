// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include "core/cords/CordShape.h"
#include "gui/common/Localisation.h"

namespace hum {

inline juce::String shownNameOf(CordStyle style) {
    switch (style) {
        case CordStyle::Straight: return tr("cord-style.straight", "Straight");
        case CordStyle::RightAngles: return tr("cord-style.right-angles", "Right Angles");
        case CordStyle::Loose: break;
    }
    return tr("cord-style.loose", "Loose");
}

}
