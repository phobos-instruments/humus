// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <map>
#include <memory>
#include <string>

#include <juce_gui_basics/juce_gui_basics.h>

namespace hum {
class FreeWindow;
}

namespace hum::integrations {

class IntegrationRuntime;
class SettingsForm;

class SettingsWindows {
public:
    explicit SettingsWindows(IntegrationRuntime& runtime);
    ~SettingsWindows();

    void open(const std::string& id, const juce::String& reason);
    void saved(const std::string& id, const std::string& key);
    void close(const std::string& id);
    bool isOpen(const std::string& id) const { return windows_.count(id) != 0; }
    SettingsForm* formFor(const std::string& id) const;
    std::shared_ptr<juce::ChangeBroadcaster> news() const { return news_; }

private:
    IntegrationRuntime& runtime_;
    std::shared_ptr<juce::ChangeBroadcaster> news_ = std::make_shared<juce::ChangeBroadcaster>();
    std::map<std::string, std::unique_ptr<FreeWindow>> windows_;
};

}
