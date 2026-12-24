// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/api/ToolRunner.h"

#include <algorithm>
#include <cstdint>
#include <memory>

#include <juce_audio_formats/juce_audio_formats.h>

#include "core/analysis/BeatDetector.h"
#include "gui/api/ToolInput.h"
#include "gui/integrations/AnswerText.h"
#include "gui/integrations/GetMenu.h"
#include "gui/integrations/Hearing.h"
#include "gui/integrations/IntegrationSettings.h"
#include "gui/integrations/Makers.h"
#include "gui/integrations/ServiceCalls.h"

namespace hum {

namespace {

using toolinput::object;
using toolinput::rounded;

constexpr double kHeardSeconds = kBeatListenSeconds;

constexpr double kBytesPerGigabyte = 1.0e9;

juce::String makerProblem(const integrations::Maker& maker) {
    const juce::String name(maker.name);
    if (!maker.on)
        return "error: " + name + ", the maker the person chose, is switched off; they switch it on in Sample Lab "
               "(Control > AI Sample Lab) or Settings > Integrations";
    if (!maker.needsFirstDownload()) return {};
    const auto bytes = maker.chosenModel()->bytes;
    const auto size = bytes > 0 ? " (a " + juce::String(bytes / kBytesPerGigabyte, 1) + " GB download)" : juce::String();
    return "error: " + juce::String(maker.label()) + " is not on this computer yet" + size
           + "; the person downloads it in Sample Lab (Control > AI Sample Lab), or chooses a "
             "model there that is";
}

juce::String costProblem(const integrations::Maker& maker) {
    const auto payer = integrations::makers::behind(integrations::Service::TextToSound, maker);
    if (!payer.costs || integrations::IntegrationSettings::aiClientsMay(payer.id)) return {};
    const juce::String name(payer.name);
    return "error: " + name + " costs the person money each time, and they have not let AI clients use it; they allow it with "
           "'AI clients may use this' in its settings (Settings > Integrations > " + name + " > the gear), or choose another "
           "maker in Sample Lab (Control > AI Sample Lab)";
}

juce::String heardJson(const std::string& file) {
    juce::AudioFormatManager formats;
    formats.registerBasicFormats();
    std::unique_ptr<juce::AudioFormatReader> reader(formats.createReaderFor(fileAt(file)));
    if (!reader || reader->sampleRate <= 0.0 || reader->lengthInSamples <= 0)
        return "error: Humus cannot read '" + juce::String(file) + "' as sound";
    const int frames = (int) std::min<std::int64_t>(reader->lengthInSamples, (std::int64_t) (reader->sampleRate * kHeardSeconds));
    juce::AudioBuffer<float> audio((int) std::max(1u, reader->numChannels), frames);
    reader->read(&audio, 0, frames, 0, true, true);
    const auto heard = integrations::hearSound(audio, reader->sampleRate, file);
    if (!heard.ok()) return "error: " + juce::String(heard.detail.empty() ? "it could not be heard" : heard.detail);
    auto out = object({{"file", juce::String(file)}});
    auto* o = out.getDynamicObject();
    if (heard.heardBeat()) o->setProperty("bpm", rounded(heard.beat.bpm));
    if (heard.heardKey()) o->setProperty("key", juce::String(heard.key.name));
    if (!heard.heardBeat() && !heard.heardKey()) o->setProperty("note", "no steady tempo or clear key was heard");
    return toolinput::jsonText(out);
}

}

juce::String ToolRunner::getTool(const juce::var& in) {
    const auto name = toolinput::text(in, "name");
    if (host_.model().byName(name) == nullptr) return unknownNode(in["name"]);
    auto* calls = host_.serviceCalls();
    if (calls == nullptr) return juce::String("error: getting from a link is not available in this Humus");
    const auto wantText = in["want"].toString();
    const auto want = wantText == "video" ? integrations::Want::Video : integrations::Want::Sound;
    const auto offer = integrations::boxGetOffer(host_, name);
    const bool offered = want == integrations::Want::Video ? offer.video : offer.sound;
    if (!offered)
        return "error: '" + juce::String(name) + "' cannot take a " + (wantText == "video" ? "video" : "sound")
               + " from a link, or no integration that gets one is switched on (Settings > Integrations)";
    if (!calls->get(toolinput::text(in, "link"), want, offer.target))
        return juce::String("error: the link was refused - it must be an http or https link");
    return "started - '" + juce::String(name) + "' plays the file once it lands in Downloads";
}

void ToolRunner::makeSoundAsync(const ToolCall& c, Done done) {
    auto* calls = host_.serviceCalls();
    if (calls == nullptr) return done(juce::String("error: making sound is not available in this Humus"));
    if (!calls->canMakeSound())
        return done(juce::String("error: nothing makes sound yet; the person sets up a maker in Settings > Integrations"));
    const auto maker = integrations::makers::chosen(integrations::Service::TextToSound);
    if (const auto problem = makerProblem(maker); problem.isNotEmpty()) return done(problem);
    if (const auto problem = forAiClient_ ? costProblem(maker) : juce::String(); problem.isNotEmpty()) return done(problem);
    const auto words = toolinput::text(c.input, "words");
    if (words.empty()) return done(juce::String("error: say in words what sound to make"));
    const auto name = toolinput::text(c.input, "name");
    integrations::FileTarget target;
    if (!name.empty()) {
        if (host_.model().byName(name) == nullptr) return done(unknownNode(c.input["name"]));
        const auto offer = integrations::boxGetOffer(host_, name);
        if (!offer.makeSound) return done("error: '" + juce::String(name) + "' does not play a sound file");
        target = offer.target;
    }
    const double seconds = c.input["seconds"].isVoid() ? -1.0 : (double) c.input["seconds"];
    const bool started = calls->makeSound(words, target, seconds, [done, name, maker, alive = alive_](const integrations::MadeSound& made) {
        if (!*alive) return;
        const auto& answer = made.answer;
        if (answer.failure == integrations::Failure::Stopped) return done(juce::String("error: the person stopped it on its card"));
        if (!answer.ok()) return done("error: " + integrations::answerProblem(integrations::Service::TextToSound, answer));
        const juce::String box(name);
        const auto said = made.loaded ? "made it and loaded it into '" + box + "'"
                          : name.empty() ? juce::String("made it in the Library's Samples folder")
                                         : "made it, but '" + box + "' was gone by then";
        auto out = object({{"file", juce::String(answer.files.front())}, {"said", said}, {"made_by", juce::String(maker.name)}});
        if (!maker.model.empty()) out.getDynamicObject()->setProperty("model", juce::String(maker.model));
        done(toolinput::jsonText(out));
    });
    if (!started) done(juce::String("error: the sound could not be started; nothing chosen to make it is switched on"));
}

void ToolRunner::hearAsync(const ToolCall& c, Done done) {
    juce::String error;
    const auto found = toolinput::soundFile(c.input, "file", sharedPlaces(), error);
    if (!found) { done(error); return; }
    const auto file = *found;
    juce::Thread::launch([file, done, alive = alive_] {
        auto answer = heardJson(file);
        juce::MessageManager::callAsync([answer, done, alive] {
            if (*alive) done(answer);
        });
    });
}

}
