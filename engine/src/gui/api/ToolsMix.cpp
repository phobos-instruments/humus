// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/api/ToolRunner.h"

#include <algorithm>
#include <optional>
#include <utility>
#include <vector>

#include "core/graph/AutoWire.h"
#include "core/graph/PodModel.h"
#include "core/graph/SoundPath.h"
#include "core/packs/Categories.h"
#include "core/packs/StripFamily.h"
#include "gui/api/ToolInput.h"
#include "gui/host/RowMute.h"
#include "gui/host/TimelineRows.h"

namespace hum {

namespace {

constexpr const char* kStripMute = "Mute_";
constexpr const char* kStripSolo = "Solo_";

std::string channelParam(const std::string& cls, const char* kind, int channel) {
    int seen = 0;
    for (const auto& d : schemaFor(cls))
        if (d.name.rfind(kind, 0) == 0 && seen++ == channel - 1) return d.name;
    return {};
}

void setValue(OrganismModel& cm, const std::string& name, double value) {
    for (auto& p : cm.properties)
        if (p.name == name) { p.value = value; return; }
    Parameter p;
    p.index = (int) cm.properties.size();
    p.name = name;
    p.type = "bool";
    p.value = value;
    cm.properties.push_back(p);
}

std::vector<char> inletsBusy(const PatchDocumentModel& model, const std::string& node, int inlets) {
    std::vector<char> busy((size_t) std::max(0, inlets), 0);
    for (const auto& c : model.connections)
        if (c.dst == node && c.dstInlet >= 0 && c.dstInlet < inlets) busy[(size_t) c.dstInlet] = 1;
    return busy;
}

bool runFree(const std::vector<char>& busy, int base, int need) {
    if (base < 0 || base + need > (int) busy.size()) return false;
    for (int i = base; i < base + need; ++i)
        if (busy[(size_t) i]) return false;
    return true;
}

}

juce::String ToolRunner::addToMixTool(const juce::var& in) {
    const auto name = toolinput::text(in, "name");
    if (host_.model().byName(name) == nullptr) return unknownNode(in["name"]);
    return addToMix(name);
}

int ToolRunner::stripCount(const std::string& node) const {
    const auto* cm = host_.model().byName(node);
    if (cm == nullptr) return 0;
    const auto canon = canonicalClass(cm->classRaw);
    const auto* manifest = PackRegistry::instance().classManifest(canon);
    if (manifest == nullptr || !manifest->strips) return 0;
    return strips::parse(canon).count;
}

bool ToolRunner::isStripMixer(const std::string& node) const { return stripCount(node) > 0; }

std::optional<ToolRunner::MixChannel> ToolRunner::mixChannelOf(const std::string& node) {
    for (const auto& c : host_.model().connections) {
        if (c.src != node) continue;
        const int channels = stripCount(c.dst);
        if (channels <= 0) continue;
        const int width = std::max(1, host_.inletsOf(c.dst) / channels);
        const int channel = c.dstInlet / width + 1;
        const auto& cls = host_.model().byName(c.dst)->classRaw;
        return MixChannel{c.dst, channel, channelParam(cls, kStripMute, channel), channelParam(cls, kStripSolo, channel)};
    }
    return std::nullopt;
}

std::string ToolRunner::masterNode() const {
    for (const auto& cm : host_.model().organisms)
        if (classHasRole(cm.classRaw, role::kMasterOut)) return cm.name;
    return {};
}

std::string ToolRunner::mixerFeedingMaster() const {
    const auto master = masterNode();
    std::string anyMixer;
    for (const auto& cm : host_.model().organisms) {
        if (!isStripMixer(cm.name)) continue;
        for (const auto& c : host_.model().connections)
            if (c.src == cm.name && c.dst == master) return cm.name;
        if (anyMixer.empty()) anyMixer = cm.name;
    }
    return anyMixer;
}

juce::String ToolRunner::addToMix(const std::string& node) {
    const int outs = host_.outletsOf(node);
    if (outs <= 0) return "error: '" + juce::String(node) + "' has no audio outlets to mix";
    if (const auto ch = mixChannelOf(node))
        return "'" + juce::String(node) + "' is already on " + juce::String(ch->mixer) + " channel " + juce::String(ch->channel);
    const auto mixer = mixerFeedingMaster();
    host_.pushUndo();
    edited_ = true;
    if (mixer.empty() || mixer == node) {
        host_.connectToMaster(node);
        return juce::String(mixer.empty() ? "there is no mixer, so '" : "it is the mixer, so '") + juce::String(node) + "' is corded straight to the master";
    }
    const int channels = stripCount(mixer);
    const int width = std::max(1, host_.inletsOf(mixer) / channels);
    auto busy = inletsBusy(host_.model(), mixer, host_.inletsOf(mixer));
    int base = firstFreeInletRun(busy, width);
    if (!runFree(busy, base, width)) {
        const auto family = strips::parse(canonicalClass(host_.model().byName(mixer)->classRaw));
        const int bigger = strips::sizeFor(family, channels + 1);
        if (bigger <= channels)
            return "error: " + juce::String(mixer) + " is full and comes no bigger - add another mixer";
        host_.replaceOrganism(mixer, strips::sized(family, bigger));
        busy = inletsBusy(host_.model(), mixer, bigger * width);
        base = firstFreeInletRun(busy, width);
        if (!runFree(busy, base, width)) return "error: " + juce::String(mixer) + " grew but still has no free channel";
    }
    for (int k = 0; k < width; ++k) host_.connect(node, std::min(k, outs - 1), mixer, base + k);
    const auto& cords = host_.model().connections;
    const bool leads = std::any_of(cords.begin(), cords.end(), [&](const ConnectionModel& c) { return c.src == mixer; });
    if (!leads) host_.connectToMaster(mixer);
    return "'" + juce::String(node) + "' plays on " + juce::String(mixer) + " channel " + juce::String(base / width + 1)
           + (leads ? juce::String() : ", and " + juce::String(mixer) + " is now corded to the master");
}

bool ToolRunner::isRow(const std::string& node) { return timelinerows::isSoundRow(host_, node, host_.arrangeableNodes()); }

juce::String ToolRunner::muteTool(const juce::var& in) {
    const auto name = toolinput::text(in, "name");
    if (host_.model().byName(name) == nullptr) return unknownNode(in["name"]);
    const bool on = (bool) in["on"];
    const juce::String done = on ? "muted" : "unmuted";
    if (const auto ch = mixChannelOf(name); ch && !ch->mute.empty()) {
        host_.pushUndo();
        host_.setParam(ch->mixer, ch->mute, on ? 1.0 : 0.0);
        edited_ = true;
        return done + " on " + juce::String(ch->mixer) + " channel " + juce::String(ch->channel);
    }
    if (!rowmute::hasOwnMute(host_, name) && !isRow(name))
        return "error: '" + juce::String(name) + "' feeds no mixer channel and is not a timeline row - "
               "mute what it plays into, or put it in the mix first (add_to_mix)";
    host_.pushUndo();
    rowmute::setMuted(host_, name, on);
    edited_ = true;
    return done;
}

std::optional<ToolRunner::MeasuredPart> ToolRunner::partOf(const std::string& node, juce::String& error) {
    const bool pod = pods::isPod(host_.model(), node);
    if (host_.model().byName(node) == nullptr && !pod) {
        error = "error: there is no box or pod named '" + juce::String(node) + "' - list_patch names them";
        return std::nullopt;
    }
    if (!pod) {
        if (const auto ch = mixChannelOf(node); ch && !ch->solo.empty()) {
            std::vector<std::string> solos;
            for (const auto& d : schemaFor(host_.model().byName(ch->mixer)->classRaw))
                if (d.name.rfind(kStripSolo, 0) == 0) solos.push_back(d.name);
            return MeasuredPart{[mixer = ch->mixer, solo = ch->solo, solos](PatchDocumentModel& m) {
                                    if (auto* cm = m.byName(mixer))
                                        for (const auto& s : solos) setValue(*cm, s, s == solo ? 1.0 : 0.0);
                                },
                                {}, kMeasuredSoloed};
        }
        if (isRow(node))
            return MeasuredPart{[node](PatchDocumentModel& m) {
                                    const auto heard = soundpath::through(m, {node});
                                    for (auto& cm : m.organisms)
                                        if (cm.name == node) setValue(cm, kTrackMuteParam, 0.0);
                                        else if (heard.count(cm.name) == 0) setValue(cm, kTrackMuteParam, 1.0);
                                },
                                {}, kMeasuredSoloed};
    }
    AssistantHost::Ports ports;
    if (pod)
        for (const auto& r : pods::outletRefs(host_.model(), node)) ports.emplace_back(r.node, r.chan);
    else
        for (int i = 0; i < host_.outletsOf(node); ++i) ports.emplace_back(node, i);
    if (ports.empty()) {
        error = "error: '" + juce::String(node) + "' has no audio outlet, so there is no sound of its own to measure";
        return std::nullopt;
    }
    return MeasuredPart{{}, std::move(ports), pod ? kMeasuredAtPodOutlets : kMeasuredAtOutlets};
}

juce::String ToolRunner::soloTool(const juce::var& in) {
    const auto name = toolinput::text(in, "name");
    if (host_.model().byName(name) == nullptr) return unknownNode(in["name"]);
    const bool on = (bool) in["on"];
    const juce::String done = on ? "soloed" : "unsoloed";
    if (const auto ch = mixChannelOf(name); ch && !ch->solo.empty()) {
        host_.pushUndo();
        host_.setParam(ch->mixer, ch->solo, on ? 1.0 : 0.0);
        edited_ = true;
        return done + " on " + juce::String(ch->mixer) + " channel " + juce::String(ch->channel);
    }
    if (!isRow(name))
        return "error: '" + juce::String(name) + "' feeds no mixer channel and is not a timeline row - "
               "put it in the mix first (add_to_mix)";
    host_.setSoloed(name, on);
    return done + " against the other timeline rows";
}

}
