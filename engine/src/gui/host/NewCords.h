// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <string>

#include <juce_core/juce_core.h>

#include "core/cords/CordShape.h"
#include "gui/app/AppSettings.h"

namespace hum {

inline CordStyle chosenCordStyle() {
    return cordStyleNamed(AppSettings::instance().getString("patcher.newCords").toStdString());
}

inline void chooseCordStyle(CordStyle style) {
    AppSettings::instance().set("patcher.newCords", juce::String(std::string(nameOf(style))));
}

}
