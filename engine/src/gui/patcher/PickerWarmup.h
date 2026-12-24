// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <string>
#include <vector>

#include <juce_gui_basics/juce_gui_basics.h>

#include "core/app/PageLanguage.h"
#include "core/plugins/PluginHost.h"
#include "gui/patcher/ClassPickerMenu.h"
#include "gui/patcher/OrganismBlurb.h"

namespace hum {

class PickerWarmup : private juce::Timer {
public:
    static constexpr int kFirstMs = 1500, kWarmHz = 30, kWatchMs = 2000;
    static constexpr double kSliceMs = 3.0;

    PickerWarmup() { startTimer(kFirstMs); }
    ~PickerWarmup() override { stopTimer(); }

    bool stale() const {
        return generation_ != PluginHost::instance().paletteGeneration() || language_ != pageLanguage();
    }

    bool warming() const { return !pending_.empty(); }

    void warmAllForTest() {
        if (!warming()) begin();
        while (warming()) warmNext();
    }

private:
    void begin() {
        generation_ = PluginHost::instance().paletteGeneration();
        language_ = pageLanguage();
        pending_ = PluginHost::allPaletteClasses();
        classPickerGroups();
    }

    void warmNext() {
        organismBlurb(pending_.back());
        pending_.pop_back();
    }

    void timerCallback() override {
        if (!warming() && !stale()) {
            if (getTimerInterval() != kWatchMs) startTimer(kWatchMs);
            return;
        }
        if (!warming()) begin();
        const double until = juce::Time::getMillisecondCounterHiRes() + kSliceMs;
        while (warming() && juce::Time::getMillisecondCounterHiRes() < until) warmNext();
        if (getTimerInterval() != 1000 / kWarmHz) startTimerHz(kWarmHz);
    }

    std::vector<std::string> pending_;
    unsigned generation_ = ~0u;
    std::string language_;
};

}
