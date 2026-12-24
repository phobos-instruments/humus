// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <juce_gui_basics/juce_gui_basics.h>

#include "gui/style/Colours.h"
#include "gui/style/LookAndFeel.h"
#include "gui/common/Localisation.h"
#include "gui/settings/PreviewCard.h"

namespace hum {

class MenuStylePreviewCard : public PreviewCard {
public:
    bool modern = false;

protected:
    juce::String title() const override {
        return modern ? tr("menu-style-preview.modern-cards", "Modern cards") : tr("menu-style-preview.classic-menus", "Classic menus");
    }
    juce::String about() const override {
        return modern ? tr("menu-style-preview.cards-with-breadcrumbs-and-search", "Cards with breadcrumbs and search")
                      : tr("menu-style-preview.nested-submenus-classic-style", "Nested submenus, classic-style");
    }
    void drawMock(juce::Graphics& g, juce::Rectangle<float> area) override {
        if (modern) drawModernMock(g, area);
        else drawClassicMock(g, area);
    }

private:
    static void drawClassicMock(juce::Graphics& g, juce::Rectangle<float> r) {
        const float rowH = juce::jmax(6.0f, r.getHeight() / 9.0f);
        auto menu = r.withWidth(r.getWidth() * 0.52f).withTrimmedBottom(r.getHeight() * 0.18f);
        auto sub = r.withTrimmedLeft(r.getWidth() * 0.44f)
                       .withTrimmedTop(r.getHeight() * 0.22f);
        for (const auto* p : {&menu, &sub}) {
            g.setColour(Palette::panelLight);
            g.fillRoundedRectangle(*p, 4.0f);
            g.setColour(Palette::border);
            g.drawRoundedRectangle(*p, 4.0f, 1.0f);
        }
        auto rows = menu.reduced(5.0f);
        const int n = juce::jmax(3, (int) (rows.getHeight() / rowH));
        for (int i = 0; i < n; ++i) {
            auto row = rows.removeFromTop(rowH).withTrimmedBottom(3.0f);
            const bool hot = i == 2;
            g.setColour(hot ? Palette::accent : Palette::textDim.withAlpha(alpha::mid));
            g.fillRoundedRectangle(row.withWidth(row.getWidth() * (hot ? 0.85f : 0.6f)), 2.0f);
            if (hot) {
                g.setColour(Palette::accent);
                juce::Path chev;
                const float cx = row.getRight() - 4.0f, cy = row.getCentreY();
                chev.addTriangle(cx, cy - 3.0f, cx, cy + 3.0f, cx + 4.0f, cy);
                g.fillPath(chev);
            }
        }
        auto subRows = sub.reduced(5.0f);
        for (int i = 0; i < 4 && subRows.getHeight() > rowH; ++i) {
            auto row = subRows.removeFromTop(rowH).withTrimmedBottom(3.0f);
            g.setColour(Palette::textDim.withAlpha(alpha::mid));
            g.fillRoundedRectangle(row.withWidth(row.getWidth() * 0.7f), 2.0f);
        }
    }

    static void drawModernMock(juce::Graphics& g, juce::Rectangle<float> r) {
        auto crumbs = r.removeFromTop(r.getHeight() * 0.16f);
        float x = crumbs.getX();
        for (int i = 0; i < 3; ++i) {
            const float w = 22.0f + 8.0f * (float) i;
            g.setColour(i == 2 ? Palette::accent.withAlpha(alpha::muted) : Palette::panelLight);
            g.fillRoundedRectangle(x, crumbs.getY(), w, crumbs.getHeight() - 2.0f,
                                   crumbs.getHeight() * 0.5f);
            x += w + 8.0f;
        }
        r.removeFromTop(4.0f);
        auto searchBar = r.removeFromTop(r.getHeight() * 0.18f);
        g.setColour(Palette::panelLight);
        g.fillRoundedRectangle(searchBar, 3.0f);
        g.setColour(Palette::textDim);
        g.drawEllipse(searchBar.getX() + 5.0f, searchBar.getCentreY() - 3.5f, 6.0f, 6.0f, 1.4f);
        r.removeFromTop(5.0f);
        const float gap = 5.0f;
        const float cw = (r.getWidth() - 2.0f * gap) / 3.0f;
        const float ch = (r.getHeight() - gap) / 2.0f;
        for (int row = 0; row < 2; ++row)
            for (int col = 0; col < 3; ++col) {
                const juce::Rectangle<float> card(r.getX() + (float) col * (cw + gap),
                                                  r.getY() + (float) row * (ch + gap), cw, ch);
                g.setColour(Palette::panelLight);
                g.fillRoundedRectangle(card, 3.0f);
                const auto tile = card.reduced(3.0f).removeFromLeft(ch - 6.0f);
                g.setColour(Palette::accent
                                .withRotatedHue(((float) (row * 3 + col) - 2.5f) * 0.03f)
                                .withAlpha(alpha::dim));
                g.fillRoundedRectangle(tile, 2.5f);
                g.setColour(Palette::textDim.withAlpha(alpha::mid));
                g.fillRoundedRectangle(tile.getRight() + 3.0f, card.getCentreY() - 1.5f,
                                       juce::jmax(4.0f, card.getRight() - tile.getRight() - 8.0f),
                                       3.0f, 1.5f);
            }
    }
};

}
