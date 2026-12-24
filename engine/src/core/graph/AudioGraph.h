// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <array>
#include <atomic>
#include <bitset>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <mutex>
#include <string>
#include <vector>

#include "core/timeline/Automation.h"
#include "core/midi/BendRetuner.h"
#include "core/graph/ModRoutes.h"
#include "core/graph/MidiTap.h"
#include "hum/caps/Audio.h"
#include "hum/caps/Midi.h"
#include "hum/caps/Params.h"
#include "hum/NoteSchedule.h"
#include "hum/Organism.h"
#include "hum/Transport.h"

namespace hum {

class PluginNode;

class AudioGraph {
public:
    struct Cord {
        int srcNode;
        int srcOutlet;
        int dstNode;
        int dstInlet;
        float gain = 1.0f;
        float target = 1.0f;
    };
    struct MidiCord { int srcNode; int srcPort; int dstNode; int dstPort; int channel; };

    int addNode(OrganismPtr c, std::string kind = {});
    void connect(int srcNode, int srcOutlet, int dstNode, int dstInlet);
    void connectMidi(int srcNode, int srcPort, int dstNode, int dstPort, int channel = 0);

    int nodeCount() const { return (int) nodes_.size(); }
    Organism* organism(int node) { return nodes_[node].c.get(); }
    const Organism* organism(int node) const {
        return node >= 0 && node < (int) nodes_.size() ? nodes_[(size_t) node].c.get() : nullptr;
    }
    const std::vector<Cord>& cords() const { return cords_; }
    Organism* find(const std::string& name);
    int indexOf(const std::string& name) const;

    void prepare(double sampleRate, int maxBlock, double tempoBpm);
    void prepare(double sampleRate, int maxBlock, double tempoBpm, const AudioGraph& handover);
    int adoptableFrom(int node, const AudioGraph& old) const;
    int preparedBlock() const { return maxBlock_; }
    int maxTrackHeld() const { return maxTrackHeld_; }
    void resetMaxTrackHeld() { maxTrackHeld_ = 0; }
    void processBlock(int numSamples);

    void adoptMatchingNodes(AudioGraph& old);
    void handOver(int node, AudioGraph& old);
    bool takeLatencyChanges();
    bool pluginLayoutsChanged() const;
    void adoptPluginLayouts();

    void setAutomation(std::vector<AutoLane> lanes);
    const std::vector<AutoLane>& automationLanesForTest() const { return autoLanes_; }
    void setMeterMap(std::vector<MeterChange> changes);
    const std::vector<MeterChange>& meterMap() const { return meterChanges_; }
    void setModRoutes(std::vector<ModRoute> routes);
    int modRouteCount() const { return (int) modRoutes_.size(); }
    void rebindNamedInlets();
    void applyModRoutes(int numSamples);
    void applyModRoutesInto(int node, int numSamples);
    void applyNamedTaps(int node);
    void applyModRoute(ModRoute& route, double dt);

    Transport& transport() { return transport_; }

    void setExternalTempoMaster(bool on) { externalTempo_.store(on, std::memory_order_relaxed); }

    int outputChannels(int node) const {
        return node >= 0 && node < (int) nodes_.size() ? nodes_[(size_t) node].outChannels : 0;
    }
    const float* outputData(int node, int channel) const {
        if (channel < 0 || channel >= outputChannels(node)) return nullptr;
        return nodes_[(size_t) node].outBuf[(size_t) channel].data();
    }

    const std::vector<int>& order() const { return order_; }
    bool hasFeedback() const { return hasFeedback_; }

    static constexpr double kBypassFadeMs = 10.0;
    static constexpr double kCordFadeMs = 8.0;

    void rampInCordsNewTo(const AudioGraph& old);
    std::vector<int> cordsMissingFrom(const AudioGraph& next) const;
    void fadeOutCords(const std::vector<int>& cords);
    bool cordsFaded(const std::vector<int>& cords) const;
    void setNodeBypass(int node, bool on);
    bool nodeBypass(int node) const;

    void setNodeTrack(int node, std::vector<noteschedule::Voice> voices);
    void setNodeSilenced(int node, bool silenced);
    bool nodeSilenced(int node) const;
    void panic();
    void setMidiInletTap(int node, bool on);
    MidiTapRing& midiInletTap() { return inletTap_; }
    void pushLiveMidi(int node, const MidiEvent& e);
    bool acceptsLiveMidi(int node) const;
    bool hasNodeTrack(int node) const {
        return node >= 0 && node < (int) nodes_.size() && !nodes_[(size_t) node].track.empty();
    }

    float nodeAudioActivity(int node) const;
    float takeNodeHeldPeak(int node);

    float nodeInputActivity(int node) const;
    float nodeMidiActivity(int node) const;
    unsigned nodeMidiInletCount(int node) const;
    int nodeMidiOut(int node, int port, const MidiEvent*& out) const {
        if (node < 0 || node >= (int) nodes_.size()) return 0;
        const Node& nd = nodes_[(size_t) node];
        if (port < 0 || port >= nd.midiOuts) return 0;
        out = nd.midiOut[(size_t) port].data();
        return nd.midiOutCount[(size_t) port];
    }

