// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/patcher/PatcherCanvas.h"

#include <algorithm>
#include <climits>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "core/graph/GraphLayout.h"
#include "core/graph/PodModel.h"

namespace hum {

std::vector<PatcherCanvas::DisplayNode> PatcherCanvas::arrangeTargets() const {
    auto all = displayNodes();
    std::vector<DisplayNode> chosen;
    for (const auto& d : all)
        if (selection_.count(d.name) != 0) chosen.push_back(d);
    return chosen.size() >= 2 && chosen.size() < all.size() ? chosen : all;
}

bool PatcherCanvas::arrangesSelection() const { return arrangeTargets().size() < displayNodes().size(); }

void PatcherCanvas::autoArrange(bool onlySelection) {
    if (arrangeNodes(onlySelection ? arrangeTargets() : displayNodes())) refresh();
}

void PatcherCanvas::autoArrangeScope(const std::string& scope) {
    bool moved = false;
    {
        const juce::ScopedValueSetter<std::string> inScope(scope_, scope);
        moved = arrangeNodes(displayNodes());
    }
    if (moved) refresh();
}

bool PatcherCanvas::arrangeNodes(const std::vector<DisplayNode>& disp) {
    static_assert(pods::kInnerTopY >= kCrumbH + 16, "a pod's boxes start below its breadcrumb");
    if (disp.empty()) return false;
    const bool part = disp.size() < displayNodes().size();

    std::vector<LayoutNode> nodes;
    std::map<std::string, int> index;
    for (const auto& d : disp) {
        index[d.name] = (int) nodes.size();
        nodes.push_back({nodeWidth(d.name), kH});
    }
    std::vector<LayoutEdge> edges;
    auto addEdges = [&](const std::vector<ConnectionModel>& cords, bool midi) {
        for (const auto& c : cords) {
            std::string sn, dn;
            int sp, dp;
            if (!mapEndpoint(c.src, c.srcOutlet, false, midi, sn, sp)
                || !mapEndpoint(c.dst, c.dstInlet, true, midi, dn, dp) || sn == dn)
                continue;
            const auto si = index.find(sn), di = index.find(dn);
            if (si != index.end() && di != index.end())
                edges.push_back({si->second, di->second, sp, dp});
        }
    };
    addEdges(host_.model().connections, false);
    addEdges(host_.model().midiConnections, true);
    for (const auto& c : host_.model().videoConnections) {
        const auto si = index.find(c.src), di = index.find(c.dst);
        if (si != index.end() && di != index.end() && si->second != di->second)
            edges.push_back({si->second, di->second});
    }
    for (const auto& c : host_.controlCordsInScope(scope_)) {
        const auto si = index.find(c.src), di = index.find(c.dst);
        if (si != index.end() && di != index.end() && si->second != di->second)
            edges.push_back({si->second, di->second});
    }

    LayoutMetrics metrics;
    metrics.marginY = scope_.empty() ? 24 + 16 : pods::kInnerTopY;

    const auto placed = layoutFlowGraph(nodes, edges, metrics);

    int minX = placed[0].first, maxX = placed[0].first + nodes[0].width, minY = placed[0].second;
    for (size_t i = 1; i < placed.size(); ++i) {
        minX = std::min(minX, placed[i].first);
        maxX = std::max(maxX, placed[i].first + nodes[i].width);
        minY = std::min(minY, placed[i].second);
    }
    int dx = 0, dy = 0;
    if (part) {
        juce::Point<int> corner{INT_MAX, INT_MAX};
        for (const auto& d : disp) {
            const auto at = host_.position(d.name);
            corner = {std::min(corner.x, at.x), std::min(corner.y, at.y)};
        }
        dx = corner.x - minX;
        dy = corner.y - minY;
    } else {
        int visW = getLocalBounds().getWidth();
        if (auto* vp = dynamic_cast<const juce::Viewport*>(getParentComponent()))
            visW = vp->getViewArea().getWidth();
        dx = std::max(0, (visW - (maxX - minX)) / 2 - minX);
    }

    host_.pushUndo();
    std::set<std::string> arranged;
    for (const auto& d : disp) arranged.insert(d.name);
    removeBendsAround(arranged);
    for (size_t i = 0; i < disp.size(); ++i)
        host_.setPosition(disp[i].name, {placed[i].first + dx, placed[i].second + dy});
    host_.markDirty();
    return true;
}

}
