// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/api/FolderAsk.h"

#include <algorithm>
#include <utility>

#include <juce_events/juce_events.h>

#include "gui/api/ToolInput.h"

namespace hum {

FolderAsk::~FolderAsk() { *alive_ = false; }

juce::String FolderAsk::stillOpen() {
    return toolinput::jsonText(toolinput::object(
        {{"waiting", true},
         {"note", "The question is still on the person's screen. Call request_folder again to wait for their answer."}}));
}

void FolderAsk::wait(Done done, int withinMs) {
    auto waiter = std::make_shared<Waiter>();
    waiter->done = std::move(done);
    waiters_.push_back(waiter);
    juce::Timer::callAfterDelay(withinMs, [this, alive = alive_, waiter] {
        if (!*alive || waiter->answered) return;
        waiter->answered = true;
        waiters_.erase(std::remove(waiters_.begin(), waiters_.end(), waiter), waiters_.end());
        waiter->done(stillOpen());
    });
}

void FolderAsk::settle(const juce::String& answer) {
    open_ = false;
    auto waiting = std::exchange(waiters_, {});
    if (waiting.empty()) {
        kept_ = answer;
        return;
    }
    for (const auto& w : waiting) {
        w->answered = true;
        w->done(answer);
    }
}

}
