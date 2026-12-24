// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "core/app/AppPaths.h"
#include "gui/host/EngineHost.h"
#include "core/library/BankLibrary.h"
#include "core/library/UserLibrary.h"
#include <algorithm>
#include <cstddef>
#include <map>
#include <utility>
#include <vector>
#include "core/graph/GraphLayout.h"
#include "core/plugins/HostedPlugin.h"
#include "core/plugins/PluginNode.h"
#include "core/packs/PackRegistry.h"
#include "core/graph/PerfBox.h"
#include "core/graph/PodModel.h"
#include "core/packs/Roles.h"
#include "hum/Registry.h"
#include "io/PatchWriter.h"
#include "io/ModRouteBuild.h"
#include "io/PatchLoader.h"
#include "core/project/ProjectFolder.h"
#include "gui/app/AppSettings.h"

namespace hum {

void EngineHost::newDocument(juce::Point<int> masterPos) {
    stopAudio();
    discardLiveGraph();
    cues_.reset();
    solo_.clear();
    beginTransaction();
    pushUndo();
    model_ = PatchDocumentModel{};
    model_.version = "1";
    model_.clock.tempo = 120.0;
    outputGain_.store(1.0f);
    limiterOn_.store(false);
    docPath_.clear();
    positions_.clear();
    original_.reset();
    midi().syncMapFromModel();
    osc().syncMapFromModel();
    mod().syncMapFromModel();
    if (const auto out = classWithRole(role::kMasterOut); !out.empty())
        addOrganism(out, masterPos);
    endTransaction();
    undo_.clear();
    redo_.clear();
    paramHistory_.clear();
    dirty_ = false;
}

bool EngineHost::loadFileAs(const std::string& path, const std::string& documentPath, std::string& error) {
    stopAudio();
    PatchDocumentModel m;
    std::unique_ptr<xml::Element> raw;
    if (!parsePatchFile(path, m, error, &raw)) return false;
    adoptDocument(std::move(m), std::move(raw), documentPath);
    return true;
}

bool EngineHost::loadDocumentText(const std::string& text, const std::string& documentPath, std::string& error) {
    PatchDocumentModel m;
    std::unique_ptr<xml::Element> raw;
    const auto folder = documentPath.empty() ? std::string() : pathOf(fileAt(documentPath).getParentDirectory());
    if (!parsePatchTextBeside(text, folder, m, error, &raw)) return false;
    if (!env_.drivenByDaw) stopAudio();
    adoptDocument(std::move(m), std::move(raw), documentPath);
    return true;
}

std::string EngineHost::documentText() {
    prepareSnapshot();
    const auto folder = docPath_.empty() ? std::string() : pathOf(fileAt(docPath_).getParentDirectory());
    return writePatchTextBeside(model_, folder, original_.get());
}

void EngineHost::adoptDocument(PatchDocumentModel m, std::unique_ptr<xml::Element> raw,
                               const std::string& documentPath) {
    discardLiveGraph();
    cues_.reset();
    solo_.clear();
    model_ = std::move(m);
    reconcilePropertyTypes(model_);
    for (auto& c : model_.organisms)
        for (auto& p : c.properties)
            if (p.name == "Record") p.value = 0.0;
    pods::resolvePodVideoCords(model_);
    original_ = std::move(raw);
    docPath_ = documentPath;
    positions_.clear();
    midi().syncMapFromModel();
    osc().syncMapFromModel();
    mod().syncMapFromModel();
    perfbox::derive(model_);
    annotationDesk_.tidy();
    applyLoadedLayout();
    if (model_.metapad.present) metapad_.completeMask();
    requestRebuild();
    undo_.clear();
    redo_.clear();
    paramHistory_.clear();
    dirty_ = false;
    if (link_ && linkEnabled_.load(std::memory_order_relaxed) && link_->numPeers() == 0)
        link_->proposeTempo(model_.clock.tempo);
    if (onDocumentAdopted) onDocumentAdopted();
}

void EngineHost::applyLoadedLayout() {
    if (model_.views.empty() && !model_.organisms.empty()) {
        std::vector<LayoutNode> nodes;
        std::map<std::string, int> idx;
        for (auto& c : model_.organisms) {
            idx[c.name] = (int) nodes.size();
            const int ports = std::max(countInlets(model_, c.name), countOutlets(model_, c.name));
            nodes.push_back({std::max(116, 18 + ports * 12), 38});
        }
        std::vector<LayoutEdge> edges;
        auto add = [&](const std::vector<ConnectionModel>& cords) {
            for (auto& cn : cords) {
                const auto s = idx.find(cn.src), d = idx.find(cn.dst);
                if (s != idx.end() && d != idx.end() && s->second != d->second)
                    edges.push_back({s->second, d->second});
            }
        };
        add(model_.connections);
        add(model_.midiConnections);
        add(model_.videoConnections);
        const auto placed = layoutFlowGraph(nodes, edges);
        for (auto& c : model_.organisms) {
            const auto& p = placed[(size_t) idx[c.name]];
            positions_[c.name] = {p.first, p.second};
        }
        return;
    }

    std::map<std::string, const OrganismView*> byName;
    for (auto& v : model_.views) byName[v.organismName] = &v;

    constexpr int margin = 40;
    bool any = false;
    int minX = 0, minY = 0;
    auto widen = [&](int x, int y) {
        if (!any) { minX = x; minY = y; any = true; }
        else { minX = std::min(minX, x); minY = std::min(minY, y); }
    };
    for (auto& v : model_.views) widen(v.patcherX, v.patcherY);
    for (const auto& a : model_.annotations) widen(a.x, a.y);
    const int offX = any ? margin - minX : 0;
    const int offY = any ? margin - minY : 0;

    int gridIdx = 0;
    for (auto& c : model_.organisms) {
        auto it = byName.find(c.name);
        if (it != byName.end()) {
            positions_[c.name] = {it->second->patcherX + offX, it->second->patcherY + offY};
        } else {
            positions_[c.name] = {60 + (gridIdx % 4) * 180, 60 + (gridIdx / 4) * 130};
            ++gridIdx;
        }
    }

    for (auto& v : model_.views)
        if (!model_.byName(v.organismName) && pods::isPod(model_, v.organismName))
            positions_[v.organismName] = {v.patcherX + offX, v.patcherY + offY};
    for (auto& a : model_.annotations) {
        a.x += offX;
        a.y += offY;
    }
    changeCordShapes([&](const std::string&, const std::string&, CordShape& shape) { shape.shift(offX, offY); });
}

void EngineHost::syncViewsFromPositions() {
    std::vector<OrganismView> merged;
    merged.reserve(model_.organisms.size());
    for (auto& c : model_.organisms) {
        OrganismView v;
        v.organismName = c.name;
        auto p = position(c.name);
        v.patcherX = p.x;
        v.patcherY = p.y;
        for (auto& old : model_.views)
            if (old.organismName == c.name) {
                v.hasEditor = old.hasEditor;
                v.editorVisible = old.editorVisible;
                v.editorX = old.editorX;
                v.editorY = old.editorY;
                v.editorMode = old.editorMode;
                v.editorW = old.editorW;
                v.editorH = old.editorH;
                v.editorHalf = old.editorHalf;
                v.editorCollapsed = old.editorCollapsed;
                v.editorFloating = old.editorFloating;
                v.floatX = old.floatX; v.floatY = old.floatY;
                v.floatW = old.floatW; v.floatH = old.floatH;
                v.hasFreeSpot = old.hasFreeSpot;
                v.freeX = old.freeX; v.freeY = old.freeY;
                break;
            }
        merged.push_back(std::move(v));
    }
    for (auto& [n, p] : positions_) {
        if (model_.byName(n) || !pods::isPod(model_, n)) continue;
        OrganismView v;
        v.organismName = n;
        v.patcherX = p.x;
        v.patcherY = p.y;
        merged.push_back(std::move(v));
    }
    model_.views = std::move(merged);
}

bool EngineHost::writeDocumentTo(const std::string& path, std::string& error,
                                 bool pullPluginState) {
    syncViewsFromPositions();
    if (patcherViewSource) model_.patcherView = patcherViewSource();
    midi().syncMapToModel();
    osc().syncMapToModel();
    mod().syncMapToModel();
    if (pullPluginState) syncPluginStateToModel();
    storeSessionAudioTo(path);
    return writePatchFile(path, model_, error, original_.get());
}

void EngineHost::storeSessionAudioTo(const std::string& path) {
    const auto dir = fileAt(project::loopsDirFor(path));
    for (auto& cm : model_.organisms) {
        auto* sa = dynamic_cast<SessionAudio*>(liveOrganism(cm.name));
        if (sa == nullptr) continue;
        const auto prefix = dir.getChildFile(juce::File::createLegalFileName(juce::String(cm.name)));
        std::vector<std::pair<std::string, std::string>> vals;
        if (!sa->storeSessionAudio(pathOf(prefix), vals)) continue;
        for (const auto& [param, text] : vals) {
            const auto was = soundSlot(cm, param).text;
            if (text.empty() && !was.empty())
                if (const auto old = fileAt(was); old.isAChildOf(dir)) old.deleteFile();
            adoptSessionText(cm, param, text);
        }
    }
}

bool EngineHost::saveFile(const std::string& path, std::string& error) {
    gatherRecordingsFor(path);
    if (!writeDocumentTo(path, error)) return false;
    dirty_ = false;
    for (auto& s : undo_) s.wasDirty = true;
    for (auto& s : redo_) s.wasDirty = true;
    docPath_ = path;
    return true;
}

void EngineHost::prepareSnapshot() {
    syncViewsFromPositions();
    annotationDesk_.tidy();
    if (patcherViewSource) model_.patcherView = patcherViewSource();
    midi().syncMapToModel();
    osc().syncMapToModel();
    mod().syncMapToModel();
    if (env_.drivenByDaw || !(audioRunning_ && playing_)) syncPluginStateToModel();
}

bool EngineHost::writeSnapshot(const std::string& path, std::string& error) {
    prepareSnapshot();
    return writePatchFile(path, model_, error, original_.get());
}

bool EngineHost::saveCopy(const std::string& path, std::string& error) {
    const bool audible = audioRunning_ && playing_;
    return writeDocumentTo(path, error, !audible);
}

}
