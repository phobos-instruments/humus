// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <memory>
#include <string>
#include <string_view>

#include <juce_gui_basics/juce_gui_basics.h>

#include "gui/host/BrickHost.h"

namespace hum {

inline constexpr std::string_view kDetailCommands = "commands";

class ListDetail : public juce::Component {
public:
    virtual void showItem(int item) = 0;
    virtual std::string summary(int item) const = 0;
    virtual void poll() {}
};

std::unique_ptr<ListDetail> makeListDetail(std::string_view kind, BrickHost& host, const std::string& organism,
                                           const std::string& listParam);

}
