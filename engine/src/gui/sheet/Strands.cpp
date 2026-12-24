// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/sheet/Strands.h"

#include <cmath>

#include "gui/style/Colours.h"
#include "hum/dsp/DspMath.h"

namespace hum {

namespace {

constexpr int kStrands = 15;
constexpr int kStep = 4;
constexpr int kFineStep = 2;
constexpr int kFineBelow = 200;
constexpr double kFaintUntil = 0.5;
constexpr float kWeight = 1.1f;

}

void Strands::paint(juce::Graphics& g, juce::Rectangle<int> area) const {
    juce::Random rng(seed);
    const float x0 = (float) area.getX(), y0 = (float) area.getY();
    const float w = (float) area.getWidth(), h = (float) area.getHeight();
    const int step = area.getWidth() < kFineBelow ? kFineStep : kStep;
    const float from = w * startsAt, knot = w * (0.66f + 0.12f * rng.nextFloat()), middle = h * (0.40f + 0.20f * rng.nextFloat());
    const float slow = 1.1f + rng.nextFloat(), quick = 2.6f + 1.6f * rng.nextFloat(), turn = rng.nextFloat() * (float) kTwoPi;
    for (int i = 0; i < kStrands; ++i) {
        const float lane = (float) i / (float) (kStrands - 1) * 2.0f - 1.0f;
        juce::Path strand;
        for (int x = (int) from; x <= area.getWidth() + step; x += step) {
            const float t = ((float) x - from) / (w - from);
            const float away = ((float) x - knot) / (w * 0.30f);
            const float spread = h * (0.10f + 0.46f * (1.0f - std::exp(-away * away)));
            const float y = middle + lane * spread + h * 0.13f * std::sin(turn + t * slow * (float) kTwoPi + lane * 0.9f)
                            + h * 0.035f * std::sin(turn * 2.0f + t * quick * (float) kTwoPi + lane * 2.4f);
            if (x == (int) from) strand.startNewSubPath(x0 + (float) x, y0 + y);
            else strand.lineTo(x0 + (float) x, y0 + y);
        }
        const float weight = 1.0f - 0.65f * std::abs(lane);
        if (fadesIn) {
            juce::ColourGradient fade(ink.withAlpha(alpha::none), x0 + from, y0, ink.withAlpha(alpha::mid * weight), x0 + w, y0, false);
            fade.addColour(kFaintUntil, ink.withAlpha(alpha::wash * weight));
            g.setGradientFill(fade);
        } else {
            g.setColour(ink.withAlpha(alpha::mid * weight));
        }
        g.strokePath(strand, juce::PathStrokeType(kWeight, juce::PathStrokeType::curved));
    }
}

}
