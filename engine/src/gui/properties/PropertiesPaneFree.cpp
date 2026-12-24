// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include <cstdlib>

#include "gui/app/AppSettings.h"
#include "gui/properties/PropertiesPane.h"

namespace hum {

namespace {
constexpr int kGrid = 16;
constexpr float kLifted = 0.85f;
}

void PropertiesPane::setSnap(bool on) {
    snap_ = on;
    snapBtn_.setToggleState(on, juce::dontSendNotification);
    AppSettings::instance().set("properties.freeSnap", on ? 1 : 0);
    if (mode_ == LayoutMode::Blocks) layoutBlocks();
}

void PropertiesPane::followDrag(const std::string& name, juce::Point<int> screenPos) {
    auto it = windows_.find(name);
    if (it == windows_.end() || mode_ != LayoutMode::Blocks) return;
    viewport_.cancelReveal();
    const auto at = viewport_.getLocalPoint(nullptr, screenPos);
    const auto box = movingBounds(name);
    int w = surface_.getWidth(), h = surface_.getHeight();
    if (at.y > viewport_.getViewHeight() - kDragEdge) h = juce::jmax(h, box.getBottom() + kDragRoom);
    if (at.x > viewport_.getViewWidth() - kDragEdge) w = juce::jmax(w, box.getRight() + kDragRoom);
    if (w != surface_.getWidth() || h != surface_.getHeight()) surface_.setSize(w, h);
    viewport_.autoScroll(at.x, at.y, kDragEdge, kDragSpeed);
}

void PropertiesPane::placeFree(const std::string& name, juce::Point<int> p) {
    host_.setEditorState(name, p, true);
    host_.setEditorFreeSpot(name, p);
}

juce::Point<int> PropertiesPane::snapFree(juce::Point<int> p) const {
    if (!snap_) return {juce::jmax(0, p.x), juce::jmax(0, p.y)};
    return {juce::jmax(0, p.x / kGrid * kGrid), juce::jmax(0, p.y / kGrid * kGrid)};
}

juce::Point<int> PropertiesPane::nearestFreePos(juce::Point<int> want,
                                                juce::Point<int> size,
                                                const std::string& exclude) const {
    const auto base = snapFree(want);
    return base + freeOffset({{base.x, base.y, size.x, size.y}}, {exclude});
}

juce::Point<int> PropertiesPane::freeOffset(std::vector<juce::Rectangle<int>> rects,
                                            const std::set<std::string>& movers) const {
    if (rects.empty()) return {};
    auto span = rects.front();
    for (const auto& r : rects) span = span.getUnion(r);
    auto collides = [&](juce::Point<int> by) {
        for (const auto& r : rects)
            for (auto& [n, w] : windows_)
                if (!movers.count(n) && placedFree_.count(n) && w->getBounds().intersects(r + by)) return true;
        return false;
    };
    auto inside = [&](juce::Point<int> by) {
        return juce::Point<int>(juce::jmax(by.x, -span.getX()), juce::jmax(by.y, -span.getY()));
    };
    if (!collides(inside({}))) return inside({});
    for (int ring = 1; ring <= 48; ++ring)
        for (int dy = -ring; dy <= ring; ++dy)
            for (int dx = -ring; dx <= ring; ++dx) {
                if (juce::jmax(std::abs(dx), std::abs(dy)) != ring) continue;
                const auto by = inside({dx * kGrid, dy * kGrid});
                if (!collides(by)) return by;
            }
    int bottom = 8;
    for (auto& [n, w] : windows_)
        if (placedFree_.count(n) && !movers.count(n)) bottom = juce::jmax(bottom, w->getBottom());
    return snapFree({8, bottom + 8}) - span.getPosition();
}

void PropertiesPane::resolveFreeOverlaps(const std::string& fixedName) {
    auto it = windows_.find(fixedName);
    if (it == windows_.end()) return;
    for (auto& [n, w] : windows_) {
        if (n == fixedName || !placedFree_.count(n)) continue;
        if (!it->second->getBounds().intersects(w->getBounds())) continue;
        const auto p = nearestFreePos(w->getPosition(),
                                      {w->getWidth(), w->getHeight()}, n);
        w->setTopLeftPosition(p);
        placeFree(n, p);
    }
    updateSurfaceSize();
}

void PropertiesPane::autoArrangeFree() {
    if (mode_ != LayoutMode::Blocks) return;
    ensureOrder();
    const int avail = juce::jmax(200, viewport_.getMaximumVisibleWidth());
    constexpr int gap = 8;
    int x = gap, y = gap, rowH = 0;
    for (const auto& n : order_) {
        if (floating_.count(n)) continue;
        auto* win = windows_.at(n).get();
        win->layoutNatural();
        const auto s = win->freeSize();
        if (x > gap && x + s.x > avail) { x = gap; y += rowH + gap; rowH = 0; }
        win->setTopLeftPosition(x, y);
        placedFree_.insert(n);
        placeFree(n, {x, y});
        x += s.x + gap;
        rowH = juce::jmax(rowH, s.y);
    }
    updateSurfaceSize();
}

void PropertiesPane::beginGroupDrag(const std::string& name) {
    groupFrom_.clear();
    draggedBox_ = name;
    const bool together = mode_ == LayoutMode::Blocks && group_.count(name) > 0 && group_.size() > 1;
    for (auto& [n, w] : windows_)
        if ((together ? group_.count(n) > 0 : n == name) && !floating_.count(n)) groupFrom_[n] = w->getPosition();
}

juce::Point<int> PropertiesPane::dragGroupTo(const std::string& name, juce::Point<int> want) {
    const auto from = groupFrom_.find(name);
    if (from == groupFrom_.end()) return want;
    auto by = want - from->second;
    for (auto& [n, p] : groupFrom_)
        if (auto it = windows_.find(n); it != windows_.end()) {
            by.x = juce::jmin(by.x, surface_.getWidth() - it->second->getWidth() - p.x);
            by.y = juce::jmin(by.y, surface_.getHeight() - it->second->getHeight() - p.y);
        }
    for (auto& [n, p] : groupFrom_) by = {juce::jmax(by.x, -p.x), juce::jmax(by.y, -p.y)};
    for (auto& [n, p] : groupFrom_)
        if (auto it = windows_.find(n); it != windows_.end() && n != name) {
            it->second->setTopLeftPosition(p + by);
            it->second->setAlpha(kLifted);
        }
    return from->second + by;
}

juce::Rectangle<int> PropertiesPane::movingBounds(const std::string& name) const {
    juce::Rectangle<int> span;
    for (auto& [n, p] : groupFrom_)
        if (auto it = windows_.find(n); it != windows_.end())
            span = span.isEmpty() ? it->second->getBounds() : span.getUnion(it->second->getBounds());
    if (span.isEmpty())
        if (auto it = windows_.find(name); it != windows_.end()) span = it->second->getBounds();
    return span;
}

void PropertiesPane::dropGroup(const std::string& name) {
    hideGhost();
    auto anchor = windows_.find(name);
    if (anchor == windows_.end()) return;
    std::set<std::string> movers;
    std::vector<juce::Rectangle<int>> rects;
    for (auto& [n, p] : groupFrom_)
        if (auto it = windows_.find(n); it != windows_.end()) {
            movers.insert(n);
            rects.push_back(it->second->getBounds());
        }
    const auto at = anchor->second->getPosition();
    auto by = snap_ ? snapFree(at) - at : juce::Point<int>();
    for (auto& r : rects) r += by;
    by += snap_ ? freeOffset(rects, movers) : freeOffset({}, movers);
    for (const auto& n : movers) {
        auto& w = *windows_.at(n);
        const auto p = w.getPosition() + by;
        w.setTopLeftPosition(p);
        w.setAlpha(1.0f);
        placeFree(n, p);
    }
    groupFrom_.clear();
    updateSurfaceSize();
}

void PropertiesPane::followScroll() {
    auto it = windows_.find(draggedBox_);
    if (it != windows_.end() && it->second->isBeingDragged()) it->second->followPointer();
}

}
