// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <algorithm>
#include <functional>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include <juce_gui_basics/juce_gui_basics.h>

#include "core/app/AppPaths.h"
#include "core/assistant/RecipeSynth.h"
#include "core/json/Json.h"
#include "core/midi/MidiFormat.h"
#include "core/packs/Roles.h"
#include "io/PatchDocument.h"
#include "gui/app/TimedCard.h"
#include "core/integrations/ServiceRegistry.h"
#include "gui/integrations/AnswerText.h"
#include "gui/integrations/BuiltInSound.h"
#include "gui/common/Localisation.h"
#include "gui/host/AssistantHost.h"
#include "gui/style/LookAndFeel.h"
#include "io/WavWriter.h"

#include "hum/dsp/DspMath.h"

namespace hum {

namespace samplelab {

struct Landing {
    bool ok = false;
    juce::String message;
};

inline constexpr double kCleanBits = 24.0;
inline constexpr double kCleanRateKhz = 48.0;
inline constexpr int kSamplerSlots = 8;
inline constexpr int kFirstKey = kMiddleC;
inline constexpr int kKitSize = 4;
inline constexpr int kCounts[] = {1, 2, 4, 8};

struct Target {
    std::string sampler;
    bool track = false;
};

struct Order {
    Target onto;
    int count = kKitSize;
};

inline std::vector<int> emptySlots(AssistantHost& host, const std::string& sampler) {
    std::vector<int> out;
    for (int slot = 1; slot <= kSamplerSlots; ++slot)
        if (host.liveParamText(sampler, "File" + std::to_string(slot)).empty()) out.push_back(slot);
    return out;
}

inline Landing landSamples(AssistantHost& host, const std::string& targetSampler, const std::vector<juce::String>& paths) {
    if (paths.empty())
        return {false, tr("sample-lab.could-not-write-the-sample", "Could not write the sample files.")};
    host.pushUndo();
    std::string sampler = targetSampler;
    const bool exists = !sampler.empty() && host.model().byName(sampler) != nullptr;
    auto slots = exists ? emptySlots(host, sampler) : std::vector<int>{};
    if (slots.size() < paths.size()) {
        sampler = host.addOrganism(classWithRole(role::kSampleKit), {160, 160});
        host.setParam(sampler, "Bits", kCleanBits);
        host.setParam(sampler, "Rate", kCleanRateKhz);
        slots = emptySlots(host, sampler);
    }
    host.setParam(sampler, "Mode", 1.0);
    const auto count = std::min(paths.size(), slots.size());
    for (size_t i = 0; i < count; ++i) {
        const auto zone = std::to_string(slots[i]);
        host.setParamText(sampler, "File" + zone, paths[i].toStdString());
        host.setParam(sampler, "Root" + zone, (double) (kFirstKey + slots[i] - 1));
    }
    const auto key = juce::String(noteName(kFirstKey + (slots.empty() ? 0 : slots.front() - 1)));
    return {true, trn("sample-lab.landed-from", "{n} sound on '{sampler}'. {key} plays it. Undo takes it back.",
                      "{n} sounds on '{sampler}'. Keys from {key} up play them. Undo takes them back.", (long long) count,
                      {{"sampler", juce::String(sampler)}, {"key", key}})};
}

inline Landing landOnTrack(AssistantHost& host, const std::vector<juce::String>& paths) {
    if (paths.empty())
        return {false, tr("sample-lab.could-not-write-the-sample", "Could not write the sample files.")};
    std::vector<std::string> files, names;
    for (const auto& p : paths) {
        files.push_back(p.toStdString());
        names.push_back(fileAt(p.toStdString()).getFileNameWithoutExtension().toStdString());
    }
    std::string track;
    const int placed = host.soundsToTimeline(files, names, track);
    if (placed == 0) return {false, tr("sample-lab.could-not-place", "Could not put the sounds on the timeline.")};
    return {true, trn("sample-lab.landed-on-track", "{n} sound on the new track '{track}' at the playhead's bar. Undo takes it back.",
                      "{n} sounds one after another on the new track '{track}' from the playhead's bar. Undo takes them back.",
                      (long long) placed, {{"track", juce::String(track)}})};
}

inline Landing land(AssistantHost& host, const Target& onto, const std::vector<juce::String>& paths) {
    return onto.track ? landOnTrack(host, paths) : landSamples(host, onto.sampler, paths);
}

inline Landing applyRecipes(AssistantHost& host, const Target& onto, const std::vector<Recipe>& recipes) {
    if (recipes.empty())
        return {false, tr("sample-lab.the-reply-contained-no-usable", "The reply contained no usable sounds.")};
    std::vector<juce::String> paths;
    for (const auto& p : integrations::renderRecipes(recipes, integrations::samplesFolder())) paths.push_back(juce::String(p));
    return land(host, onto, paths);
}

}

class SampleLabCard : public TimedCard, private juce::Timer {
public:
    enum class State { Designing, Done, Failed, Stopped };
    struct Maker {
        std::function<integrations::StopAsk(const integrations::Ask&, integrations::AskProgress, integrations::AskDone)> ask;
        bool honoursCount = true;
    };

    static constexpr double kDoneLingerSeconds = 10.0;

    static Maker chosenMaker() {
        auto& registry = integrations::ServiceRegistry::instance();
        const auto provider = registry.active(integrations::Service::TextToSound, integrations::Want::Any);
        const auto hints = provider == nullptr ? std::vector<std::string>{} : provider->hints(integrations::Service::TextToSound);
        return {[](const integrations::Ask& a, integrations::AskProgress p, integrations::AskDone d) {
                    return integrations::ServiceRegistry::instance().ask(a, std::move(p), std::move(d));
                },
                std::find(hints.begin(), hints.end(), integrations::kHintCount) != hints.end()};
    }

