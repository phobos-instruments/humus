// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <array>
#include <cstdint>
#include <functional>
#include <map>
#include <memory>
#include <set>
#include <string>
#include <vector>

#include <juce_gui_basics/juce_gui_basics.h>

#include "gui/properties/PaneRefresher.h"
#include "gui/app/DeviceWatch.h"
#include "core/app/UiWatchdog.h"
#include "io/AutosaveStore.h"
#include "gui/app/AutosaveInPlace.h"
#include "gui/app/Dock.h"
#include "gui/app/DockLayout.h"
#include "gui/app/PatcherBody.h"
#include "gui/editor/ParamSlider.h"
#include "gui/host/EngineHost.h"
#include "gui/style/IconButton.h"
#include "gui/style/LitPad.h"
#include "gui/editor/Mappable.h"
#include "gui/app/BuildDemo.h"
#include "gui/app/CardDesk.h"
#include "gui/host/HostHistory.h"
#include "gui/host/FileShelf.h"
#include "gui/host/PatchSaver.h"
#include "gui/app/CardStack.h"
#include "gui/app/NoticeCard.h"
#include "gui/app/TempoSlider.h"
#include "gui/app/ViewLevels.h"
#include "gui/app/GroovePots.h"
#include "gui/app/TransportControl.h"
#include "gui/app/TransportWidgets.h"
#include "gui/common/AppTooltips.h"
#include "gui/common/Localisation.h"
#include "gui/patcher/PickerWarmup.h"

