// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <functional>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

#include <juce_gui_basics/juce_gui_basics.h>

#include "gui/integrations/SettingFieldList.h"

namespace hum::integrations {

class CommandCalls;
class IntegrationRuntime;

class SettingsSections : public juce::Component, private juce::ChangeListener {
public:
    SettingsSections(CommandCalls* calls, IntegrationRuntime* runtime);
    ~SettingsSections() override;

    std::function<void()> onHeight;

    void showPage(std::string_view page);
    int preferredHeight(int width) const;

    juce::StringArray titlesForTest() const;
    SettingFieldList* fieldsForTest(const std::string& integration) const;
    bool showsAllForTest() const;

    void paint(juce::Graphics& g) override;
    void resized() override;

private:
    struct Section {
        std::string integration;
        std::vector<std::string> keys;
        std::unique_ptr<juce::Label> title, from, status;
        std::unique_ptr<SettingFieldList> fields;
        int top = 0;
        int statusHeight(int width) const;
        int height(int width) const;
    };

    static constexpr int kMargin = 16;
    static constexpr int kPad = 10;
    static constexpr int kHeadH = 24;
    static constexpr int kStatusH = 34;
    static constexpr int kGap = 8;

    void changeListenerCallback(juce::ChangeBroadcaster*) override;
    std::vector<Installed> contributors() const;
    bool sameAs(const std::vector<Installed>& wanted) const;
    void build(const std::vector<Installed>& wanted);
    void told();
    static int innerWidth(int width) { return width - 2 * (kMargin + kPad); }

    CommandCalls* calls_;
    IntegrationRuntime* runtime_;
    std::shared_ptr<juce::ChangeBroadcaster> news_;
    std::string page_;
    std::vector<Section> sections_;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SettingsSections)
};

}
