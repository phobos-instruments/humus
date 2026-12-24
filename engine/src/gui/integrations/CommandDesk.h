// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <cstdint>
#include <functional>
#include <map>
#include <memory>
#include <string>
#include <utility>

#include <juce_gui_basics/juce_gui_basics.h>

#include "core/integrations/Session.h"
#include "gui/integrations/CommandCalls.h"
#include "gui/integrations/SettingsWindows.h"

namespace hum {
class BrickHost;
class NoticeCard;
class PropertiesHost;
}

namespace hum::integrations {

class IntegrationRuntime;

class CommandDesk final : public CommandCalls {
public:
    using SettingsOpener = std::function<void(const std::string& integration, const juce::String& reason)>;

    CommandDesk(BrickHost& host, const PropertiesHost& cards, IntegrationRuntime& runtime);
    ~CommandDesk() override;

    bool run(const MenuEntry& entry, const CommandTarget& target, json::Value input) override;
    void runForClient(const MenuEntry& entry, const CommandTarget& target, json::Value input, Answered answered) override;
    void stopClientRuns() override;
    void openSettings(const std::string& integration, const juce::String& reason) override { opener_(integration, reason); }
    std::shared_ptr<juce::ChangeBroadcaster> settingsChanges() override { return windows_.news(); }
    void settingSaved(const std::string& integration, const std::string& key) override { windows_.saved(integration, key); }
    void switched(const std::string& integration, bool on) override;
    void removed(const std::string& integration) override;
    BuiltIn* builtIn(const std::string& integration) const override;
    SettingsForm* settingsFormForTest(const std::string& integration) const { return windows_.formFor(integration); }
    void setSettingsOpenerForTest(SettingsOpener opener) { opener_ = std::move(opener); }
    int running() const { return (int) jobs_.size(); }
    void stopAll();
    const juce::String& toldForTest() const { return told_; }
    juce::String cardForTest() const;

private:
    struct Job {
        MenuEntry entry;
        CommandTarget target;
        std::string document;
        juce::File folder;
        std::int64_t call = 0;
        juce::Component::SafePointer<NoticeCard> card;
        Answered answered;
    };

    static constexpr int kMostProgressChars = 120;

    void start(const MenuEntry& entry, const CommandTarget& target, json::Value input, Answered answered);
    bool runningForClient(const MenuEntry& entry) const;
    void progressed(int id, double fraction, const std::string& message);
    void finish(int id, Outcome outcome);
    void answer(const Job& job, const Outcome& outcome);
    void land(const Job& job, const Outcome& outcome);
    void tell(const juce::String& text, const std::string& details);

    BrickHost& host_;
    const PropertiesHost& cards_;
    IntegrationRuntime& runtime_;
    SettingsWindows windows_;
    SettingsOpener opener_;
    std::map<int, Job> jobs_;
    std::shared_ptr<bool> alive_ = std::make_shared<bool>(true);
    int nextId_ = 1;
    juce::String told_;
};

}
