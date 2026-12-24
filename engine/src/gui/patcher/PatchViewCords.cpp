// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/patcher/PatchView.h"

#include <algorithm>
#include <cstddef>

#include "gui/style/Colours.h"
#include "gui/style/LookAndFeel.h"

namespace hum {

namespace {

constexpr float kCordReach = 6.0f;
constexpr float kDotReach = 6.0f;
constexpr float kDotSize = 7.0f;
constexpr float kChosenDotSize = 10.0f;
constexpr float kGripSize = 11.0f;

cords::Spot spotOf(juce::Point<float> p) { return {p.x, p.y}; }
juce::Point<float> pointOf(cords::Spot s) { return {s.x, s.y}; }

juce::Path drawnPath(const cords::Path& path) {
    juce::Path out;
    out.startNewSubPath(pointOf(path.from));
    for (const auto& s : path.steps) {
        if (s.kind == cords::Step::Kind::Cubic) out.cubicTo(pointOf(s.c1), pointOf(s.c2), pointOf(s.to));
        else if (s.kind == cords::Step::Kind::Quadratic) out.quadraticTo(pointOf(s.c1), pointOf(s.to));
        else out.lineTo(pointOf(s.to));
    }
    return out;
}

cords::Path pathOf(const PatchView::CordLine& line) {
    return cords::pathOf(spotOf(line.a), spotOf(line.b), line.shape, line.lift);
}

juce::Rectangle<float> around(juce::Point<float> p, float size) {
    return juce::Rectangle<float>(size, size).withCentre(p);
}

}

void PatchView::paintCord(juce::Graphics& g, const CordLine& line, bool selected, bool hovered) {
    const auto path = drawnPath(pathOf(line));
    if (!path.getBounds().expanded(4.0f).intersects(g.getClipBounds().toFloat())) return;
    const auto base = line.cord.midi ? Palette::midiCord()
                    : line.cord.video ? Palette::videoCord()
                    : line.cord.control ? Palette::controlCord() : Palette::cord;
    g.setColour(selected ? Palette::accent : (hovered ? Palette::accent.withAlpha(alpha::mid) : base));
    const juce::PathStrokeType stroke(selected ? 3.0f : (hovered ? 2.5f : 2.0f), juce::PathStrokeType::curved,
                                      juce::PathStrokeType::rounded);
    if (!line.cord.midi) {
        g.strokePath(path, stroke);
        return;
    }
    const float dashes[] = {4.0f, 4.0f};
    juce::Path dashed;
    stroke.createDashedStroke(dashed, path, dashes, 2);
    g.fillPath(dashed);
}

void PatchView::paintCordBeforeBend(juce::Graphics& g, const CordLine& line) {
    const float dashes[] = {3.0f, 5.0f};
    juce::Path dashed;
    juce::PathStrokeType(1.5f).createDashedStroke(dashed, drawnPath(pathOf(line)), dashes, 2);
    g.setColour(Palette::accent.withAlpha(alpha::muted));
    g.fillPath(dashed);
}

void PatchView::paintBendDots(juce::Graphics& g, const CordLine& line) {
    for (std::size_t i = 0; i < line.shape.bends.size(); ++i) {
        const auto& bend = line.shape.bends[i];
        const bool chosen = isDotChosen(line.cord, i);
        const auto dot = around({(float) bend.x, (float) bend.y}, chosen ? kChosenDotSize : kDotSize);
        g.setColour(chosen ? Palette::text : Palette::accent);
        g.fillEllipse(dot);
        g.setColour(chosen ? Palette::accent : Palette::background);
        g.drawEllipse(dot, 1.5f);
    }
}

void PatchView::paintCords(juce::Graphics& g) {
    const auto lines = visibleCords(Bends::AsDragged);
    if (drag_ == Drag::Bend && bendLifted_)
        for (const auto& b : bending_) paintCordBeforeBend(g, b.was);
    for (const auto& line : lines) {
        if (isCarried(line.cord)) continue;
        paintCord(g, line, isCordSelected(line.cord), cordHovered_ && line.cord == hoverCord_);
    }
    for (const auto& line : lines)
        if (showsDots(line.cord) && !isCarried(line.cord)) paintBendDots(g, line);
    if (cordHovered_ && drag_ == Drag::None && !gripOnDot_) {
        g.setColour(Palette::background);
        g.fillEllipse(around(grip_, kGripSize - 3.0f));
        g.setColour(Palette::accent);
        g.drawEllipse(around(grip_, kGripSize - 3.0f), 1.5f);
    }
}

bool PatchView::showsDots(const Edge& cord) const {
    return isCordSelected(cord) || (cordHovered_ && cord == hoverCord_) || isBending(cord);
}

bool PatchView::isDotChosen(const Edge& cord, std::size_t index) {
    if (!chosenDot_ || !(chosenDot_->cord == cord) || chosenDot_->index != index) return false;
    if (isBending(cord)) return true;
    if (selectedCords_.size() != 1 || !(selectedCords_.front() == cord) || !selection_.empty() || !noteSelection_.empty())
        return false;
    for (const auto& line : visibleCords())
        if (line.cord == cord) return index < line.shape.bends.size() && line.shape.bends[index] == chosenDot_->at;
    return false;
}

bool PatchView::isBending(const Edge& e) const {
    return drag_ == Drag::Bend && bendLifted_
        && std::any_of(bending_.begin(), bending_.end(), [&](const Bending& b) { return b.was.cord == e; });
}

void PatchView::layLanes(std::vector<CordLine>& lines) {
    std::vector<cords::Laned> now;
    for (const auto& line : lines)
        if (line.shape.square() && !isCarried(line.cord)) now.push_back({spotOf(line.a), spotOf(line.b), line.shape});
    if (!(now == laned_)) {
        lifts_ = cords::liftsFor(now);
        laned_ = std::move(now);
    }
    std::size_t next = 0;
    for (auto& line : lines)
        if (line.shape.square() && !isCarried(line.cord)) line.lift = lifts_[next++];
}

void PatchView::moveGrip(juce::Point<int> p) {
    const auto was = grip_;
    const bool wasOnDot = gripOnDot_;
    Bent dot;
    gripOnDot_ = hitBend(p, dot);
    for (const auto& line : visibleCords())
        if (line.cord == hoverCord_)
            grip_ = pointOf(cords::nearestOn(cords::samplesOf(pathOf(line)), spotOf(p.toFloat())).at);
    if (was == grip_ && wasOnDot == gripOnDot_) return;
    for (const auto at : {was, grip_})
        repaint(viewRect(around(at, kGripSize + 6.0f).getSmallestIntegerContainer()));
}

bool PatchView::hitBend(juce::Point<int> p, Bent& out) {
    if (!hitNode(p).empty()) return false;
    float best = kDotReach;
    bool found = false;
    for (const auto& line : visibleCords()) {
        if (!showsDots(line.cord)) continue;
        for (std::size_t i = 0; i < line.shape.bends.size(); ++i) {
            const auto& b = line.shape.bends[i];
            const float d = juce::Point<float>((float) b.x, (float) b.y).getDistanceFrom(p.toFloat());
            if (d > best) continue;
            best = d;
            out = {line, i};
            found = true;
        }
    }
    return found;
}

bool PatchView::hitCord(juce::Point<int> p, Edge& out) const {
    CordLine line;
    cords::Nearest at;
    if (!const_cast<PatchView*>(this)->hitCord(p, line, at)) return false;
    out = line.cord;
    return true;
}

bool PatchView::hitCord(juce::Point<int> p, CordLine& out, cords::Nearest& at) {
    if (!hitNode(p).empty()) return false;
    bool found = false;
    for (const auto& line : visibleCords()) {
        const auto near = cords::nearestOn(cords::samplesOf(pathOf(line)), spotOf(p.toFloat()));
        if (near.distance > kCordReach || (found && near.distance >= at.distance)) continue;
        out = line;
        at = near;
        found = true;
    }
    return found;
}

std::vector<PatchView::Edge> PatchView::cordsCrossing(juce::Rectangle<int> band) {
    std::vector<Edge> out;
    const auto r = band.toFloat();
    for (const auto& line : visibleCords()) {
        const auto samples = cords::samplesOf(pathOf(line));
        for (std::size_t i = 1; i < samples.size(); ++i)
            if (r.intersects(juce::Line<float>(pointOf(samples[i - 1].at), pointOf(samples[i].at)))) {
                out.push_back(line.cord);
                break;
            }
    }
    return out;
}

bool PatchView::isCordSelected(const Edge& e) const {
    return std::find(selectedCords_.begin(), selectedCords_.end(), e) != selectedCords_.end();
}

juce::Rectangle<int> PatchView::looseExtent() {
    auto box = annotationExtent();
    for (const auto& line : visibleCords())
        for (const auto& b : line.shape.bends) {
            const juce::Rectangle<int> spot(b.x, b.y, 1, 1);
            box = box.isEmpty() ? spot : box.getUnion(spot);
        }
    return box;
}

}
