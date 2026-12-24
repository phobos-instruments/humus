// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/app/MainComponent.h"
#include "gui/app/FilePickWindow.h"
#include "gui/browser/Audition.h"
#include "core/browser/BrowserIndex.h"
#include "gui/common/Dialogs.h"
#include "gui/editor/files/BankFavourites.h"
#include "gui/editor/juce/JuceFilePicker.h"
#include "gui/app/AboutWindow.h"
#include "gui/app/WhatsNewWindow.h"
#include "gui/app/AppUpdater.h"
#include "gui/app/BounceJob.h"
#include "gui/help/GuideView.h"
#include "gui/properties/MetapadView.h"
#include "gui/app/UpdateNotice.h"
#include "gui/plugins/PluginEditorWindow.h"
#include "gui/app/SetupWizard.h"
#include "gui/app/StartWindow.h"
#include "gui/tracks/TracksPane.h"
#include "gui/app/TransportStrip.h"
#include "gui/video/VideoRenderService.h"
#include "gui/video/VideoTrackerFeed.h"
#include "gui/video/VisualWindow.h"
#include "gui/app/FloatingWindows.h"
#include "gui/app/FreeWindow.h"
#include "gui/patcher/OrganismTreePanel.h"
#include "gui/patcher/PatcherCanvas.h"
#include "gui/patcher/SizePanel.h"
#include "gui/properties/PropertiesPane.h"
#include "gui/common/UiTicker.h"
#include "gui/editor/AutomateMenu.h"

#include <cmath>
#include <cstdlib>
#include <iostream>

#include "core/packs/Categories.h"
#include "hum/Registry.h"
#include "core/packs/PackLoader.h"
#include "gui/host/McpSwitch.h"
#include "gui/host/UserExtensions.h"
#include "core/packs/ClassString.h"
#include "core/plugins/BridgeRing.h"
#include "core/plugins/HostedPlugin.h"
#include "core/plugins/PluginHost.h"
#include "core/plugins/PluginListStore.h"
#include "core/packs/PackRegistry.h"
#include "core/app/AppPaths.h"
#include "gui/app/AppSettings.h"
#include "gui/assistant/AssistantPane.h"
#include "gui/app/HubClient.h"
#include "gui/app/Telemetry.h"
#include "gui/app/TelemetryEvents.h"
#include "gui/app/DefaultPatchHandler.h"
#include "gui/style/LookAndFeel.h"
#include "gui/plugins/PluginBridgePolicy.h"
#include "gui/plugins/PluginHostingSetup.h"
#include "gui/plugins/PluginEditorTeardown.h"
#include "gui/host/NodeRandomize.h"
#include "gui/app/KeyMapper.h"
#include "gui/app/QwertyPiano.h"
#include "gui/editor/KeyLearner.h"
#include "gui/editor/KeyOverview.h"
#include "gui/plugins/EmbeddedDebug.h"
#include "gui/app/NativeMac.h"
#include "gui/settings/SettingsComponent.h"
#include "gui/common/Languages.h"
#include "gui/common/Localisation.h"
#include "gui/integrations/IntegrationRuntime.h"
#include "gui/integrations/IntegrationsLoaded.h"

