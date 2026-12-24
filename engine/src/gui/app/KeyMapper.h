// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <functional>
#include <string>
#include <vector>

#include <juce_gui_basics/juce_gui_basics.h>

#include "gui/editor/KeyOverview.h"
#include "gui/host/BrickHost.h"

namespace hum {

class KeyMapper {
public:
    static KeyMapper& instance();

    void attach(BrickHost* host);
    bool keyPressed(const juce::KeyPress& k);
    void keyStateChanged();
    void releaseAll();
    bool maps(const std::string& address) const;
    KeysByParam keysOf(const std::string& organism) const;

    std::function<bool(int keyCode)> keyIsDown = [](int keyCode) {
        return juce::KeyPress::isKeyCurrentlyDown(keyCode);
    };

private:
    struct Held {
        int keyCode = 0;
        std::string address;
    };
    BrickHost* host_ = nullptr;
    std::vector<Held> held_;
};

}
