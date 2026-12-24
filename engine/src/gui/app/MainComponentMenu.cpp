// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "core/browser/BrowserIndex.h"
#include "core/integrations/ServiceRegistry.h"
#include "gui/app/AboutCredits.h"
#include "gui/app/MainComponent.h"
#include "gui/app/UsageLog.h"
#include "gui/editor/KeyOverview.h"
#include "gui/patcher/PatcherCanvas.h"
#include "gui/properties/PropertiesPane.h"
#include "gui/tracks/TracksPane.h"
#include "gui/app/AboutWindow.h"
#include "gui/app/WhatsNew.h"
#include "gui/app/StartWindow.h"

#include "core/library/ExamplesTree.h"

#include "gui/video/VisualPlanBuilder.h"

#include "gui/settings/SettingsComponent.h"

#include "gui/common/CordStyleNames.h"
#include "gui/common/Localisation.h"

namespace hum {

static constexpr int kCordStyleItem = 47;

static std::vector<std::string> videoOutNames(EngineHost& host) {
    std::vector<std::string> out;
    for (const auto& c : host.model().organisms)
        if (isVideoOutputNode(host, c.name)) out.push_back(c.name);
    return out;
}

static void addAiMenu(juce::PopupMenu& m) {
    const auto& services = integrations::ServiceRegistry::instance();
    const bool writes = services.offered(integrations::Service::TextToText);
    const bool makes = services.offered(integrations::Service::TextToSound);
    if (!writes && !makes) return;
    juce::PopupMenu ai;
    if (writes) ai.addItem(29, tr("menu.ai.assistant", "Assistant..."));
    if (makes) ai.addItem(30, tr("menu.ai.sample-lab", "Sample Lab..."));
    m.addSubMenu(tr("menu.generative-ai", "Generative AI"), ai);
}

juce::StringArray MainComponent::getMenuBarNames() {
    return {tr("menu.file", "File"), tr("menu.edit", "Edit"), tr("menu.control", "Control"), tr("menu.window", "Window"),
            tr("menu.help", "Help")};
}

juce::PopupMenu MainComponent::getMenuForIndex(int index, const juce::String&) {
    juce::PopupMenu m;
    if (index == 0) {
#if JUCE_MAC
        m.addItem(1, tr("menu.new-mac", "New (Cmd+N)"));
        m.addItem(2, tr("menu.open-mac", "Open... (Cmd+O)"));
#else
        m.addItem(1, tr("menu.new-win", "New (Ctrl+N)"));
        m.addItem(2, tr("menu.open-win", "Open... (Ctrl+O)"));
#endif
        {
            juce::PopupMenu recent;
            recentMenu_ = recents::get();
            while (recentMenu_.size() > 10) recentMenu_.remove(recentMenu_.size() - 1);
            const auto names = recents::labels(recentMenu_);
            for (int i = 0; i < recentMenu_.size(); ++i)
                recent.addItem(recents::kMenuIdBase + i, names[i]);
            recent.addSeparator();
            recent.addItem(59, tr("menu.clear-menu", "Clear Menu"), !recentMenu_.isEmpty());
            m.addSubMenu(tr("menu.open-recent", "Open Recent"), recent, !recentMenu_.isEmpty());
            exampleMenu_.clear();
            juce::PopupMenu examplesMenu;
            addExampleItems(examplesMenu, examples::shipped());
            m.addSubMenu(tr("menu.examples", "Examples"), examplesMenu, !exampleMenu_.empty());
        }
        m.addSeparator();
#if JUCE_MAC
        m.addItem(3, tr("menu.save-mac", "Save (Cmd+S)"), !currentFile_.isEmpty());
        m.addItem(4, tr("menu.save-as-mac", "Save As... (Cmd+Shift+S)"));
        m.addItem(5, tr("menu.bounce-mac", "Bounce... (Cmd+B)"));
        m.addItem(63, tr("menu.autosave", "Autosave"), true, autosaveInPlaceOn());
#else
        m.addItem(3, tr("menu.save-win", "Save (Ctrl+S)"), !currentFile_.isEmpty());
        m.addItem(4, tr("menu.save-as-win", "Save As... (Ctrl+Shift+S)"));
        m.addItem(5, tr("menu.bounce-win", "Bounce... (Ctrl+B)"));
        m.addItem(63, tr("menu.autosave", "Autosave"), true, autosaveInPlaceOn());
#endif
        m.addSeparator();
        m.addItem(6, tr("menu.revert", "Revert"), !currentFile_.isEmpty());
        m.addItem(61, tr("menu.history", "History..."));
        if constexpr (kShowBuildDemo) {
            const auto demo = buildDemoMenu(kBuildDemoMenuId);
            m.addSubMenu(tr("menu.build-demo", "Build Demo of This Patch"), demo, demo.getNumItems() > 0);
        }
        m.addItem(9, tr("menu.locate-missing-media", "Locate Missing Media..."),
                  !host_.missingMedia().empty());
        m.addSeparator();
        m.addItem(68, tr("menu.collect-files", "Collect Files into Project..."));
        m.addItem(69, tr("menu.share-patch", "Share Patch..."));
        m.addSeparator();
#if JUCE_MAC
        m.addItem(8, tr("menu.close-project-mac", "Close Project (Cmd+W)"));
#else
        m.addItem(8, tr("menu.close-project-win", "Close Project (Ctrl+W)"));
#endif
#if !JUCE_MAC
        m.addSeparator();
        m.addItem(7, tr("menu.quit", "Quit"));
#endif
    } else if (index == 1) {
        m.addItem(15, tr("menu.undo", "Undo"), host_.canUndo());
        m.addItem(17, tr("menu.redo", "Redo"), host_.canRedo());
        m.addSeparator();
        m.addItem(14, tr("menu.cut", "Cut"));
        m.addItem(10, tr("menu.copy", "Copy"));
        m.addItem(11, tr("menu.paste", "Paste"));
        m.addItem(12, tr("menu.duplicate", "Duplicate"));
        m.addItem(13, tr("menu.clear", "Clear"));
        m.addItem(18, tr("menu.select-all", "Select All"));
        m.addItem(34, tr("menu.rename-organism", "Rename Organism... (F2)"), !canvas_->selected().empty());
#if JUCE_MAC
        m.addItem(66, tr("menu.find-box-mac", "Find Box... (Cmd+F)"));
        m.addItem(67, tr("menu.find-next-mac", "Find Next (Cmd+G)"), !lastFind_.empty());
#else
        m.addItem(66, tr("menu.find-box-win", "Find Box... (Ctrl+F)"));
        m.addItem(67, tr("menu.find-next-win", "Find Next (Ctrl+G)"), !lastFind_.empty());
#endif
        m.addSeparator();
        m.addItem(33, canvas_->arrangesSelection() ? tr("menu.auto-arrange-selection", "Auto-arrange Selection")
                                                   : tr("menu.auto-arrange", "Auto-arrange"));
        m.addItem(35, tr("menu.fit-to-screen", "Fit to Screen"));
        {
            const auto all = canvas_->allCords();
            juce::PopupMenu style;
            for (const auto s : kCordStyles) style.addItem(kCordStyleItem + (int) s, shownNameOf(s), true, all.style == s);
            m.addSubMenu(tr("menu.all-cords", "All Cords"), style, all.any);
        }
#if !JUCE_MAC
        m.addSeparator();
        m.addItem(16, tr("menu.settings", "Settings..."));
#endif
    } else if (index == 2) {
        m.addItem(20, tr("menu.enable-audio", "Enable Audio"), true, host_.audioRunning());
        m.addItem(27, tr("menu.audio-settings", "Audio Settings..."));
        {
            juce::PopupMenu vids;
            const auto outs = videoOutNames(host_);
            for (int i = 0; i < (int) outs.size() && i < 10; ++i)
                vids.addItem(70 + i, juce::String(outs[(size_t) i]), true,
                             visualWindows_.count(outs[(size_t) i]) != 0);
            m.addSubMenu(tr("menu.video-outputs", "Video Outputs"), vids, !outs.empty());
        }
        m.addSeparator();
        m.addItem(60, tr("menu.enable-midi", "Enable MIDI"), true, host_.midi().enabled());
        m.addItem(31, tr("menu.generate-midi-clock", "Generate MIDI Clock"), true,
                  host_.midiSyncMode() == EngineHost::kSyncGenerate);
        m.addItem(32, tr("menu.chase-midi-clock", "Chase MIDI Clock"), true,
                  host_.midiSyncMode() == EngineHost::kSyncChase);
        m.addSeparator();
        m.addItem(38, tr("menu.parameter-control", "Parameter Control... (F3)"));
#if JUCE_MAC
        m.addItem(kKeyMappingsMenuId, tr("menu.show-key-mappings-mac", "Show Key Mappings (Cmd+K)"), true, KeyOverview::instance().shown());
#else
        m.addItem(kKeyMappingsMenuId, tr("menu.show-key-mappings-win", "Show Key Mappings (Ctrl+K)"), true, KeyOverview::instance().shown());
#endif
        {
            juce::PopupMenu mappings;
            mappings.addItem(65, tr("menu.import-mappings", "Import Mappings..."));
            mappings.addItem(64, tr("menu.export-mappings", "Export Mappings..."));
            m.addSubMenu(tr("menu.mappings", "Mappings"), mappings);
        }
        addAiMenu(m);
        m.addSeparator();
#if JUCE_MAC
        m.addItem(25, tr("menu.capture-performance-mac", "Capture Performance (Cmd+R)"), true, host_.record().armed());
#else
        m.addItem(25, tr("menu.capture-performance-win", "Capture Performance (Ctrl+R)"), true, host_.record().armed());
#endif
        m.addItem(37, tr("menu.keep-last-8-bars-retroactive", "Keep Last 8 Bars (retroactive)"), host_.isPlaying());
        m.addItem(28, host_.isMixRecording() ? tr("menu.stop-recording-live-performance", "Stop Recording Live Performance") : tr("menu.record-live-performance", "Record Live Performance..."),
                  true, host_.isMixRecording());
        m.addSeparator();
        m.addItem(21, tr("menu.play-from-start", "Play From Start"));
        m.addItem(22, host_.isPlaying() ? tr("menu.stop", "Stop") : tr("menu.play", "Play"));
        m.addItem(24, tr("menu.go-to-start", "Go to Start"));
        m.addSeparator();
        double f, t;
        const bool sel = tracksPane_ && tracksPane_->timeSelection(f, t);
        m.addItem(40, tr("menu.loop-selection", "Loop Selection"), sel);
        m.addItem(26, host_.automation().loopEnabled() ? tr("menu.disable-loop", "Disable Loop") : tr("menu.enable-loop", "Enable Loop"));
        m.addSeparator();
        juce::PopupMenu autoEdit;
        autoEdit.addItem(41, tr("menu.cut-time", "Cut Time"), sel);
        autoEdit.addItem(42, tr("menu.copy-time", "Copy Time"), sel);
        autoEdit.addItem(43, tr("menu.paste-time", "Paste Time"), host_.automation().hasClip());
        autoEdit.addItem(44, tr("menu.insert-time", "Insert Time"), sel);
        autoEdit.addItem(45, tr("menu.delete-time", "Delete Time"), sel);
        autoEdit.addItem(46, tr("menu.clear", "Clear"), sel);
        m.addSubMenu(tr("menu.automation", "Automation"), autoEdit);
    } else if (index == 3) {
        m = windowMenu();
    } else if (index == 4) {
        m.addItem(55, tr("menu.humus-help", "Humus Help"));
        m.addItem(52, tr("menu.meet-humus", "Meet Humus..."));
        m.addItem(62, tr("menu.whats-new", "What's New..."));
        m.addItem(51, tr("menu.setup-wizard", "Setup Wizard..."));
        m.addSeparator();
        m.addItem(56, tr("menu.start-window", "Start Window..."));
        m.addItem(57, tr("menu.report-a-bug", "Report a Bug..."));
        m.addItem(54, tr("menu.enter-license", "Enter License..."));
        m.addItem(58, tr("menu.support-humus", "Support Humus..."));
#if !JUCE_MAC
        m.addItem(53, tr("menu.check-for-updates", "Check for Updates..."));
        m.addSeparator();
        m.addItem(50, tr("menu.about-humus", "About Humus..."));
#endif
    }
    return m;
}

static_assert(MainComponent::kKeyMappingsMenuId >= MainComponent::kBuildDemoMenuId
                  + (int) MainComponent::kBuildDemoSpeeds.size()
              && MainComponent::kKeyMappingsMenuId < MainComponent::kViewMenuId,
              "Show Key Mappings needs a menu id of its own");

void MainComponent::menuItemSelected(int id, int) {
    if (id >= 70 && id <= 79) {
        const auto outs = videoOutNames(host_);
        if (id - 70 < (int) outs.size()) {
            const auto& n = outs[(size_t) (id - 70)];
            if (visualWindows_.count(n) != 0) closeVisualUI(n);
            else openVisualUI(n);
        }
        return;
    }
    if (viewMenuItem(id)) return;
    if (id >= kBuildDemoMenuId && id < kBuildDemoMenuId + (int) kBuildDemoSpeeds.size()) {
        runBuildDemo(juce::File(currentFile_), kBuildDemoSpeeds[(size_t) (id - kBuildDemoMenuId)]);
        return;
    }
    switch (id) {
        case 1: newPatch(); break;
        case 2: openPatch(); break;
        case 3: savePatch(); break;
        case 4: savePatchAs(); break;
        case 5: bounce(); break;
        case 6: revertPatch(); break;
        case 7: juce::JUCEApplication::getInstance()->systemRequestedQuit(); break;
        case 8: closeProject(); break;
        case 9: locateMissingMedia(); break;
        case 68: collectFilesIntoProject(); break;
        case 69: sharePatch(); break;
        case 61: openHistory(); break;
        case 63: toggleAutosaveInPlace(); break;
        case 15: canvas_->undo(); break;
        case 17: canvas_->redo(); break;
        case 16: openSettings(); break;
        case 51: openSetupWizard(false); break;
        case 52: openGuide(false); break;
        case 62: showWhatsNew(); break;
        case 53: checkForUpdatesManually(); break;
        case 54: openSettings(SettingsComponent::kLicense); break;
        case 55: openHelpBrowser(); break;
        case 56: showStartWindow(); break;
        case 57: openBugReport(); break;
        case 58: usagelog::openDonatePage(); break;
        case 10: canvas_->copySelection(); break;
        case 14: canvas_->cutSelection(); break;
        case 11: canvas_->pasteClipboard(); break;
        case 12: canvas_->duplicateSelection(); break;
        case 13: canvas_->deleteSelection(); break;
        case 18: canvas_->selectAll(); break;
        case 34: canvas_->renameSelection(); break;
        case 33: {
            const bool part = canvas_->arrangesSelection();
            canvas_->autoArrange();
            notify(part ? tr("menu.arranged-the-selection", "arranged the selected boxes as a top-down flow (Undo restores the old layout)")
                        : tr("menu.arranged-as-a-top-down", "arranged as a top-down flow (Undo restores the old layout)"));
            break;
        }
        case 35: canvas_->frameContent(); break;
        case kCordStyleItem + (int) CordStyle::Loose: canvas_->setAllCords(CordStyle::Loose); break;
        case kCordStyleItem + (int) CordStyle::Straight: canvas_->setAllCords(CordStyle::Straight); break;
        case kCordStyleItem + (int) CordStyle::RightAngles: canvas_->setAllCords(CordStyle::RightAngles); break;
        case 20: toggleAudio(); break;
        case 27: openAudioSettings(); break;
        case 60: toggleMidi(); break;
        case 38: openParameterControl(); break;
        case kKeyMappingsMenuId: KeyOverview::instance().toggle(); break;
        case 64: exportMappingsFile(); break;
        case 65: importMappingsFile(); break;
        case 31:
            host_.setMidiSyncMode(host_.midiSyncMode() == EngineHost::kSyncGenerate
                                      ? EngineHost::kSyncOff : EngineHost::kSyncGenerate);
            notify(host_.midiSyncMode() == EngineHost::kSyncGenerate
                          ? tr("menu.sending-midi-clock", "sending MIDI clock") : tr("menu.midi-clock-off", "MIDI clock off"));
            break;
        case 32:
            host_.setMidiSyncMode(host_.midiSyncMode() == EngineHost::kSyncChase
                                      ? EngineHost::kSyncOff : EngineHost::kSyncChase);
            notify(host_.midiSyncMode() == EngineHost::kSyncChase
                          ? tr("menu.chasing-incoming-midi-clock", "chasing incoming MIDI clock") : tr("menu.midi-clock-off", "MIDI clock off"));
            break;
        case 21: ensureAudio(); host_.playFromStart(); break;
        case 22: togglePlay(); break;
        case 24: host_.goToStart(); break;
        case 25: host_.record().captureToggle(); break;
        case 37: host_.keepLast(8); refreshTimelinePanes(); break;
        case 28: toggleMixRecording(); break;
        case 26: host_.automation().setLoop(host_.automation().loopStartBeat(), host_.automation().loopEndBeat(), !host_.automation().loopEnabled());
                 if (tracksPane_) tracksPane_->repaint(); break;
        case 40: { double f, t; if (tracksPane_ && tracksPane_->timeSelection(f, t)) {
                     host_.automation().setLoop(f, t, true); tracksPane_->repaint(); } } break;
        case 66: findBox(); break;
        case 67: findNext(false); break;
        case 41: { double f, t; if (tracksPane_ && tracksPane_->timeSelection(f, t)) {
                     host_.automation().cutTimeRange(f, t); tracksPane_->rebuild(); } } break;
        case 42: { double f, t; if (tracksPane_ && tracksPane_->timeSelection(f, t)) host_.automation().copyTimeRange(f, t); } break;
        case 43: { double f, t; const double at = (tracksPane_ && tracksPane_->timeSelection(f, t)) ? f : 0.0;
                     if (host_.automation().pasteTimeRange(at) && tracksPane_) tracksPane_->rebuild(); } break;
        case 44: { double f, t; if (tracksPane_ && tracksPane_->timeSelection(f, t)) {
                     host_.automation().insertTime(f, t - f); tracksPane_->rebuild(); } } break;
        case 45: { double f, t; if (tracksPane_ && tracksPane_->timeSelection(f, t)) {
                     host_.automation().deleteTimeRange(f, t); tracksPane_->rebuild(); } } break;
        case 46: { double f, t; if (tracksPane_ && tracksPane_->timeSelection(f, t)) {
                     host_.automation().clearTimeRange(f, t); tracksPane_->rebuild(); } } break;
        case 29: openAssistant(); break;
        case 30: openSampleLab(); break;
        case 50: showAbout(); break;
        case 59:
            recents::clear();
            browserIndex().edit([](browser::FileIndex& i) { i.forgetRecentPatches(); });
            break;
        default:
            if (id >= recents::kMenuIdBase && id < recents::kMenuIdBase + 10) {
                if (const auto f = recents::resolve(recentMenu_, id); f != juce::File())
                    confirmDiscardThenRun([this, f] { openFileAt(f); });
            }
            if (id >= kExamplesIdBase && id < kExamplesIdBase + (int) exampleMenu_.size()) {
                const auto f = exampleMenu_[(size_t) (id - kExamplesIdBase)];
                confirmDiscardThenRun([this, f] { openFileAt(f); });
            }
            break;
    }
}

void MainComponent::addExampleItems(juce::PopupMenu& into, const examples::Node& node) {
    for (const auto& c : node.children) {
        if (c.isPatch()) {
            const int id = kExamplesIdBase + (int) exampleMenu_.size();
            exampleMenu_.push_back(c.file);
            into.addItem(id, juce::String::fromUTF8(c.label.c_str()));
            continue;
        }
        juce::PopupMenu sub;
        addExampleItems(sub, c);
        into.addSubMenu(juce::String::fromUTF8(c.label.c_str()), sub);
    }
}

void MainComponent::showAbout() {
    if (aboutWin_) { aboutWin_->toFront(true); return; }
    auto dismiss = [this] {
        if (auto* w = aboutWin_.release())
            juce::MessageManager::callAsync([w] { delete w; });
    };
    AboutWindow::Actions a;
    a.onDismiss = dismiss;
    a.onEnterLicense = [this, dismiss] {
        dismiss();
        openSettings(SettingsComponent::kLicense);
    };
    a.onSupport = [] { usagelog::openDonatePage(); };
    noteOpenTime();
    aboutWin_ = std::make_unique<AboutWindow>(std::move(a));
    aboutWin_->addToDesktop(juce::ComponentPeer::windowHasDropShadow);
    aboutWin_->setCentrePosition(getScreenBounds().getCentre());
    aboutWin_->setVisible(true);
    aboutWin_->toFront(true);
}

void MainComponent::showWhatsNew() {
    showWhatsNewForThisVersion(whatsNewWin_, getScreenBounds().getCentre());
}

void MainComponent::showStartWindow() {
    if (startWin_) { startWin_->toFront(true); return; }
    auto dismiss = [this] {
        if (auto* w = startWin_.release())
            juce::MessageManager::callAsync([w] { delete w; });
    };
    StartWindow::Actions a;
    a.onDismiss = dismiss;
    a.onEnterLicense = [this, dismiss] {
        dismiss();
        openSettings(SettingsComponent::kLicense);
    };
    a.onNewSession = [this, dismiss] { dismiss(); newPatch(); };
    a.onOpenFile = [this, dismiss](juce::File f) {
        dismiss();
        confirmDiscardThenRun([this, f] { openFileAt(f); });
    };
    a.onOpenOther = [this, dismiss] { dismiss(); openPatch(); };
    a.onTour = [this, dismiss] { dismiss(); openGuide(false); };
    a.onWizard = [this, dismiss] { dismiss(); openSetupWizard(false); };
    a.onHelp = [this, dismiss] { dismiss(); openHelpBrowser(); };
    startWin_ = std::make_unique<StartWindow>(std::move(a));
    startWin_->addToDesktop(juce::ComponentPeer::windowHasDropShadow);
    startWin_->setCentrePosition(getScreenBounds().getCentre());
    startWin_->setVisible(true);
    startWin_->toFront(true);
}

}

namespace hum {
namespace {
juce::URL bugReportUrl() {
#if JUCE_MAC && JUCE_ARM
    const char* platform = "macos-arm";
#elif JUCE_MAC
    const char* platform = "macos-intel";
#elif JUCE_WINDOWS
    const char* platform = "win10+";
#elif JUCE_LINUX
    const char* platform = "linux";
#else
    const char* platform = "other";
#endif
    auto* app = juce::JUCEApplication::getInstance();
    return juce::URL(juce::String(about::kSite) + "/report")
        .withParameter("version", app != nullptr ? app->getApplicationVersion() : juce::String())
        .withParameter("platform", platform)
        .withParameter("os", juce::SystemStats::getOperatingSystemName());
}
}

void MainComponent::openBugReport() { bugReportUrl().launchInDefaultBrowser(); }

}
