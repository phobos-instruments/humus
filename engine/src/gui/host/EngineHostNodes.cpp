// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/host/EngineHost.h"
#include "core/graph/GraphIo.h"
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
#include "gui/app/AppSettings.h"
#include "hum/caps/Audio.h"
#include "hum/caps/Files.h"
#include "hum/caps/Video.h"

namespace hum {

int EngineHost::countInlets(const PatchDocumentModel& m, const std::string& name) {
    int n = 0;
    for (auto& c : m.connections) if (c.dst == name) n = std::max(n, c.dstInlet + 1);
    return n;
}

int EngineHost::countOutlets(const PatchDocumentModel& m, const std::string& name) {
    int n = 0;
    for (auto& c : m.connections) if (c.src == name) n = std::max(n, c.srcOutlet + 1);
    return n;
}

const Organism* EngineHost::liveNode(const std::string& name) {
    if (!graph_) return nullptr;
    if (auto* c = graph_->find(name)) return c;
    if (!rebuildDue_) return nullptr;
    rebuild();
    return graph_ ? graph_->find(name) : nullptr;
}

const Organism* EngineHost::reclassProbe(const std::string& name) const {
    const auto it = reclassProbes_.find(name);
    return it != reclassProbes_.end() ? it->second.get() : nullptr;
}

const Organism* EngineHost::currentNode(const std::string& name) {
    if (const auto* probe = reclassProbe(name)) return probe;
    return graph_ ? graph_->find(name) : nullptr;
}

int EngineHost::inletsOf(const std::string& name) {
    const auto* c = reclassProbe(name);
    if (c == nullptr) c = liveNode(name);
    if (c != nullptr) return std::max(c->numAudioInputs(), countInlets(model_, name));
    return countInlets(model_, name);
}

int EngineHost::outletsOf(const std::string& name) {
    const auto* c = reclassProbe(name);
    if (c == nullptr) c = liveNode(name);
    if (c != nullptr) return std::max(c->numAudioOutputs(), countOutlets(model_, name));
    return countOutlets(model_, name);
}

void EngineHost::nodeActivity(const std::string& name, float& audioPeak, float& midiCount) {
    audioPeak = 0.0f;
    midiCount = 0.0f;
    if (!graph_) return;
    const int i = graph_->indexOf(name);
    if (i < 0) return;
    audioPeak = graph_->nodeAudioActivity(i);
    midiCount = graph_->nodeMidiActivity(i);
}

float EngineHost::takeHeldPeak(const std::string& name) {
    const int i = graph_ ? graph_->indexOf(name) : -1;
    return i >= 0 ? graph_->takeNodeHeldPeak(i) : 0.0f;
}

float EngineHost::nodeOutputPeak(const std::string& name) {
    const int i = graph_ && audioAlive() ? graph_->indexOf(name) : -1;
    return i >= 0 ? graph_->nodeAudioActivity(i) : 0.0f;
}

float EngineHost::nodeInputPeak(const std::string& name) {
    const int i = graph_ && audioAlive() ? graph_->indexOf(name) : -1;
    return i >= 0 ? graph_->nodeInputActivity(i) : 0.0f;
}

bool EngineHost::armNodeCapture(int samples) {
    const AudioLock::Scope sl(lock_);
    if (!graph_) return false;
    graph_->armCapture(samples);
    return true;
}

void EngineHost::disarmNodeCapture() {
    const AudioLock::Scope sl(lock_);
    if (graph_) graph_->disarmCapture();
}

int EngineHost::copyNodeCapture(const std::string& name, std::vector<float>& out) {
    const AudioLock::Scope sl(lock_);
    out.clear();
    if (!graph_) return 0;
    const int node = graph_->indexOf(name);
    const int n = graph_->captureFill(node);
    const float* d = graph_->captureData(node);
    if (d == nullptr || n <= 0) return 0;
    out.assign(d, d + n);
    return n;
}

int EngineHost::nodeMeter(const std::string& name, float* levels, int maxCh) {
    auto* src = dynamic_cast<LevelMeterSource*>(liveOrganism(name));
    if (src == nullptr) return 0;
    const int n = std::min(src->meterChannels(), maxCh);
    const bool live = audioAlive() && !bypassed(name);
    for (int c = 0; c < n; ++c) levels[c] = live ? src->meterLevel(c) : 0.0f;
    return n;
}

int EngineHost::nodeInletMeter(const std::string& name, float* levels, int maxCh) {
    auto* src = dynamic_cast<InletMeter*>(liveOrganism(name));
    if (src == nullptr) return 0;
    if (!audioAlive()) return 0;
    return src->inletMeter(levels, maxCh);
}

unsigned EngineHost::nodePictureGeneration(const std::string& name) {
    auto* live = liveOrganism(name);
    if (auto* beat = dynamic_cast<PictureHeartbeat*>(live)) return beat->pictureGeneration();
    if (auto* cam = dynamic_cast<CamPreviewSource*>(live)) return cam->camGeneration();
    return 0;
}

std::string EngineHost::masterOutputName() {
    if (!graph_) return {};
    const int i = masterTapIndex(*graph_);
    auto* c = i < 0 ? nullptr : graph_->organism(i);
    return c ? c->name() : std::string();
}

std::vector<std::string> EngineHost::arrangeableNodes() {
    std::vector<std::string> out;
    if (graph_ == nullptr) return out;
    for (int i = 0; i < graph_->nodeCount(); ++i) {
        auto* c = graph_->organism(i);
        if (c == nullptr) continue;
        if (nodeIsInternal(c->name())) continue;
        const bool holdsClips = dynamic_cast<ClipRecorder*>(c) != nullptr
                                && dynamic_cast<ClipArrangement*>(c) != nullptr;
        if (holdsClips || nodeIsNoteTrack(c->name())
            || dynamic_cast<VideoTimelineSource*>(c) != nullptr)
            out.push_back(c->name());
    }
    return out;
}

std::vector<std::string> EngineHost::recorderNodes() {
    std::vector<std::string> out = arrangeableNodes();
    if (graph_ == nullptr) return out;
    for (int i = 0; i < graph_->nodeCount(); ++i) {
        auto* c = graph_->organism(i);
        if (c == nullptr || nodeIsInternal(c->name())) continue;
        if (dynamic_cast<ClipRecorder*>(c) == nullptr) continue;
        if (std::find(out.begin(), out.end(), c->name()) == out.end()) out.push_back(c->name());
    }
    return out;
}

bool EngineHost::nodeRecordsAudio(const std::string& name) {
    if (!graph_) return false;
    return dynamic_cast<ClipRecorder*>(graph_->find(name)) != nullptr;
}

bool EngineHost::nodeArrangesVideo(const std::string& name) {
    if (!graph_) return false;
    return dynamic_cast<VideoTimelineSource*>(graph_->find(name)) != nullptr;
}

bool EngineHost::nodeRecordsVideo(const std::string& name) {
    if (!graph_) return false;
    auto* live = graph_->find(name);
    auto* vn = dynamic_cast<VideoNode*>(live);
    if (vn == nullptr || vn->numVideoInputs() <= 0) return false;
    return dynamic_cast<VideoTimelineSource*>(live) != nullptr
           || dynamic_cast<PlaysOwnPicture*>(live) != nullptr;
}

}
