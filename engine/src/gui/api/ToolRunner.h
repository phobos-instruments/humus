// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include <juce_core/juce_core.h>

#include <juce_dsp/juce_dsp.h>
#include <juce_events/juce_events.h>

#include "core/app/AppPaths.h"
#include "core/assistant/AssistantProtocol.h"
#include "core/assistant/AutomixPlan.h"
#include "core/assistant/StateCard.h"
#include "core/browser/SharedFiles.h"
#include "core/params/ParamSchema.h"
#include "core/graph/PodModel.h"
#include "core/packs/PackRegistry.h"
#include "core/analysis/SpectrumBands.h"
#include "core/packs/Roles.h"
#include "gui/api/FolderAsk.h"
#include "gui/editor/SizeChoices.h"
#include "gui/host/AssistantHost.h"
#include "hum/Registry.h"
#include "io/PatchDocument.h"

namespace hum::integrations {
struct ClientCommand;
struct CommandTarget;
}

namespace hum {

class ToolRunner {
public:
    using Done = std::function<void(juce::String)>;

    explicit ToolRunner(AssistantHost& host);
    ~ToolRunner();

    enum class Wait { Moment, Render, Program };

    struct Binding {
        const char* name;
        juce::String (*now)(ToolRunner&, const ToolCall&);
        void (*later)(ToolRunner&, const ToolCall&, Done);
        Wait wait;
    };
    static const std::vector<Binding>& bindings();
    static const Binding* binding(const juce::String& name);
    static constexpr int kBatchMost = 200;

    void run(const ToolCall& c, Done done);
    void abandonJob();
    void answerAiClients() { forAiClient_ = true; }
    void setFolderAnswerWithin(int ms) { folderAnswerWithinMs_ = ms; }
    static juce::String levelParamOf(const std::string& cls);

    bool edited() const { return edited_; }
    void clearEdited() { edited_ = false; }
    std::set<std::string> boxes() const;
    harness::PatchFacts patchFacts();
    static juce::StringArray boxesFor(const std::string& request);
    std::vector<integrations::ClientCommand> offeredCommands();
    static bool costsUnallowed(const integrations::ClientCommand& c);
    bool canMakeSound();
    juce::StringArray unheardSince(const std::set<std::string>& before) const;
    juce::String outputName() const;
    enum class Silence { Other, NotesGoNowhere, NoSoundFile, LanesWithoutSound, EmptySteps, NoNotes };
    struct SilentBox {
        std::string name;
        juce::String why;
        Silence cause = Silence::Other;
    };
    void silentAmong(const std::set<std::string>& watched, std::function<void(std::vector<SilentBox>)> done);
    std::string takePicture() { return std::exchange(picture_, {}); }

    static constexpr const char* kMeasuredSoloed = "alone on the master, as solo plays it";
    static constexpr const char* kMeasuredAtOutlets = "at the box's own outlets, before any mixer it feeds";
    static constexpr const char* kMeasuredAtPodOutlets = "at the pod's outlets, before any mixer they feed";
    static constexpr const char* kNotPlaying =
        "error: the transport is stopped - start playback (transport tool) first";

private:
    class Ticker : public juce::Timer {
    public:
        void start(int intervalMs, int ticks, std::function<void()> onTick, std::function<void()> onDone);
        void timerCallback() override;
        bool finished() const { return finished_; }

    private:
        int left_ = 0;
        bool finished_ = false;
        std::function<void()> onTick_;
        std::function<void()> onDone_;
    };

    static constexpr int kNamesListed = 12;
    static constexpr std::size_t kClassesHinted = 4;
    static constexpr int kPeakTicks = 24;
    static constexpr int kPeakTickMs = 25;
    static constexpr int kSpectrumWaitMs = 900;
    static constexpr int kClockCheckMs = 300;
    static constexpr int kStopRenderMs = 4000;

    void startTicker(int intervalMs, int ticks, std::function<void()> onTick, std::function<void()> onDone);

    juce::String unknownNode(const juce::var& n) const;
    juce::String unknownPod(const std::string& pod) const;
    static std::string resolveClass(const std::string& cls);
    static juce::String unknownClass(const std::string& cls);
    std::optional<juce::String> fileTextRefusal(const std::string& param, std::string& text);
    browser::SharedPlaces sharedPlaces();
    juce::String findFilesTool(const juce::var& in);
    juce::String batchTool(const juce::var& in);
    void requestFolderAsync(const ToolCall& c, Done done);

