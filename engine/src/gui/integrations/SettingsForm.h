// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <functional>
#include <memory>
#include <string>
#include <vector>

#include <juce_gui_basics/juce_gui_basics.h>

#include "gui/integrations/IntegrationsStore.h"
#include "gui/integrations/SettingFieldList.h"
#include "gui/sheet/SheetBanner.h"

namespace hum::integrations {

class IntegrationRuntime;

class SettingsForm : public juce::Component {
public:
    static constexpr int kWidth = 600;
    static constexpr int kMargin = 16;
    static constexpr int kTallestList = 560;

    SettingsForm(Installed installed, IntegrationRuntime* runtime);
    ~SettingsForm() override;

    std::function<void(const std::string& key)> onSaved;
    std::function<void()> onAsked;

    const std::string& integration() const { return installed_.manifest.id; }
    void setReason(const juce::String& reason);
    void reread();

    bool shownForTest(const std::string& key) const { return fields_.shownForTest(key); }
    void commitForTest(const std::string& key, const std::string& text) { fields_.commitForTest(key, text); }
    bool markedForTest(const std::string& key) const { return fields_.markedForTest(key); }
    juce::String textForTest(const std::string& key) const { return fields_.textForTest(key); }
    int topForTest(const std::string& key) const;
    std::string storedForTest(const std::string& key) const { return fields_.storedForTest(key); }
    std::vector<std::string> optionsForTest(const std::string& key) const { return fields_.optionsForTest(key); }
    juce::StringArray optionsShownForTest(const std::string& key) const { return fields_.optionsShownForTest(key); }
    void typeForTest(const std::string& key, const std::string& text) { fields_.typeForTest(key, text); }
    juce::TextButton* sideForTest(const std::string& key) const { return fields_.sideForTest(key); }
    void pressForTest(const std::string& button);
    juce::String statusForTest() const { return status_.getText(); }
    int pendingForTest() const { return fields_.pendingForTest(); }
    bool showsAllForTest() const;
    juce::ToggleButton& aiClientsForTest() { return aiClients_; }
    SettingFieldList& fieldsForTest() { return fields_; }
    SheetBanner::Mood moodForTest() const { return banner_.mood(); }

    void paint(juce::Graphics& g) override;
    void resized() override;

private:
    void fit();
    bool costsNow() const;
    SheetBanner::Mood moodNow() const;
    void press(const ButtonSpec& button);

    Installed installed_;
    SheetBanner banner_;
    juce::Label reason_, status_;
    SettingFieldList fields_;
    juce::Viewport viewport_;
    SheetTick aiClients_;
    juce::Label aiClientsNote_;
    std::vector<std::unique_ptr<SheetButton>> buttons_;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SettingsForm)
};

}
