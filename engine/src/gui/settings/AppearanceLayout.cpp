// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include <algorithm>
#include <initializer_list>

#include "gui/settings/AppearanceSettingsView.h"
#include "gui/sheet/SheetCard.h"

namespace hum {

namespace {

constexpr int kColumns = 3;
constexpr int kMostCellW = 170;
constexpr int kCellGap = 10;
constexpr int kSwatchLabelH = 18;
constexpr int kSwatchH = 26;
constexpr int kSwatchRowGap = 8;
constexpr int kGridPad = 8;
constexpr int kButtonGap = 8;
constexpr int kChoiceW = 240;
constexpr int kSliderW = 360;
constexpr int kPreviewW = 240;
constexpr int kPreviewH = 196;
constexpr int kPreviewGap = 12;

int swatchRows() { return (AppearanceSettingsView::kNumRolesForLayout + kColumns - 1) / kColumns; }

}

void AppearanceSettingsView::placeSwatches(juce::Rectangle<int> grid) {
    const int cellW = std::min(kMostCellW, (grid.getWidth() + kCellGap) / kColumns);
    for (int r = 0; r < kNumRoles; ++r) {
        auto cell = juce::Rectangle<int>(grid.getX() + (r % kColumns) * cellW,
                                         grid.getY() + (r / kColumns) * (kSwatchLabelH + kSwatchH + kSwatchRowGap),
                                         cellW - kCellGap, kSwatchLabelH + kSwatchH);
        swatchLabels_[(size_t) r]->setBounds(cell.removeFromTop(kSwatchLabelH));
        swatches_[(size_t) r]->setBounds(cell);
    }
}

int AppearanceSettingsView::arrange(int width, bool apply) {
    sheet::CardFlow flow(width, apply, &shapes_);
    flow.title(title_, &about_);

    flow.open();
    flow.beside(themeLabel_, themeCombo_, kChoiceW, rollThemeBtn_, rollThemeBtn_.bestWidth());
    flow.rule();
    flow.gap(kGridPad);
    const auto grid = flow.take(swatchRows() * (kSwatchLabelH + kSwatchH + kSwatchRowGap) - kSwatchRowGap);
    if (apply) placeSwatches(grid);
    flow.gap(kGridPad);
    const auto buttons = flow.take(sheet::kRowH).withSizeKeepingCentre(flow.inner(), sheet::kControlH);
    if (apply) {
        auto row = buttons;
        for (auto* b : {&saveCustomBtn_, &deleteThemeBtn_, &exportThemeBtn_, &importThemeBtn_}) {
            b->setBounds(row.removeFromLeft(std::min(b->bestWidth(), row.getWidth())));
            row.removeFromLeft(kButtonGap);
        }
    }
    flow.rule();
    flow.labelled(brightnessLabel_, brightness_, kSliderW);
    flow.rule();
    flow.labelled(contrastLabel_, contrast_, kSliderW);
    flow.close();

    flow.open();
    flow.labelled(languageLabel_, languageCombo_, kChoiceW);
    flow.rule();
    const auto lights = flow.take(sheet::kRowH).withSizeKeepingCentre(flow.inner(), sheet::kControlH);
    if (apply) flowLights_.setBounds(lights);
    flow.rule();
    flow.labelled(scrollLabel_, scrollCombo_, kChoiceW);
    flow.close();

    flow.open();
    const auto previews = [&](std::initializer_list<juce::Component*> cards) {
        const auto row = flow.take(kPreviewH);
        if (apply) {
            const int n = (int) cards.size(), w = std::min(kPreviewW, (row.getWidth() - (n - 1) * kPreviewGap) / n);
            int x = row.getX();
            for (auto* card : cards) {
                card->setBounds(x, row.getY(), w, kPreviewH);
                x += w + kPreviewGap;
            }
        }
        flow.gap(kGridPad);
    };
    flow.head(menuStyleLabel_);
    previews({&classicCard_, &modernCard_});
    flow.close();

    flow.open();
    flow.head(cordStyleLabel_);
    previews({&cordCards_[0], &cordCards_[1], &cordCards_[2]});
    flow.close();
    return flow.end();
}

void AppearanceSettingsView::resized() { arrange(getWidth(), true); }

}
