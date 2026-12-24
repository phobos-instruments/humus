// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/patcher/PatchView.h"

#include <algorithm>
#include <cmath>

#include "core/annotations/Annotations.h"
#include "gui/style/LookAndFeel.h"

namespace hum {

namespace {

constexpr float kGripReach = 12.0f;
constexpr float kSmallestZoom = 0.05f;

}

std::vector<const AnnotationModel*> PatchView::annotationsInScope() const {
    std::vector<const AnnotationModel*> out;
    for (const auto& a : src_.model().annotations)
        if (a.pod == scope_) out.push_back(&a);
    return out;
}

juce::Rectangle<int> PatchView::annotationBounds(const AnnotationModel& a) {
    return annotationPainter_.bounds(a);
}

juce::Rectangle<int> PatchView::annotationBoundsForTest(const std::string& id) {
    for (const auto* a : annotationsInScope())
        if (a->id == id) return annotationBounds(*a);
    return {};
}

juce::Rectangle<int> PatchView::annotationExtent() {
    juce::Rectangle<int> box;
    for (const auto* a : annotationsInScope()) {
        if (a->fillsWindow()) continue;
        const auto b = annotationBounds(*a);
        box = box.isEmpty() ? b : box.getUnion(b);
    }
    return box;
}

std::string PatchView::hitAnnotation(juce::Point<int> p, bool evenLocked) {
    const auto list = annotationsInScope();
    for (const bool front : {true, false})
        for (auto it = list.rbegin(); it != list.rend(); ++it)
            if ((*it)->front == front && !(*it)->fillsWindow() && (evenLocked || !(*it)->locked)
                && annotationBounds(**it).contains(p))
                return (*it)->id;
    return {};
}

bool PatchView::windowFilled() const {
    const auto* vp = findParentComponentOfClass<juce::Viewport>();
    if (vp == nullptr || backdrop_.getParentComponent() != vp) return false;
    for (const auto& a : src_.model().annotations)
        if (a.pod == scope_ && a.fillsWindow()) return true;
    return false;
}

void PatchView::paintBackdrop(juce::Graphics& g, juce::Rectangle<int> area) {
    if (!windowFilled()) return;
    g.fillAll(Palette::background);
    for (const auto* a : annotationsInScope()) {
        if (!a->fillsWindow()) continue;
        if (a->isVideo()) paintVideoBackdrop(g, area);
        else annotationPainter_.paintFilling(g, *a, area);
    }
}

void PatchView::paintVideoBackdrop(juce::Graphics& g, juce::Rectangle<int> area) {
    const auto& frame = videoBackdrop_.frame();
    if (!frame.isValid()) return;
    g.setImageResamplingQuality(juce::Graphics::mediumResamplingQuality);
    g.drawImage(frame, area.toFloat(), juce::RectanglePlacement::fillDestination);
}

void PatchView::serviceVideoBackdrop() {
    const AnnotationModel* video = nullptr;
    for (const auto* a : annotationsInScope())
        if (a->isVideo()) video = a;
    if (video == nullptr || !windowFilled()) {
        videoBackdrop_.follow({}, 0);
        return;
    }
    videoBackdrop_.follow(src_.videoKey(video->source), VideoBackdropFeed::widthFor(video->blur, backdrop_.getWidth()));
    videoTick_ = !videoTick_;
    if (videoTick_ && videoBackdrop_.poll(video->opacity, video->blur, Palette::background)) backdrop_.repaint();
}

bool PatchView::frontAnnotation(const std::string& id) const {
    const auto* a = annotation::find(src_.model().annotations, id);
    return a != nullptr && a->front;
}

void PatchView::paintAnnotations(juce::Graphics& g, juce::Rectangle<int> clip, bool front) {
    const auto& all = src_.model().annotations;
    annotationPainter_.prune(all, src_.changeStamp());
    const auto reach = (int) std::ceil(kGripReach / std::max(kSmallestZoom, zoom_));
    for (const auto* a : annotationsInScope()) {
        if (a->front != front || a->fillsWindow() || a->id == editingNote_
            || !annotationBounds(*a).expanded(reach).intersects(clip))
            continue;
        const auto marks = noteSelection_.count(a->id) != 0 ? AnnotationPainter::Marks::Chosen
                           : a->id == hoverAnnotation_    ? AnnotationPainter::Marks::Grip
                                                          : AnnotationPainter::Marks::None;
        annotationPainter_.paint(g, *a, marks, zoom_);
    }
}

}