namespace hum {

class AboutWindow;
class WhatsNewWindow;
class AppUpdater;
class BounceJob;
struct BounceWants;
struct MappingSet;
class FloatingPaneWindow;
class FreeWindow;
class GuideView;
class MetapadWindow;
class PatcherCanvas;
class PluginEditorWindow;
class PropertiesPane;
class SetupWizard;
class StartWindow;
class TracksPane;
class TransportStrip;
class UpdateNotice;
class VideoRenderService;
class VideoTrackerFeed;
class VisualWindow;
class FilePickWindow;
struct PickOffer;

namespace examples { struct Node; }
namespace share { struct ArchivePlan; }
class OrganismTreePanel;
namespace browser { class BrowserIndex; class Audition; class FileBrowserView; class FileIndex; struct PickRequest; struct PlaceRoots; }

class MainComponent : public juce::Component,
                      public juce::DragAndDropContainer,
                      private juce::MenuBarModel,
                      private juce::Timer,
                      private PatchSaver,
                      private FileShelf {
public:
    MainComponent();
    ~MainComponent() override;

    void resized() override;
    void paint(juce::Graphics&) override;
    bool keyPressed(const juce::KeyPress&) override;
    void parentHierarchyChanged() override;
    void visibilityChanged() override;
    void ensureKeyboardFocus();
    bool keyStateChanged(bool isKeyDown) override;

    void demoScene();

    void runBuildDemo(const juce::File& patch, double speed = 1.0);
    static constexpr bool kShowBuildDemo = false;
    static constexpr std::array<double, 4> kBuildDemoSpeeds{1.0, 2.0, 4.0, 8.0};
    static constexpr int kBuildDemoMenuId = 80;
    static constexpr int kKeyMappingsMenuId = 85;
    bool openFileAt(const juce::File& f);
    void openSetupWizard(bool firstBoot);
    void openGuide(bool firstBoot);
    void openHelpBrowser();
    void promptOpen() { openPatch(); }
    void showAbout();
    void showWhatsNew();
    void showStartWindow();
    void openBugReport();
    juce::PopupMenu menuForTest(int index) { return getMenuForIndex(index, {}); }
    juce::MenuBarModel& menuBarForTest() { return *this; }
    EngineHost& hostForTest() { return host_; }
    void newPatchForTest() { newPatchImpl(); }
    PatcherCanvas& canvasForTest() { return *canvas_; }
    IconButton& organismsButtonForTest() { return viewOrganisms_; }
    PatcherBody& patcherBodyForTest() { return patcherBody_; }
    juce::Rectangle<int> organismsPaneForTest() {
        const auto inside = patcherBody_.listBoundsForTest();
        return inside.isEmpty() ? inside : getLocalArea(&patcherBody_, inside);
    }
    juce::Rectangle<int> organismsOpenButtonForTest() {
        const auto inside = patcherBody_.openBoundsForTest();
        return inside.isEmpty() ? inside : getLocalArea(&patcherBody_, inside);
    }
    void foldOrganismsForTest() { if (patcherBody_.listPane().onClose) patcherBody_.listPane().onClose(); }
    void detachOrganismsForTest() { detach(left_); }
    juce::Component* organismsWindowForTest() { return left_.floated ? left_.win.get() : nullptr; }
    juce::Rectangle<int> patcherPaneForTest() const { return paneCenter_.getBounds(); }
    juce::Rectangle<int> patcherCanvasForTest() { return getLocalArea(&patcherBody_, patcherView_.getBounds()); }
    void autosaveTickForTest(std::int64_t now) { autosaveTick(now); }
    void menuItemForTest(int id) { menuItemSelected(id, 0); }
    juce::Viewport& patcherViewForTest() { return patcherView_; }
    const juce::String& currentFileForTest() const { return currentFile_; }
    void routeFilePicksToBrowser();
    browser::FileBrowserView* libraryViewForTest() { return libraryView_; }
    bool libraryOpenForTest() const { return libraryWindow_ != nullptr; }
    void pickForTest(const browser::PickRequest& r, std::function<void(const std::vector<std::string>&)> done) {
        pickWithBrowser(r, std::move(done));
    }
    void browseLibraryForTest() { browseLibrary(); }
    int cardCountForTest() const { return cards_.count(); }
    void tellSceneErrorsForTest() { tellSceneErrors(); }
    NoticeCard* sceneCardForTest(const std::string& node, bool script = false) {
        return notices_.cardFor(sceneCardKey(node, script));
    }
    static juce::String sceneCardKey(const std::string& node, bool script) {
        return "scene:" + juce::String(node) + (script ? ":script" : "");
    }
    void noteBounceForTest(double seconds) { noteBounce(seconds); }
    bool bounceWindowOpenForTest() const { return bounceWindow_ != nullptr; }
    void closeBounceWindowForTest() { closeBounceWindow(); }
    FilePickWindow* pickWindowForTest() const { return pickWindow_.get(); }
    void collectFilesForTest() { collectFilesIntoProject(); }
    void sharePatchForTest() { sharePatch(); }
    void changeLanguage();
    PropertiesPane& propsForTest() { return *propsPane_; }
    void setRightWidthForTest(int w) { rightW_ = w; resized(); }
    juce::StringArray menuNamesForTest() { return getMenuBarNames(); }
    static constexpr int kViews = 3;
    static constexpr int kViewMenuId = 90;
    static constexpr int kVideoView = kViews;
    static constexpr int kVideoMenuId = kViewMenuId + kViews + 1;
    static constexpr int kFirstFloatW = 720, kFirstFloatH = 520, kFirstFloatMin = 120;
    void detachViewForTest(int view);
    TransportStrip* timelineStripForTest() { return bottom_.strip.get(); }
    juce::Button& transportButtonForTest(TransportControl c) { return transportButton(c); }
    juce::Component* viewWindowForTest(int view);
    const juce::TooltipWindow& tooltipsForTest() const { return tooltips_; }
    bool viewDockedForTest(int view);
    void openVideoWindowForTest(const std::string& name) { openVisualUI(name); }
    juce::Component* videoWindowForTest(const std::string& name);
    void startupCheckin();
    void checkForUpdatesManually();
    void restoreAutosave(const AutosaveStore::Recovery& r);

    void confirmDiscardThenRun(std::function<void()> action);
    void closeProject();
    std::function<void()> onCloseProject;

private:
    juce::StringArray getMenuBarNames() override;
    juce::PopupMenu getMenuForIndex(int index, const juce::String& name) override;
    void menuItemSelected(int menuItemID, int topLevelMenuIndex) override;

    void addAt(const std::string& className, juce::Point<int> at, bool askSize = true);
    void placeAt(const std::string& className, juce::Point<int> at);

    void buildTransportRow();
    void buildWorkspaceRail();
    void buildPatchPanes();
    void buildTracksPane();
    void rebuildPanes();
    void reopenRailWindows();
    void applyTexts();
    void installMacMenu();

    void toggleAudio();
    void toggleMidi();
    void findBox();
    void findNext(bool backwards);
    void jumpToBox(const std::string& name);
    juce::Rectangle<int> findAnchor();
    void exportMappingsFile();
    void importMappingsFile();
    void placeImportedMappings(MappingSet set);
    void toggleMetapad();
    void openAssistant();
    void openSampleLab(const std::string& organism = {}, const std::string& param = {});
    void ensureAudio();
    void togglePlay();
    void stopTransport();
    void toggleLoop();
    void globalRoll();
    void showTempoMenu(juce::Point<int> screen);
    juce::Button& transportButton(TransportControl c);
    void showTransportMenu(TransportControl c, juce::Point<int> at);
    void timerCallback() override;
    void refreshTransportMarks();
    std::vector<std::pair<Mappable<IconButton>*, std::string>> mappedTransport_;
    void showLoadProgress();
    static juce::String loadLeftText(const EngineHost::Loading& load);

    void newPatch();
    void newPatchImpl();
    void centreStartupOut(const std::string& master, juce::Point<int> placed);
    void openPatch();
    void openPatchImpl();
    void savePatch(std::function<void()> onSaved = nullptr);
    void savePatchAs(std::function<void()> onSaved = nullptr);
    void savePatchInto(const juce::File& chosen, std::function<void()> onSaved);
    std::string openPatchFile() const override;
    bool saveOpenPatch(std::string& error) override;
    bool savePatchAt(const std::string& chosen, std::string& landed, std::string& error) override;
    void readIndex(const std::function<void(const browser::FileIndex&)>& read) override;
    bool indexing() override;
    void askForFolder(const std::string& path, const std::string& why, std::function<void(FolderAnswer)> done) override;
    void shareFolder(const juce::File& dir, const std::function<void(FolderAnswer)>& done);
    std::unique_ptr<juce::FileChooser> folderChooser_;
    bool askingForFolder_ = false;
    void bounce();
    void startBounce(const BounceWants& wants);
    void closeBounceWindow();
    void toggleMixRecording();
    void revertPatch();
    void locateMissingMedia();
    void offerToLocate(int missing);
    void collectFilesIntoProject();
    void sharePatch();
    void chooseWhereToShare(std::shared_ptr<share::ArchivePlan> plan);
    void writeShare(std::shared_ptr<share::ArchivePlan> plan, const juce::File& target);
    void openPickWindow(PickOffer offer, const juce::String& title,
                        std::function<void(std::vector<std::string>, std::vector<std::string>)> picked);
    void closePickWindow();
    void openSettings(int category = -1);
    std::unique_ptr<juce::Component> makeSettingsContent(int category);
    void openAudioSettings();
    void openNotes();
    void openLibrary();
    browser::BrowserIndex& browserIndex();
    browser::Audition& audition();
    void noteOpened(const juce::File& f);
    void openFromBrowser(const std::string& path);
    std::string browserLoadTarget(const std::string& path);
    browser::PlaceRoots browserRoots() const;
    void pickWithBrowser(const browser::PickRequest& request, std::function<void(const std::vector<std::string>&)> done,
                         std::function<void()> other = {});
    void openPatchNative();
    void endBrowserPick(bool closeWindow);
    void browseLibrary();
    void openDocSwitcher();
    void openParameterControl(const std::string& organism = {},
                              const std::string& param = {});
    void wireGlobalKeys(FreeWindow&);
    void openPluginUI(const std::string& name);
    void openPluginUIImpl(const std::string& name);
    void openVisualUI(const std::string& name, int width = 0, int height = 0);
    void reopenVisualOutputs();
    int displayHoldingMain() const;
    void closeVisualUI(const std::string& name);
    void tellSceneErrors();
    void openClipEditor(const std::string& node, int clip);
    void refreshTimelinePanes();
    void refreshAfterOutsideEdit();
    void closePluginUI(const std::string& name);
    void updateDspReadout();
    void logAudioGlitchesEverySecond();
    void presentCard(std::unique_ptr<juce::Component> card);
    void notify(const juce::String& s) { notices_.say(s); }
    void notifyError(const juce::String& s, const juce::String& details = {}) {
        notices_.warn(s, {}, details);
    }
    void notifyOn(const char* key, const juce::String& s) {
        notices_.say(s, NoticeCard::Kind::Passing, key);
    }
    void notifyErrorOn(const char* key, const juce::String& s) {
        notices_.warn(s, key);
    }

    void openHistory();
    void finishBuildDemo();
    BuildDemo& buildDemo();
    juce::PopupMenu buildDemoMenu(int firstId);
    void refreshAfterLoad();
    static std::int64_t nowMs() { return juce::Time::currentTimeMillis(); }

    void autosaveTick(std::int64_t now);
    void performAutosave();
    void clearAutosave();
    bool autosaveInPlaceOn() const;
    void toggleAutosaveInPlace();
    void autosaveInPlaceTick(std::int64_t now);

    juce::File lastDir(bool forSave) const;
    void rememberDir(const juce::File& chosen, bool forSave);
    void refreshAppearance();
    juce::String strayWarning() const;
    void updateWindowTitle();

    EngineHost host_;

    AppTooltips tooltips_;
    unsigned lastDeviceRestarts_ = 0;

    juce::MenuBarComponent menuBar_{this};
    std::unique_ptr<PatcherCanvas> canvas_;
    juce::Viewport patcherView_;
    std::string lastFind_;
    std::unique_ptr<PropertiesPane> propsPane_;

    IconButton undoBtn_{IconButton::Glyph::Undo, {}};
    IconButton redoBtn_{IconButton::Glyph::Redo, {}};
    Mappable<IconButton> playFromStartBtn_{IconButton::Glyph::PlayFromStart, {}};
    Mappable<IconButton> playBtn_{IconButton::Glyph::Play, {}};
    Mappable<IconButton> stopBtn_{IconButton::Glyph::Stop, {}};
    Mappable<IconButton> recordBtn_{IconButton::Glyph::Record, {}};
    Mappable<IconButton> panicBtn_{IconButton::Glyph::Panic, {}};
    IconButton keepBtn_{IconButton::Glyph::Keep, {}};
    Mappable<IconButton> goStartBtn_{IconButton::Glyph::GoToStart, {}};
    Mappable<IconButton> goEndBtn_{IconButton::Glyph::GoToEnd, {}};
    Mappable<IconButton> loopBtn_{IconButton::Glyph::Loop, {}};
    IconButton enableAudioBtn_{IconButton::Glyph::EnableAudio, {}};
    IconButton enableMidiBtn_{IconButton::Glyph::EnableMidi, {}};
    IconButton qwertyBtn_{IconButton::Glyph::QwertyPiano, {}};
    Mappable<IconButton> globalDiceBtn_{IconButton::Glyph::Dice, {}};
    TempoSlider tempo_;
    TimeSigChip tsig_;
    juce::TextButton tapBtn_{"Tap"};
    juce::TextButton beat1Btn_{"1"};
    juce::TextButton metroBtn_{"Click"};
    juce::TextButton linkBtn_{"Link"};
    struct MetroMenu : juce::MouseListener {
        explicit MetroMenu(MainComponent& o) : mc(o) {}
        void mouseDown(const juce::MouseEvent& e) override {
            if (e.mods.isPopupMenu()) mc.showMetroMenu(mc.metroBtn_.getScreenBounds());
        }
        MainComponent& mc;
    };
    MetroMenu metroMenu_{*this};
    void rollScope(const std::string& pod);
    void showMetroMenu(juce::Rectangle<int> anchor);
    struct LinkMenu : juce::MouseListener {
        explicit LinkMenu(MainComponent& o) : mc(o) {}
        void mouseDown(const juce::MouseEvent& e) override {
            if (e.mods.isPopupMenu()) mc.showLinkMenu();
        }
        MainComponent& mc;
    };
    LinkMenu linkMenu_{*this};
    void showLinkMenu();
    std::vector<double> tapTimesMs_;
    ClockReadout clock_;
    ParamSlider masterLevel_{juce::Slider::RotaryVerticalDrag, juce::Slider::NoTextBox};
    juce::Label masterCaption_;
    LitPad limiterBtn_{LitPad::Look{std::nullopt, tr("main-transport.limit", "LIMIT")}};
    GroovePots groove_{host_};
    bool limGlowLit_ = false;
    TransportMeter meter_;
    juce::Label dspLabel_;
    juce::Rectangle<int> timeWell_;
    juce::Image hypha_[2];
    std::vector<int> sepX_;
    void rebuildChromeTextures();
    IconButton overflowBtn_{IconButton::Glyph::Overflow, {}};
    void showOverflowMenu();
    void showGrooveMenu(const std::string& param, juce::Point<int> screen);
    float dspLoadHold_ = 0.0f;
    unsigned lastDropouts_ = 0;
    double lastGlitchReportMs_ = 0.0;
    int dropFlashTicks_ = 0;
    IconButton viewOrganisms_{IconButton::Glyph::DockLeft, {}};
    IconButton viewPatcher_{IconButton::Glyph::Patcher, {}};
    IconButton viewProperties_{IconButton::Glyph::Properties, {}};
    IconButton viewAutomation_{IconButton::Glyph::Automation, {}};
    IconButton viewMetapad_{IconButton::Glyph::Metapad, {}};
    IconButton viewParamControl_{IconButton::Glyph::ParameterControl, {}};
    IconButton viewNotes_{IconButton::Glyph::Notes, {}};
    IconButton viewDocSwitcher_{IconButton::Glyph::DocumentSwitcher, {}};
    IconButton viewHelp_{IconButton::Glyph::Help, {}};
    IconButton viewLibrary_{IconButton::Glyph::Library, {}};
    IconButton settingsBtn_{IconButton::Glyph::Gear, {}};
    NoticeDesk notices_;
    bool loadNoticeShown_ = false;

    std::unique_ptr<TracksPane> tracksPane_;
    std::unique_ptr<MetapadWindow> metaWindow_;
    std::unique_ptr<juce::DocumentWindow> assistantWin_;
    std::unique_ptr<AboutWindow> aboutWin_;
    std::unique_ptr<WhatsNewWindow> whatsNewWin_;
    std::unique_ptr<StartWindow> startWin_;
    std::unique_ptr<SetupWizard> wizard_;
    std::unique_ptr<GuideView> guide_;
    std::unique_ptr<UpdateNotice> updateNotice_;
    std::unique_ptr<AppUpdater> updater_;
    juce::File downloaded_;
    juce::int64 openSinceMs_ = 0;
    std::unique_ptr<DeviceWatch> deviceWatch_;
    void showDeviceNotice(const DeviceChange& change);
    CardStack cards_;
    bool crashedLastRun_ = false;
    void showUpdateNotice(const std::string& version, const std::string& url,
                          const std::string& notes, const std::string& sha256);
    void placeUpdateNotice();
    void dismissUpdateNotice();
    void noteOpenTime();
    void noteBounce(double seconds);
    void flushTelemetry();
    juce::int64 lastTelemetryFlushMs_ = 0;
    juce::int64 lastTelemetrySaveMs_ = 0;
    juce::int64 sessionStartMs_ = 0;

    DockPane paneCenter_{"Patcher"}, paneRight_{"Properties"}, paneBottom_{"Automation"};
    PatcherBody patcherBody_{patcherView_};
    SplitterBar splitV_{SplitterBar::Vertical}, splitH_{SplitterBar::Horizontal};
    int rightW_ = 636, bottomH_ = 150;
    std::unique_ptr<OrganismTreePanel> organismTree_;
    bool dockRelayoutQueued_ = false;
    void queueDockRelayout();
    void layDock(juce::Rectangle<int> area);

    struct Dockable {
        DockPane* pane = nullptr;
        juce::Component* content = nullptr;
        IconButton* toggle = nullptr;
        juce::String key;
        bool floated = false;
        std::unique_ptr<FloatingPaneWindow> win;
        std::unique_ptr<TransportStrip> strip;
        bool wantsTransport = false;
        juce::Rectangle<int> floatBounds;
    };
    Dockable center_, right_, bottom_, left_;

    void buildDock();
    void updateDock();
    void detach(Dockable&);
    void redock(Dockable&);
    void persistDock();
    void restoreDock();
    std::array<Dockable*, kViews> views();
    bool viewKeyPressed(const juce::KeyPress&);
    void bringViewForward(int view);
    std::vector<viewlevels::VideoWindow> videoWindows() const;
    void moveToMainDisplay(juce::Component& window);
    void settleViewLevels();
    void bringVideoForward();
    juce::Rectangle<int> firstFloatBounds(const Dockable& d) const;
    void defaultLayout();
    juce::PopupMenu windowMenu();
    bool viewMenuItem(int id);

    juce::String currentFile_;
    bool startupOutCentered_ = false;
    AutosaveStore autosave_;
    int autosaveTicks_ = 0;
    juce::uint64 lastAutosaveStamp_ = 0;
    AutosaveInPlace inPlace_;
    HostHistory history_{host_};
    std::unique_ptr<browser::BrowserIndex> browserIndex_;
    std::unique_ptr<browser::Audition> audition_;
    std::unique_ptr<FreeWindow> historyWindow_;
    std::unique_ptr<BuildDemo> buildDemo_;
    juce::File buildDemoFile_;
    UiWatchdog watchdog_;
    PickerWarmup pickerWarmup_;
    int tickerId_ = 0;
    int integrationsLoaded_ = 0;
    juce::String lastTitle_;
    PaneRefresher paneRefresher_;
    unsigned lastLaneStamp_ = 0;
    unsigned recBlink_ = 0;
    std::unique_ptr<juce::FileChooser> chooser_;
    std::unique_ptr<BounceJob> bounce_;
    std::unique_ptr<juce::Component> bounceWindow_;
    std::unique_ptr<FilePickWindow> pickWindow_;
    juce::StringArray recentMenu_;
    static constexpr int kExamplesIdBase = 1000;
    std::vector<juce::File> exampleMenu_;
    void addExampleItems(juce::PopupMenu& into, const examples::Node& node);
    juce::Component::SafePointer<juce::DialogWindow> settingsWindow_;
    std::unique_ptr<FreeWindow> paramControlWindow_;
    std::unique_ptr<FreeWindow> notesWindow_;
    std::unique_ptr<FreeWindow> libraryWindow_;
    browser::FileBrowserView* libraryView_ = nullptr;
    std::unique_ptr<FreeWindow> helpWindow_;
    std::unique_ptr<FreeWindow> sampleLab_;
    std::unique_ptr<FreeWindow> docSwitcherWindow_;
    std::map<std::string, std::unique_ptr<PluginEditorWindow>> pluginWindows_;
    std::map<std::string, std::unique_ptr<VisualWindow>> visualWindows_;
    std::unique_ptr<VideoRenderService> renderService_;
    std::map<std::string, std::unique_ptr<VideoTrackerFeed>> trackerFeeds_;
    void serviceTrackerFeeds();

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MainComponent)
};

}
