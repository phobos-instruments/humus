// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/integrations/GetDesk.h"

#include <chrono>
#include <thread>
#include <utility>

#include "core/app/AppPaths.h"
#include "core/integrations/Recipe.h"
#include "core/integrations/ServiceRegistry.h"
#include "gui/app/CardDesk.h"
#include "gui/app/NoticeCard.h"
#include "gui/common/Localisation.h"
#include "gui/host/BrickHost.h"
#include "gui/host/HostScheduler.h"
#include "gui/host/PropertiesHost.h"
#include "gui/integrations/GetJob.h"
#include "gui/integrations/MakeJob.h"

namespace hum::integrations {

namespace {

constexpr int kShortLink = 48;
constexpr int kWaitStepMs = 10;

juce::String shortLink(const std::string& link) {
    auto s = juce::String(link).fromFirstOccurrenceOf("://", false, false);
    if (s.startsWith("www.")) s = s.substring(4);
    return s.length() > kShortLink ? s.substring(0, kShortLink) + "..." : s;
}

juce::String failureText(Failure failure, const std::string& provider, const std::string& link) {
    const TrArgs args{{"provider", juce::String(provider)}, {"link", shortLink(link)}};
    switch (failure) {
        case Failure::BadLink: return tr("get.bad-link", "{link} is not a web link", args);
        case Failure::NoProgram:
            return tr("get.no-program", "{provider} cannot find its program. Choose it in Settings, Integrations", args);
        case Failure::DidNotStart: return tr("get.did-not-start", "{provider} did not start", args);
        case Failure::TimedOut: return tr("get.timed-out", "{provider} took too long, so it was stopped", args);
        case Failure::TooMuchOutput: return tr("get.too-much", "{provider} said too much, so it was stopped", args);
        case Failure::NoResult: return tr("get.no-file", "{provider} finished, but no file came back", args);
        case Failure::OutsideFolder:
            return tr("get.outside", "{provider} put the file somewhere else, so Humus left it alone", args);
        default: return tr("get.failed", "{provider} could not get {link}", args);
    }
}

juce::File keepBeside(const juce::File& file, const juce::File& folder) {
    auto dest = folder.getChildFile(file.getFileName());
    if (dest.exists()) dest = dest.getNonexistentSibling();
    return file.moveFileTo(dest) ? dest : juce::File();
}

}

struct GetDesk::Job {
    int id = 0;
    FileTarget target;
    std::string document;
    std::string link;
    juce::File staging;
    std::unique_ptr<GetJob> run;
    juce::Component::SafePointer<NoticeCard> card;
};

GetDesk::GetDesk(BrickHost& host, const PropertiesHost& cards, HostScheduler& scheduler)
    : host_(host), cards_(cards), scheduler_(scheduler) {}

GetDesk::~GetDesk() {
    *alive_ = false;
    stopMaking();
    for (auto& job : jobs_) {
        job->run.reset();
        job->staging.deleteRecursively();
    }
}

juce::File GetDesk::landingFolder(const std::string& integration) {
    return userDownloadsDir().getChildFile(juce::String(integration));
}

bool GetDesk::canGet(Want want) const { return ServiceRegistry::instance().has(Service::Get, want); }

bool GetDesk::get(const std::string& link, Want want, const FileTarget& target) {
    const auto provider = ServiceRegistry::instance().active(Service::Get, want);
    if (provider == nullptr) return false;
    const auto info = provider->info();
    if (!linkAcceptable(link)) {
        tell(failureText(Failure::BadLink, info.name, link), {});
        return false;
    }
    auto job = std::make_unique<Job>();
    job->id = nextId_++;
    job->target = target;
    job->document = host_.documentPath();
    job->link = link;
    job->staging = landingFolder(info.integration).getChildFile(".getting-" + juce::Uuid().toString());
    job->run = std::make_unique<GetJob>(provider, GetRequest{link, want, pathOf(job->staging)});
    auto card = std::make_unique<NoticeCard>(
        tr("get.getting", "Getting {link} with {provider}",
           {{"link", shortLink(link)}, {"provider", juce::String(info.name)}}),
        NoticeCard::Kind::Sticky);
    card->setProgress(-1.0f);
    card->setAction(tr("get.stop", "Stop"), [this, alive = alive_, id = job->id] {
        if (!*alive) return;
        for (auto& j : jobs_)
            if (j->id == id) j->run->stop();
    });
    job->card = card.get();
    cards::present(cards_, std::move(card));
    jobs_.push_back(std::move(job));
    if (repeat_ == nullptr) repeat_ = scheduler_.repeat(kPollMs, [this] { poll(); });
    return true;
}

void GetDesk::poll() {
    for (auto it = jobs_.begin(); it != jobs_.end();) {
        auto& job = **it;
        if (auto* card = job.card.getComponent()) card->setProgress((float) job.run->fraction());
        if (!job.run->finished()) {
            ++it;
            continue;
        }
        land(job);
        if (auto* card = job.card.getComponent()) card->dismiss();
        job.staging.deleteRecursively();
        it = jobs_.erase(it);
    }
    if (jobs_.empty() && repeat_ != nullptr)
        scheduler_.post([this, alive = alive_] {
            if (*alive && jobs_.empty()) repeat_.reset();
        });
}

void GetDesk::land(Job& job) {
    const auto& result = job.run->result();
    const auto& provider = job.run->provider().name;
    if (result.failure == Failure::Stopped) return;
    if (!result.ok()) {
        tell(failureText(result.failure, provider, job.link), result.detail);
        return;
    }
    const auto file = keepBeside(fileAt(result.file), job.staging.getParentDirectory());
    if (file == juce::File()) {
        tell(failureText(Failure::NoResult, provider, job.link), result.file);
        return;
    }
    if (host_.documentPath() != job.document || host_.model().byName(job.target.organism) == nullptr) {
        tell(tr("get.box-gone", "Got {file}, but its box is gone, so it waits in Downloads",
                {{"file", file.getFileName()}}),
             pathOf(file));
        return;
    }
    host_.pushUndo();
    host_.setParamText(job.target.organism, job.target.param, pathOf(file));
}

void GetDesk::tell(const juce::String& text, const std::string& details) {
    told_ = text + "\n" + juce::String(details);
    auto card = std::make_unique<NoticeCard>(text, NoticeCard::Kind::Sticky, juce::String(details));
    card->offerCopy(!details.empty());
    cards::present(cards_, std::move(card));
}

void GetDesk::stopAll() {
    stopMaking();
    for (auto& job : jobs_) job->run->stop();
}

void GetDesk::waitForAll() {
    for (;;) {
        bool busy = false;
        for (const auto& job : jobs_) busy = busy || !job->run->finished();
        if (!busy) break;
        std::this_thread::sleep_for(std::chrono::milliseconds(kWaitStepMs));
    }
    poll();
}

}
