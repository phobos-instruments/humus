// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <string>
#include <vector>

#include <juce_gui_basics/juce_gui_basics.h>

#include "gui/integrations/CommandCalls.h"

namespace hum {
class BrickHost;
}

namespace hum::integrations {

struct CommandOffer {
    std::vector<MenuEntry> entries;
    CommandTarget target;

    bool any() const { return !entries.empty(); }
};

inline constexpr int kMostCommandItems = 500;

CommandOffer slotCommandOffer(BrickHost& host, const std::string& organism, const std::string& param,
                              const std::vector<std::string>& slots);
CommandOffer boxCommandOffer(BrickHost& host, const std::string& organism);
CommandOffer canvasCommandOffer(BrickHost& host);

void addCommandItems(juce::PopupMenu& menu, const CommandOffer& offer, int firstId);
bool runCommandItem(BrickHost& host, const CommandOffer& offer, int chosen, int firstId, juce::Rectangle<int> anchor);

}
