// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include <algorithm>
#include <string>
#include <vector>

#include "core/timeline/ClipOps.h"
#include "gui/common/Localisation.h"
#include "gui/style/Colours.h"
#include "gui/style/LookAndFeel.h"
#include "gui/tracks/ClipChrome.h"
#include "gui/tracks/SongView.h"
#include "hum/ClipStack.h"

namespace hum {

namespace {

constexpr float kGhostAlpha = 0.45f;
constexpr float kGhostDash[] = {4.0f, 3.0f};
constexpr int kGhostDashCount = 2;
constexpr float kGhostOutline = 1.0f;
constexpr float kGhostCorner = 3.0f;
constexpr float kGhostDetailPx = 8.0f;

}

std::vector<SongView::Ghost> SongView::ghostsOf(const std::string& node, const ClipEditor::ClipInfo& ci,
                                                int fromTick, int toTick) const {
    std::vector<Ghost> out;
    if (!ci.looped || ci.lengthTicks <= 0 || toTick <= fromTick) return out;
    const auto* cm = host().model().byName(node);
    if (cm == nullptr) return out;
    const auto chans = clipops::clipChannels(cm->pattern);
    if (ci.index < 0 || ci.index >= (int) chans.size()) return out;
    const int clipEnd = ci.startTick + ci.lengthTicks;
    for (const auto& span : clipstack::soundingSpans(cm->pattern, chans[(size_t) ci.index])) {
        const int from = std::max({span.startTick, clipEnd, fromTick});
        const int to = std::min(span.startTick + span.lengthTicks, toTick);
        if (from >= to) continue;
        const int first = ci.startTick + (from - ci.startTick) / ci.lengthTicks * ci.lengthTicks;
        for (int start = first; start < to; start += ci.lengthTicks)
            out.push_back({start, std::max(start, from), std::min(start + ci.lengthTicks, to)});
    }
    return out;
}

void SongView::paintGhosts(juce::Graphics& g, const std::string& node, const ClipEditor::ClipInfo& ci,
                           juce::Rectangle<int> clipRect, juce::Colour fill, juce::Colour ink) {
    const auto shown = g.getClipBounds();
    const int left = std::max(kStripW, shown.getX());
    const int right = std::min(getWidth(), shown.getRight());
    if (right <= left) return;
    const auto ghosts = ghostsOf(node, ci, std::max(0, xToTick((float) left)), xToTick((float) right) + 1);
    if (ghosts.empty()) return;
    const bool detailed = tickToX(ci.startTick + ci.lengthTicks) - tickToX(ci.startTick) >= kGhostDetailPx;
    const int top = clipRect.getY(), height = clipRect.getHeight();

    juce::Graphics::ScopedSaveState rowState(g);
    g.reduceClipRegion(left, top, right - left, height);
    g.beginTransparencyLayer(kGhostAlpha);
    for (const auto& ghost : ghosts) {
        const int x0 = (int) tickToX(ghost.repeatStart);
        const int x1 = (int) tickToX(ghost.repeatStart + ci.lengthTicks);
        const juce::Rectangle<int> whole(x0, top, std::max(1, x1 - x0), height);
        const int px0 = (int) tickToX(ghost.from), px1 = (int) tickToX(ghost.to);
        juce::Graphics::ScopedSaveState pieceState(g);
        g.reduceClipRegion(px0, top, std::max(1, px1 - px0), height);
        timelinechrome::paintGummy(g, whole.toFloat(), fill);
        if (!detailed) continue;
        const auto drawn = whole.withLeft(std::max(whole.getX(), left));
        if (ci.isAudio)                paintWaveform(g, drawn, whole.getX(), ci, ink);
        else if (showsFramestrip(ci))  paintFramestrip(g, whole, ci, ink);
        else                           paintNotes(g, drawn, whole.getX(), node, ci, ink);
        juce::Path outline, dashed;
        outline.addRoundedRectangle(whole.toFloat().reduced(0.5f), kGhostCorner);
        juce::PathStrokeType(kGhostOutline).createDashedStroke(dashed, outline, kGhostDash, kGhostDashCount);
        g.setColour(ink);
        g.fillPath(dashed);
    }
    g.endTransparencyLayer();
}

int SongView::ghostAt(int row, juce::Point<int> p, int& repeatStart) const {
    repeatStart = -1;
    if (row < 0 || row >= (int) rows_.size() || p.x < kStripW) return -1;
    const auto& node = rows_[(size_t) row];
    const int tick = xToTick((float) p.x);
    const auto clips = host().clips().list(node);
    for (int i = (int) clips.size() - 1; i >= 0; --i) {
        const auto& ci = clips[(size_t) i];
        const auto rect = clipBounds(row, ci);
        if (p.y < rect.getY() || p.y >= rect.getBottom()) continue;
        const auto hit = ghostsOf(node, ci, tick, tick + 1);
        if (hit.empty()) continue;
        repeatStart = hit.front().repeatStart;
        return i;
    }
    return -1;
}

bool SongView::selectGhostOwner(int row, juce::Point<int> p) {
    int repeatStart = -1;
    const int clip = ghostAt(row, p, repeatStart);
    if (clip < 0) return false;
    clearSelection();
    sel_.insert(clipRef(row, clip));
    selectClip(row, clip);
    repaintAll();
    return true;
}

juce::PopupMenu SongView::ghostMenu() {
    juce::PopupMenu m;
    m.addItem((int) GhostChoice::RemoveLoop, tr("tracks-pane-ghost.remove-loop", "Remove Loop"));
    m.addItem((int) GhostChoice::CopyHere, tr("tracks-pane-ghost.make-a-copy-here", "Make a Copy Here"));
    return m;
}

bool SongView::showGhostMenuAt(int row, juce::Point<int> p, juce::Point<int> screenPos) {
    int repeatStart = -1;
    const int clip = ghostAt(row, p, repeatStart);
    if (clip < 0) return false;
    selectGhostOwner(row, p);
    const auto node = rows_[(size_t) row];
    const int clipId = host().clips().list(node)[(size_t) clip].id;
    ghostMenu().showMenuAsync(juce::PopupMenu::Options().withTargetScreenArea({screenPos.x, screenPos.y, 1, 1}),
                              [this, node, clipId, repeatStart](int choice) {
        if (choice > 0) applyGhostChoice((GhostChoice) choice, node, clipId, repeatStart);
    });
    return true;
}

void SongView::applyGhostChoice(GhostChoice choice, const std::string& node, int clipId, int repeatStart) {
    const int clip = clipIndexOfId(node, clipId);
    if (clip < 0) return;
    host().pushUndo();
    if (choice == GhostChoice::RemoveLoop) {
        host().clips().setLooped(node, clip, false);
    } else if (const int made = host().clips().duplicate(node, clip, repeatStart); made >= 0) {
        if (const int row = roworder::positionOf(rows_, node); row >= 0) {
            clearSelection();
            sel_.insert(clipRef(row, made));
            selectClip(row, made);
        }
    }
    repaintAll();
}

}
