// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <cstddef>
#include <functional>
#include <memory>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include <juce_core/juce_core.h>

#include "core/assistant/AssistantProtocol.h"
#include "core/assistant/Skill.h"
#include "core/assistant/ToolRegistry.h"
#include "core/assistant/TurnOutcome.h"
#include "gui/assistant/AiClient.h"
#include "gui/api/ToolRunner.h"
#include "gui/host/AssistantHost.h"
#include "gui/common/Localisation.h"

namespace hum {

namespace integrations {
class ChatProvider;
}

class AssistantEngine {
public:
    explicit AssistantEngine(AssistantHost& host);
    ~AssistantEngine();

    std::function<void(const juce::String& role, const juce::String& text)> onLine;
    std::function<void(bool)> onBusy;
    std::function<void()> onPatchEdited;

    bool busy() const { return busy_; }
    void resetConversation() {
        messages_ = juce::Array<juce::var>();
        made_.clear();
        turnStarts_.clear();
        lastGroups_.clear();
        outcomes_.clear();
    }

    void runToolForTest(const juce::String& name, std::function<void(juce::String)> done);

    void send(const juce::String& userText);

    void stop();

private:
    static constexpr int kMaxRounds = 20;
    static constexpr int kMostPlayAsks = 2;
    static constexpr std::size_t kSeveral = 2;

    void line(const juce::String& role, const juce::String& text);
    void setBusy(bool b);
    void finishTurn();
    void sayOutcome();
    void sayCannot(const juce::var& response, const std::vector<ToolCall>& calls, const ToolCall& call);
    bool lookFirst(const juce::var& response, const std::vector<ToolCall>& calls, const ToolCall& cannot);
    AiClient::ChatRequest requestFor(const integrations::ChatProvider& model) const;
    void routeTools(const harness::PatchFacts& facts);
    void loadSkills();
    bool skillReady(const harness::SkillAsk& asked);
    void chooseSkill(const std::string& name);
    const harness::Skill* loadedSkill(const ToolCall& call) const;
    static juce::String followingLine(const harness::Skill& skill);
    void addSkillGroups(const harness::Skill& skill);
    ToolCall commandCall(const ToolCall& asked, const harness::ToolEntry& entry);
    bool loadTools(const ToolCall& call, std::vector<std::pair<juce::String, juce::String>>& results);

    void continueLoop();
    void answerSilence();
    bool askedToJoin();
    void sayUnheard();
    void listenThenFinish(bool mayAsk);
    bool askedToPlay(const std::vector<ToolRunner::SilentBox>& silent);
    void saySilent(const std::vector<ToolRunner::SilentBox>& silent);
    static juce::String silenceLine(ToolRunner::Silence cause, const juce::String& boxes);

    void runToolChain(std::shared_ptr<std::vector<ToolCall>> calls, size_t i, std::shared_ptr<std::vector<std::pair<juce::String, juce::String>>> results);

    bool stopped() const { return turn_ != nullptr && turn_->cancelled(); }

    AssistantHost& host_;
    ToolRunner tools_;
    AiClient::TicketPtr turn_;
    juce::var messages_;
    int rounds_ = 0;
    bool busy_ = false;
    bool nudged_ = false;
    bool askedAgain_ = false;
    bool joinAsked_ = false;
    bool lookedFirst_ = false;
    bool composing_ = false;
    int playAsks_ = 0;
    juce::String request_;
    juce::String lastSilent_;
    std::set<std::string> before_;
    std::set<std::string> made_;
    std::vector<std::size_t> turnStarts_;
    std::vector<std::string> outcomes_;
    std::vector<harness::Step> steps_;
    harness::ToolRegistry registry_;
    harness::SkillCatalogue skills_;
    std::string skill_;
    std::set<std::string> groups_;
    std::vector<std::string> lastGroups_;
    std::shared_ptr<bool> alive_ = std::make_shared<bool>(true);
};

}
