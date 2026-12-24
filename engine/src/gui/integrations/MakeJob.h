// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <string>

#include <juce_gui_basics/juce_gui_basics.h>

#include "gui/app/NoticeCard.h"
#include "gui/integrations/GetDesk.h"

namespace hum::integrations {

struct GetDesk::MakeJob {
    int id = 0;
    FileTarget target;
    std::string document;
    StopAsk stop;
    OnMadeSound made;
    juce::Component::SafePointer<NoticeCard> card;
};

}
