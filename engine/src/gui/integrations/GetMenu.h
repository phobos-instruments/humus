// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <string>

#include <juce_gui_basics/juce_gui_basics.h>

#include "gui/integrations/ServiceCalls.h"

namespace hum {
class BrickHost;
}

namespace hum::integrations {

struct GetOffer {
    bool sound = false;
    bool video = false;
    bool makeSound = false;
    FileTarget target;

    bool any() const { return sound || video || makeSound; }
};

GetOffer slotGetOffer(BrickHost& host, const std::string& organism, const std::string& param, bool takesSound,
                      bool takesVideo);
GetOffer boxGetOffer(BrickHost& host, const std::string& organism);

void addGetItems(juce::PopupMenu& menu, const GetOffer& offer, int firstId);
bool runGetItem(BrickHost& host, const GetOffer& offer, int chosen, int firstId, juce::Rectangle<int> anchor);

}
