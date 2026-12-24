// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include <string>

#include "gui/app/MainComponent.h"
#include "gui/assistant/SampleLab.h"
#include "gui/patcher/PatcherCanvas.h"
#include "gui/properties/PropertiesPane.h"
#include "gui/settings/SettingsComponent.h"

namespace hum {

void MainComponent::openSampleLab(const std::string& organism, const std::string& param) {
    samplelab::WindowCalls calls;
    calls.present = [this](std::unique_ptr<juce::Component> card) { presentCard(std::move(card)); };
    calls.changed = [this] {
        canvas_->refresh();
        propsPane_->reload();
    };
    calls.close = [safe = SafePointer<MainComponent>(this)] {
        juce::MessageManager::callAsync([safe] {
            if (safe != nullptr) safe->sampleLab_.reset();
        });
    };
    calls.openIntegrations = [this] { openSettings(SettingsComponent::kIntegrations); };
    sampleLab_ = samplelab::openWindow(host_, std::move(calls), {organism, param});
    clickableAboveAnyModal(*sampleLab_);
    sampleLab_->toFront(true);
}

}
