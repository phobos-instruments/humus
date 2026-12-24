// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include <algorithm>
#include <vector>

#include "gui/app/FloatingWindows.h"
#include "gui/app/MainComponent.h"
#include "gui/app/ViewLevels.h"
#include "gui/common/Localisation.h"
#include "gui/video/VisualWindow.h"

namespace hum {

namespace {

#if JUCE_MAC
constexpr const char* kCommandKey = "Cmd";
#else
constexpr const char* kCommandKey = "Ctrl";
#endif

juce::String viewKeys(int view) { return juce::String(kCommandKey) + "+" + juce::String(view + 1); }
juce::String defaultLayoutKeys() { return juce::String(kCommandKey) + "+0"; }

void raise(juce::Component& top) {
    if (auto* window = dynamic_cast<juce::DocumentWindow*>(&top); window != nullptr && window->isMinimised())
        window->setMinimised(false);
    top.toFront(true);
}

std::vector<juce::Rectangle<int>> displayAreas() {
    std::vector<juce::Rectangle<int>> out;
    for (const auto& d : juce::Desktop::getInstance().getDisplays().displays) out.push_back(d.totalArea);
    return out;
}

}

std::array<MainComponent::Dockable*, MainComponent::kViews> MainComponent::views() {
    return {&center_, &right_, &bottom_};
}

bool MainComponent::viewKeyPressed(const juce::KeyPress& k) {
    const auto cmd = juce::ModifierKeys::commandModifier;
    for (int v = 0; v < kViews; ++v)
        if (k == juce::KeyPress('1' + v, cmd, 0)) {
            bringViewForward(v);
            return true;
        }
    if (k == juce::KeyPress('1' + kVideoView, cmd, 0)) {
        bringVideoForward();
        return true;
    }
    if (k == juce::KeyPress('0', cmd, 0)) {
        defaultLayout();
        return true;
    }
    return false;
}

void MainComponent::bringViewForward(int view) {
    auto& d = *views()[(size_t) view];
    if (!d.floated) {
        d.toggle->setToggleState(true, juce::dontSendNotification);
        detach(d);
    }
    if (d.win == nullptr) return;
    const auto displays = displayAreas();
    const auto videos = videoWindows();
    if (viewlevels::onFilledDisplay(displays, d.win->getBounds(), videos)) moveToMainDisplay(*d.win);
    d.win->setAlwaysOnTop(viewlevels::liftsOver(displays, d.win->getBounds(), videos));
    raise(*d.win);
    if (d.content != nullptr && d.content->getWantsKeyboardFocus() && d.content->isShowing())
        d.content->grabKeyboardFocus();
}

std::vector<viewlevels::VideoWindow> MainComponent::videoWindows() const {
    std::vector<viewlevels::VideoWindow> out;
    for (const auto& [name, window] : visualWindows_)
        if (window != nullptr && window->isVisible() && !window->isMinimised())
            out.push_back({window->getBounds(), window->isAlwaysOnTop(), window->fullScreen()});
    return out;
}

void MainComponent::moveToMainDisplay(juce::Component& window) {
    const auto* top = getTopLevelComponent();
    const auto& displays = juce::Desktop::getInstance().getDisplays();
    const auto* home = top != nullptr ? displays.getDisplayForRect(top->getScreenBounds()) : displays.getPrimaryDisplay();
    if (home == nullptr) return;
    const auto area = home->userArea;
    window.setBounds(area.withSizeKeepingCentre(std::min(window.getWidth(), area.getWidth()),
                                                std::min(window.getHeight(), area.getHeight())));
}

void MainComponent::settleViewLevels() {
    const auto displays = displayAreas();
    const auto videos = videoWindows();
    for (auto* d : views())
        if (d->win != nullptr && d->win->isAlwaysOnTop()
            && !viewlevels::liftsOver(displays, d->win->getBounds(), videos))
            d->win->setAlwaysOnTop(false);
}

void MainComponent::bringVideoForward() {
    if (visualWindows_.empty()) return;
    auto next = visualWindows_.begin();
    for (auto it = visualWindows_.begin(); it != visualWindows_.end(); ++it)
        if (it->second->isActiveWindow()) {
            next = std::next(it);
            break;
        }
    if (next == visualWindows_.end()) next = visualWindows_.begin();
    raise(*next->second);
}

juce::Rectangle<int> MainComponent::firstFloatBounds(const Dockable& d) const {
    if (d.pane->isShowing() && d.pane->getWidth() >= kFirstFloatMin && d.pane->getHeight() >= kFirstFloatMin)
        return d.pane->getScreenBounds();
    const auto* top = getTopLevelComponent();
    const auto* display = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay();
    const auto around = top != nullptr && top->isShowing() ? top->getScreenBounds()
                        : display != nullptr          ? display->userArea
                                                      : juce::Rectangle<int>(0, 0, kFirstFloatW, kFirstFloatH);
    return around.withSizeKeepingCentre(kFirstFloatW, kFirstFloatH);
}

void MainComponent::defaultLayout() {
    for (auto* d : views()) redock(*d);
    redock(left_);
    viewPatcher_.setToggleState(true, juce::dontSendNotification);
    viewProperties_.setToggleState(true, juce::dontSendNotification);
    viewAutomation_.setToggleState(true, juce::dontSendNotification);
    viewOrganisms_.setToggleState(false, juce::dontSendNotification);
    updateDock();
    persistDock();
    raise(*getTopLevelComponent());
    ensureKeyboardFocus();
}

juce::PopupMenu MainComponent::windowMenu() {
    juce::PopupMenu m;
    const auto all = views();
    for (int v = 0; v < kViews; ++v)
        if (const auto* pane = all[(size_t) v]->pane; pane != nullptr)
            m.addItem(kViewMenuId + v, tr("menu.bring-view", "{view} ({keys})",
                                          {{"view", pane->title()}, {"keys", viewKeys(v)}}));
    m.addItem(kVideoMenuId, tr("menu.video-window", "Video Window ({keys})", {{"keys", viewKeys(kVideoView)}}),
              !visualWindows_.empty());
    m.addSeparator();
    m.addItem(kViewMenuId + kViews, tr("menu.default-layout", "Default Layout ({keys})", {{"keys", defaultLayoutKeys()}}));
    return m;
}

bool MainComponent::viewMenuItem(int id) {
    if (id < kViewMenuId || id > kVideoMenuId) return false;
    if (id == kVideoMenuId) bringVideoForward();
    else if (id == kViewMenuId + kViews) defaultLayout();
    else bringViewForward(id - kViewMenuId);
    return true;
}

void MainComponent::detachViewForTest(int view) { detach(*views()[(size_t) view]); }

juce::Component* MainComponent::viewWindowForTest(int view) {
    auto& d = *views()[(size_t) view];
    return d.floated ? d.win.get() : nullptr;
}

juce::Component* MainComponent::videoWindowForTest(const std::string& name) {
    const auto it = visualWindows_.find(name);
    return it != visualWindows_.end() ? it->second.get() : nullptr;
}

bool MainComponent::viewDockedForTest(int view) {
    auto& d = *views()[(size_t) view];
    return !d.floated && d.pane->isVisible();
}

}
