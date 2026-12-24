// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/patcher/PatcherCanvas.h"

#include <algorithm>
#include <cstddef>
#include <utility>

#include "core/cords/CordCompany.h"
#include "gui/style/HandCursors.h"

namespace hum {

namespace {

constexpr float kBendDistance = 4.0f;

}

CordId PatcherCanvas::idOf(const Edge& e) {
    const auto kind = e.control ? CordKind::Control : e.midi ? CordKind::Midi : e.video ? CordKind::Video : CordKind::Audio;
    return {kind, e.src, e.srcOutlet, e.dst, e.dstInlet};
}

bool PatcherCanvas::pressBend(const juce::MouseEvent& e, juce::Point<int> p) {
    Bent dot;
    if (!hitBend(p, dot)) return false;
    selectOnlyCord(dot.line.cord);
    if (e.getNumberOfClicks() >= 2) {
        removeBend(dot.line.cord, dot.index);
        cordHovered_ = false;
        return true;
    }
    chosenDot_ = ChosenDot{dot.line.cord, dot.index, dot.line.shape.bends[dot.index]};
    beginBend(dot.line, cords::pullBend(dot.line.shape, dot.index), p);
    return true;
}

bool PatcherCanvas::pressCord(juce::Point<int> p, bool additive) {
    CordLine line;
    cords::Nearest at;
    if (!hitCord(p, line, at)) return false;
    if (additive) {
        toggleCord(line.cord);
        return true;
    }
    selectOnlyCord(line.cord);
    beginBend(line, cords::pullFrom({line.b.x, line.b.y}, line.shape, at), p);
    return true;
}

void PatcherCanvas::selectOnlyCord(const Edge& cord) {
    selectedCords_ = {cord};
    chosenDot_.reset();
    selection_.clear();
    primary_.clear();
    noteSelection_.clear();
    notifySelection();
}

bool PatcherCanvas::twinOf(const CordLine& line, const std::vector<CordLine>& lines, CordLine& out) const {
    if (line.cord.midi || line.cord.video || line.cord.control) return false;
    const auto side = [](int port) { return port ^ 1; };
    int best = 0;
    for (const auto& other : lines) {
        if (other.cord.midi || other.cord.video || other.cord.control || other.from != line.from || other.to != line.to)
            continue;
        const bool outs = other.fromPort == side(line.fromPort), ins = other.toPort == side(line.toPort);
        const int fit = outs && ins ? 3 : ins && other.fromPort == line.fromPort ? 2 : outs && other.toPort == line.toPort ? 1 : 0;
        if (fit <= best) continue;
        best = fit;
        out = other;
    }
    return best > 0;
}

float PatcherCanvas::gapTo(const CordLine& line, const CordLine& twin) {
    const float atInlet = twin.b.x - line.b.x;
    return atInlet != 0.0f ? atInlet : twin.a.x - line.a.x;
}

CordShape PatcherCanvas::besideShape(const CordLine& line, const CordShape& shape, const CordLine& twin) {
    return cords::besideOf({line.a.x, line.a.y}, {line.b.x, line.b.y}, shape,
                           {{twin.b.x, twin.b.y}, gapTo(line, twin)});
}

void PatcherCanvas::beginBend(const CordLine& line, const cords::Pull& pull, juce::Point<int> p) {
    drag_ = Drag::Bend;
    dragStart_ = p;
    bending_ = {{line, line.shape}};
    bendPull_ = pull;
    bendLifted_ = false;
    setMouseCursor(grabbingHandCursor());
    bendTwin_.reset();
    bendOthers_.clear();
    const auto lines = visibleCords();
    if (CordLine twin; twinOf(line, lines, twin)) bendTwin_ = twin;
    for (const auto& other : lines)
        if (!(other.cord == line.cord) && !(bendTwin_ && other.cord == bendTwin_->cord))
            bendOthers_.insert(bendOthers_.end(), other.shape.bends.begin(), other.shape.bends.end());
}

void PatcherCanvas::dragBend(juce::Point<int> p, bool withTwin, bool freely) {
    if (!bendLifted_ && (float) p.getDistanceFrom(dragStart_) * zoom() < kBendDistance) return;
    bendLifted_ = true;
    const auto line = bending_.front().was;
    auto d = p - dragStart_;
    alignGuideX_ = alignGuideY_ = -1;
    const bool pair = withTwin && bendTwin_.has_value();
    if (!freely) {
        auto others = bendOthers_;
        if (bendTwin_ && !pair) others.insert(others.end(), bendTwin_->shape.bends.begin(), bendTwin_->shape.bends.end());
        const auto snap = cords::snapped({line.a.x, line.a.y}, {line.b.x, line.b.y}, line.shape, bendPull_, d.x, d.y, others);
        d = {snap.dx, snap.dy};
        alignGuideX_ = snap.guideX;
        alignGuideY_ = snap.guideY;
    }
    const auto shape = cords::pulled(line.shape, bendPull_, d.x, d.y);
    bending_ = {{line, shape}};
    if (pair) bending_.push_back({*bendTwin_, besideShape(line, shape, *bendTwin_)});
    setMouseCursor(grabbingHandCursor());
    refresh();
}

void PatcherCanvas::dropBend() {
    if (!bendLifted_) return;
    bendLifted_ = false;
    std::vector<std::pair<Edge, CordShape>> shapes;
    for (const auto& b : bending_) shapes.emplace_back(b.was.cord, b.shape);
    applyShapes(shapes);
    if (chosenDot_) chosenDot_->at = bending_.front().shape.bends[chosenDot_->index];
}

void PatcherCanvas::cancelBend() {
    bendLifted_ = false;
    alignGuideX_ = alignGuideY_ = -1;
    drag_ = Drag::None;
    setMouseCursor(juce::MouseCursor::NormalCursor);
    refresh();
}

void PatcherCanvas::applyShapes(const std::vector<std::pair<Edge, CordShape>>& shapes) {
    std::vector<std::pair<CordId, CordShape>> changed;
    for (const auto& [cord, shape] : shapes)
        if (const auto id = idOf(cord); !(host_.cordShape(id) == shape)) changed.emplace_back(id, shape);
    if (changed.empty()) return;
    host_.pushUndo();
    for (const auto& [id, shape] : changed) host_.setCordShape(id, shape);
    host_.markDirty();
}

void PatcherCanvas::reshapeCords(const std::vector<Edge>& cords, const std::function<void(CordShape&)>& change) {
    std::vector<std::pair<Edge, CordShape>> shapes;
    const auto done = [&](const Edge& e) {
        return std::any_of(shapes.begin(), shapes.end(), [&](const auto& s) { return s.first == e; });
    };
    const auto lines = visibleCords();
    for (const auto& line : lines) {
        if (std::find(cords.begin(), cords.end(), line.cord) == cords.end() || done(line.cord)) continue;
        auto shape = line.shape;
        change(shape);
        shapes.emplace_back(line.cord, shape);
        CordLine twin;
        if (twinOf(line, lines, twin) && !done(twin.cord) && cords::inStep(line.shape, twin.shape, gapTo(line, twin)))
            shapes.emplace_back(twin.cord, besideShape(line, shape, twin));
    }
    applyShapes(shapes);
}

void PatcherCanvas::removeBend(const Edge& cord, std::size_t index) {
    reshapeCords({cord}, [index](CordShape& shape) { shape = cords::withoutBend(shape, index); });
    chosenDot_.reset();
    refresh();
}

void PatcherCanvas::removeBends(const std::vector<Edge>& cords) {
    reshapeCords(cords, [](CordShape& shape) { shape.bends.clear(); });
    refresh();
}

void PatcherCanvas::setCordStyle(const std::vector<Edge>& cords, CordStyle style) {
    reshapeCords(cords, [style](CordShape& shape) { shape.style = style; });
    refresh();
}

void PatcherCanvas::CordLooks::add(const CordShape& shape) {
    if (!any) style = shape.style;
    else if (style != shape.style) style.reset();
    any = true;
    bent = bent || !shape.bends.empty();
}

PatcherCanvas::CordLooks PatcherCanvas::allCords() {
    CordLooks looks;
    host_.changeCordShapes([&](const std::string&, const std::string&, CordShape& shape) { looks.add(shape); });
    return looks;
}

void PatcherCanvas::setAllCords(CordStyle style) {
    const auto now = allCords();
    if (!now.any || now.style == style) return;
    host_.pushUndo();
    host_.changeCordShapes([&](const std::string&, const std::string&, CordShape& shape) { shape.style = style; });
    host_.markDirty();
    refresh();
}

PatcherCanvas::CordLooks PatcherCanvas::looksOf(const std::vector<Edge>& cords) {
    CordLooks looks;
    for (const auto& cord : cords) looks.add(host_.cordShape(idOf(cord)));
    return looks;
}

void PatcherCanvas::captureCarriedBends() {
    origBends_.clear();
    for (const auto& line : visibleCords())
        if (!line.shape.bends.empty() && selection_.count(line.from) != 0 && selection_.count(line.to) != 0)
            origBends_.emplace_back(idOf(line.cord), line.shape);
}

void PatcherCanvas::moveCarriedBends(juce::Point<int> d) {
    for (const auto& [id, shape] : origBends_) {
        auto moved = shape;
        moved.shift(d.x, d.y);
        host_.setCordShape(id, moved);
    }
}

void PatcherCanvas::removeBendsAround(const std::set<std::string>& boxes) {
    for (const auto& line : visibleCords()) {
        if (line.shape.bends.empty() || (boxes.count(line.from) == 0 && boxes.count(line.to) == 0)) continue;
        auto shape = line.shape;
        shape.bends.clear();
        host_.setCordShape(idOf(line.cord), shape);
    }
}

}
