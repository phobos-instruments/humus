// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/integrations/BuiltInSound.h"

#include <algorithm>
#include <utility>

#include "core/app/AppPaths.h"
#include "core/integrations/ServiceRegistry.h"
#include "gui/common/Localisation.h"
#include "hum/dsp/DspMath.h"
#include "io/WavWriter.h"

namespace hum::integrations {

namespace {

juce::String legalName(const std::string& name) {
    return juce::File::createLegalFileName(juce::String(name)).replaceCharacter(' ', '-');
}

class SampleLab final : public Provider {
public:
    ProviderInfo info() const override { return {kBuiltInSound, "Sample Lab", true}; }
    bool provides(Service service, Want) const override { return service == Service::TextToSound; }
    std::vector<Service> leansOn() const override { return {Service::TextToText}; }
    std::vector<std::string> hints(Service service) const override {
        if (service != Service::TextToSound) return {};
        return {kHintCount};
    }

    StopAsk ask(const Ask& ask, AskProgress progress, AskDone done) const override {
        if (ask.service != Service::TextToSound) {
            if (done) done(failedAnswer(Failure::NotOffered));
            return {};
        }
        Ask words;
        words.service = Service::TextToText;
        words.text = recipeAsk(ask.text, ask.hints);
        words.hints = json::Value::fromMembers({{kHintInstructions, json::Value::fromString(recipeSystemPrompt().toStdString())}});
        const auto folder = ask.folder.empty() ? samplesFolder() : fileAt(ask.folder);
        return ServiceRegistry::instance().ask(words, std::move(progress), [done, folder](Answer written) {
            if (done == nullptr) return;
            if (!written.ok()) {
                done(std::move(written));
                return;
            }
            const auto recipes = parseRecipes(juce::String(written.text));
            Answer made;
            made.files = renderRecipes(recipes, folder);
            if (made.files.empty())
                made = failedAnswer(Failure::NoResult,
                                    tr("sample-lab.the-reply-contained-no-usable", "The reply contained no usable sounds.").toStdString());
            done(std::move(made));
        });
    }

    void check(Service, StateDone done) const override {
        if (done == nullptr) return;
        const auto writer = ServiceRegistry::instance().answering(Service::TextToText);
        if (writer == nullptr) {
            done({Readiness::Off, tr("integrations.state-nothing-writes", "nothing writes text").toStdString()});
            return;
        }
        writer->check(Service::TextToText, std::move(done));
    }
};

}

juce::File samplesFolder() {
    auto dir = userLibraryRoot().getChildFile("Library").getChildFile("Samples");
    dir.createDirectory();
    return dir;
}

std::vector<std::string> renderRecipes(const std::vector<Recipe>& recipes, const juce::File& folder) {
    folder.createDirectory();
    const auto stamp = juce::Time::getCurrentTime().formatted("%H%M%S");
    std::vector<std::string> paths;
    for (size_t i = 0; i < recipes.size(); ++i) {
        const auto mono = renderRecipe(recipes[i], kDefaultSampleRate);
        const auto name = legalName(recipes[i].name) + "-" + stamp + "-" + juce::String((int) i + 1) + ".wav";
        const auto path = pathOf(folder.getChildFile(name));
        if (writeWav(path, {mono}, kDefaultSampleRate)) paths.push_back(path);
    }
    return paths;
}

std::string recipeAsk(const std::string& words, const json::Value& hints) {
    if (!hints[kHintCount].isNumber()) return words;
    const int count = std::clamp(hints[kHintCount].integer(), 1, kMostRecipes);
    return words + "\n\nDesign exactly " + std::to_string(count) + (count == 1 ? " sound." : " sounds.");
}

std::shared_ptr<const Provider> builtInSound() {
    static const std::shared_ptr<const Provider> made = [] {
        std::shared_ptr<const Provider> p = std::make_shared<SampleLab>();
        ServiceRegistry::instance().add(p);
        return p;
    }();
    return made;
}

}
