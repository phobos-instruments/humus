// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <functional>
#include <memory>
#include <string>

#include <juce_events/juce_events.h>

#include "core/integrations/CommandMenus.h"
#include "core/json/Json.h"

namespace hum::integrations {

class BuiltIn;

struct CommandTarget {
    std::string on;
    std::string organism;
    std::string param;
    std::string slot;
};

struct ClientAnswer {
    bool ok = false;
    std::string error;
    std::string text;
    std::string file;
};

class CommandCalls {
public:
    using Answered = std::function<void(ClientAnswer)>;

    virtual ~CommandCalls() = default;
    virtual bool run(const MenuEntry& entry, const CommandTarget& target, json::Value input) = 0;
    virtual void runForClient(const MenuEntry& entry, const CommandTarget& target, json::Value input, Answered answered) = 0;
    virtual void openSettings(const std::string& integration, const juce::String& reason) = 0;
    virtual std::shared_ptr<juce::ChangeBroadcaster> settingsChanges() = 0;
    virtual void settingSaved(const std::string& integration, const std::string& key) = 0;
    virtual void switched(const std::string& integration, bool on) = 0;
    virtual void removed(const std::string& integration) = 0;
    virtual BuiltIn* builtIn(const std::string&) const { return nullptr; }
    virtual void stopClientRuns() {}
};

}