    juce::String patchJson() const;
    juce::String classesJson(bool about = false) const;
    juce::String describeJson(const std::string& nameOrClass, const juce::String& filter = {}) const;
    juce::String describePlugin(const std::string& nameOrClass, const juce::String& filter) const;
    juce::String pluginsJson(const juce::var& in) const;
    std::string paramOf(const std::string& node, const juce::String& asked);
    juce::String connectTool(const ToolCall& c);
    juce::String controlCordTool(const ToolCall& c);
    int laneOutlets(const std::string& node);
    bool sendsControlValues(const std::string& node);
    bool meantNoteCord(const std::string& src, const std::string& dst);
    juce::String laneCordNote(const std::string& src, int outlet);
    juce::String addTool(const juce::var& in);
    juce::String removeTool(const juce::var& in);
    juce::String renameTool(const juce::var& in);
    juce::String replaceTool(const juce::var& in);
    juce::String resizeTool(const juce::var& in);
    static juce::var sizesJson(const std::string& cls);
    static sizes::Outcome sizedClass(const std::string& cls, const juce::var& asked);
    juce::String makePodTool(const juce::var& in);
    juce::String ungroupPodTool(const juce::var& in);
    juce::String renamePod(const std::string& pod, const std::string& newName);
    juce::String removePod(const std::string& pod);
    juce::String setParamTool(const ToolCall& c);
    juce::String setNoteValue(const ToolCall& c, const std::string& node, const std::string& param);
    juce::String setTempoTool(const juce::var& in);
    static std::string paramNamed(const std::string& cls, const juce::String& asked);
    static juce::String unknownParam(const std::string& cls, const juce::String& display, const juce::String& asked);

    struct LaneTarget {
        std::string param;
        std::function<double(double)> stored;
        bool scene = false;
        juce::String error;
    };
    juce::var sceneControlsJson(const std::string& node) const;
    std::optional<juce::String> setSceneControl(const std::string& node, const juce::String& asked, double value);
    LaneTarget laneTarget(const std::string& node, const juce::String& asked);
    void adoptSceneOf(const std::string& node);

    juce::String songJson();
    juce::String autoArrangeTool(const juce::var& in);
    juce::String undoTool();
    juce::var rowJson(const std::string& row);
    std::vector<std::string> songRows();
    bool isClipRow(const std::string& node);
    juce::String setSong(const juce::var& in);
    juce::String insertBars(const juce::var& in);
    void splitRowAt(const std::string& row, int atTick);
    void shiftRowFrom(const std::string& row, int atTick, int deltaTicks);

    enum class OwnGrid { None, Drum, Melodic, Trigger };
    OwnGrid ownGridOf(const std::string& node) const;
    bool ownGridPlays(const std::string& node) const;
    bool holdsNoSound(const std::string& node) const;
    bool holdsNotes(const std::string& node);
    bool playsClips(const std::string& node);
    bool takesNotes(const std::string& node);
    bool carriesSound(const std::string& node);
    bool comesInLater(const std::string& node);
    bool sendsToNobody(const std::string& node);
    bool shouldSound(const std::string& node, const std::set<std::string>& watched, const std::set<std::string>& joined);
    juce::String howToStep(const std::string& node) const;
    juce::String playedBy(const std::string& node);
    SilentBox whySilent(const std::string& node);
    std::vector<std::pair<int, std::string>> lanesWithoutSound(const std::string& node) const;
    static juce::String bareLanesReason(const std::vector<std::pair<int, std::string>>& bare);
    juce::String notAParam(const OrganismModel& cm, const juce::String& asked);
    juce::String cordRefusal(const std::string& src, const std::string& dst, bool midi);

    juce::String writeNotes(const juce::var& in);
    juce::String readNotes(const juce::var& in);
    juce::String removeClips(const juce::var& in);

    juce::String presetsTool(const juce::var& in);
    juce::String loadPresetTool(const juce::var& in);

