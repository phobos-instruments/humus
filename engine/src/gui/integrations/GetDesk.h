// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <memory>
#include <string>
#include <vector>

#include <juce_core/juce_core.h>

#include "core/integrations/Ask.h"
#include "gui/integrations/ServiceCalls.h"

namespace hum {
class BrickHost;
class PropertiesHost;
class HostScheduler;
class HostRepeat;
}

namespace hum::integrations {

class GetDesk final : public ServiceCalls {
public:
    static constexpr int kPollMs = 100;

    GetDesk(BrickHost& host, const PropertiesHost& cards, HostScheduler& scheduler);
    ~GetDesk() override;

    bool canGet(Want want) const override;
    bool get(const std::string& link, Want want, const FileTarget& target) override;
    bool canMakeSound() const override;
    using ServiceCalls::makeSound;
    bool makeSound(const std::string& words, const FileTarget& target, double seconds, OnMadeSound made) override;
    int making() const { return (int) makes_.size(); }

    void poll();
    int running() const { return (int) jobs_.size(); }
    void stopAll();
    void waitForAll();

    static juce::File landingFolder(const std::string& integration);
    const juce::String& toldForTest() const { return told_; }

private:
    struct Job;
    struct MakeJob;

    void land(Job& job);
    void landMade(int id, Answer answer);
    void tell(const juce::String& text, const std::string& details);
    void stopMaking();

    BrickHost& host_;
    const PropertiesHost& cards_;
    HostScheduler& scheduler_;
    std::vector<std::unique_ptr<Job>> jobs_;
    std::vector<std::unique_ptr<MakeJob>> makes_;
    std::unique_ptr<HostRepeat> repeat_;
    std::shared_ptr<bool> alive_ = std::make_shared<bool>(true);
    int nextId_ = 1;
    juce::String told_;
};

}
