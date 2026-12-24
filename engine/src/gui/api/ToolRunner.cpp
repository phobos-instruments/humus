// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/api/ToolRunner.h"

#include "core/assistant/ClassHints.h"
#include "core/packs/Categories.h"

#include "core/plugins/PluginHost.h"
#include "gui/integrations/CommandCalls.h"
#include "gui/patcher/OrganismBlurb.h"

namespace hum {

void ToolRunner::Ticker::start(int intervalMs, int ticks, std::function<void()> onTick,
                               std::function<void()> onDone) {
    left_ = ticks;
    onTick_ = std::move(onTick);
    onDone_ = std::move(onDone);
    startTimer(intervalMs);
}

void ToolRunner::Ticker::timerCallback() {
    if (onTick_) onTick_();
    if (--left_ > 0) return;
    stopTimer();
    finished_ = true;
    auto done = std::move(onDone_);
    onDone_ = nullptr;
    onTick_ = nullptr;
    if (done) done();
}

ToolRunner::ToolRunner(AssistantHost& host) : host_(host) {}

ToolRunner::~ToolRunner() {
    *alive_ = false;
    if (measuring_) measuring_->stopThread(kStopRenderMs);
}

ToolRunner::Done ToolRunner::answeringJob(Done done) {
    return [this, done = std::move(done)](juce::String answer) {
        jobRunning_ = false;
        done(std::move(answer));
    };
}

void ToolRunner::startJob(std::unique_ptr<juce::Thread> job) {
    if (measuring_) measuring_->stopThread(kStopRenderMs);
    measuring_ = std::move(job);
    jobRunning_ = true;
    measuring_->startThread();
}

void ToolRunner::abandonJob() {
    if (measuring_ != nullptr && jobRunning_) measuring_->signalThreadShouldExit();
    if (auto* calls = host_.commandCalls()) calls->stopClientRuns();
}

void ToolRunner::startTicker(int intervalMs, int ticks, std::function<void()> onTick,
                             std::function<void()> onDone) {
    tickers_.erase(std::remove_if(tickers_.begin(), tickers_.end(),
                                  [](const auto& t) { return t->finished(); }),
                   tickers_.end());
    tickers_.push_back(std::make_unique<Ticker>());
    tickers_.back()->start(intervalMs, ticks, std::move(onTick), std::move(onDone));
}

void ToolRunner::run(const ToolCall& c, Done done) {
    const auto* b = binding(c.name);
    if (b == nullptr) {
        done("error: unknown tool");
        return;
    }
    if (b->later != nullptr) {
        b->later(*this, c, std::move(done));
        return;
    }
    done(b->now(*this, c));
}

void ToolRunner::levelsAsync(Done done) {
    if (!host_.isPlaying()) { done(kNotPlaying); return; }
    measurePeaksAsync([this, done](const std::map<std::string, float>& peaks) { done(levelsJson(peaks)); });
}

void ToolRunner::transportAsync(const ToolCall& c, Done done) {
    const auto action = c.input["action"].toString();
    if (action == "stop") { host_.stop(); done("stop ok"); return; }
    if (action == "play") host_.play();
    else if (action == "play_from_start") host_.playFromStart();
    else { done("error: unknown action"); return; }
    const double from = host_.positionBeats();
    startTicker(kClockCheckMs, 1, {}, [this, done, action, from] {
        if (!host_.isPlaying() || host_.positionBeats() != from) { done(action + " ok"); return; }
        done("error: the transport is on, but the clock has not moved in " + juce::String(kClockCheckMs)
             + " ms, so no audio is running. Ask the person to check the output device in Settings > Audio "
               "and play again. Until it moves, levels and spectrum hear nothing; measure and compare render "
               "offline and still work.");
    });
}

void ToolRunner::spectrumAsync(Done done) {
    if (!host_.isPlaying()) { done(kNotPlaying); return; }
    if (capturing_) { done("error: busy - a spectrum is already listening, try again in a moment"); return; }
    const double sr = host_.sampleRate();
    if (!host_.armNodeCapture((int) (sr * 0.7))) { done("error: no live audio engine"); return; }
    capturing_ = true;
    startTicker(kSpectrumWaitMs, 1, {}, [this, done, sr] {
        host_.disarmNodeCapture();
        capturing_ = false;
        done(spectrumJsonFromCapture(sr));
    });
}

void ToolRunner::automixAsync(Done done) {
    if (!host_.isPlaying()) { done(kNotPlaying); return; }
    measurePeaksAsync([this, done](const std::map<std::string, float>& first) {
        auto staged = std::make_shared<AutomixStage>(automixStage(first));
        if (staged->error.isNotEmpty()) { done(staged->error); return; }
        measurePeaksAsync([this, done, staged](const std::map<std::string, float>& second) {
            done(automixFinish(*staged, second));
        });
    });
}

juce::String ToolRunner::unknownNode(const juce::var& n) const {
    const auto& organisms = host_.model().organisms;
    juce::StringArray there;
    for (const auto& cm : organisms) there.add(juce::String(cm.name));
    return "error: no node named '" + n.toString() + "'"
           + (there.isEmpty()               ? juce::String(" - the patch is empty")
              : there.size() > kNamesListed ? juce::String(" (see list_patch)")
                                            : " - the patch has: " + there.joinIntoString(", "));
}

juce::String ToolRunner::unknownPod(const std::string& pod) const {
    juce::StringArray there;
    for (const auto& scope : pods::allScopes(host_.model())) there.add(juce::String(scope));
    there.removeEmptyStrings();
    return "error: no pod named '" + juce::String(pod) + "' - "
           + (there.isEmpty() ? juce::String("this patch has no pods, so leave pod out") : "the pods are: " + there.joinIntoString(", "));
}

std::string ToolRunner::resolveClass(const std::string& cls) {
    if (PluginHost::instance().isPluginClass(cls)) return PluginHost::instance().descriptionFor(cls) ? cls : std::string();
    std::string ci;
    for (const auto& n : Registry::instance().classNames()) {
        if (n == cls) return n;
        if (ci.empty() && juce::String(n).equalsIgnoreCase(juce::String(cls))) ci = n;
    }
    return ci;
}

namespace {

std::vector<classhints::Known> knownClasses(bool english) {
    std::vector<classhints::Known> known;
    for (const auto& n : Registry::instance().classNames())
        if (PackRegistry::instance().isClassEnabled(n) && !categoryOf(n).empty())
            known.push_back({n, english ? englishOrganismBlurb(n) : organismBlurb(n).toStdString()});
    return known;
}

}

juce::StringArray ToolRunner::boxesFor(const std::string& request) {
    juce::StringArray out;
    for (const auto& k : classhints::named(request, knownClasses(true), kClassesHinted)) {
        auto about = juce::String(k.about);
        if (about.length() > kBlurbMaxChars) about = about.substring(0, kBlurbMaxChars).upToLastOccurrenceOf(" ", false, false) + "...";
        out.add(juce::String(k.name) + (about.isEmpty() ? juce::String() : " (" + about + ")"));
    }
    return out;
}

juce::String ToolRunner::unknownClass(const std::string& cls) {
    const auto known = knownClasses(false);
    juce::StringArray close;
    for (const auto& k : classhints::closest(cls, known, kClassesHinted))
        close.add(juce::String(k.name) + (k.about.empty() ? juce::String() : " (" + juce::String(k.about) + ")"));
    return "error: unknown class '" + juce::String(cls) + "'"
           + (close.isEmpty() ? juce::String(" - nothing is like it: pick one from list_classes by what it says it is")
                              : " - closest classes: " + close.joinIntoString("; "));
}

}