    SampleLabCard(AssistantHost& host, samplelab::Order order, juce::String prompt,
                  std::function<void()> onChanged, Maker maker = chosenMaker())
        : host_(host), order_(std::move(order)), prompt_(std::move(prompt)),
          onChanged_(std::move(onChanged)), maker_(std::move(maker)) {
        action_.onClick = [this] { state_ == State::Designing ? stop() : start(); };
        addAndMakeVisible(action_);
        setSize(kCardWidth, 112);
    }

    ~SampleLabCard() override { stopAsking(); }

    void start() {
        stopAsking();
        made_.clear();
        asked_ = 0;
        ticks_ = 0;
        enter(State::Designing, {});
        askNext();
    }

    void stop() {
        if (state_ != State::Designing) return;
        stopAsking();
        finish(State::Stopped, tr("sample-lab-card.stopped", "Stopped. Nothing was added."));
    }

    State state() const { return state_; }
    const juce::String& message() const { return message_; }
    juce::TextButton& actionButton() { return action_; }
    int askedForTest() const { return asked_; }

    void paint(juce::Graphics& g) override {
        paintBody(g, state_ != State::Failed);
        g.setColour(Palette::text);
        g.setFont(juce::FontOptions(14.0f, juce::Font::bold));
        g.drawText(tr("sample-lab-card.title", "Sample Lab"), 14, 10, titleWidth(), 20,
                   juce::Justification::centredLeft);
        g.setColour(Palette::textDim);
        g.setFont(juce::FontOptions(12.0f));
        g.drawText("\"" + prompt_ + "\"", 14, 30, getWidth() - 28, 16,
                   juce::Justification::centredLeft, true);
        if (state_ == State::Designing) {
            g.setColour(Palette::text);
            g.drawText(workingLine(), 14, 48, getWidth() - 28, 16, juce::Justification::centredLeft);
            paintWorkingBar(g, {14.0f, 67.0f, (float) getWidth() - 28.0f, 4.0f}, ticks_);
        } else {
            g.setColour(state_ == State::Done ? Palette::text : Palette::textDim);
            g.drawFittedText(message_, 14, 48, getWidth() - 28, 22,
                             juce::Justification::topLeft, 2);
        }
    }

    void layout() override {
        action_.setVisible(state_ != State::Done);
        placeButtons(buttonRow(), {&action_});
    }

private:
    juce::String workingLine() const {
        const auto seconds = juce::String(ticks_ / kTickHz);
        if (maker_.honoursCount)
            return tr("sample-lab-card.designing-for", "Making sounds... {seconds} s", {{"seconds", seconds}});
        return tr("sample-lab-card.making-one-of", "Making sound {n} of {count}... {seconds} s",
                  {{"n", juce::String(asked_)}, {"count", juce::String(order_.count)}, {"seconds", seconds}});
    }

    void askNext() {
        integrations::Ask ask;
        ask.service = integrations::Service::TextToSound;
        ask.text = prompt_.toStdString();
        ask.folder = pathOf(integrations::samplesFolder());
        ask.hints = json::Value::fromMembers({});
        if (maker_.honoursCount) ask.hints.set(integrations::kHintCount, json::Value::fromInt(order_.count));
        ++asked_;
        const int round = ++round_;
        stop_ = maker_.ask(ask, {}, [safe = juce::Component::SafePointer<SampleLabCard>(this), round](integrations::Answer a) {
            juce::MessageManager::callAsync([safe, round, a = std::move(a)] {
                if (safe != nullptr && safe->round_ == round) safe->answered(a);
            });
        });
    }

    void answered(const integrations::Answer& answer) {
        if (state_ != State::Designing) return;
        stop_ = nullptr;
        if (!answer.ok() && made_.empty()) {
            finish(State::Failed, integrations::answerProblem(integrations::Service::TextToSound, answer));
            return;
        }
        for (const auto& f : answer.files) made_.push_back(juce::String(f));
        if (answer.ok() && !maker_.honoursCount && asked_ < order_.count) {
            askNext();
            return;
        }
        land();
    }

    void land() {
        const auto landing = samplelab::land(host_, order_.onto, made_);
        if (!landing.ok) { finish(State::Failed, landing.message); return; }
        if (onChanged_) onChanged_();
        finish(State::Done, landing.message);
    }

    void stopAsking() {
        ++round_;
        if (auto stop = std::move(stop_)) stop();
        stop_ = nullptr;
    }

    void enter(State s, juce::String message) {
        keep();
        state_ = s;
        message_ = std::move(message);
        action_.setButtonText(s == State::Designing ? tr("sample-lab-card.stop", "Stop")
                                                    : tr("sample-lab-card.try-again", "Try again"));
        if (s == State::Designing) startTimerHz(kTickHz); else stopTimer();
        layout();
        repaint();
    }

    void finish(State s, juce::String message) {
        ticks_ = 0;
        enter(s, std::move(message));
        if (s == State::Done) expireIn(kDoneLingerSeconds);
    }

    void timerCallback() override {
        ++ticks_;
        repaint();
    }

    AssistantHost& host_;
    samplelab::Order order_;
    juce::String prompt_;
    std::function<void()> onChanged_;
    Maker maker_;
    integrations::StopAsk stop_;
    std::vector<juce::String> made_;
    int asked_ = 0;
    int round_ = 0;
    State state_ = State::Designing;
    juce::String message_;
    int ticks_ = 0;
    juce::TextButton action_;
};

}
