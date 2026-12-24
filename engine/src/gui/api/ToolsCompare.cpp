// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/api/ToolRunner.h"

#include <cmath>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <utility>

#include "core/app/AppPaths.h"
#include "core/match/MatchPlan.h"
#include "core/match/StereoAudio.h"
#include "gui/api/CompareReport.h"
#include "gui/api/ToolInput.h"
#include "gui/match/ReferenceFile.h"

namespace hum {

namespace {

using match::MixFingerprint;
using toolinput::fileName;
using toolinput::number;
using toolinput::object;
using toolinput::rounded;
using toolinput::wrong;

constexpr double kMsPerSecond = 1000.0;
constexpr double kTenth = 10.0;

double tenth(double v) { return std::round(v * kTenth) / kTenth; }

struct Heard {
    juce::String error;
    std::optional<MixFingerprint> file, song;
    double fileSeconds = 0.0;
    double tookSeconds = 0.0;
};

class ListenJob : public juce::Thread {
public:
    using Finished = std::function<void(Heard)>;

    ListenJob(std::string path, double fileFrom, double fileTo, AssistantHost::OfflineRender render, double songFrom,
              double songTo, double sampleRate, Finished finished)
        : juce::Thread("compare-sound"), path_(std::move(path)), fileFrom_(fileFrom), fileTo_(fileTo),
          render_(std::move(render)), songFrom_(songFrom), songTo_(songTo), sampleRate_(sampleRate),
          finished_(std::move(finished)) {}

    void run() override {
        const auto started = juce::Time::getMillisecondCounterHiRes();
        Heard heard;
        if (const auto audio = match::readReference(path_, [this] { return threadShouldExit(); })) {
            heard.file = match::fingerprintOfSpan(*audio, fileFrom_, fileTo_);
            heard.fileSeconds = audio->seconds();
        } else {
            heard.error = "could not read the sound file - is it a sound, and under 10 minutes?";
        }
        if (heard.file && render_) {
            match::StereoAudio song;
            song.sampleRate = sampleRate_;
            std::string why;
            const bool made = render_(songFrom_, songTo_, [this, &song](const float* const* in, int channels, int n) {
                if (threadShouldExit()) return false;
                song.append(in, channels, n);
                return true;
            }, why);
            if (made && song.frames() > 0) heard.song = match::fingerprintOf(song.left.data(), song.right.data(), song.frames(), sampleRate_);
            else heard.error = "the render stopped - " + juce::String(why);
        }
        heard.tookSeconds = (juce::Time::getMillisecondCounterHiRes() - started) / kMsPerSecond;
        finished_(std::move(heard));
    }

private:
    std::string path_;
    double fileFrom_, fileTo_;
    AssistantHost::OfflineRender render_;
    double songFrom_, songTo_, sampleRate_;
    Finished finished_;
};

}

void ToolRunner::analyseAsync(const ToolCall& c, Done done) {
    if (rendering()) { done("error: busy - a render is still running, try again when it answers"); return; }
    done = answeringJob(std::move(done));
    juce::String error;
    const auto path = toolinput::soundFile(c.input, "file", sharedPlaces(), error);
    if (!path) { done(error); return; }
    const double from = number(c.input, "from").value_or(0.0), to = number(c.input, "to").value_or(0.0);
    auto finished = [done, name = fileName(*path), from, to, alive = alive_](Heard heard) {
        juce::MessageManager::callAsync([=] {
            if (!*alive) return;
            if (!heard.file) { done("error: " + heard.error); return; }
            auto sound = comparereport::soundJson(*heard.file);
            auto* o = sound.getDynamicObject();
            o->setProperty("file", name);
            o->setProperty("seconds_of_file", tenth(heard.fileSeconds));
            if (to > from) o->setProperty("heard_seconds", juce::Array<juce::var>{rounded(from), rounded(to)});
            o->setProperty("legend", "loudness in LUFS and LU, peak and crest (peak over average) in dB; width_db is the "
                                     "sides against the middle, -150 for mono, low_width_db the same below 120 Hz; "
                                     "tone_db is each octave around the level of 250 Hz to 4 kHz. Tempo and key: call hear.");
            done(toolinput::jsonText(sound));
        });
    };
    startJob(std::make_unique<ListenJob>(*path, from, to, AssistantHost::OfflineRender{}, 0.0, 0.0, 0.0, std::move(finished)));
}

void ToolRunner::compareAsync(const ToolCall& c, Done done) {
    if (rendering()) { done("error: busy - a render is still running, try again when it answers"); return; }
    done = answeringJob(std::move(done));
    const auto& in = c.input;
    juce::String error;
    const auto path = toolinput::soundFile(in, "reference", sharedPlaces(), error);
    if (!path) { done(error); return; }
    const auto span = songSpan(in, error);
    if (!span) { done(error); return; }
    if (span->toSeconds - span->fromSeconds > match::kLongestReferenceSeconds) {
        done("error: compare renders at most 10 minutes of song - give from_bar and bars");
        return;
    }
    match::MatchOptions options;
    options.ceilingLufs = number(in, "ceiling_lufs").value_or(options.ceilingLufs);
    std::string why;
    auto render = host_.openOfflineRender(why);
    if (!render) { done("error: could not render the patch - " + juce::String(why)); return; }
    const double from = number(in, "reference_from").value_or(0.0), to = number(in, "reference_to").value_or(0.0);
    auto finished = [done, name = fileName(*path), song = *span, options, alive = alive_](Heard heard) {
        juce::MessageManager::callAsync([=] {
            if (!*alive) return;
            if (!heard.file || !heard.song) { done("error: " + heard.error); return; }
            const auto plan = match::planMatch(*heard.file, *heard.song, options);
            auto answer = comparereport::differencesJson(*heard.file, *heard.song, plan);
            auto* o = answer.getDynamicObject();
            o->setProperty("reference", name);
            o->setProperty("song", object({{"from_bar", rounded(song.fromBar)}, {"bars", rounded(song.toBar - song.fromBar)},
                                           {"tempo", song.bpm}, {"rendered_in_seconds", tenth(heard.tookSeconds)}}));
            o->setProperty("biggest", comparereport::biggest(*heard.file, *heard.song, plan));
            o->setProperty("starting_point", comparereport::startingPointJson(plan));
            o->setProperty("legend", "reference against the master of the song; tone_gap_db is reference minus mix per "
                                     "octave with the loudness difference taken out, so + means the mix needs more there; "
                                     "starting_point is a fitted master chain (EQ, compressor, limiter toward the "
                                     "reference's loudness but no louder than ceiling_lufs, width), a place to start, not "
                                     "a verdict: fix a difference where it comes from, on the part or bus that makes it");
            done(toolinput::jsonText(answer));
        });
    };
    startJob(std::make_unique<ListenJob>(*path, from, to, std::move(render), span->fromSeconds, span->toSeconds,
                                         host_.sampleRate(), std::move(finished)));
}

}
