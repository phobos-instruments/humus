// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <array>
#include <functional>
#include <memory>

#include <juce_gui_basics/juce_gui_basics.h>

#include "gui/common/Localisation.h"
#include "gui/settings/ColourSwatch.h"
#include "gui/settings/CordStylePreview.h"
#include "gui/settings/MenuStylePreview.h"
#include "gui/sheet/CardFlow.h"
#include "gui/sheet/SheetButton.h"
#include "gui/sheet/TallPage.h"
#include "gui/style/LookAndFeel.h"

namespace hum {

class AppearanceSettingsView : public TallPage {
public:
    static constexpr int kUserThemeBase = 200;
    static constexpr int kCustomComboId = 100;
    static constexpr int kNumRolesForLayout = 9;

    explicit AppearanceSettingsView(std::function<void()> onAppearanceChanged);

    std::function<void()> onLanguageChanged;

    int preferredHeight(int width) override { return arrange(width, false); }
    void resized() override;
    void paint(juce::Graphics& g) override { shapes_.paint(g); }

    bool showsAllForTest() const { return sheet::showsAllIn(*this); }
    PreviewCard& cordCardForTest(CordStyle style) { return cordCards_[(size_t) style]; }

private:
    int arrange(int width, bool apply);
    void placeSwatches(juce::Rectangle<int> grid);

    static constexpr int kNumRoles = kNumRolesForLayout;

    void rebuildFromState();
    void rebuildThemeCombo();
    void promptSaveTheme();
    void rollTheme();
    void updateThemeButtons();
    void exportTheme();
    void importTheme();
    void pushAppearance();
    void applyMenuStyle(bool modern);
    void buildCordStyle();
    void showCordStyle();
    void buildScrollChoice();
    ThemeColours coloursFromSwatches() const;
    void setSwatches(const ThemeColours&);

    std::function<void()> onAppearanceChanged_;

    juce::Label title_, about_;
    juce::Label themeLabel_;
    juce::ComboBox themeCombo_;
    juce::Label languageLabel_;
    juce::ComboBox languageCombo_;

    std::array<std::unique_ptr<ColourSwatch>, kNumRoles> swatches_;
    std::array<std::unique_ptr<juce::Label>, kNumRoles> swatchLabels_;
    SheetButton rollThemeBtn_{tr("settings.roll-theme", "Random"), SheetButton::Weight::Framed};
    SheetButton saveCustomBtn_{tr("settings.save-theme", "Save Theme..."), SheetButton::Weight::Framed};
    SheetButton deleteThemeBtn_{tr("settings.delete-theme", "Delete Theme"), SheetButton::Weight::Framed};
    SheetButton exportThemeBtn_{tr("settings.export-theme", "Export..."), SheetButton::Weight::Framed};
    SheetButton importThemeBtn_{tr("settings.import-theme", "Import..."), SheetButton::Weight::Framed};
    std::unique_ptr<juce::FileChooser> chooser_;

    juce::Label brightnessLabel_, contrastLabel_;
    juce::Slider brightness_, contrast_;
    SheetTick flowLights_{{}};
    juce::Label scrollLabel_;
    juce::ComboBox scrollCombo_;

    juce::Label menuStyleLabel_;
    MenuStylePreviewCard classicCard_, modernCard_;
    juce::Label cordStyleLabel_;
    std::array<CordStylePreviewCard, 3> cordCards_{CordStylePreviewCard{CordStyle::Loose},
                                                   CordStylePreviewCard{CordStyle::Straight},
                                                   CordStylePreviewCard{CordStyle::RightAngles}};
    sheet::CardShapes shapes_;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(AppearanceSettingsView)
};

}
