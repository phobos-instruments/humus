// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <initializer_list>

#include "core/cords/CordPath.h"
#include "gui/common/CordStyleNames.h"
#include "gui/common/Localisation.h"
#include "gui/settings/PreviewCard.h"

namespace hum {

class CordStylePreviewCard : public PreviewCard {
public:
    explicit CordStylePreviewCard(CordStyle style) : style_(style) {}
    CordStyle style() const { return style_; }

protected:
    juce::String title() const override { return shownNameOf(style_); }
    juce::String about() const override {
        switch (style_) {
            case CordStyle::Straight: return tr("cord-style-preview.port-to-port", "Port to port");
            case CordStyle::RightAngles: return tr("cord-style-preview.level-and-upright", "Level and upright");
            case CordStyle::Loose: break;
        }
        return tr("cord-style-preview.soft-curves", "Soft curves");
    }
    void drawMock(juce::Graphics& g, juce::Rectangle<float> r) override {
        const juce::Rectangle<float> box(r.getWidth() * 0.36f, r.getHeight() * 0.2f);
        const auto left = box.withPosition(r.getX(), r.getY());
        const auto right = box.withPosition(r.getRight() - box.getWidth(), r.getY());
        const auto below = box.withPosition(r.getCentreX() - box.getWidth() / 2.0f, r.getBottom() - box.getHeight());
        const auto cord = [&](juce::Point<float> from, juce::Point<float> to, float lift) {
            const auto path = cords::pathOf({from.x, from.y}, {to.x, to.y}, {style_, {}}, lift);
            juce::Path line;
            line.startNewSubPath(from);
            for (const auto& s : cords::samplesOf(path)) line.lineTo(s.at.x, s.at.y);
            g.setColour(Palette::cord);
            g.strokePath(line, juce::PathStrokeType(2.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        };
        for (const float side : {0.0f, 1.0f}) {
            const float port = 10.0f + 10.0f * side, lane = 8.0f * side;
            cord({left.getX() + port, left.getBottom()}, {below.getX() + port, below.getY()}, -lane);
            cord({right.getX() + port, right.getBottom()}, {below.getX() + port + 24.0f, below.getY()}, lane);
        }
        for (const auto& b : {left, right, below}) {
            g.setColour(Palette::panelLight);
            g.fillRoundedRectangle(b, 4.0f);
            g.setColour(Palette::border);
            g.drawRoundedRectangle(b, 4.0f, 1.0f);
        }
    }

private:
    const CordStyle style_;
};

}
