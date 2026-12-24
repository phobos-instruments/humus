// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <functional>
#include <memory>

#include <juce_gui_basics/juce_gui_basics.h>

#include "core/app/WizardFlow.h"
#include "gui/settings/MenuStylePreview.h"
#include "gui/sheet/TallPage.h"

namespace hum {

class EngineHost;
class AudioSettingsPanel;
class MidiSettingsView;

class SetupWizard : public juce::Component {
public:
    struct Callbacks {
        std::function<void()> onAppearanceChanged;
        std::function<void()> onFinished;
    };

    SetupWizard(EngineHost& host, Callbacks cbs, bool firstBoot);
    ~SetupWizard() override;

    void resized() override;
    void paint(juce::Graphics& g) override;
    bool keyPressed(const juce::KeyPress& k) override;

    void showPageForTest(wizard::Page p) { setPage(p); }
    void finishForTest() { finish(); }
    juce::ToggleButton& updatesForTest() { return updatesToggle_; }
    juce::ToggleButton& telemetryForTest() { return telemetryToggle_; }

private:
    class ThemeGallery;

    void setPage(wizard::Page p);
    void finish();
    juce::Rectangle<int> contentArea() const;
    std::vector<juce::String> summary() const;

    EngineHost& host_;
    Callbacks cbs_;
    const bool firstBoot_;
    wizard::Page page_ = wizard::kAudio;
    bool sawPrivacyPage_ = false;

    std::unique_ptr<AudioSettingsPanel> audio_;
    std::unique_ptr<MidiSettingsView> midi_;
    PageScroll audioScroll_, midiScroll_;
    std::unique_ptr<ThemeGallery> themes_;
    juce::Label hintLabel_, menuStyleLabel_;
    MenuStylePreviewCard classicCard_, modernCard_;
    juce::ToggleButton telemetryToggle_, updatesToggle_;

    juce::TextButton backBtn_, nextBtn_, skipBtn_;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SetupWizard)
};

}
