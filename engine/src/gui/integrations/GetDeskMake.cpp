// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include <algorithm>
#include <utility>

#include "core/app/AppPaths.h"
#include "core/integrations/ServiceRegistry.h"
#include "gui/app/CardDesk.h"
#include "gui/app/NoticeCard.h"
#include "gui/common/Localisation.h"
#include "gui/host/BrickHost.h"
#include "gui/host/HostScheduler.h"
#include "gui/integrations/AnswerText.h"
#include "gui/integrations/BuiltInSound.h"
#include "gui/integrations/Makers.h"
#include "gui/integrations/GetDesk.h"
#include "gui/integrations/MakeJob.h"

namespace hum::integrations {

namespace {

constexpr int kShortWords = 40;

juce::String shortWords(const std::string& words) {
    const juce::String s(words);
    return s.length() > kShortWords ? s.substring(0, kShortWords) + "..." : s;
}

}

bool GetDesk::canMakeSound() const { return ServiceRegistry::instance().offered(Service::TextToSound); }

bool GetDesk::makeSound(const std::string& words, const FileTarget& target, double seconds, OnMadeSound made) {
    const auto maker = makers::chosen(Service::TextToSound);
    const auto provider = ServiceRegistry::instance().active(Service::TextToSound, Want::Any);
    if (!maker.on || provider == nullptr || words.empty()) return false;
    auto job = std::make_unique<MakeJob>();
    const int id = nextId_++;
    job->id = id;
    job->target = target;
    job->document = host_.documentPath();
    job->made = std::move(made);
    auto card = std::make_unique<NoticeCard>(
        tr("make.making", "Making \"{words}\" with {provider}",
           {{"words", shortWords(words)}, {"provider", juce::String(maker.label())}}),
        NoticeCard::Kind::Sticky);
    card->setProgress(-1.0f);
    card->setAction(tr("get.stop", "Stop"), [this, alive = alive_, id] {
        if (!*alive) return;
        for (auto& j : makes_)
            if (j->id == id && j->stop) j->stop();
    });
    job->card = card.get();
    cards::present(cards_, std::move(card));
    auto* raw = job.get();
    makes_.push_back(std::move(job));
    Ask ask;
    ask.service = Service::TextToSound;
    ask.text = words;
    ask.folder = pathOf(samplesFolder());
    ask.hints = json::Value::fromMembers({{kHintCount, json::Value::fromInt(1)}});
    if (host_.tempo() > 0.0) ask.hints.set(kHintTempo, json::Value::fromDouble(host_.tempo()));
    if (seconds > 0.0) ask.hints.set(kHintSeconds, json::Value::fromDouble(seconds));
    auto stop = ServiceRegistry::instance().ask(
        ask,
        [this, alive = alive_, id](double fraction, const std::string&) {
            scheduler_.post([this, alive, id, fraction] {
                if (!*alive) return;
                for (auto& j : makes_)
                    if (j->id == id)
                        if (auto* c = j->card.getComponent()) c->setProgress((float) fraction);
            });
        },
        [this, alive = alive_, id](Answer answer) {
            scheduler_.post([this, alive, id, answer = std::move(answer)]() mutable {
                if (*alive) landMade(id, std::move(answer));
            });
        });
    for (auto& j : makes_)
        if (j.get() == raw) j->stop = std::move(stop);
    return true;
}

void GetDesk::landMade(int id, Answer answer) {
    const auto it = std::find_if(makes_.begin(), makes_.end(), [id](const auto& j) { return j->id == id; });
    if (it == makes_.end()) return;
    const auto job = std::move(*it);
    makes_.erase(it);
    if (auto* card = job->card.getComponent()) card->dismiss();
    MadeSound result{std::move(answer), false};
    const bool told = job->made != nullptr;
    if (result.answer.ok() && result.answer.files.empty()) result.answer = failedAnswer(Failure::NoResult);
    if (!result.answer.ok()) {
        if (!told && result.answer.failure != Failure::Stopped)
            tell(answerProblem(Service::TextToSound, result.answer), result.answer.detail);
    } else if (!job->target.organism.empty()) {
        const auto& file = result.answer.files.front();
        if (host_.documentPath() != job->document || host_.model().byName(job->target.organism) == nullptr) {
            if (!told)
                tell(tr("make.box-gone", "Made {file}, but its box is gone, so it waits in your Library",
                        {{"file", fileAt(file).getFileName()}}),
                     file);
        } else {
            host_.pushUndo();
            host_.setParamText(job->target.organism, job->target.param, file);
            result.loaded = true;
        }
    }
    if (told) job->made(result);
}

void GetDesk::stopMaking() {
    for (auto& j : makes_)
        if (j->stop) j->stop();
}

}
