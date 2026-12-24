// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/host/EngineHost.h"

#include "io/FfmpegAudioFormat.h"

#include "core/library/BankLibrary.h"
#include "hum/dsp/SoundFileBuffer.h"
#include "core/library/UserLibrary.h"

#include <string>
#include <atomic>
#include <algorithm>
#include <cstddef>
#include <map>
#include <utility>
#include <vector>

#include "core/graph/GraphLayout.h"
#include "core/plugins/HostedPlugin.h"
#include "core/plugins/PluginHost.h"
#include "core/plugins/PluginNode.h"
#include "core/packs/PackRegistry.h"
#include "core/graph/PerfBox.h"
#include "core/graph/PodModel.h"
#include "core/packs/Roles.h"
#include "core/integrations/ToolCalls.h"
#include "gui/integrations/CommandDesk.h"
#include "gui/integrations/GetDesk.h"
#include "gui/integrations/IntegrationRuntime.h"
#include "gui/integrations/IntegrationSettings.h"
#include "gui/mcp/McpIntegration.h"
#include "gui/mcp/McpServer.h"
#include "hum/Registry.h"
#include "io/PatchWriter.h"
#include "io/ModRouteBuild.h"
#include "io/PatchLoader.h"
#include "gui/app/AppSettings.h"

namespace hum {

namespace {

std::string nextPluginVideoScope() {
    static std::atomic<unsigned> instances{0};
    return "humus-" + std::to_string(++instances) + "/";
}

}

EngineHost::EngineHost() : EngineHost(messageThreadScheduler()) {}

EngineHost::EngineHost(HostScheduler& scheduler) : EngineHost(scheduler, deviceAudioIo()) {}

EngineHost::EngineHost(HostScheduler& scheduler, std::unique_ptr<HostAudioIo> audio, HostEnvironment environment)
    : scheduler_(scheduler), audio_(std::move(audio)), env_(std::move(environment)) {
    if (env_.sharesProcessWithOtherHosts) videoScope_ = nextPluginVideoScope();
    if (env_.drivenByDaw) daw_ = std::make_unique<DawBridge>();
    static const bool soundFormatsInstalled = [] { installExtraSoundFormats(); return true; }();
    juce::ignoreUnused(soundFormatsInstalled);
    for (int row = 0; row < kMidiPortRows; ++row)
        for (int i = 0; i < kMidiSourceCount; ++i) midiState_.ccValue[row][i].store(-1);
    for (int i = 0; i < kMaxDeviceChannels; ++i) { inMap_[i] = i; outMap_[i] = i; }
    seedDeviceFormatFromSettings();
    midiDeviceListConn_ = juce::MidiDeviceListConnection::make([this] {
        if (midiState_.enabled) midi().refreshDevices();
    });
    if (env_.claimsMachineResources) {
        if (AppSettings::instance().getInt("osc.enabled", 0) != 0) osc_.setEnabled(true);
        osc_.applySerialSettings();
        McpIntegration::carryOverOldSettings();
        if (integrations::IntegrationSettings::isOn(McpIntegration::kId)) mcpIntegration()->apply(true);
        attachToolCalls();
    }
    if (const auto lib = AppSettings::instance().getString("library.path"); lib.isNotEmpty())
        library::configuredRoot() = lib.toStdString();
    latch_ = AppSettings::instance().getInt("automation.latch", 0) != 0;
    mod_.newCordShape = [this] { return newCordShape(); };
    registerBuiltinOrganisms();
    asyncPluginListener_ = PluginHost::instance().addAsyncReadyListener([this, alive = hostAlive_] {
        scheduler_.post([this, alive] {
            if (!*alive) return;
            requestRebuild();
            ++liveControlGen_;
            ++changeStamp_;
        });
    });
    newDocument();
}

EngineHost::~EngineHost() {
    integrations::ToolCalls::instance().detach(toolCallsToken_);
    if (integrationRuntime_ != nullptr) integrationRuntime_->removeBuiltIn(McpIntegration::kId);
    mcpIntegration_.reset();
    mcp_.reset();
    *hostAlive_ = false;
    hostClosing_->store(true);
    PluginHost::instance().removeAsyncReadyListener(asyncPluginListener_);
    waitForLoads(true);
    midi().setEnabled(false);
    stopAudio();
}

void EngineHost::requestRebuild() {
    if (inTxn_) { rebuildDue_ = true; return; }
    rebuild();
}

void EngineHost::fadeOutRemovedCords(const AudioGraph& next) {
    if (!audioRunning_ || fadeGainPub_.load() <= 0.0005f) return;
    const auto removed = graph_->cordsMissingFrom(next);
    if (removed.empty()) return;
    graph_->fadeOutCords(removed);
    for (int i = 0; i < 40 && !graph_->cordsFaded(removed); ++i) juce::Thread::sleep(1);
}

void EngineHost::reloadChangedBoxes() {
    if (reloadAfterRebuild_.empty()) return;
    auto names = std::move(reloadAfterRebuild_);
    reloadAfterRebuild_.clear();
    std::sort(names.begin(), names.end());
    names.erase(std::unique(names.begin(), names.end()), names.end());
    std::vector<Organism*> reloaded;
    {
        const AudioLock::Scope sl(lock_);
        for (const auto& name : names)
            if (const auto* cm = model_.byName(name))
                if (auto* live = graph_ ? graph_->find(name) : nullptr) {
                    live->loadFrom(OrganismState{cm->properties, cm->pattern});
                    reloaded.push_back(live);
                }
    }
    reloadedBoxes_ += (unsigned) reloaded.size();
    for (auto* live : reloaded) {
        if (auto* cr = dynamic_cast<ClipRecorder*>(live)) cr->ensureClipsLoaded();
        if (auto* sa = dynamic_cast<SessionAudio*>(live)) sa->loadSessionAudio();
    }
}

void EngineHost::rebuild() {
    rebuildDue_ = false;
    reclassProbes_.clear();
    ++rebuilds_;
    ++laneStamp_;
    syncMidiTrackTargets();

    outputGain_.store((float) juce::jlimit(0.0, 1.0, model_.masterLevel));
    limiterOn_.store(model_.masterLimiter);
    const bool canAdopt =
        graph_ != nullptr && sampleRate_ == preparedSampleRate_ && block_ == preparedBlock_;
    if (onBeforeRebuild)
        onBeforeRebuild([&](const std::string& name) {
            if (!canAdopt) return false;
            const auto* cm = model_.byName(name);
            if (cm == nullptr) return false;
            const Organism* live = graph_->find(name);
            return live != nullptr && !live->matchToken().empty()
                   && live->matchToken() == cm->classRaw;
        });
    {
        const juce::ScopedLock ml(midiState_.targetsLock);
        midiState_.targets.clear();
        liveMidiIns_.clear();
        midiMonitors_.clear();
        namedLiveIns_.clear();
        midiDrains_.clear();
    }

    std::function<const Organism*(const OrganismModel&)> reuse;
    if (canAdopt)
        reuse = [this](const OrganismModel& cm) -> const Organism* {
            const Organism* live = graph_->find(cm.name);
            return live != nullptr && !live->matchToken().empty()
                        && live->matchToken() == cm.classRaw ? live : nullptr;
        };
    auto g = std::make_unique<AudioGraph>();
    std::string err;
    if (!buildGraph(model_, *g, err, reuse, true)) {
        juce::Logger::writeToLog("rebuild failed, the previous graph keeps running: " + juce::String(err));
        if (onBuildFailed) onBuildFailed(err);
        return;
    }
    if (canAdopt) g->prepare(sampleRate_, block_, model_.clock.tempo, *graph_);
    else g->prepare(sampleRate_, block_, model_.clock.tempo);
    findSilence();
    silenceInto(*g);

    const bool seamless = canAdopt;
    if (seamless) {
        g->rampInCordsNewTo(*graph_);
        fadeOutRemovedCords(*g);
    }
    const bool audible = !seamless && audioRunning_ && fadeGainPub_.load() > 0.0005f && !(midiOnlyEdit_ && canAdopt);
    if (audible) {
        ++fadedRebuilds_;
        fadeTarget_.store(0.0f);
        for (int i = 0; i < 60 && fadeGainPub_.load() > 0.0005f; ++i)
            juce::Thread::sleep(1);
    }

    std::unique_ptr<AudioGraph> retired;
    {
        const AudioLock::Scope sl(lock_);
        const int64_t pos = graph_ ? graph_->transport().samplePosition() : 0;
        const double beats = graph_ ? graph_->transport().beats() : 0.0;
        g->transport().setPlaying(playing_);
        g->transport().restorePosition(pos, beats);
        g->setExternalTempoMaster(linkEnabled_.load(std::memory_order_relaxed));
        if (canAdopt) g->adoptMatchingNodes(*graph_);
        std::vector<std::pair<MasterTap*, int>> taps;
        std::vector<std::pair<HardwareOut*, int>> auxes;
        for (int i = 0; i < g->nodeCount(); ++i) {
            if (auto* s = dynamic_cast<MasterTap*>(g->organism(i))) taps.emplace_back(s, i);
            else if (auto* a = dynamic_cast<HardwareOut*>(g->organism(i))) auxes.emplace_back(a, i);
        }
        retired = std::move(graph_);
        graph_ = std::move(g);
        if (daw_ != nullptr) daw_->rebuild(graph_.get(), model_);
        refreshArmedInputs();
        graph_->setModRoutes([&] {
            std::vector<ModRoute> routes;
            for (const auto& e : mod_.map().entries()) {
                const auto* target = model_.byName(e.organism);
                if (target == nullptr || !routeLivesInEngine(*target, e.param)) continue;
                ModRoute r;
                aimModRoute(r, e.param);
                if (fillModRoute(r, *target, model_.byName(e.source), e.value, e.min, e.max, e.shape,
                                 [&](const std::string& n) { return graph_->indexOf(n); }))
                    routes.push_back(std::move(r));
            }
            return routes;
        }());
        soundOut_ = taps.empty() ? nullptr : taps.front().first;
        masterTaps_ = std::move(taps);
        auxOuts_ = std::move(auxes);
        recorders_.clear();
        for (auto& c : model_.organisms)
            if (auto* fr = dynamic_cast<Recorder*>(graph_->find(c.name)))
                recorders_.emplace_back(c.name, fr);
        {
            const juce::ScopedLock ml(midiState_.targetsLock);
            for (auto& c : model_.organisms) {
                auto* node = graph_->find(c.name);
                if (!node) continue;
                if (auto* hp = dynamic_cast<PluginNode*>(node))
                    midiState_.targets.push_back({hp, c.midiReceiveMode, c.midiReceiveChannel});
                if (auto* in = dynamic_cast<LiveMidiIn*>(node)) {
                    if (in->monitorsAllPorts()) midiMonitors_.push_back(in);
                    else if (classHasRole(c.classRaw, role::kMidiIn)
                             && (in->liveMidiPort() >= 0 || in->liveMidiPort() == kLiveMidiAllPorts))
                        liveMidiIns_.push_back(in);
                    namedLiveIns_.push_back({c.name, in});
                }
                if (auto* out = dynamic_cast<PendingMidiOut*>(node))
                    midiDrains_.push_back(out);
            }
        }
        publishClock();
    }
    if (!loadsOutliveGraph()) waitForLoads(true);
    retired.reset();

    preparedSampleRate_ = sampleRate_;
    preparedBlock_ = block_;
    reloadChangedBoxes();
    syncAutomation();
    for (const auto& cm : model_.organisms) syncNodeTrack(cm.name);
    for (const auto& cm : model_.organisms)
        for (const auto& p : cm.properties) {
            if (p.name.rfind("File", 0) != 0) continue;
            if (p.text.rfind(kAssetScheme, 0) != 0
                && p.text.rfind(banks::kLegacyPrefix, 0) != 0) continue;
            const auto resolved = banks::resolve(p.text, cm.displayClass);
            if (loadInBackground(cm.name, resolved)) continue;
            if (auto* fl = dynamic_cast<FileLoader*>(graph_ ? graph_->find(cm.name) : nullptr))
                fl->loadFromFile(resolved);
        }
    queueDeferredLoads();
    if (audioRunning_ && !seamless) requestFadeIn();
    scheduleAuxChannelCheck();
}

void EngineHost::discardLiveGraph() {
    waitForLoads(true);
    if (onBeforeRebuild) onBeforeRebuild([](const std::string&) { return false; });
    {
        const juce::ScopedLock ml(midiState_.targetsLock);
        midiState_.targets.clear();
        liveMidiIns_.clear();
        midiMonitors_.clear();
        namedLiveIns_.clear();
        midiDrains_.clear();
    }
    std::unique_ptr<AudioGraph> retired;
    {
        const AudioLock::Scope sl(lock_);
        retired = std::move(graph_);
        if (daw_ != nullptr) daw_->rebuild(nullptr, model_);
        soundOut_ = nullptr;
        masterTaps_.clear();
        auxOuts_.clear();
        recorders_.clear();
        publishClock();
    }
    retired.reset();
}

}