namespace hum {

namespace {
constexpr float kEtaFloor = 0.02f;
constexpr double kEtaSettleMs = 800.0;
constexpr double kMillisPerSecond = 1000.0;
}

MainComponent::MainComponent()
    : watchdog_(UiWatchdog::defaultBreadcrumb(), UiWatchdog::defaultLog(),
                AppSettings::instance().getInt("watchdog.stallSec", 10) * 1000) {
    setWantsKeyboardFocus(true);
    beginAppKeepAwake();
    registerBuiltinOrganisms();
    if (AppSettings::instance().getInt("watchdog.stallSec", 10) > 0) {
        watchdog_.makeActive();
        watchdog_.startThread();
    }
    if (const auto msg = EditorOpGuard::sweepAtStartup(); msg.isNotEmpty())
        dialogs::message(juce::MessageBoxIconType::InfoIcon,
                         tr("main.plugin-safe-mode", "Plugin safe mode"), msg, this);
    loadUserExtensions();
    i18n::refresh();
    setUpPluginHosting(juce::File::getSpecialLocation(juce::File::currentExecutableFile));

    buildPatchPanes();
    host_.onBeforeRebuild = [this](const std::function<bool(const std::string&)>& survives) {
        for (auto it = pluginWindows_.begin(); it != pluginWindows_.end();)
            it = survives(it->first) ? std::next(it) : pluginWindows_.erase(it);
        propsPane_->releaseEmbeddedEditorsWhere(
            [&](const std::string& n) { return !survives(n); });
    };
    host_.openVisuals = [this](const std::string& n, int w, int h) { openVisualUI(n, w, h); };
    host_.onOpenSoundMaker = [this](const std::string& organism, const std::string& param) { openSampleLab(organism, param); };
    addChildComponent(cards_);
    cards::attach(host_, [this](std::unique_ptr<juce::Component> card) { presentCard(std::move(card)); });
    notices_.present = [this](std::unique_ptr<juce::Component> card) { presentCard(std::move(card)); };
    deviceWatch_ = std::make_unique<DeviceWatch>(host_.audioDevices());
    deviceWatch_->onChange = [this](const DeviceChange& c) { showDeviceNotice(c); };
    host_.openParameterControl = [this](const std::string& c, const std::string& p) {
        openParameterControl(c, p);
    };
    host_.onBuildFailed = [this](const std::string& e) {
        notifyError(tr("main.rebuild-failed", "the patch could not be rebuilt, the last good one keeps playing: {reason}",
                       {{"reason", juce::String(e)}}));
    };
    host_.onRenamed = [this](const std::string& from, const std::string& to) {
        propsPane_->followRename(from, to);
    };
    host_.onTopologyChanged = [this] {
        canvas_->refresh();
        propsPane_->reload();
    };
    host_.onArrangementChanged = [this] {
        refreshTimelinePanes();
        if (!viewAutomation_.getToggleState())
            viewAutomation_.setToggleState(true, juce::sendNotification);
    };
    if (auto* mcp = host_.mcp()) mcp->setOnPatchEdited([this] { refreshAfterOutsideEdit(); });
    if (auto* runtime = host_.integrationRuntime()) runtime->setOnPatchEdited([this] { refreshAfterOutsideEdit(); });
    host_.setPatchSaver(this);
    host_.setFileShelf(this);
    host_.onArrangeCanvas = [this](const std::optional<std::string>& scope) {
        if (scope) canvas_->autoArrangeScope(*scope);
        else canvas_->autoArrange(false);
        return true;
    };
    host_.onNodeRolled = [this](const std::string& n) { propsPane_->reloadValuesFor(n); };
    host_.patcherViewSource = [this] { return canvas_ ? canvas_->shownView() : host_.model().patcherView; };
    host_.onDocumentAdopted = [this] { if (canvas_) canvas_->showView(host_.model().patcherView); };
    host_.onPanelEdit = [this](const std::string& n) { propsPane_->reloadValuesFor(n); };
    host_.gamepads().setEnabled(AppSettings::instance().getInt("gamepad.enabled", 1) != 0);
    QwertyPiano::instance().emitDirect = [this](const juce::MidiMessage& m) {
        host_.injectLiveMidi(m);
    };
    host_.record().onSessionEnded = [this] { refreshTimelinePanes(); };
    host_.record().onStartRolling = [this] { ensureAudio(); host_.play(); };

#if JUCE_MAC
    installMacMenu();
#else
    addAndMakeVisible(menuBar_);
#endif

    buildTransportRow();
    buildWorkspaceRail();

    applySavedAppearance();
    refreshAppearance();
    buildDock();
    restoreDock();
    applyTexts();

    if (AppSettings::instance().getInt("audio.enabled", 1) != 0)
        juce::MessageManager::callAsync([safe = juce::Component::SafePointer<MainComponent>(this)] {
            if (safe != nullptr && !safe->host_.audioRunning()) safe->ensureAudio();
        });

    if (!EngineHost::headless() && AppSettings::instance().getInt("midi.enabled", 1) != 0)
        juce::MessageManager::callAsync([safe = juce::Component::SafePointer<MainComponent>(this)] {
            if (safe != nullptr && !safe->host_.midi().enabled())
                safe->host_.midi().setEnabled(true);
        });

    MidiLearner::instance().onStatus =
        [safe = juce::Component::SafePointer<MainComponent>(this)](const juce::String& s) {
            if (safe == nullptr) return;
            const bool waiting = MidiLearner::instance().armed() || OscLearner::instance().armed()
                                 || KeyLearner::instance().armed() || followpick::armed();
            if (waiting) safe->notifyErrorOn("learn", s); else safe->notifyOn("learn", s);
        };
    OscLearner::instance().onStatus = MidiLearner::instance().onStatus;
    KeyLearner::instance().onStatus = MidiLearner::instance().onStatus;
    FollowPicker::instance().onStatus = MidiLearner::instance().onStatus;
    KeyMapper::instance().attach(&host_);
    KeyOverview::instance().keysOf = [](const std::string& organism) {
        return KeyMapper::instance().keysOf(organism);
    };
    KeyOverview::instance().waits = [](const std::string& key) {
        return QwertyPiano::instance().active() && QwertyPiano::playsNotes(key);
    };

    host_.applyMidiSyncFromSettings();
    host_.applyLinkFromSettings();

    history_.begin({}, false, nowMs());
    tickerId_ = UiTicker::instance().add([this] { timerCallback(); });

    if (juce::JUCEApplication::getInstance() != nullptr) {
        const auto marker = appDataDir().getChildFile("running.marker");
        crashedLastRun_ = marker.existsAsFile();
        marker.create();

        telemetrySyncConsent();
        telemetrySpool().addFromJson(telemetryFile().loadFileAsString());
        if (crashedLastRun_ && telemetrySpool().enabled())
            telemetrySpool().setCrashedLastRun(true);
        telemetryCount(telemetry::kBoot);
        sessionStartMs_ = juce::Time::currentTimeMillis();
        lastTelemetryFlushMs_ = sessionStartMs_;
        flushTelemetry();
    }

    startupCheckin();
    integrationsLoaded_ = integrations::loaded::listen([safe = juce::Component::SafePointer<MainComponent>(this)] {
        juce::MessageManager::callAsync([safe] {
            if (safe != nullptr) safe->menuItemsChanged();
        });
    });

    setSize(1180, 720);
}

void MainComponent::ensureKeyboardFocus() {
    if (!isShowing() || hasKeyboardFocus(true)) return;
    grabKeyboardFocus();
    if (hasKeyboardFocus(true)) return;
    juce::MessageManager::callAsync([safe = juce::Component::SafePointer<MainComponent>(this)] {
        if (safe != nullptr && safe->isShowing() && !safe->hasKeyboardFocus(true))
            safe->grabKeyboardFocus();
    });
}

void MainComponent::parentHierarchyChanged() { ensureKeyboardFocus(); }
void MainComponent::visibilityChanged() { ensureKeyboardFocus(); }

MainComponent::~MainComponent() {
    integrations::loaded::forget(integrationsLoaded_);
    if (auto* mcp = host_.mcp()) mcp->setOnPatchEdited({});
    if (auto* runtime = host_.integrationRuntime()) runtime->setOnPatchEdited({});
    host_.onArrangeCanvas = {};
    host_.setPatchSaver(nullptr);
    host_.setFileShelf(nullptr);
    noteOpenTime();
    cards::detach(host_);
#if JUCE_MAC
    juce::MenuBarModel::setMacMainMenu(nullptr);
#endif
    MidiLearner::instance().onStatus = {};
    OscLearner::instance().onStatus = {};
    KeyLearner::instance().cancel();
    KeyLearner::instance().onStatus = {};
    KeyMapper::instance().attach(nullptr);
    KeyOverview::instance().keysOf = {};
    KeyOverview::instance().waits = {};
    FollowPicker::instance().cancel();
    FollowPicker::instance().onStatus = {};
    MidiLearner::instance().cancel();
    OscLearner::instance().cancel();
    UiTicker::instance().remove(tickerId_);
    JuceFilePicker::browserRoute() = {};
    files::bankFavourites() = {};
    stopTimer();
    persistDock();
    host_.stopAudio();
    if (juce::JUCEApplication::getInstance() != nullptr) {
        if (sessionStartMs_ > 0)
            telemetryCount(telemetry::kSessionMinutes,
                           (juce::Time::currentTimeMillis() - sessionStartMs_) / 60000);
        telemetrySave();
        appDataDir().getChildFile("running.marker").deleteFile();
    }
}

void MainComponent::addAt(const std::string& className, juce::Point<int> at, bool askSize) {
    if (askSize && SizePanel::offers(className)) {
        const auto mouse = juce::Desktop::getMousePosition();
        SizePanel::show({mouse.x, mouse.y, 1, 1}, className,
                        [safe = juce::Component::SafePointer<MainComponent>(this), at](const std::string& sized) {
                            if (safe != nullptr) safe->placeAt(sized, at);
                        });
        return;
    }
    placeAt(className, at);
}

void MainComponent::placeAt(const std::string& className, juce::Point<int> at) {
    auto name = host_.addOrganism(className, at, canvas_->scope());
    canvas_->select(name);
    propsPane_->openFor(name);
    canvas_->refresh();
}

juce::String MainComponent::loadLeftText(const EngineHost::Loading& load) {
    if (load.progress < kEtaFloor || load.progress >= 1.0f) return {};
    const double elapsed = juce::Time::getMillisecondCounterHiRes() - load.startMs;
    if (elapsed < kEtaSettleMs) return {};
    const int secs = juce::roundToInt(elapsed * (1.0 - load.progress) / load.progress
                                      / kMillisPerSecond);
    if (secs < (int) kSecondsPerMinute)
        return "  " + trn("main.load-left-sec", "about {n} s left", "about {n} s left", std::max(1, secs));
    return "  " + trn("main.load-left-min", "about {n} min left", "about {n} min left",
                      secs / (int) kSecondsPerMinute + 1);
}

void MainComponent::showLoadProgress() {
    for (const auto& f : host_.takeLoadFaults())
        notices_.say(tr("main.load-failed", "Could not load {file}: {reason}",
                        {{"file", juce::String(f.file)}, {"reason", juce::String(f.message)}}),
                     NoticeCard::Kind::Passing);
    const auto loads = host_.loadsInFlight();
    if (loads.empty()) {
        if (loadNoticeShown_) {
            loadNoticeShown_ = false;
            notifyOn("loading", {});
        }
        return;
    }
    const auto& first = loads.front();
    const bool listening = first.stage == EngineHost::Loading::Stage::Listening;
    const juce::String file(first.file);
    juce::String text = listening ? tr("main.load-beat", "Reading the beat of {file}", {{"file", file}})
                                  : tr("main.loading", "Loading {file}", {{"file", file}});
    if (loads.size() > 1)
        text = trn("main.and-others", "{what} and {n} more", "{what} and {n} more", (int) loads.size() - 1,
                   {{"what", text}});
    if (!listening) {
        text += "  " + juce::String(juce::roundToInt(first.progress * 100.0f)) + "%";
        text += loadLeftText(first);
    }
    loadNoticeShown_ = true;
    notices_.say(text, NoticeCard::Kind::Sticky, "loading");
    if (auto* card = notices_.cardFor("loading")) {
        card->setProgress(listening ? -1.0f : first.progress);
        if (!card->hasAction())
            card->setAction(tr("main.stop-loading", "Stop"), [this] { host_.abandonLoads(); });
    }
}

void MainComponent::timerCallback() {
    showLoadProgress();
    playBtn_.setOn(host_.isPlaying());
    refreshTransportMarks();
    enableAudioBtn_.setOn(host_.audioRunning() || host_.audioStarting());
    enableMidiBtn_.setOn(host_.midi().enabled());
    if (viewParamControl_.getToggleState() != (paramControlWindow_ != nullptr))
        viewParamControl_.setToggleState(paramControlWindow_ != nullptr,
                                         juce::dontSendNotification);
    if (viewNotes_.getToggleState() != (notesWindow_ != nullptr))
        viewNotes_.setToggleState(notesWindow_ != nullptr, juce::dontSendNotification);
    if (viewLibrary_.getToggleState() != (libraryWindow_ != nullptr))
        viewLibrary_.setToggleState(libraryWindow_ != nullptr, juce::dontSendNotification);
    if (viewHelp_.getToggleState() != (helpWindow_ != nullptr))
        viewHelp_.setToggleState(helpWindow_ != nullptr, juce::dontSendNotification);
    if (viewDocSwitcher_.getToggleState() != (docSwitcherWindow_ != nullptr))
        viewDocSwitcher_.setToggleState(docSwitcherWindow_ != nullptr,
                                        juce::dontSendNotification);
    qwertyBtn_.setOn(QwertyPiano::instance().enabled());
    if (!masterLevel_.isMouseButtonDown()
        && std::abs(masterLevel_.getValue() - (double) host_.outputGain()) > 1e-4)
        masterLevel_.setValue(host_.outputGain(), juce::dontSendNotification);
    groove_.refresh();
    if (limiterBtn_.getToggleState() != host_.limiterEnabled())
        limiterBtn_.setToggleState(host_.limiterEnabled(), juce::dontSendNotification);
    {
        const bool glow = host_.limiterEnabled() && host_.limiterReduction() > 0.01f;
        if (glow != limGlowLit_) {
            limGlowLit_ = glow;
            limiterBtn_.setWorking(glow);
        }
    }
    if (linkBtn_.getToggleState() != host_.linkEnabled())
        linkBtn_.setToggleState(host_.linkEnabled(), juce::dontSendNotification);
    {
        const int peers = host_.linkPeers();
        const auto label = peers > 0 ? juce::String(peers) + " Link" : juce::String("Link");
        if (linkBtn_.getButtonText() != label) linkBtn_.setButtonText(label);
    }
    UiTicker::instance().setBusy(host_.audioRunning());
    tellSceneErrors();
    host_.serviceTick();
    if (juce::Time::currentTimeMillis() - openSinceMs_ >= 60'000) noteOpenTime();
    if (sessionStartMs_ > 0 && telemetrySpool().enabled()) {
        const auto now = juce::Time::currentTimeMillis();
        if (TelemetrySpool::flushDue(now, lastTelemetryFlushMs_, true,
                                     telemetrySpool().empty()))
            flushTelemetry();
        if (now - lastTelemetrySaveMs_ >= 60'000 && !telemetrySpool().empty()) {
            lastTelemetrySaveMs_ = now;
            telemetrySave();
        }
    }
    undoBtn_.setEnabled(host_.canUndo());
    redoBtn_.setEnabled(host_.canRedo());
    const bool preRoll = host_.record().preRolling();
    const bool recArmed = host_.record().armed() || preRoll;
    const bool pending = preRoll || (recArmed && !host_.isPlaying());
    recordBtn_.setOn(recArmed && (!pending || (++recBlink_ / 15) % 2 == 0));
    keepBtn_.setEnabled(host_.isPlaying());
    loopBtn_.setOn(host_.automation().loopEnabled());
    clock_.setPosition(host_.positionBar(), host_.positionBeat(),
                       host_.positionSeconds());
    tsig_.repaint();
    if (tracksPane_) {
        tracksPane_->setLiveRecording(host_.isPlaying()
                                      && (host_.record().capturing()
                                          || host_.record().sessionActive()
                                          || (host_.midi().anyRecordTarget() && !host_.midi().anyInletArmed())));
        tracksPane_->setPlaybackBeat(host_.positionBeats());
    }
    if (const unsigned ls = host_.laneStamp(); ls != lastLaneStamp_) {
        lastLaneStamp_ = ls;
        refreshTimelinePanes();
    }
    meter_.push(host_.outputLevel(0), host_.outputLevel(1));
    updateDspReadout();
    paneRefresher_.tick(*propsPane_, host_);
    if (const char* flip = std::getenv("HUM_DEBUG_FLIP")) {
        static int flipTicks = 0;
        ++flipTicks;
        if (flipTicks == 1) std::cerr << "[flip] armed for " << flip << std::endl;
        auto dumpBoxes = [this](const char* tag) {
            for (const auto& cm : host_.model().organisms)
                if (auto* b = propsPane_->boxFor(cm.name))
                    std::cerr << "[flip] " << tag << " " << cm.name << " "
                              << b->getBounds().toString()
                              << " h@w=" << b->heightAtWidth(b->getWidth()) << "\n";
            std::cerr << std::flush;
        };
        auto shoot = [this](const char* tag) {
#if JUCE_MAC
            const auto f = juce::File("/tmp/hum-flip-" + juce::String(tag) + ".png");
            std::cerr << "[flip] shot " << tag << " ok="
                      << (debugCaptureOwnWindow(getPeer(), f) ? 1 : 0) << std::endl;
#endif
        };
        if (flipTicks == 20) propsPane_->openFor(flip);
        if (flipTicks == 70) {
            dumpBoxes("before");
            shoot("before");
            host_.setEditorMode(flip, 0);
            if (auto* b = propsPane_->boxFor(flip)) b->reloadValues();
            dumpBoxes("after");
        }
        if (flipTicks == 100) {
            shoot("after");
#if JUCE_MAC
            std::cerr << "[flip] occlusion map:\n"
                      << debugDumpPeerSubviews(getPeer()) << std::endl;
#endif
        }
        if (flipTicks == 110) {
            dumpBoxes("late");
#if JUCE_MAC
            for (const auto& cm : host_.model().organisms)
                if (auto* hp = host_.hostedPluginFor(cm.name))
                    if (auto* act = hp->instance()->getActiveEditor())
                        std::cerr << "[flip] native " << cm.name << " painted="
                                  << embeddedEffectiveFrame(*act).toString()
                                  << std::endl;
#endif
        }
    }
    serviceTrackerFeeds();
    if (const double bpm = host_.liveTempo();
        !tempo_.userDragging() && std::abs(tempo_.getValue() - bpm) > 0.01)
        tempo_.setValue(bpm, juce::dontSendNotification);
    if (const auto clock = host_.clockNodeNameIfAny(); !clock.empty())
        tempo_.setExternallyControlled(host_.isExternallyControlled(clock, kTempoParam));
    updateWindowTitle();
    autosaveTick(nowMs());
    watchdog_.heartbeat();
}

}