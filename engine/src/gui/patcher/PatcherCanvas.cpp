// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/style/Colours.h"
#include "gui/patcher/PatcherCanvas.h"

#include "gui/style/IconGlyph.h"

#include <algorithm>
#include <cmath>

#include "core/packs/Categories.h"
#include "core/graph/PodModel.h"
#include "gui/app/AppSettings.h"

namespace hum {

void PatcherCanvas::refresh() {
    if (!scope_.empty() && !pods::isPod(host_.model(), scope_)) {
        exitToScope("");
        return;
    }
    updateContentSize();
    repaint();
}

void PatcherCanvas::enterPod(const std::string& pod) { exitToScope(pod); }

void PatcherCanvas::select(const std::string& n) {
    bool navigated = false;
    if (!n.empty() && (host_.model().byName(n) != nullptr || pods::isPod(host_.model(), n))) {
        const auto home = pods::parentOf(n);
        if (home != scope_) { exitToScope(home); navigated = true; }
    }
    selection_.clear();
    noteSelection_.clear();
    if (!n.empty()) selection_.insert(n);
    primary_ = n;
    repaint();
    if (n.empty()) return;
    if (auto* vp = findParentComponentOfClass<juce::Viewport>()) {
        const auto b = viewRect(nodeBounds(n));
        if (!b.isEmpty() && (navigated || !seenArea().intersects(b)))
            vp->setViewPosition(viewPositionCentring(b.getCentre(), *vp));
    }
}

void PatcherCanvas::exitToScope(const std::string& scope) {
    if (scope_ == scope) return;
    auto* vp = findParentComponentOfClass<juce::Viewport>();
    if (vp != nullptr) scopeViews_[scope_] = vp->getViewPosition();
    closeNoteEditor(true);
    scope_ = scope;
    selection_.clear();
    noteSelection_.clear();
    primary_.clear();
    selectedCords_.clear();
    cordHovered_ = portHover_ = cordTarget_ = false;
    drag_ = Drag::None;
    notifySelection();
    updateCrumbBar();
    refresh();
    if (vp != nullptr) showScopeView(*vp);
}

void PatcherCanvas::showScopeView(juce::Viewport& vp) {
    const auto holds = [this](const std::string& outer) {
        return outer.empty() || outer == scope_ || scope_.rfind(outer + "/", 0) == 0;
    };
    for (auto it = scopeViews_.begin(); it != scopeViews_.end();)
        it = holds(it->first) ? std::next(it) : scopeViews_.erase(it);
    if (const auto it = scopeViews_.find(scope_); it != scopeViews_.end()) {
        vp.setViewPosition(it->second);
        scopeViews_.erase(it);
        return;
    }
    juce::Rectangle<int> box;
    for (const auto& d : displayNodes())
        box = box.isEmpty() ? nodeBounds(d.name) : box.getUnion(nodeBounds(d.name));
    if (const auto loose = looseExtent(); !loose.isEmpty()) box = box.isEmpty() ? loose : box.getUnion(loose);
    if (box.isEmpty()) {
        vp.setViewPosition(0, 0);
        return;
    }
    vp.setViewPosition(viewPositionCentring(viewPos(box.getCentre()), vp));
}

void PatcherCanvas::parentHierarchyChanged() {
    if (auto* vp = findParentComponentOfClass<juce::Viewport>();
        vp != nullptr && crumbBar_.getParentComponent() != vp) {
        vp->addChildComponent(crumbBar_);
        crumbBar_.layoutInViewport();
        PatchView::parentHierarchyChanged();
        updateCrumbBar();
    }
}

void PatcherCanvas::updateCrumbBar() {
    crumbBar_.setVisible(!scope_.empty());
    crumbBar_.layoutInViewport();
    crumbBar_.repaint();
}

void PatcherCanvas::CrumbBar::layoutInViewport() {
    if (auto* vp = dynamic_cast<juce::Viewport*>(getParentComponent())) {
        const int cover = canvas_.coverWithin(*vp);
        setBounds(cover, 0, vp->getMaximumVisibleWidth() - cover, kCrumbH);
    }
}

void PatcherCanvas::CrumbBar::mouseDown(const juce::MouseEvent& e) {
    for (auto& [r, target] : crumbs_)
        if (r.contains(e.getPosition())) { canvas_.exitToScope(target); return; }
}

void PatcherCanvas::notifySelection() {
    if (onSelect) onSelect(selection_.size() == 1 ? primary_ : std::string());
}

}
