// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <functional>
#include <memory>
#include <string>

#include <juce_gui_basics/juce_gui_basics.h>

#include "gui/common/Localisation.h"
#include "gui/common/ShutdownSingleton.h"
#include "gui/editor/KeyNames.h"
#include "gui/editor/QuickMapWindow.h"
#include "gui/host/BrickHost.h"

namespace hum {

class KeyLearner : public ShutdownSingleton<KeyLearner>, private juce::Timer {
public:
    std::function<void(const juce::String&)> onStatus;

    void arm(BrickHost& host, std::string organism, std::string param, double min, double max) {
        if (host_ != nullptr) host_->stopAiming(organism_, param_);
        host_ = &host; organism_ = std::move(organism); param_ = std::move(param);
        min_ = min; max_ = max;
        host.aimLearning(organism_, param_);
        armedAt_ = juce::Time::getMillisecondCounter();
        window_ = std::make_unique<QuickMapWindow>(
            tr("organism-editor.quick-map-key", "Quick Map Key"),
            tr("organism-editor.key-learn-card", "Press a key to control\n{target}", {{"target", target()}}),
            [] { KeyLearner::instance().cancel(); },
            [](const juce::KeyPress& k) { return KeyLearner::instance().take(k); });
        window_->setCountdown(secondsLeft());
        startTimerHz(kTicksPerSecond);
    }

    bool armed() const { return host_ != nullptr; }
    bool armedOn(const BrickHost& host) const { return host_ == &host; }

    void cancel() { disarm(); }

    bool take(const juce::KeyPress& k) {
        if (host_ == nullptr) return false;
        const auto key = learnableKeyName(k);
        if (key.empty()) return false;
        auto* host = host_;
        const auto org = organism_, prm = param_;
        const auto shown = target();
        const double lo = min_, hi = max_;
        auto status = onStatus;
        disarm();
        auto commit = [host, key, org, prm, lo, hi, shown, status](bool steal) {
            const auto stolen = mapKey(*host, key, org, prm, lo, hi, steal);
            if (!status) return;
            status(stolen.empty()
                ? tr("organism-editor.key-mapped", "Key: mapped {source} to {target}",
                     {{"source", juce::String(key)}, {"target", shown}})
                : tr("organism-editor.key-mapped-reassigned",
                     "Key: mapped {source} to {target} (reassigned from {previous})",
                     {{"source", juce::String(key)}, {"target", shown},
                      {"previous", juce::String::fromUTF8(stolen.c_str())}}));
        };
        const auto others = host->osc().map().usersOf(keyAddress(key), org, prm);
        if (others.empty()) commit(true);
        else mapconflict::ask(tr("organism-editor.key-word", "Key"), juce::String(key), shown, others, commit);
        return true;
    }

private:
    static constexpr juce::uint32 kTimeoutMs = 15000;
    static constexpr juce::uint32 kMsPerSecond = 1000;
    static constexpr int kTicksPerSecond = 4;

    juce::String target() const { return juce::String(organism_) + " / " + juce::String(param_); }

    int secondsLeft() const {
        const auto elapsed = juce::Time::getMillisecondCounter() - armedAt_;
        return elapsed >= kTimeoutMs ? 0 : (int) ((kTimeoutMs - elapsed) / kMsPerSecond) + 1;
    }

    void disarm() {
        if (host_ != nullptr) host_->stopAiming(organism_, param_);
        host_ = nullptr;
        stopTimer();
        if (window_ == nullptr) return;
        window_->setVisible(false);
        juce::MessageManager::callAsync([w = window_.release()] { delete w; });
    }

    void timerCallback() override {
        if (host_ == nullptr) { disarm(); return; }
        if (juce::Time::getMillisecondCounter() - armedAt_ > kTimeoutMs) {
            if (onStatus) onStatus(tr("organism-editor.key-learn-timed-out", "Key Learn timed out (no key pressed)"));
            disarm();
            return;
        }
        if (window_) window_->setCountdown(secondsLeft());
    }

    BrickHost* host_ = nullptr;
    std::string organism_, param_;
    double min_ = 0.0, max_ = 1.0;
    juce::uint32 armedAt_ = 0;
    std::unique_ptr<QuickMapWindow> window_;
};

}
