// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <functional>
#include <map>
#include <string>
#include <vector>

#include <juce_gui_basics/juce_gui_basics.h>

namespace hum {

class Faceplate;

using KeysByParam = std::map<std::string, std::vector<std::string>>;

class KeyOverview {
public:
    static KeyOverview& instance();

    bool shown() const { return shown_; }
    void setShown(bool on);
    void toggle() { setShown(!shown_); }

    std::function<KeysByParam(const std::string& organism)> keysOf;
    std::function<bool(const std::string& key)> waits;

private:
    bool shown_ = false;
};

void paintKeyBadges(juce::Graphics& g, const std::string& organism, const Faceplate& face);

}
