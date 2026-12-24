// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only

#include "gui/assistant/AssistantEngine.h"

#include <string>
#include <utility>
#include <vector>

#include "core/assistant/HarnessTools.h"
#include "gui/api/ToolInput.h"
#include "gui/assistant/TurnWords.h"

namespace hum {

namespace {

const char* const kNotRun = "not run: cannot_do came in the same reply";

std::vector<std::pair<juce::String, juce::String>> answers(const std::vector<ToolCall>& calls, const ToolCall& cannot,
                                                           const juce::String& cannotAnswer) {
    std::vector<std::pair<juce::String, juce::String>> out;
    for (const auto& c : calls) out.push_back({c.id, &c == &cannot ? cannotAnswer : juce::String(kNotRun)});
    return out;
}

}

void AssistantEngine::sayCannot(const juce::var& response, const std::vector<ToolCall>& calls, const ToolCall& call) {
    const auto cannot = harness::cannotDoOf(toolinput::fromVar(call.input));
    const auto reply = cannotReply(cannot.value_or(harness::CannotDo{}));
    messages_.append(assistantMessage(response));
    messages_.append(toolResultsMessage(answers(calls, call, "told the person: " + reply)));
    messages_.append(assistantTextMessage(reply));
    line("assistant", reply);
    finishTurn();
}

bool AssistantEngine::lookFirst(const juce::var& response, const std::vector<ToolCall>& calls, const ToolCall& cannot) {
    if (lookedFirst_) return false;
    lookedFirst_ = true;
    const auto said = harness::cannotDoOf(toolinput::fromVar(cannot.input));
    if (!said || said->reason != harness::Reason::NotInHumus) return false;
    const auto boxes = ToolRunner::boxesFor(request_.toStdString());
    if (boxes.isEmpty()) return false;
    std::vector<std::string> listed;
    for (const auto& b : boxes) listed.push_back(b.toStdString());
    line("tool", tr("assistant-engine.looking-first", "Looking for a box that does it before saying no"));
    messages_.append(assistantMessage(response));
    messages_.append(toolResultsMessage(answers(calls, cannot, juce::String(harness::lookFirstNote(listed)))));
    continueLoop();
    return true;
}

}