    bool hasStepGrid(const std::string& node);
    juce::String noStepGrid(const std::string& node);
    bool playsOwnGrid(const std::string& node) const;
    static juce::String stepGridClasses();
    bool hasMelodicGrid(const std::string& node) const;
    bool melodicGridPlays(const std::string& node) const;
    static juce::String melodicGridClasses();
    std::vector<BasslineStep> melodicSteps(const std::string& node);
    juce::String readMelodicSteps(const std::string& node);
    juce::String writeMelodicSteps(const std::string& node, const juce::var& in);
    bool hasTriggerGrid(const std::string& node) const;
    bool triggerGridPlays(const std::string& node) const;
    static juce::String triggerGridClasses();
    std::vector<ArpStep> triggerSteps(const std::string& node);
    juce::String readTriggerSteps(const std::string& node);
    juce::String writeTriggerSteps(const std::string& node, const juce::var& in);
    juce::String readSteps(const juce::var& in);
    juce::String writeSteps(const juce::var& in);
    static juce::String stepLengthClasses();
    juce::String setStepLength(const juce::var& in);
    juce::String annotate(const juce::var& in);
    juce::String saveTool(const juce::var& in);
    juce::var annotationsJson() const;

    struct MixChannel {
        std::string mixer;
        int channel = 0;
        std::string mute;
        std::string solo;
    };
    bool isStripMixer(const std::string& node) const;
    int stripCount(const std::string& node) const;
    std::optional<MixChannel> mixChannelOf(const std::string& node);
    struct MeasuredPart {
        AssistantHost::ModelChange alone;
        AssistantHost::Ports ports;
        const char* measured = "";
    };
    std::optional<MeasuredPart> partOf(const std::string& node, juce::String& error);
    std::string mixerFeedingMaster() const;
    std::string masterNode() const;
    juce::String addToMix(const std::string& node);
    juce::String addToMixTool(const juce::var& in);
    juce::String muteTool(const juce::var& in);
    juce::String soloTool(const juce::var& in);
    bool isRow(const std::string& node);

    juce::String automate(const juce::var& in);
    juce::String clearAutomation(const juce::var& in);
    juce::String switchAutomation(const juce::var& in);
    juce::String automateTempo(const juce::var& in);
    juce::String clearTempo(const juce::var& in);
    const AutomationLane* tempoLane() const;
    std::function<double(double)> secondsOfBars();

    struct SongSpan {
        double fromBar = 0.0, toBar = 0.0, bpm = 0.0, fromSeconds = 0.0, toSeconds = 0.0;
    };
    std::optional<SongSpan> songSpan(const juce::var& in, juce::String& error);
    bool rendering() const { return jobRunning_; }
    Done answeringJob(Done done);
    void startJob(std::unique_ptr<juce::Thread> job);
    void measureAsync(const ToolCall& c, Done done);
    void compareAsync(const ToolCall& c, Done done);
    void analyseAsync(const ToolCall& c, Done done);
    void transcribeAsync(const ToolCall& c, Done done);
    std::unique_ptr<juce::Thread> measuring_;
    bool jobRunning_ = false;

    juce::String getTool(const juce::var& in);
    juce::String actionsTool(const juce::var& in);
    juce::String runActionTool(const juce::var& in);
    juce::String commandsTool();
    void runCommandAsync(const ToolCall& c, Done done);
    std::optional<integrations::CommandTarget> commandTarget(const integrations::ClientCommand& c, const std::string& box,
                                                             juce::String& error);
    static juce::var actionNames(const std::string& cls);
    void hearAsync(const ToolCall& c, Done done);
    void makeSoundAsync(const ToolCall& c, Done done);
    void lookAsync(const ToolCall& c, Done done);

    void measurePeaksAsync(std::function<void(const std::map<std::string, float>&)> done);
    void levelsAsync(Done done);
    juce::String levelsJson(const std::map<std::string, float>& peaksIn);
    juce::String spectrumJsonFromCapture(double sr);
    void transportAsync(const ToolCall& c, Done done);
    void spectrumAsync(Done done);

    struct AutomixStage {
        juce::Array<juce::var> moved;
        juce::StringArray skipped;
        std::string anchor;
        std::string master;
        juce::String error;
    };

    void automixAsync(Done done);
    static void paramRange(const std::string& cls, const juce::String& param, double& mn, double& mx);
    void applyMove(const std::string& node, const juce::String& param, double from, double to, juce::Array<juce::var>& moved);
    AutomixStage automixStage(const std::map<std::string, float>& peaksIn);
    juce::String automixFinish(AutomixStage st, const std::map<std::string, float>& peaks);

    AssistantHost& host_;
    FolderAsk folderAsk_;
    int folderAnswerWithinMs_ = FolderAsk::kAnswerWithinMs;
    std::shared_ptr<bool> alive_ = std::make_shared<bool>(true);
    std::vector<std::unique_ptr<Ticker>> tickers_;
    bool capturing_ = false;
    bool edited_ = false;
    bool forAiClient_ = false;
    std::string picture_;
};

}
