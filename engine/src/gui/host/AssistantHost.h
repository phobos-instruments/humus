// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <functional>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "gui/host/AnnotationEdits.h"
#include "gui/host/BrickHost.h"

namespace juce { template <typename> class Point; }

namespace hum {

class FileShelf;
class PatchSaver;
class PresetHost;
class PluginNode;

class AssistantHost : public virtual BrickHost {
public:
    ~AssistantHost() override = default;

    virtual juce::Point<int> position(const std::string& name) const = 0;
    virtual std::string addOrganism(const std::string& className, juce::Point<int> at,
                               const std::string& podScope = {}) = 0;
    virtual void removeOrganism(const std::string& name) = 0;
    virtual bool renameOrganism(const std::string& oldName, const std::string& newName) = 0;
    virtual std::string replaceOrganism(const std::string& name, const std::string& newClass) override = 0;
    virtual std::string makePod(const std::vector<std::string>& nodes, juce::Point<int> at,
                                const std::string& scope = {}, const std::vector<std::string>& notes = {}) = 0;
    virtual AnnotationEdits& annotations() = 0;
    virtual bool renamePod(const std::string& pod, const std::string& newLeaf) = 0;
    virtual void ungroupPod(const std::string& pod) = 0;
    virtual void deletePod(const std::string& pod) = 0;
    virtual void connect(const std::string& src, int outlet, const std::string& dst, int inlet) = 0;
    virtual void removeConnection(const std::string& src, int outlet, const std::string& dst, int inlet) = 0;
    virtual void connectMidi(const std::string& src, int srcPort, const std::string& dst, int dstPort) = 0;
    virtual void removeMidiConnection(const std::string& src, int srcPort, const std::string& dst, int dstPort) = 0;
    virtual void connectVideo(const std::string& src, int srcPort, const std::string& dst, int dstPort) = 0;
    virtual void removeVideoConnection(const std::string& src, int srcPort, const std::string& dst, int dstPort) = 0;
    virtual int videoInletsOf(const std::string& name) = 0;
    virtual int videoOutletsOf(const std::string& name) = 0;
    struct ControlRoute {
        std::string source, output, target, param;
        double min = 0.0, max = 1.0;
    };
    virtual std::vector<ControlRoute> controlRoutes() = 0;
    virtual std::vector<std::string> controlOutputNames(const std::string& name) = 0;
    virtual void nodeActivity(const std::string& name, float& audioPeak, float& midiCount) = 0;
    virtual float takeHeldPeak(const std::string& name) = 0;
    virtual bool armNodeCapture(int samples) = 0;
    virtual void disarmNodeCapture() = 0;
    virtual int copyNodeCapture(const std::string& name, std::vector<float>& out) = 0;
    virtual double sampleRate() const = 0;
    virtual void playFromStart() = 0;
    virtual void stop() = 0;
    virtual void performTempo(double bpm) = 0;
    virtual int outletsOf(const std::string& name) = 0;
    virtual int soundsToTimeline(const std::vector<std::string>& paths, const std::vector<std::string>& names, std::string& track) = 0;
    virtual int inletsOf(const std::string& name) = 0;
    virtual int midiInletsOf(const std::string& name) = 0;
    virtual int midiOutletsOf(const std::string& name) = 0;
    virtual bool undo() = 0;
    virtual PresetHost& presets() = 0;
    virtual PluginNode* pluginNodeFor(const std::string& name) = 0;
    virtual std::vector<std::string> arrangeableNodes() = 0;
    virtual bool nodeRecordsAudio(const std::string& name) = 0;
    virtual bool nodeArrangesVideo(const std::string& name) = 0;
    virtual void setSoloed(const std::string& name, bool on) = 0;
    virtual bool soloed(const std::string& name) const = 0;
    virtual void setTrackMuted(const std::string& name, bool on) = 0;
    virtual bool trackMuted(const std::string& name) const = 0;
    virtual double songEndBeat() const = 0;
    virtual void setSongLengthBeats(double beats) = 0;
    virtual int connectToMaster(const std::string& node) = 0;
    virtual bool inTransaction() const = 0;
    virtual bool arrangeCanvas(const std::optional<std::string>&) { return false; }
    virtual PatchSaver* patchSaver() { return nullptr; }
    virtual FileShelf* fileShelf() { return nullptr; }

    using OfflineSink = std::function<bool(const float* const*, int, int)>;
    using OfflineRender = std::function<bool(double fromSeconds, double toSeconds, const OfflineSink&, std::string&)>;
    virtual OfflineRender openOfflineRender(std::string& error) {
        error = "this host cannot render offline";
        return {};
    }
    using ModelChange = std::function<void(PatchDocumentModel&)>;
    virtual OfflineRender openOfflineRenderOf(const ModelChange& change, std::string& error) {
        (void) change;
        return openOfflineRender(error);
    }
    using Ports = std::vector<std::pair<std::string, int>>;
    virtual OfflineRender openOfflineRenderAt(const Ports& ports, std::string& error) {
        (void) ports;
        error = "this host cannot render a box's own output";
        return {};
    }
};

}
