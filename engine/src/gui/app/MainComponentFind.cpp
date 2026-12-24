// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/app/MainComponent.h"

#include "core/graph/BoxSearch.h"
#include "core/graph/PodModel.h"
#include "gui/patcher/FindBoxPalette.h"
#include "gui/patcher/PatcherCanvas.h"
#include "gui/properties/PropertiesPane.h"

namespace hum {

namespace {

constexpr int kAnchorDrop = 24;

}

juce::Rectangle<int> MainComponent::findAnchor() {
    juce::Component* over = this;
    if (patcherView_.isShowing()) over = &patcherView_;
    else if (propsPane_ != nullptr && propsPane_->isShowing()) over = propsPane_.get();
    const auto b = over->getScreenBounds();
    return {b.getCentreX() - 1, b.getY() + kAnchorDrop, 2, 2};
}

void MainComponent::findBox() {
    FindBoxPalette::show(
        findAnchor(), [this]() -> const PatchDocumentModel& { return host_.model(); }, lastFind_,
        [safe = juce::Component::SafePointer<MainComponent>(this)](const std::string& name, const std::string& query) {
            if (safe == nullptr) return;
            safe->lastFind_ = query;
            safe->jumpToBox(name);
        });
}

void MainComponent::findNext(bool backwards) {
    if (lastFind_.empty()) { findBox(); return; }
    const auto next = nextBoxMatch(host_.model(), lastFind_, canvas_->selected(), backwards);
    if (!next.empty()) jumpToBox(next);
}

void MainComponent::jumpToBox(const std::string& name) {
    canvas_->select(name);
    if (host_.model().byName(name) != nullptr && propsPane_ != nullptr) propsPane_->setSelected(name);
}

}
