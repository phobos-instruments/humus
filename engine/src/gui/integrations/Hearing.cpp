// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/integrations/Hearing.h"

#include <utility>

#include "core/analysis/BeatDetector.h"
#include "core/analysis/KeyDetector.h"
#include "core/integrations/ServiceRegistry.h"
#include "gui/integrations/ProgramRunner.h"

namespace hum::integrations {

namespace {

class BuiltInHear final : public Provider {
public:
    ProviderInfo info() const override { return {kBuiltInIntegration, "Humus", true}; }
    bool provides(Service service, Want) const override { return service == Service::Hear; }

    HearResult hear(const HearRequest& request, Context&) const override {
        HearResult out;
        if (!request.sound.present()) {
            out.failure = Failure::NotOffered;
            return out;
        }
        const juce::AudioBuffer<float> view(const_cast<float* const*>(request.sound.channels),
                                            request.sound.channelCount, (int) request.sound.frames);
        if (request.beat) out.beat = detectBeat(view, request.sound.sampleRate);
        if (request.key) out.key = detectKey(view, request.sound.sampleRate);
        return out;
    }
};

class HearContext final : public Context {
public:
    explicit HearContext(std::function<bool()> stopped) : stopped_(std::move(stopped)) {}
    bool stopped() const override { return stopped_ && stopped_(); }
    void progress(double) override {}
    ProgramRun runProgram(const std::vector<std::string>& argv, double timeoutSeconds,
                          const LineSink& onLine) override {
        return runChildProgram(argv, timeoutSeconds, [this] { return stopped(); }, onLine);
    }

private:
    std::function<bool()> stopped_;
};

}

std::shared_ptr<const Provider> builtInHear() {
    static const std::shared_ptr<const Provider> made = [] {
        std::shared_ptr<const Provider> p = std::make_shared<BuiltInHear>();
        ServiceRegistry::instance().add(p);
        return p;
    }();
    return made;
}

HearResult hearSound(const juce::AudioBuffer<float>& audio, double sampleRate, const std::string& file,
                     HearWants wants, const std::function<bool()>& stopped) {
    const HearRequest request{file,
                              {audio.getArrayOfReadPointers(), audio.getNumChannels(), audio.getNumSamples(), sampleRate},
                              wants.beat,
                              wants.key};
    const auto fallback = builtInHear();
    HearContext context(stopped);
    const auto chosen = ServiceRegistry::instance().active(Service::Hear, Want::Any);
    if (chosen == nullptr || chosen == fallback || file.empty()) return fallback->hear(request, context);
    auto heard = chosen->hear(request, context);
    if (!heard.ok()) return fallback->hear(request, context);
    const bool missingBeat = wants.beat && !heard.heardBeat();
    const bool missingKey = wants.key && !heard.heardKey();
    if (!missingBeat && !missingKey) return heard;
    auto rest = request;
    rest.beat = missingBeat;
    rest.key = missingKey;
    const auto mine = fallback->hear(rest, context);
    if (missingBeat) heard.beat = mine.beat;
    if (missingKey) heard.key = mine.key;
    return heard;
}

}
