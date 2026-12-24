// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <functional>
#include <memory>
#include <string>
#include <vector>

#include <juce_gui_basics/juce_gui_basics.h>

#include "gui/integrations/BuiltIn.h"
#include "gui/integrations/IntegrationsStore.h"
#include "gui/sheet/ListCard.h"
#include "gui/sheet/SheetButton.h"
#include "gui/style/IconButton.h"

namespace hum::integrations {

class IntegrationRow : public ListCard {
public:
    IntegrationRow(Installed installed, const std::vector<std::string>& folders);

    std::function<void()> onChanged;
    std::function<void(const std::string& id)> onRemove;
    std::function<void(const std::string& id, bool on)> onSwitched;
    std::function<void(const std::string& id)> onInfo;
    void switchForTest(bool on) { power().setToggleState(on, juce::sendNotificationSync); }
    void removeForTest() { remove_.triggerClick(); }
    void infoForTest() { info_.triggerClick(); }
    bool switchedOnForTest() const { return power().getToggleState(); }
    void offerSettings(std::function<void(const std::string& id)> open);
    enum class Ask { Now, Later };
    void runBy(BuiltIn* handler, Ask ask = Ask::Now);
    const std::string& idForTest() const { return installed_.manifest.id; }
    bool removableForTest() const { return remove_.isVisible(); }
    bool copiesForTest() const { return copy_.isVisible(); }

    std::function<void()> onStatus;
    bool ready() const { return ready_; }
    juce::String statusText() const { return stateWords(); }
    juce::String tagForTest() const { return versionTag(); }

private:
    juce::String readiness(const std::vector<std::string>& folders);
    juce::String heldStatus() const;
    juce::String versionTag() const;
    Tone readyTone() const;
    void arrived(const State& state);
    void show(const juce::String& status, Tone tone);

    Installed installed_;
    bool ready_ = false;
    IconButton remove_, settings_, info_;
    SheetButton copy_;
    BuiltIn* handler_ = nullptr;
    std::function<void(const std::string& id)> openSettings_;
};

}
