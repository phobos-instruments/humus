// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/integrations/CommandDesk.h"

#include <cstdint>
#include <string>
#include <utility>
#include <vector>

#include "core/app/AppPaths.h"
#include "gui/app/CardDesk.h"
#include "gui/app/NoticeCard.h"
#include "gui/common/Localisation.h"
#include "gui/host/BrickHost.h"
#include "gui/host/PropertiesHost.h"
#include "gui/integrations/GetDesk.h"
#include "gui/integrations/IntegrationRuntime.h"
#include "gui/integrations/IntegrationsStore.h"

namespace hum::integrations {

namespace {

json::Value targetJson(const CommandTarget& t, const juce::File& folder) {
    auto v = json::Value::fromMembers({{"on", json::Value::fromString(t.on)}});
    if (!t.organism.empty()) v.set("box", json::Value::fromString(t.organism));
    if (!t.param.empty()) v.set("param", json::Value::fromString(t.param));
    if (!t.slot.empty()) v.set("slot", json::Value::fromString(t.slot));
    if (folder != juce::File()) v.set("folder", json::Value::fromString(pathOf(folder)));
    return v;
}

juce::String commandOf(const MenuEntry& e) { return juce::String(e.command.title); }
juce::String integrationOf(const MenuEntry& e) { return juce::String(e.integrationName); }

juce::File madeFile(const Outcome& o) {
    const auto named = o.structured["file"].isString() ? o.structured["file"].text()
                                                       : juce::String(o.text).trim().upToFirstOccurrenceOf("\n", false, false).toStdString();
    if (named.empty()) return {};
    const auto file = fileAt(named);
    return file.existsAsFile() ? file : juce::File();
}

std::string firstMissing(const MenuEntry& entry) {
    Installed installed;
    if (!IntegrationsStore::installed(entry.integration, installed)) return {};
    const auto missing = missingSettings(installed.manifest, IntegrationsStore::readerFor(installed.manifest));
    return missing.empty() ? std::string() : missing.front()->title;
}

juce::File keptIn(const juce::File& file, const juce::File& folder) {
    if (file.isAChildOf(folder)) return file;
    auto dest = folder.getChildFile(file.getFileName());
    if (dest.exists()) dest = dest.getNonexistentSibling();
    return file.copyFileTo(dest) ? dest : juce::File();
}

}

CommandDesk::CommandDesk(BrickHost& host, const PropertiesHost& cards, IntegrationRuntime& runtime)
    : host_(host), cards_(cards), runtime_(runtime), windows_(runtime),
      opener_([this](const std::string& integration, const juce::String& reason) { windows_.open(integration, reason); }) {}

CommandDesk::~CommandDesk() {
    *alive_ = false;
    stopAll();
}

bool CommandDesk::run(const MenuEntry& entry, const CommandTarget& target, json::Value input) {
    if (const auto missing = firstMissing(entry); !missing.empty()) {
        opener_(entry.integration, tr("command.fill-in", "Fill in {setting} to run {command}",
                                      {{"setting", juce::String(missing)}, {"command", commandOf(entry)}}));
        return false;
    }
    start(entry, target, std::move(input), nullptr);
    return true;
}

void CommandDesk::runForClient(const MenuEntry& entry, const CommandTarget& target, json::Value input, Answered answered) {
    if (const auto missing = firstMissing(entry); !missing.empty()) {
        answered({false, "it needs " + missing + ", which the person fills in under Settings > Integrations > "
                             + entry.integrationName + " > Settings...", {}, {}});
        return;
    }
    if (runningForClient(entry)) {
        answered({false, "busy: " + entry.command.title + " is already running for an AI client; wait for it to finish", {}, {}});
        return;
    }
    start(entry, target, std::move(input), std::move(answered));
}

void CommandDesk::stopClientRuns() {
    std::vector<std::int64_t> calls;
    for (const auto& [id, job] : jobs_)
        if (job.answered) calls.push_back(job.call);
    for (const auto call : calls) runtime_.cancel(call);
}

bool CommandDesk::runningForClient(const MenuEntry& entry) const {
    for (const auto& [id, job] : jobs_)
        if (job.answered && job.entry.integration == entry.integration && job.entry.command.id == entry.command.id) return true;
    return false;
}

void CommandDesk::start(const MenuEntry& entry, const CommandTarget& target, json::Value input, Answered answered) {
    const int id = nextId_++;
    Job job;
    job.entry = entry;
    job.target = target;
    job.document = host_.documentPath();
    job.answered = std::move(answered);
    if (entry.command.result == kFileResult) {
        job.folder = GetDesk::landingFolder(entry.integration);
        job.folder.createDirectory();
    }
    const auto running = job.answered
                             ? tr("command.running-for-client", "{command} with {integration}, for an AI client",
                                  {{"command", commandOf(entry)}, {"integration", integrationOf(entry)}})
                             : tr("command.running", "{command} with {integration}",
                                  {{"command", commandOf(entry)}, {"integration", integrationOf(entry)}});
    auto card = std::make_unique<NoticeCard>(running, NoticeCard::Kind::Sticky);
    card->setProgress(-1.0f);
    card->setAction(tr("command.stop", "Stop"), [this, alive = alive_, id] {
        if (!*alive) return;
        if (const auto it = jobs_.find(id); it != jobs_.end()) runtime_.cancel(it->second.call);
    });
    job.card = card.get();
    cards::present(cards_, std::move(card));
    const auto where = targetJson(target, job.folder);
    jobs_[id] = std::move(job);
    const auto call = runtime_.run(
        entry.integration, entry.command.id, std::move(input), where,
        [this, alive = alive_, id](double fraction, const std::string& message) {
            if (*alive) progressed(id, fraction, message);
        },
        [this, alive = alive_, id](Outcome o) {
            if (*alive) finish(id, std::move(o));
        });
    if (const auto it = jobs_.find(id); it != jobs_.end()) it->second.call = call;
}

void CommandDesk::progressed(int id, double fraction, const std::string& message) {
    const auto it = jobs_.find(id);
    if (it == jobs_.end()) return;
    auto* card = it->second.card.getComponent();
    if (card == nullptr) return;
    card->setProgress((float) fraction);
    if (message.empty()) return;
    const auto text = tr("command.progress", "{command} with {integration}: {message}",
                         {{"command", commandOf(it->second.entry)},
                          {"integration", integrationOf(it->second.entry)},
                          {"message", juce::String(message).substring(0, kMostProgressChars)}});
    if (text != card->text()) card->set(text, NoticeCard::Kind::Sticky);
}

juce::String CommandDesk::cardForTest() const {
    for (const auto& [id, job] : jobs_)
        if (auto* card = job.card.getComponent()) return card->text();
    return {};
}

void CommandDesk::switched(const std::string& integration, bool on) {
    IntegrationsStore::load();
    if (on) runtime_.wake(integration);
    else runtime_.stop(integration);
    windows_.news()->sendChangeMessage();
}

BuiltIn* CommandDesk::builtIn(const std::string& integration) const { return runtime_.builtIn(integration); }

void CommandDesk::removed(const std::string& integration) {
    runtime_.stop(integration);
    windows_.close(integration);
    windows_.news()->sendChangeMessage();
}

void CommandDesk::finish(int id, Outcome o) {
    const auto it = jobs_.find(id);
    if (it == jobs_.end()) return;
    const Job job = std::move(it->second);
    jobs_.erase(it);
    if (auto* card = job.card.getComponent()) card->dismiss();
    if (job.answered) {
        answer(job, o);
        return;
    }
    if (!o.ok) {
        if (o.error != kCancelledCall && o.error != kStoppedCall)
            tell(tr("command.failed", "{command} with {integration} did not finish: {reason}",
                    {{"command", commandOf(job.entry)}, {"integration", integrationOf(job.entry)}, {"reason", juce::String(o.error)}}),
                 o.error);
        return;
    }
    if (job.entry.command.result == kFileResult) land(job, o);
    else if (job.entry.command.result == kTextResult) tell(juce::String(o.text), o.text);
}

void CommandDesk::land(const Job& job, const Outcome& o) {
    const auto made = madeFile(o);
    const auto file = made != juce::File() ? keptIn(made, job.folder) : juce::File();
    if (file == juce::File()) {
        tell(tr("command.no-file", "{command} with {integration} finished, but no file came back",
                {{"command", commandOf(job.entry)}, {"integration", integrationOf(job.entry)}}),
             o.text);
        return;
    }
    if (host_.documentPath() != job.document || host_.model().byName(job.target.organism) == nullptr) {
        tell(tr("command.box-gone", "Made {file}, but its box is gone, so it waits in Downloads", {{"file", file.getFileName()}}),
             pathOf(file));
        return;
    }
    host_.pushUndo();
    host_.setParamText(job.target.organism, job.target.param, pathOf(file));
}

void CommandDesk::answer(const Job& job, const Outcome& o) {
    if (!o.ok) {
        const auto why = o.error == kCancelledCall ? std::string("the person stopped it")
                         : o.error == kStoppedCall ? std::string("the integration was switched off")
                                                   : o.error;
        job.answered({false, job.entry.command.title + " with " + job.entry.integrationName + " did not finish: " + why, {}, {}});
        return;
    }
    if (job.entry.command.result != kFileResult) {
        job.answered({true, {}, o.text, {}});
        return;
    }
    const auto made = madeFile(o);
    const auto file = made != juce::File() ? keptIn(made, job.folder) : juce::File();
    if (file == juce::File()) job.answered({false, job.entry.command.title + " finished, but no file came back", o.text, {}});
    else job.answered({true, {}, {}, pathOf(file)});
}

void CommandDesk::tell(const juce::String& text, const std::string& details) {
    told_ = text;
    auto card = std::make_unique<NoticeCard>(text, NoticeCard::Kind::Sticky, juce::String(details));
    card->offerCopy(!details.empty());
    cards::present(cards_, std::move(card));
}

void CommandDesk::stopAll() {
    std::vector<std::int64_t> calls;
    for (const auto& [id, job] : jobs_) calls.push_back(job.call);
    for (const auto call : calls) runtime_.cancel(call);
}

}
