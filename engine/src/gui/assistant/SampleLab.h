// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <functional>
#include <memory>
#include <utility>

#include "gui/app/FreeWindow.h"
#include "gui/assistant/SampleLabPanel.h"
#include "gui/common/Localisation.h"

namespace hum::samplelab {

struct WindowCalls {
    Present present;
    std::function<void()> changed;
    std::function<void()> close;
    std::function<void()> openIntegrations;
};

inline std::unique_ptr<FreeWindow> openWindow(AssistantHost& host, WindowCalls calls, Aim aim = {}) {
    auto* panel = new SampleLabPanel(host, std::move(calls.present), std::move(calls.changed), std::move(aim));
    panel->onClose = calls.close;
    panel->onOpenIntegrations = std::move(calls.openIntegrations);
    auto window = std::make_unique<FreeWindow>(tr("sample-lab.dialog-title", "AI Sample Lab"), panel);
    window->onClose = std::move(calls.close);
    return window;
}

}
