// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <functional>
#include <memory>

#include <juce_gui_basics/juce_gui_basics.h>

#include "gui/settings/Appearance.h"

namespace hum {

namespace integrations {
class SettingsSections;
}

class SettingsHost;
class AppearanceSettingsView;
class MidiSettingsView;

class SettingsComponent : public juce::Component,
                          private juce::ListBoxModel {
public:
    enum Category { kAudio = 0, kAppearance, kIntegrations, kLicense, kMidi, kPacks, kPlugins, kVideo,
                    kNumCategories };
    static constexpr int kMinWidth = 700;
    static constexpr int kMinHeight = 560;

    explicit SettingsComponent(std::function<void()> onAppearanceChanged,
                               SettingsHost* host = nullptr);
    ~SettingsComponent() override;

    void selectCategory(int index);
    int category() const { return category_; }
    integrations::SettingsSections& sectionsForTest() { return *sections_; }

    std::function<void()> onPacksChanged;
    std::function<void()> onLanguageChanged;
    std::function<void()> onPluginsChanged;
    std::function<void(int, int)> onSized;

    void resized() override;
    void paint(juce::Graphics&) override;

private:
    int getNumRows() override { return kNumCategories; }
    void paintListBoxItem(int row, juce::Graphics&, int w, int h, bool selected) override;
    void selectedRowsChanged(int lastRow) override;
    void showCategory(int index);
    juce::Component* sectionPage(int index) const;
    void layOutWithSections(juce::Component& page, juce::Rectangle<int> area);

    juce::ListBox categories_{"categories", this};
    std::unique_ptr<AppearanceSettingsView> appearanceView_;
    std::unique_ptr<MidiSettingsView> midiView_;
    std::unique_ptr<juce::Component> audioView_;
    std::unique_ptr<juce::Component> packsView_;
    std::unique_ptr<juce::Component> pluginsView_;
    std::unique_ptr<juce::Component> licenseView_;
    std::unique_ptr<juce::Component> videoView_;
    std::unique_ptr<juce::Component> integrationsView_;
    std::unique_ptr<integrations::SettingsSections> sections_;
    juce::Component sectionHolder_;
    juce::Viewport sectionViewport_;
    int category_ = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SettingsComponent)
};

}