    void armCapture(int samples);
    void disarmCapture();
    bool capturing() const { return capturing_; }
    int captureFill(int node) const;
    const float* captureData(int node) const;

private:
    struct Node {
        OrganismPtr c;
        std::string kind;
        int inChannels = 0;
        int outChannels = 0;
        int latencySamples = 0;
        std::vector<std::vector<float>> outBuf;
        std::vector<std::vector<float>> inBuf;

        std::vector<const float*> inPtrs;
        std::vector<float*> outPtrs;
        float actAudio = 0.0f;
        float heldAudio = 0.0f;
        unsigned heldTaken = 0;
        unsigned heldSeen = 0;
        float actIn = 0.0f;
        float actMidi = 0.0f;
        unsigned inletEvents = 0;
        bool bypass = false;
        float bypassMix = 0.0f;
        bool bypassMixKnown = false;
        std::vector<std::vector<float>> bypassRing;
        int bypassPos = 0;
        std::vector<float> capBuf;
        int capPos = 0;
        std::vector<noteschedule::Voice> track;
        std::vector<bool> trackHeld = std::vector<bool>(128, false);
        bool trackBent = false;
        bool trackWasPlaying = false;
        bool trackSwapped = false;
        std::uint32_t trackSeenSeek = 0;
        bool silenced = false;
        float loudness = 1.0f;
        bool loudnessKnown = false;
        bool playsOutside = false;
        std::bitset<(std::size_t) kMidiChannels * 128> withheld;
        int withheldCount = 0;
        bool inletTapped = false;
        struct LiveQueue {
            std::mutex m;
            std::array<MidiEvent, 64> buf{};
            int count = 0;
        };
        std::unique_ptr<LiveQueue> live;
        MidiNode* midi = nullptr;
        LatencyReporting* latency = nullptr;
        TuningProvider* tuningProvider = nullptr;
        PluginNode* plugin = nullptr;
        Tuning sentTuning;
        BendRetuner bendRetuner;
        bool bendVerdict = true;
        bool verdictKnown = false;
        const Tuning* tuning = nullptr;
        int midiIns = 0, midiOuts = 0;
        std::vector<std::vector<MidiEvent>> midiOut;
        std::vector<int> midiOutCount;
    };

    void prepareNodes(double sampleRate, int maxBlock, const AudioGraph* handover);
    void computeOrder();
    void computeLatencyCompensation();
    void resolveTunings();

public:
    void pumpPluginTunings();
    bool pluginsMayNeedRetuning() const;

    std::vector<std::string> pluginsNeedingVerdict() const;
    void setBendVerdict(const std::string& classRaw, bool needsBend);

private:
    void routeMidiInto(Node& nd, int node, int numSamples);
    int appendTrackMidi(Node& nd, int count, int numSamples);
    int appendLiveMidi(Node& nd, int count);
    static bool makesNoSound(const Node& nd) { return nd.outChannels == 0 && !nd.playsOutside; }
    void fadeSilenced(Node& nd, std::vector<std::vector<float>>& bufs, int channels, int numSamples);
    static int withholdNotes(Node& nd, MidiEvent* events, int count);
    static void withholdOutgoing(Node& nd);
    int appendPanic(Node& nd, int count);
    void openPanicSlice();
    static constexpr int kPanicChannels = kMidiChannels;
    int panicLeft_ = 0;
    int panicChannel_ = -1;
    void dropWhileBypassed(Node& nd);
    std::vector<noteschedule::Edge> trackEdges_;
    void processNode(Node& nd, int node, int numSamples);
    void runBypassable(Node& nd, int node, int numSamples);
    static void holdPeak(Node& nd, float blockPeak);
    void crossfadeBypass(Node& nd, int node, int numSamples, float target);
    void passAudio(Node& nd, float* const* dst, int numSamples);
    void feedBypassRing(Node& nd, int numSamples);
    void passMidi(Node& nd, int node);
    std::vector<std::vector<float>> dryScratch_;
    std::vector<float*> dryPtrs_;
    float bypassStep_ = 1.0f;
    float cordStep_ = 1.0f;
    std::vector<float> cordScratch_;
    void sumCord(Cord& c, const float* s, float* d, int numSamples);
    int gatherMidiFor(int node, int port);

    struct CordDelay { std::vector<float> buf; int pos = 0; };

    void applyAutomation();

    std::vector<Node> nodes_;
    std::vector<Cord> cords_;
    std::vector<CordDelay> cordDelay_;
    std::vector<MidiCord> midiCords_;
    std::vector<std::vector<int>> inCords_;
    std::vector<std::vector<int>> inMidiCords_;
    const std::vector<int>& inboundCords(int node) const;
    const std::vector<int>& inboundMidiCords(int node) const;
    TuningProvider* defaultTuning_ = nullptr;
    std::vector<MidiEvent> midiScratch_;
    MidiTapRing inletTap_;
    std::vector<MidiEvent> midiScratch2_;
    std::vector<int> order_;
    std::vector<AutoLane> autoLanes_;
    std::vector<ModRoute> modRoutes_;
    std::vector<std::vector<int>> routesInto_;
    std::vector<std::vector<NamedTap>> tapsInto_;
    Transport transport_;
    std::vector<MeterChange> meterChanges_;
    TransportExt transportExt_;
    std::atomic<bool> externalTempo_{false};
    bool capturing_ = false;
    double lastAutoBeat_ = 0.0;
    int maxBlock_ = 0;
    int maxTrackHeld_ = 0;
    bool hasFeedback_ = false;
    bool prepared_ = false;
};

}
