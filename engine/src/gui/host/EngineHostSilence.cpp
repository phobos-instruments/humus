// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/host/EngineHost.h"

#include <algorithm>
#include <iterator>
#include <set>
#include <string>

#include "core/graph/SoundPath.h"
#include "hum/caps/Video.h"

namespace hum {

void EngineHost::applyTrackMute(const std::string& name, bool on) {
    auto* cm = model_.byName(name);
    if (cm == nullptr) return;
    bool found = false;
    for (auto& p : cm->properties)
        if (p.name == kTrackMuteParam) {
            p.value = on ? 1.0 : 0.0;
            p.userEdited = true;
            found = true;
        }
    if (!found) {
        Parameter p;
        p.index = (int) cm->properties.size();
        p.name = kTrackMuteParam;
        p.type = "bool";
        p.value = on ? 1.0 : 0.0;
        p.userEdited = true;
        cm->properties.push_back(p);
    }
    refreshSilence();
}

void EngineHost::setTrackMuted(const std::string& name, bool on) {
    const auto* cm = model_.byName(name);
    if (cm == nullptr || modelTrackMuted(*cm) == on) return;
    pushUndo();
    applyTrackMute(name, on);
    dirty_ = true;
    ++changeStamp_;
}

bool EngineHost::trackMuted(const std::string& name) const {
    const auto* cm = model_.byName(name);
    return cm != nullptr && modelTrackMuted(*cm);
}

void EngineHost::setSoloed(const std::string& name, bool on) {
    if (on) solo_.insert(name);
    else    solo_.erase(name);
    refreshSilence();
    ++changeStamp_;
}

bool EngineHost::showsPicture(const std::string& name) const {
    const auto* video = dynamic_cast<const VideoNode*>(graph_ != nullptr ? graph_->find(name) : nullptr);
    return video != nullptr && video->numVideoInputs() + video->numVideoOutputs() > 0;
}

void EngineHost::findSilence() {
    for (auto it = solo_.begin(); it != solo_.end();)
        it = model_.byName(*it) == nullptr ? solo_.erase(it) : std::next(it);
    const auto heard = solo_.empty() ? std::set<std::string>{} : soundpath::through(model_, solo_);
    silenced_.clear();
    for (const auto& cm : model_.organisms)
        if (modelTrackMuted(cm) || (!solo_.empty() && heard.count(cm.name) == 0)) silenced_.insert(cm.name);
}

void EngineHost::silenceInto(AudioGraph& graph) const {
    for (const auto& cm : model_.organisms)
        graph.setNodeSilenced(graph.indexOf(cm.name), silenced_.count(cm.name) != 0);
}

void EngineHost::refreshSilence() {
    findSilence();
    if (graph_ != nullptr) silenceInto(*graph_);
}

bool EngineHost::pictureOff(const std::string& name) const {
    if (silenced_.count(name) == 0) return false;
    return trackMuted(name)
           || std::any_of(solo_.begin(), solo_.end(), [&](const std::string& box) { return showsPicture(box); });
}

}
