// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include <cstdlib>

#include "gui/editor/AutomateMenu.h"
#include "gui/style/Colours.h"
#include "gui/common/PerfLog.h"
#include "gui/properties/PropertiesPane.h"
#include "gui/host/EngineHostClips.h"
#include "core/packs/ClassString.h"
#include "core/plugins/HostedPlugin.h"
#include "core/plugins/PluginNode.h"
#include "gui/editor/OrganismEditorFactory.h"
#include "gui/properties/DeviceStripView.h"
#include "gui/help/HelpView.h"
#include "gui/style/LookAndFeel.h"
#include "gui/plugins/EmbeddedPluginView.h"
#include "gui/host/NodeRandomize.h"
#include "gui/editor/ParameterPanel.h"
#include "gui/plugins/PluginParamTable.h"
#include "gui/properties/PresetsView.h"
#include "gui/bricks/RootCollar.h"
#include "gui/common/Localisation.h"
#include "gui/style/HandCursors.h"

namespace hum {

void ParameterWindow::gripGesture(int dw, int dh, bool done) {
    if (!inGesture_) {
        gestureBase_ = {getWidth(), getHeight()};
        inGesture_ = true;
    }
    const int byWidth = gestureBase_.x + dw;
    const int byHeight = dh != 0 && growsWithWidth() ? widthForHeight(gestureBase_.y + dh) : gestureBase_.x;
    const int w = std::abs(byHeight - gestureBase_.x) > std::abs(byWidth - gestureBase_.x) ? byHeight : byWidth;
    if (onResizeGesture) onResizeGesture(name_, w, heightAtWidth(w), done);
    if (done) inGesture_ = false;
}

bool ParameterWindow::growsWithWidth() const { return heightAtWidth(kMinW) != heightAtWidth(kMinW * 2); }

int ParameterWindow::widthForHeight(int h) const {
    int lo = kMinW, hi = juce::jmax((int) kMinW, maxUsefulWidth());
    while (lo < hi) {
        const int mid = (lo + hi) / 2;
        if (heightAtWidth(mid) >= h) hi = mid;
        else lo = mid + 1;
    }
    return lo;
}

void ParameterWindow::updateGrips() {
    const bool free = !rackMode_ && !floating_;
    gripR_.setVisible(!floating_);
    gripB_.setVisible(free && growsWithWidth());
    gripC_.setVisible(free);
}

juce::MouseCursor ParameterWindow::cursorAt(juce::Point<int> local) const {
    if (dragging_) return grabbingHandCursor();
    const bool onTitle = local.y < kTitle || strip_ != nullptr;
    return movesByTitle() && onTitle ? juce::MouseCursor::DraggingHandCursor : juce::MouseCursor::NormalCursor;
}

void ParameterWindow::showCursor(const juce::MouseCursor& cursor) {
    setMouseCursor(cursor);
    juce::Desktop::getInstance().getMainMouseSource().forceMouseCursorUpdate();
}

void ParameterWindow::mouseMove(const juce::MouseEvent& e) { setMouseCursor(cursorAt(e.getPosition())); }

void ParameterWindow::mouseDown(const juce::MouseEvent& e) {
    toFront(true);
    const bool adding = e.mods.isShiftDown() || e.mods.isCommandDown();
    if (adding && onAddToSelection) onAddToSelection(name_);
    else if (onSelect) onSelect(name_);
    pressedTitle_ = (e.y < kTitle || strip_) && !floating_;
    pressAt_ = e.getPosition();
    if (pressedTitle_ && !rackMode_) {
        dragging_ = true;
        dragStart_ = getPosition();
        grabInBox_ = e.getPosition();
        lastDragScreen_ = e.getScreenPosition();
        if (onDragBegin) onDragBegin(name_);
        beginDragAutoRepeat(kDragRepeatMs);
        showCursor(cursorAt(e.getPosition()));
    }
}

void ParameterWindow::placeUnder(juce::Point<int> screen) {
    auto* parent = getParentComponent();
    if (parent == nullptr) return;
    const auto at = parent->getLocalPoint(nullptr, screen) - grabInBox_;
    if (onDragTo) {
        setTopLeftPosition(onDragTo(name_, at));
        return;
    }
    setTopLeftPosition(juce::jlimit(0, juce::jmax(0, parent->getWidth() - getWidth()), at.x),
                       juce::jlimit(0, juce::jmax(0, parent->getHeight() - getHeight()), at.y));
}

void ParameterWindow::followPointer() {
    if (!dragging_) return;
    placeUnder(lastDragScreen_);
    if (onDragPreview) onDragPreview(name_);
}

bool ParameterWindow::leftThePane(juce::Point<int> screen) const {
    const juce::Component* frame = findParentComponentOfClass<juce::Viewport>();
    if (frame == nullptr) frame = getParentComponent();
    return frame != nullptr && !frame->getScreenBounds().expanded(kEscapeSlack).contains(screen);
}

void ParameterWindow::mouseDrag(const juce::MouseEvent& e) {
    if (rackMode_ && pressedTitle_ && host_.midiOutletsOf(name_) > 0
        && e.getPosition().getDistanceFrom(pressAt_) > 12) {
        if (auto* dnd = juce::DragAndDropContainer::findParentDragContainerFor(this)) {
            pressedTitle_ = false;
            if (onDragPreview) onDragPreview(name_);
            dnd->startDragging(juce::String("print:") + juce::String(name_), this,
                               juce::ScaledImage(), true);
        }
        return;
    }
    if (!dragging_) return;
    const auto screen = e.getScreenPosition();
    if (host_.midiOutletsOf(name_) > 0 && leftThePane(screen)) {
        if (auto* dnd = juce::DragAndDropContainer::findParentDragContainerFor(this)) {
            dragging_ = false;
            setAlpha(1.0f);
            setTopLeftPosition(dragStart_);
            if (onDragPreview) onDragPreview(name_);
            dnd->startDragging(juce::String("print:") + juce::String(name_), this,
                               juce::ScaledImage(), true);
            return;
        }
    }
    lastDragScreen_ = screen;
    if (onDragStep) onDragStep(name_, screen);
    setAlpha(0.85f);
    placeUnder(screen);
    if (onDragPreview) onDragPreview(name_);
}

bool ParameterWindow::isInterestedInDragSource(const SourceDetails& d) {
    return d.description.toString().startsWith("noteclip:") && host_.clips().ownsPattern(name_);
}

void ParameterWindow::itemDropped(const SourceDetails& d) {
    dropHot_ = false;
    repaint();
    const auto parts = juce::StringArray::fromTokens(d.description.toString(), ":", {});
    if (parts.size() < 3) return;
    host_.pushUndo();
    if (host_.clips().adoptNotes(parts[1].toStdString(), parts[2].getIntValue(), name_) && editor_)
        editor_->reloadValues();
}

void ParameterWindow::mouseUp(const juce::MouseEvent& e) {
    pressedTitle_ = false;
    setAlpha(1.0f);
    const bool wasDragging = dragging_;
    dragging_ = false;
    showCursor(cursorAt(e.getPosition()));
    if (wasDragging && onMoved) onMoved(name_, getPosition());
    const bool adding = e.mods.isShiftDown() || e.mods.isCommandDown();
    if (!adding && !e.mouseWasDraggedSinceMouseDown() && onClicked) onClicked(name_);
}

}
