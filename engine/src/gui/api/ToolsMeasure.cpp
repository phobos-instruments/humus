// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/api/ToolRunner.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "core/analysis/SectionMeter.h"
#include "core/assistant/SongUnits.h"
#include "hum/dsp/DspMath.h"
#include "gui/api/ToolInput.h"
#include "gui/host/AutomationLanes.h"

namespace hum {

namespace {

using namespace sectionmeter;
using toolinput::number;
using toolinput::object;
using toolinput::rounded;
using toolinput::wrong;

constexpr double kDefaultEvery = 8.0;
constexpr double kFallbackBpm = 120.0;
constexpr double kLongestSeconds = 20.0 * kSecondsPerMinute;
constexpr int kMostChannels = 8;
constexpr int kMostParts = 16;
constexpr double kMsPerSecond = 1000.0;
constexpr double kTenth = 10.0;

double tenth(double v) { return std::round(v * kTenth) / kTenth; }

struct Span {
    double fromBar = 0.0;
    double toBar = 0.0;
};

struct Pass {
    AssistantHost::OfflineRender render;
    std::unique_ptr<SectionMeter> meter;
};

class MeasureJob : public juce::Thread {
public:
    using Finished = std::function<void(bool, std::string, std::vector<std::vector<Stats>>, double)>;

    MeasureJob(std::vector<Pass> passes, double fromSeconds, double toSeconds, Finished finished)
        : juce::Thread("measure-song"), passes_(std::move(passes)), from_(fromSeconds), to_(toSeconds),
          finished_(std::move(finished)) {}

