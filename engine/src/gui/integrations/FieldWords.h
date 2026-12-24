// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <cmath>

#include <juce_core/juce_core.h>

#include "gui/common/Localisation.h"

namespace hum::integrations {

inline juce::String plainNumber(double v) { return v == std::floor(v) ? juce::String((juce::int64) v) : juce::String(v); }

inline juce::String rangeText(bool hasMinimum, double minimum, bool hasMaximum, double maximum) {
    const auto low = plainNumber(minimum);
    const auto high = plainNumber(maximum);
    if (hasMinimum && hasMaximum) return tr("command-prompt.range", "{low} to {high}", {{"low", low}, {"high", high}});
    if (hasMinimum) return tr("command-prompt.at-least", "at least {low}", {{"low", low}});
    if (hasMaximum) return tr("command-prompt.at-most", "at most {high}", {{"high", high}});
    return {};
}

}
