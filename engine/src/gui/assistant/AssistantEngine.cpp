// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/assistant/AssistantEngine.h"

#include <algorithm>
#include <cstddef>
#include <map>

#include "core/assistant/HistoryTrimmer.h"
#include "core/assistant/PromptAssembler.h"
#include "core/assistant/Skill.h"
#include "core/assistant/StateCard.h"
#include "gui/api/ToolInput.h"
#include "gui/assistant/TurnWords.h"
#include "gui/integrations/ChatProvider.h"

namespace hum {

AssistantEngine::AssistantEngine(AssistantHost& host)
    : host_(host), tools_(host) {
    messages_ = juce::Array<juce::var>();
    tools_.answerAiClients();
}

AssistantEngine::~AssistantEngine() {
    *alive_ = false;
    if (busy_) host_.endTransaction();
}

void AssistantEngine::runToolForTest(const juce::String& name, std::function<void(juce::String)> done) {
    ToolCall c;
    c.name = name;
    tools_.run(c, std::move(done));
}

void AssistantEngine::send(const juce::String& userText) {
    if (busy_ || userText.trim().isEmpty()) return;
    line("you", userText);
    const auto asked = harness::skillAsked(userText.trim().toStdString());
    if (asked.asked && !skillReady(asked)) return;
    turnStarts_.push_back((std::size_t) messages_.size());
    const auto facts = tools_.patchFacts();
    request_ = asked.asked ? juce::String(harness::askFor(asked)) : userText.trim();
    routeTools(facts);
    if (asked.asked) chooseSkill(asked.name);
    auto card = harness::stateCard(facts);
    if (const auto* skill = skills_.find(skill_)) {
        card = harness::withSkill(card, *skill);
        line("skill", followingLine(*skill));
    }
    messages_.append(userMessage(juce::String(harness::withCard(card, request_.toStdString()))));
    steps_.clear();
    rounds_ = 0;
    tools_.clearEdited();
    nudged_ = false;
    askedAgain_ = false;
    joinAsked_ = false;
    lookedFirst_ = false;
    composing_ = false;
    playAsks_ = 0;
    lastSilent_.clear();
    before_ = tools_.boxes();
    turn_ = std::make_shared<AiClient::Ticket>();
    setBusy(true);
    host_.beginTransaction();
    continueLoop();
}

void AssistantEngine::line(const juce::String& role, const juce::String& text) {
    if (onLine && text.isNotEmpty()) onLine(role, text);
}

void AssistantEngine::setBusy(bool b) {
    busy_ = b;
    if (onBusy) onBusy(b);
}

void AssistantEngine::stop() {
    if (!busy_) return;
    if (turn_ != nullptr) turn_->cancel();
    tools_.abandonJob();
    line("tool", tr("assistant-engine.stopped", "Stopped. Anything already changed stays changed."));
    finishTurn();
}

void AssistantEngine::sayOutcome() {
    const auto changes = harness::changesOf(steps_);
    const auto made = harness::madeOf(steps_);
    outcomes_.push_back(harness::outcomeForModel(changes, made));
    line("outcome", outcomeLine(changes, made));
}

void AssistantEngine::finishTurn() {
    sayOutcome();
    lastGroups_.assign(groups_.begin(), groups_.end());
    host_.endTransaction();
    setBusy(false);
    if (tools_.edited() && onPatchEdited) onPatchEdited();
}

void AssistantEngine::continueLoop() {
    if (stopped()) return;
    const auto model = integrations::chosenChat();
    if (model == nullptr) {
        line("error", tr("assistant-engine.nothing-answers", "Nothing that can change a patch is chosen. Pick what answers under Answered by."));
        finishTurn();
        return;
    }
    if (model->modelName().isEmpty()) {
        line("error", tr("assistant-engine.choose-model", "Choose a model under Answered by first."));
        finishTurn();
        return;
    }
    model->chat(requestFor(*model),
                       [this, alive = alive_](juce::var response, juce::String error) {
        if (!*alive || stopped()) return;
        if (error.isNotEmpty()) { line("error", error); finishTurn(); return; }
        const auto calls = extractToolCalls(response);
        if (calls.empty() && extractText(response).trim().isEmpty()) { answerSilence(); return; }
        for (const auto& c : calls)
            if (c.name == harness::kCannotDo) {
                if (!lookFirst(response, calls, c)) sayCannot(response, calls, c);
                return;
            }
        messages_.append(assistantMessage(response));
        line("assistant", extractText(response));

        if (calls.empty() || !wantsTools(response)) {
            const auto text = extractText(response);
            const bool phantomProse = !tools_.edited() && claimsEdits(text);
            if (!nudged_ && (phantomProse || looksLikePhantomEdits(text))) {
                nudged_ = true;
                line("error", phantomProse
                    ? tr("assistant-engine.reply-claims-edits",
                         "That reply claims edits, but no editing tool ran - nothing changed. "
                         "Asking the model to do it for real.")
                    : tr("assistant-engine.reply-pretended-to-edit",
                         "That reply only pretended to edit (code instead of tool calls) - "
                         "asking the model to do it for real."));
                messages_.append(userMessage(phantomProse ? editClaimNudge()
                                                          : toolNudge()));
                continueLoop();
                return;
            }
            if (askedToJoin()) return;
            sayUnheard();
            listenThenFinish(true);
            return;
        }
        if (++rounds_ > kMaxRounds) {
            line("error", tr("assistant-engine.too-many-tool-rounds", "Stopped: too many tool rounds for one request."));
            sayUnheard();
            listenThenFinish(false);
            return;
        }
        runToolChain(std::make_shared<std::vector<ToolCall>>(calls), 0,
                     std::make_shared<std::vector<std::pair<juce::String, juce::String>>>());
    }, turn_);
}

AiClient::ChatRequest AssistantEngine::requestFor(const integrations::ChatProvider& model) const {
    AiClient::ChatRequest req;
    const auto profile = model.profile();
    const auto told = harness::assemble(assistantSystemPrompt().toStdString(), registry_, groups_, profile.routedTools, &skills_);
    req.system = juce::String(told.system);
    req.tools = toolinput::asVar(told.tools);
    const auto fixed = harness::tokensOf(req.system.toStdString()) + harness::tokensOf(toolinput::fromVar(req.tools));
    harness::TrimRoom room;
    room.historyTokens = profile.historyTokens(fixed);
    req.messages = toolinput::asVar(harness::trimmedHistory(toolinput::fromVar(messages_), turnStarts_, outcomes_, room));
    return req;
}

bool AssistantEngine::askedToJoin() {
    if (joinAsked_) return false;
    const auto unheard = tools_.unheardSince(before_);
    if (unheard.isEmpty()) return false;
    joinAsked_ = true;
    line("tool", tr("assistant-engine.asking-to-join", "Not joined to {output} yet: {boxes}. Asking the model to finish.",
                    {{"output", tools_.outputName()}, {"boxes", unheard.joinIntoString(", ")}}));
    messages_.append(userMessage(unheardNudge(unheard, tools_.outputName())));
    continueLoop();
    return true;
}

void AssistantEngine::sayUnheard() {
    const auto unheard = tools_.unheardSince(before_);
    if (unheard.isEmpty()) return;
    line("error", tr("assistant-engine.not-heard", "You will not hear {boxes}: no cord leads from there to {output}.",
                     {{"output", tools_.outputName()}, {"boxes", unheard.joinIntoString(", ")}}));
}

void AssistantEngine::listenThenFinish(bool mayAsk) {
    const auto close = [this] { finishTurn(); };
    if (!tools_.edited()) {
        close();
        return;
    }
    std::set<std::string> added;
    for (const auto& name : tools_.boxes())
        if (before_.count(name) == 0) added.insert(name);
    made_.insert(added.begin(), added.end());
    tools_.silentAmong(composing_ ? made_ : added,
                       [this, alive = alive_, turn = turn_, close, mayAsk](std::vector<ToolRunner::SilentBox> silent) {
        if (!*alive || turn->cancelled()) return;
        if (mayAsk && askedToPlay(silent)) return;
        saySilent(silent);
        close();
    });
}

bool AssistantEngine::askedToPlay(const std::vector<ToolRunner::SilentBox>& silent) {
    if (silent.empty() || playAsks_ >= kMostPlayAsks || (!composing_ && silent.size() < kSeveral)) return false;
    juce::StringArray names, reasons;
    for (const auto& s : silent) {
        names.add(juce::String(s.name));
        reasons.add("- " + juce::String(s.name) + ": " + s.why);
    }
    const auto found = reasons.joinIntoString("\n");
    if (found == lastSilent_) return false;
    lastSilent_ = found;
    ++playAsks_;
    line("tool", tr("assistant-engine.asking-to-play", "Nothing to hear yet from {boxes}. Asking the model to give them something to play.",
                    {{"boxes", names.joinIntoString(", ")}}));
    messages_.append(userMessage(silentNudge(found, request_)));
    continueLoop();
    return true;
}

void AssistantEngine::saySilent(const std::vector<ToolRunner::SilentBox>& silent) {
    std::map<ToolRunner::Silence, juce::StringArray> byCause;
    for (const auto& s : silent) byCause[s.cause].add(juce::String(s.name));
    for (const auto& [cause, names] : byCause) line("error", silenceLine(cause, names.joinIntoString(", ")));
}

juce::String AssistantEngine::silenceLine(ToolRunner::Silence cause, const juce::String& boxes) {
    using S = ToolRunner::Silence;
    switch (cause) {
        case S::NoSoundFile:
            return tr("assistant-engine.silent-no-file", "No sound yet from {boxes}: no sound file is loaded.", {{"boxes", boxes}});
        case S::LanesWithoutSound:
            return tr("assistant-engine.silent-bare-lanes", "No sound yet from {boxes}: the lanes with hits have no sound file.",
                      {{"boxes", boxes}});
        case S::EmptySteps: return tr("assistant-engine.silent-no-steps", "No sound yet from {boxes}: no steps are set.", {{"boxes", boxes}});
        case S::NoNotes: return tr("assistant-engine.silent-no-notes", "No sound yet from {boxes}: no notes arrive.", {{"boxes", boxes}});
        case S::NotesGoNowhere:
            return tr("assistant-engine.silent-notes-nowhere", "No sound yet from {boxes}: its notes reach no box that makes a sound.",
                      {{"boxes", boxes}});
        case S::Other: break;
    }
    return tr("assistant-engine.no-sound-yet", "No sound yet from {boxes}: steps, notes or a sound file may be missing.",
              {{"boxes", boxes}});
}

void AssistantEngine::answerSilence() {
    if (!askedAgain_) {
        askedAgain_ = true;
        messages_.append(userMessage(silenceNudge()));
        continueLoop();
        return;
    }
    line("error", tr("assistant-engine.empty-reply",
                     "The model sent back nothing, twice. Ask again in other words, or pick a "
                     "stronger model under Answered by."));
    finishTurn();
}

void AssistantEngine::runToolChain(std::shared_ptr<std::vector<ToolCall>> calls, size_t i, std::shared_ptr<std::vector<std::pair<juce::String, juce::String>>> results) {
    if (stopped()) return;
    if (i >= calls->size()) {
        messages_.append(toolResultsMessage(*results));
        continueLoop();
        return;
    }
    const auto* entry = registry_.find((*calls)[i].name.toStdString());
    const bool command = entry != nullptr && !entry->integration.empty();
    const ToolCall c = command ? commandCall((*calls)[i], *entry) : asInApp((*calls)[i]);
    if (const auto* skill = loadedSkill(c)) line("skill", followingLine(*skill));
    else line("tool", command ? juce::String(entry->label) : progressLine(c));
    if (loadTools(c, *results)) {
        runToolChain(calls, i + 1, results);
        return;
    }
    composing_ = composing_ || composes(c);
    tools_.run(c, [this, alive = alive_, calls, i, results, id = c.id, name = c.name, input = c.input](juce::String result) {
        if (!*alive || stopped()) return;
        steps_.push_back({name.toStdString(), toolinput::fromVar(input), result.toStdString()});
        if (result.startsWith("error")) line("step-error", result);
        results->emplace_back(id, result);
        runToolChain(calls, i + 1, results);
    });
}

}
