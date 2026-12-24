// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/settings/SettingsComponent.h"

#include <algorithm>
#include <iterator>
#include <string_view>

#include "core/integrations/Contributes.h"
#include "gui/app/AppSettings.h"
#include "gui/integrations/IntegrationsView.h"
#include "gui/integrations/SettingsSections.h"
#include "gui/plugins/OrganismManagerView.h"
#include "gui/plugins/PluginManagerView.h"
#include "gui/settings/AppearanceSettingsView.h"
#include "gui/settings/AudioSettingsPanel.h"
#include "gui/settings/LicensePanel.h"
#include "gui/settings/MidiSettingsView.h"
#include "gui/settings/ThemeStore.h"
#include "gui/settings/VideoCacheSettingsView.h"
#include "gui/sheet/TallPage.h"
#include "gui/style/LookAndFeel.h"
#include "gui/common/Localisation.h"

namespace hum {

namespace {

struct SectionPage {
    std::string_view name;
    int category;
    int height;
    bool stretches;
};

constexpr SectionPage kPages[] = {
    {integrations::kAudioPage, SettingsComponent::kAudio, 420, true},
    {integrations::kGraphicsPage, SettingsComponent::kAppearance, 560, true},
    {integrations::kMidiPage, SettingsComponent::kMidi, 560, true},
    {integrations::kVideoPage, SettingsComponent::kVideo, 290, false},
};
static_assert(std::size(kPages) == integrations::kSectionPages.size());

const SectionPage* pageOf(int category) {
    for (const auto& p : kPages)
        if (p.category == category) return &p;
    return nullptr;
}

}

SettingsComponent::SettingsComponent(std::function<void()> onAppearanceChanged,
                                     SettingsHost* host) {
    addAndMakeVisible(categories_);
    categories_.setRowHeight(24);

    appearanceView_ = std::make_unique<AppearanceSettingsView>(std::move(onAppearanceChanged));
    appearanceView_->onLanguageChanged = [this] { if (onLanguageChanged) onLanguageChanged(); };
    midiView_ = std::make_unique<MidiSettingsView>(host);
    videoView_ = std::make_unique<VideoCacheSettingsView>();
    audioView_ = std::make_unique<AudioSettingsPanel>(host);
    auto packs = std::make_unique<OrganismManagerView>();
    packs->onPacksChanged = [this] { if (onPacksChanged) onPacksChanged(); };
    packsView_ = std::move(packs);
    addChildComponent(*packsView_);
    auto plugins = std::make_unique<PluginManagerView>();
    plugins->onPluginsChanged = [this] { if (onPluginsChanged) onPluginsChanged(); };
    pluginsView_ = std::move(plugins);
    addChildComponent(*pluginsView_);
    licenseView_ = std::make_unique<LicensePanel>();
    addChildComponent(*licenseView_);
    integrationsView_ = std::make_unique<integrations::IntegrationsView>(host != nullptr ? host->commandCalls() : nullptr);
    addChildComponent(*integrationsView_);
    sections_ = std::make_unique<integrations::SettingsSections>(host != nullptr ? host->commandCalls() : nullptr,
                                                                 host != nullptr ? host->integrationRuntime() : nullptr);
    sections_->onHeight = [this] { resized(); };
    sectionHolder_.addAndMakeVisible(*sections_);
    for (const auto& p : kPages) {
        sectionHolder_.addChildComponent(sectionPage(p.category));
        if (auto* tall = dynamic_cast<TallPage*>(sectionPage(p.category))) tall->onHeight = [this] { resized(); };
    }
    sectionViewport_.setViewedComponent(&sectionHolder_, false);
    sectionViewport_.setScrollBarsShown(true, false);
    addChildComponent(sectionViewport_);

    categories_.selectRow(0);
    showCategory(0);
    setSize(kMinWidth, kMinHeight);
}

SettingsComponent::~SettingsComponent() = default;

void SettingsComponent::selectedRowsChanged(int lastRow) {
    if (lastRow >= 0) showCategory(lastRow);
}

void SettingsComponent::selectCategory(int index) {
    if (index >= 0 && index < kNumCategories) categories_.selectRow(index);
}

void SettingsComponent::showCategory(int index) {
    category_ = index;
    appearanceView_->setVisible(index == kAppearance);
    audioView_->setVisible(index == kAudio);
    midiView_->setVisible(index == kMidi);
    packsView_->setVisible(index == kPacks);
    pluginsView_->setVisible(index == kPlugins);
    licenseView_->setVisible(index == kLicense);
    videoView_->setVisible(index == kVideo);
    integrationsView_->setVisible(index == kIntegrations);
    const auto* page = pageOf(index);
    sectionViewport_.setVisible(page != nullptr);
    sectionViewport_.setViewPosition(0, 0);
    sections_->showPage(page != nullptr ? page->name : std::string_view());
    if (index == kLicense)
        static_cast<LicensePanel*>(licenseView_.get())->refresh();
    if (index == kVideo)
        static_cast<VideoCacheSettingsView*>(videoView_.get())->refresh();
    if (index == kIntegrations)
        static_cast<integrations::IntegrationsView*>(integrationsView_.get())->refresh();
    resized();
}

void SettingsComponent::paintListBoxItem(int row, juce::Graphics& g, int w, int h, bool selected) {
    static const char* const names[][2] = {
        {"settings-category.audio", "Audio"},
        {"settings-category.graphics", "Graphics & UI"}, {"settings-category.integrations", "Integrations"},
        {"settings-category.license", "License & Privacy"},
        {"settings-category.midi", "MIDI & OSC"}, {"settings-category.packs", "Packs"},
        {"settings-category.plugins", "Plugins"}, {"settings-category.video", "Video"}};
    static_assert(std::size(names) == kNumCategories);
    if (row < 0 || row >= kNumCategories) return;
    g.fillAll(selected ? Palette::accentDim : Palette::panel);
    g.setColour(selected ? juce::Colours::white : Palette::text);
    g.setFont(13.0f);
    g.drawText(tr(names[row][0], names[row][1]), 10, 0, w - 12, h, juce::Justification::centredLeft, true);
}

void SettingsComponent::paint(juce::Graphics& g) {
    g.fillAll(Palette::background);
    g.setColour(Palette::border);
    g.fillRect(150, 0, 1, getHeight());
}

juce::Component* SettingsComponent::sectionPage(int index) const {
    switch (index) {
        case kAudio: return audioView_.get();
        case kAppearance: return appearanceView_.get();
        case kMidi: return midiView_.get();
        case kVideo: return videoView_.get();
        default: return nullptr;
    }
}

void SettingsComponent::layOutWithSections(juce::Component& page, juce::Rectangle<int> area) {
    sectionViewport_.setBounds(area);
    const int added = sections_->preferredHeight(area.getWidth() - sectionViewport_.getScrollBarThickness());
    const auto* shape = pageOf(category_);
    const int left = area.getHeight() - added;
    auto* tall = dynamic_cast<TallPage*>(&page);
    const int wanted = tall != nullptr ? tall->preferredHeight(area.getWidth() - sectionViewport_.getScrollBarThickness())
                       : added == 0    ? area.getHeight()
                                       : shape->height;
    const int pageH = shape->stretches ? std::max(wanted, left) : wanted;
    const bool scrolls = pageH + added > area.getHeight();
    const int width = area.getWidth() - (scrolls ? sectionViewport_.getScrollBarThickness() : 0);
    sectionHolder_.setSize(width, std::max(pageH + added, area.getHeight()));
    page.setBounds(0, 0, width, pageH);
    sections_->setBounds(0, pageH, width, added);
}

void SettingsComponent::resized() {
    if (onSized) onSized(getWidth(), getHeight());
    auto area = getLocalBounds();
    categories_.setBounds(area.removeFromLeft(150));

    if (auto* page = sectionPage(category_)) { layOutWithSections(*page, area); return; }
    if (category_ == kPacks) { packsView_->setBounds(area); return; }
    if (category_ == kPlugins) { pluginsView_->setBounds(area); return; }
    if (category_ == kLicense) { licenseView_->setBounds(area); return; }
    if (category_ == kIntegrations) integrationsView_->setBounds(area);
}

}