    void run() override {
        const auto started = juce::Time::getMillisecondCounterHiRes();
        std::string error;
        std::vector<std::vector<Stats>> stats;
        bool made = true;
        for (auto& pass : passes_) {
            auto& meter = *pass.meter;
            made = pass.render(from_, to_, [this, &meter](const float* const* in, int channels, int n) {
                if (threadShouldExit()) return false;
                meter.add(in, channels, n);
                return true;
            }, error);
            if (!made) break;
            stats.push_back(meter.results());
        }
        finished_(made, error, std::move(stats), (juce::Time::getMillisecondCounterHiRes() - started) / kMsPerSecond);
    }

private:
    std::vector<Pass> passes_;
    double from_, to_;
    Finished finished_;
};

juce::var statsJson(const Stats& s) {
    return object({{"peak_db", tenth(s.peakDb)}, {"rms_db", tenth(s.rmsDb)}, {"low_db", tenth(s.lowDb)},
                   {"mid_db", tenth(s.midDb)}, {"high_db", tenth(s.highDb)}, {"over_0db", (juce::int64) s.overs}});
}

Stats wholeOf(const std::vector<Stats>& parts, const std::vector<double>& weights) {
    Stats w;
    double total = 0.0, all = 0.0, low = 0.0, mid = 0.0, high = 0.0;
    const auto power = [](double db) { return std::pow(kTenth, db / kTenth); };
    for (std::size_t i = 0; i < parts.size(); ++i) {
        w.peakDb = std::max(w.peakDb, parts[i].peakDb);
        w.overs += parts[i].overs;
        total += weights[i];
        all += weights[i] * power(parts[i].rmsDb);
        low += weights[i] * power(parts[i].lowDb);
        mid += weights[i] * power(parts[i].midDb);
        high += weights[i] * power(parts[i].highDb);
    }
    const auto db = [total](double p) { return total > 0.0 && p > 0.0 ? std::max(kSilenceDb, kTenth * std::log10(p / total)) : kSilenceDb; };
    w.rmsDb = db(all);
    w.lowDb = db(low);
    w.midDb = db(mid);
    w.highDb = db(high);
    return w;
}

juce::var partJson(const std::string& name, const std::string& measured, const std::vector<Stats>& stats,
                   const std::vector<Span>& spans, const std::vector<double>& weights) {
    juce::Array<juce::var> sections;
    for (std::size_t i = 0; i < spans.size() && i < stats.size(); ++i)
        sections.add(object({{"from_bar", rounded(spans[i].fromBar)}, {"peak_db", tenth(stats[i].peakDb)},
                             {"rms_db", tenth(stats[i].rmsDb)}}));
    return object({{"name", juce::String(name)},
                   {"measured", juce::String(measured)},
                   {"whole", statsJson(wholeOf(stats, weights))},
                   {"sections", sections}});
}

}

std::optional<ToolRunner::SongSpan> ToolRunner::songSpan(const juce::var& in, juce::String& error) {
    const auto meter = host_.automation().meterMap();
    SongSpan span;
    span.fromBar = number(in, "from_bar").value_or(songunits::kFirstBar);
    if (span.fromBar < songunits::kFirstBar) {
        error = wrong("from_bar", "must be a bar from 1");
        return std::nullopt;
    }
    const auto bars = number(in, "bars");
    span.toBar = bars ? span.fromBar + *bars : songunits::barOfBeat(meter, host_.songEndBeat());
    if (span.toBar <= span.fromBar) {
        error = bars ? wrong("bars", "must be a number of bars above 0")
                     : juce::String("error: the song has no bars after bar ") + juce::String(span.fromBar) + " - give from_bar and bars";
        return std::nullopt;
    }
    span.bpm = host_.tempo() > 0.0 ? host_.tempo() : kFallbackBpm;
    const auto secondsAt = secondsOfBars();
    span.fromSeconds = secondsAt(span.fromBar);
    span.toSeconds = secondsAt(span.toBar);
    if (span.toSeconds > kLongestSeconds) {
        error = "error: a render covers at most 20 minutes of song - give a shorter span";
        return std::nullopt;
    }
    return span;
}

std::function<double(double)> ToolRunner::secondsOfBars() {
    const auto meter = host_.automation().meterMap();
    const auto* lane = tempoLane();
    if (lane == nullptr || lane->mute || lane->points.empty()) {
        const double bpm = host_.tempo() > 0.0 ? host_.tempo() : kFallbackBpm;
        return [meter, bpm](double bar) { return songunits::secondsOfBar(meter, bpm, bar); };
    }
    return [meter, points = lane->points](double bar) {
        const auto bpmAt = [&points](double beat) { return std::clamp(lanes::evalAt(points, beat, false), kMinTempoBpm, kMaxTempoBpm); };
        return songunits::secondsOfBeatAlong(bpmAt, songunits::beatOfBar(meter, bar));
    };
}

void ToolRunner::measureAsync(const ToolCall& c, Done done) {
    if (rendering()) { done("error: busy - a render is still running, try again when it answers"); return; }
    done = answeringJob(std::move(done));
    const auto& in = c.input;
    juce::String spanError;
    const auto span = songSpan(in, spanError);
    if (!span) { done(spanError); return; }
    const double fromBar = span->fromBar, toBar = span->toBar;
    std::vector<double> starts{fromBar};
    if (in.hasProperty("starts")) {
        if (!in["starts"].isArray()) { done(wrong("starts", "must be a list of bars")); return; }
        for (const auto& b : *in["starts"].getArray())
            if ((double) b > fromBar && (double) b < toBar) starts.push_back((double) b);
        std::sort(starts.begin(), starts.end());
        starts.erase(std::unique(starts.begin(), starts.end()), starts.end());
    } else {
        const double every = number(in, "every").value_or(kDefaultEvery);
        if (every <= 0.0) { done(wrong("every", "must be a number of bars above 0")); return; }
        for (double b = fromBar + every; b < toBar; b += every) starts.push_back(b);
    }
    std::vector<Span> spans;
    for (std::size_t i = 0; i < starts.size(); ++i) spans.push_back({starts[i], i + 1 < starts.size() ? starts[i + 1] : toBar});

    const double bpm = span->bpm;
    const double sr = host_.sampleRate();
    const auto secondsAt = secondsOfBars();
    const double fromSeconds = span->fromSeconds, toSeconds = span->toSeconds;
    std::vector<Section> sections;
    std::vector<double> weights;
    for (const auto& s : spans) {
        sections.push_back({(std::int64_t) (secondsAt(s.fromBar) * sr), (std::int64_t) (secondsAt(s.toBar) * sr)});
        weights.push_back(s.toBar - s.fromBar);
    }
    std::vector<std::string> names;
    if (in.hasProperty("parts")) {
        if (!in["parts"].isArray() || in["parts"].size() == 0 || in["parts"].size() > kMostParts) {
            done(wrong("parts", "must be a list of 1 to 16 box or pod names"));
            return;
        }
        for (const auto& n : *in["parts"].getArray()) names.push_back(n.toString().toStdString());
    }
    std::vector<MeasuredPart> alone;
    std::vector<std::string> howMeasured;
    for (const auto& n : names) {
        juce::String why;
        auto part = partOf(n, why);
        if (!part) { done(why); return; }
        if (part->ports.size() > (std::size_t) kMostChannels) part->ports.resize((std::size_t) kMostChannels);
        howMeasured.push_back(part->measured);
        alone.push_back(std::move(*part));
    }
    std::vector<Pass> passes;
    const auto addPass = [&](AssistantHost::OfflineRender render) {
        passes.push_back({std::move(render), std::make_unique<SectionMeter>(sr, kMostChannels, sections,
                                                                          (std::int64_t) (fromSeconds * sr))});
    };
    std::string error;
    auto render = host_.openOfflineRender(error);
    if (!render) { done("error: could not render the patch - " + juce::String(error)); return; }
    addPass(std::move(render));
    for (const auto& part : alone) {
        auto partRender = part.ports.empty() ? host_.openOfflineRenderOf(part.alone, error)
                                             : host_.openOfflineRenderAt(part.ports, error);
        if (!partRender) { done("error: could not render the patch - " + juce::String(error)); return; }
        addPass(std::move(partRender));
    }
    auto finished = [done, spans, weights, names, howMeasured, fromBar, toBar, bpm, toSeconds, fromSeconds, alive = alive_](
                        bool made, std::string why, std::vector<std::vector<Stats>> all, double took) {
        juce::MessageManager::callAsync([=] {
            if (!*alive) return;
            if (!made || all.empty()) { done("error: the render stopped - " + juce::String(why)); return; }
            const auto& stats = all.front();
            juce::Array<juce::var> parts;
            for (std::size_t i = 0; i < spans.size() && i < stats.size(); ++i) {
                auto part = statsJson(stats[i]);
                part.getDynamicObject()->setProperty("from_bar", rounded(spans[i].fromBar));
                part.getDynamicObject()->setProperty("bars", rounded(spans[i].toBar - spans[i].fromBar));
                parts.add(part);
            }
            auto answer = object({{"from_bar", rounded(fromBar)},
                                              {"bars", rounded(toBar - fromBar)},
                                              {"tempo", bpm},
                                              {"seconds_of_song", tenth(toSeconds - fromSeconds)},
                                              {"rendered_in_seconds", tenth(took)},
                                              {"whole", statsJson(wholeOf(stats, weights))},
                                              {"sections", parts},
                                              {"legend", "dB of the master below full scale: peak_db is the loudest sample "
                                                         "(0 is the levels tool's 1.0, over_0db counts samples past it), "
                                                         "rms_db the average level, low_db below 200 Hz, mid_db 200 Hz to "
                                                         "5 kHz, high_db above 5 kHz"}});
            if (!names.empty()) {
                juce::Array<juce::var> alone;
                for (std::size_t p = 0; p < names.size() && p + 1 < all.size(); ++p)
                    alone.add(partJson(names[p], howMeasured[p], all[p + 1], spans, weights));
                answer.getDynamicObject()->setProperty("parts", alone);
                answer.getDynamicObject()->setProperty("parts_note", "each part says where it was measured: a box on a mixer "
                                                                     "channel or a timeline row alone on the master, as solo "
                                                                     "would play it, any other box or a pod at its own outlets; "
                                                                     "the patch was not changed");
            }
            done(toolinput::jsonText(answer));
        });
    };
    startJob(std::make_unique<MeasureJob>(std::move(passes), fromSeconds, toSeconds, std::move(finished)));
}

}
