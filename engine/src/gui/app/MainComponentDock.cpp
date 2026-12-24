// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/app/MainComponent.h"
#include "gui/patcher/OrganismTreePanel.h"
#include "gui/patcher/PatcherCanvas.h"
#include "gui/properties/PropertiesPane.h"
#include "gui/tracks/TracksPane.h"
#include "gui/app/FloatingWindows.h"
#include "gui/app/TransportStrip.h"

#include "gui/app/AppSettings.h"
#include "gui/app/NotesView.h"
#include "gui/common/Localisation.h"

namespace hum {

void MainComponent::buildDock() {
    buildTracksPane();

    patcherView_.setViewedComponent(canvas_.get(), false);
    patcherView_.setScrollBarsShown(true, true);
    paneCenter_.setContent(&patcherBody_);
    paneRight_.setContent(propsPane_.get());
    paneBottom_.setContent(tracksPane_.get());
    addAndMakeVisible(paneCenter_);
    addAndMakeVisible(paneRight_);
    addAndMakeVisible(paneBottom_);
    addAndMakeVisible(splitV_);
    addAndMakeVisible(splitH_);
    organismTree_ = std::make_unique<OrganismTreePanel>();
    organismTree_->onAdd = [this](const std::string& cls) {
        addAt(cls, canvas_->seenArea().getCentre());
    };
    patcherBody_.listPane().setContent(organismTree_.get());

    center_ = {&paneCenter_, &patcherBody_, &viewPatcher_, "Patcher"};
    right_  = {&paneRight_, propsPane_.get(), &viewProperties_, "Properties"};
    bottom_ = {&paneBottom_, tracksPane_.get(), &viewAutomation_, "Timeline"};
    bottom_.wantsTransport = true;
    left_   = {&patcherBody_.listPane(), organismTree_.get(), &viewOrganisms_, "Organisms"};
    patcherBody_.onUnfold = [this] { viewOrganisms_.setToggleState(true, juce::sendNotification); };
    patcherBody_.onFold = [this] { viewOrganisms_.setToggleState(false, juce::sendNotification); };
    patcherBody_.onDetachList = [this] { detach(left_); };
    patcherBody_.onWidthChosen = [this] { persistDock(); };
    patcherBody_.onCoverChanged = [this](int width) { if (canvas_) canvas_->setCoveredLeft(width); };

    paneCenter_.onClose = [this] { viewPatcher_.setToggleState(false, juce::sendNotification); };
    paneRight_.onClose  = [this] { viewProperties_.setToggleState(false, juce::sendNotification); };
    paneBottom_.onClose = [this] { viewAutomation_.setToggleState(false, juce::sendNotification); };
    paneCenter_.onDetach = [this] { detach(center_); };
    paneRight_.onDetach  = [this] { detach(right_); };
    paneBottom_.onDetach = [this] { detach(bottom_); };

    splitV_.onDrag = [this](int d) {
        rightW_ = juce::jlimit(180, juce::jmax(200, getWidth() - 320), rightW_ - d);
        propsPane_->setDragLayout(true);
        queueDockRelayout();
    };
    splitH_.onDrag = [this](int d) {
        bottomH_ = juce::jlimit(80, juce::jmax(120, getHeight() - 220), bottomH_ - d);
        propsPane_->setDragLayout(true);
        queueDockRelayout();
    };
    splitV_.onDragEnd = [this] { propsPane_->setDragLayout(false); resized(); persistDock(); };
    splitH_.onDragEnd = [this] { propsPane_->setDragLayout(false); resized(); persistDock(); };
}

void MainComponent::updateDock() {
    auto vis = [](Dockable& d) { return d.toggle->getToggleState() && !d.floated; };
    paneCenter_.setVisible(vis(center_));
    paneRight_.setVisible(vis(right_));
    paneBottom_.setVisible(vis(bottom_));
    patcherBody_.setShelf(left_.floated ? PatcherBody::Shelf::Away
                          : viewOrganisms_.getToggleState() ? PatcherBody::Shelf::Open
                                                            : PatcherBody::Shelf::Folded);
    patcherBody_.setOpenerShown(center_.floated);
    resized();
}

void MainComponent::detach(Dockable& d) {
    if (d.floated) return;
    if (d.content == propsPane_.get()) propsPane_->releaseEmbeddedEditors();
    d.floated = true;
    d.toggle->setFloated(true);
    if (d.wantsTransport) {
        d.strip = std::make_unique<TransportStrip>(host_);
        d.strip->onPress = [this](TransportControl c) { transportButton(c).triggerClick(); };
        d.strip->onMenu = [this](TransportControl c, juce::Point<int> at) { showTransportMenu(c, at); };
        d.strip->onTempoMenu = [this](juce::Point<int> at) { showTempoMenu(at); };
    }
    if (d.floatBounds.getWidth() < kFirstFloatMin || d.floatBounds.getHeight() < kFirstFloatMin)
        d.floatBounds = firstFloatBounds(d);
    d.win = std::make_unique<FloatingPaneWindow>(d.pane->title(), d.content, d.floatBounds,
                                                 [this, &d] { redock(d); },
                                                 d.strip.get(),
                                                 d.strip ? TransportStrip::kHeight : 0,
                                                 d.strip ? TransportStrip::kMinWidth : FloatingPaneWindow::kPaneMinW);
    d.win->onUnhandledKey = [this](const juce::KeyPress& k) { return keyPressed(k); };
    d.win->onUnhandledKeyState = [this](bool down) { return keyStateChanged(down); };
    updateDock();
    persistDock();
}

juce::Button& MainComponent::transportButton(TransportControl c) {
    switch (c) {
        case TransportControl::GoToStart: return goStartBtn_;
        case TransportControl::PlayFromStart: return playFromStartBtn_;
        case TransportControl::Play: return playBtn_;
        case TransportControl::Stop: return stopBtn_;
        case TransportControl::Record: return recordBtn_;
        case TransportControl::Loop: return loopBtn_;
        case TransportControl::Click: return metroBtn_;
        case TransportControl::Undo: return undoBtn_;
        case TransportControl::Redo: return redoBtn_;
        case TransportControl::Panic: return panicBtn_;
    }
    return playBtn_;
}

void MainComponent::showTransportMenu(TransportControl c, juce::Point<int> at) {
    if (c == TransportControl::Click) {
        showMetroMenu(juce::Rectangle<int>(at.x, at.y, 1, 1));
        return;
    }
    if (auto* mappable = dynamic_cast<Mappable<IconButton>*>(&transportButton(c)))
        if (mappable->onRightClick) mappable->onRightClick(at);
}

void MainComponent::redock(Dockable& d) {
    if (!d.floated) return;
    if (d.content == propsPane_.get()) propsPane_->releaseEmbeddedEditors();
    if (d.win) d.floatBounds = d.win->getBounds();
    d.floated = false;
    if (d.win) d.win->releaseContent();
    d.strip.reset();
    d.pane->setContent(d.content);
    if (auto* w = d.win.release())
        juce::MessageManager::callAsync([w] { delete w; });
    d.toggle->setToggleState(true, juce::dontSendNotification);
    d.toggle->setFloated(false);
    updateDock();
    persistDock();
}

void MainComponent::persistDock() {
    auto& s = AppSettings::instance();
    s.beginBatch();
    s.set("dock.rightW", rightW_);
    s.set("dock.bottomH", bottomH_);
    s.set("dock.leftW", patcherBody_.listWidth());
    auto save = [&](Dockable& d) {
        s.set("dock." + d.key + ".visible", d.toggle->getToggleState() ? 1 : 0);
        s.set("dock." + d.key + ".floated", d.floated ? 1 : 0);
        auto b = (d.floated && d.win) ? d.win->getBounds() : d.floatBounds;
        s.set("dock." + d.key + ".bounds", b.toString());
    };
    save(center_); save(right_); save(bottom_); save(left_);
    s.endBatch();
}

void MainComponent::restoreDock() {
    auto& s = AppSettings::instance();
    rightW_ = s.getInt("dock.rightW", rightW_);
    bottomH_ = s.getInt("dock.bottomH", bottomH_);
    patcherBody_.setListWidth(s.getInt("dock.leftW", patcherBody_.listWidth()));
    auto load = [&](Dockable& d, int shownByDefault = 1) {
        d.toggle->setToggleState(s.getInt("dock." + d.key + ".visible", shownByDefault) != 0, juce::dontSendNotification);
        auto bs = s.getString("dock." + d.key + ".bounds", "");
        if (bs.isNotEmpty()) d.floatBounds = juce::Rectangle<int>::fromString(bs);
        if (s.getInt("dock." + d.key + ".floated", 0) != 0) detach(d);
    };
    load(center_); load(right_); load(bottom_); load(left_, 0);
    updateDock();
}

void MainComponent::refreshAfterOutsideEdit() {
    canvas_->refresh();
    propsPane_->reload();
    refreshTimelinePanes();
}

void MainComponent::refreshTimelinePanes() {
    if (tracksPane_) tracksPane_->rebuild();
    if (canvas_) canvas_->refresh();
    if (notesWindow_ != nullptr)
        if (auto* v = dynamic_cast<NotesView*>(notesWindow_->getContentComponent()))
            v->reload();
}

void MainComponent::openClipEditor(const std::string& node, int clip) {
    if (!viewProperties_.getToggleState())
        viewProperties_.setToggleState(true, juce::sendNotification);
    propsPane_->openFor(node);
    propsPane_->expandFor(node);
    if (auto* editor = propsPane_->editorFor(node)) editor->openClip(clip);
}

void MainComponent::queueDockRelayout() {
    if (dockRelayoutQueued_) return;
    dockRelayoutQueued_ = true;
    juce::Timer::callAfterDelay(16, [safe = juce::Component::SafePointer<MainComponent>(this)] {
        if (safe == nullptr) return;
        safe->dockRelayoutQueued_ = false;
        safe->resized();
    });
}

}
