// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <vector>

#include <juce_gui_basics/juce_gui_basics.h>

#include "gui/assistant/TranscriptLayout.h"
#include "gui/assistant/TranscriptLines.h"
#include "gui/common/Localisation.h"
#include "gui/style/Colours.h"
#include "gui/style/LookAndFeel.h"

namespace hum::transcript {

inline juce::String foldWords(const Fold& f, const std::vector<Say>& says) {
    if (f.live) return says[(size_t) f.last].raw;
    const auto count = (long long) f.steps();
    if (f.failed == 0)
        return trn("assistant-transcript.steps", "{count} step", "{count} steps", count, {{"count", juce::String(count)}});
    return trn("assistant-transcript.steps-failed", "{count} steps, {failed} failed", "{count} steps, {failed} failed",
               (long long) f.failed, {{"count", juce::String(count)}, {"failed", juce::String(f.failed)}});
}

inline void paintFold(juce::Graphics& g, const Fold& f, const std::vector<Say>& says) {
    const auto row = f.row;
    const auto chevron = juce::String::fromUTF8(f.open ? "\xe2\x96\xbe" : "\xe2\x96\xb8");
    g.setFont(juce::FontOptions(11.5f));
    g.setColour(Palette::textDim);
    g.drawText(chevron, row.withWidth(Room::kStepIndent), juce::Justification::centredLeft, false);
    if (f.failed > 0 && !f.live) {
        g.setColour(Palette::warnAmber());
        g.fillEllipse(row.getX() + Room::kStepIndent - 9.0f, row.getCentreY() - 2.5f, 5.0f, 5.0f);
    }
    g.setColour(f.live ? Palette::text : Palette::textDim);
    g.drawText(foldWords(f, says), row.withTrimmedLeft(Room::kStepIndent), juce::Justification::centredLeft, true);
}

inline void paintBox(juce::Graphics& g, const Say& s) {
    if (s.box.isEmpty()) return;
    switch (s.voice) {
        case Voice::You:
            g.setColour(Palette::accent.withAlpha(alpha::scrim));
            g.fillRoundedRectangle(s.box, Room::kRadius);
            g.setColour(Palette::accent.withAlpha(alpha::muted));
            g.drawRoundedRectangle(s.box.reduced(0.5f), Room::kRadius, 1.0f);
            break;
        case Voice::Error:
            g.setColour(Palette::warnAmber().withAlpha(alpha::scrim));
            g.fillRoundedRectangle(s.box, Room::kCardRadius);
            g.setColour(Palette::warnAmber().withAlpha(alpha::dim));
            g.drawRoundedRectangle(s.box.reduced(0.5f), Room::kCardRadius, 1.0f);
            break;
        case Voice::Skill:
            g.setColour(Palette::accent.withAlpha(alpha::mid));
            g.drawRoundedRectangle(s.box.reduced(0.5f), s.box.getHeight() * 0.5f, 1.0f);
            break;
        default:
            g.setColour(Palette::panelLight.withAlpha(alpha::dim));
            g.fillRoundedRectangle(s.box, Room::kCardRadius);
            g.setColour(Palette::border);
            g.drawRoundedRectangle(s.box.reduced(0.5f), Room::kCardRadius, 1.0f);
            break;
    }
}

}
