// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "core/assistant/HistoryTrimmer.h"

#include <algorithm>
#include <cstddef>

#include "core/assistant/StateCard.h"

namespace hum::harness {

namespace {

constexpr double kCharsPerToken = 3.5;
constexpr const char* kShortened = " ... (an older result, shortened)";
constexpr const char* kReminder = "(an earlier reminder from Humus)";
constexpr const char* kEarlier = "Earlier in this conversation, shortened:";

std::string cut(const std::string& text, std::size_t keep) {
    if (text.size() <= keep) return text;
    auto end = keep;
    while (end > 0 && (static_cast<unsigned char>(text[end]) & 0xC0) == 0x80) --end;
    return text.substr(0, end);
}

json::Value message(const std::string& role, json::Value content) {
    return json::Value::fromMembers({{"role", json::Value::fromString(role)}, {"content", std::move(content)}});
}

json::Value shortenedResults(const json::Value& content, std::size_t keep) {
    json::Value::Items blocks;
    for (const auto& b : content.items()) {
        if (b["type"].text() != "tool_result" || b["content"].text().size() <= keep) {
            blocks.push_back(b);
            continue;
        }
        json::Value::Members m;
        for (const auto& [k, v] : b.members()) m.emplace_back(k, k == "content" ? json::Value::fromString(cut(v.text(), keep) + kShortened) : v);
        blocks.push_back(json::Value::fromMembers(std::move(m)));
    }
    return json::Value::fromItems(std::move(blocks));
}

json::Value olderMessage(const json::Value& m, bool opensTurn, const TrimRoom& room) {
    const auto role = m["role"].text();
    const auto& content = m["content"];
    if (role != "user") return m;
    if (content.isArray()) return message(role, shortenedResults(content, room.keptResultChars));
    return message(role, json::Value::fromString(opensTurn ? withoutCard(content.text()) : kReminder));
}

struct Turn {
    std::vector<json::Value> messages;
    std::string asked;
    std::string outcome;
};

std::vector<Turn> turnsOf(const json::Value& messages, const std::vector<std::size_t>& starts, const std::vector<std::string>& outcomes) {
    std::vector<Turn> turns;
    const auto& all = messages.items();
    for (std::size_t t = 0; t < starts.size(); ++t) {
        const auto from = starts[t];
        const auto to = t + 1 < starts.size() ? starts[t + 1] : all.size();
        if (from >= all.size()) break;
        Turn turn;
        turn.messages.assign(all.begin() + (std::ptrdiff_t) from, all.begin() + (std::ptrdiff_t) std::min(to, all.size()));
        turn.asked = withoutCard(all[from]["content"].text());
        turn.outcome = t < outcomes.size() ? outcomes[t] : std::string();
        turns.push_back(std::move(turn));
    }
    return turns;
}

int tokensOfTurns(const std::vector<Turn>& turns, std::size_t from) {
    int n = 0;
    for (std::size_t t = from; t < turns.size(); ++t)
        for (const auto& m : turns[t].messages) n += tokensOf(m);
    return n;
}

std::string earlierSummary(const std::vector<Turn>& dropped, const TrimRoom& room) {
    std::string out = kEarlier;
    for (const auto& t : dropped) {
        out += "\n- The person asked: \"" + cut(t.asked, room.keptAskChars) + "\"";
        if (!t.outcome.empty()) out += " " + t.outcome;
    }
    return out + "\n\n";
}

}

int tokensOf(const std::string& text) { return (int) ((double) text.size() / kCharsPerToken) + 1; }

int tokensOf(const json::Value& v) {
    if (v.isString()) return tokensOf(v.text());
    int n = 0;
    for (const auto& i : v.items()) n += tokensOf(i);
    for (const auto& [k, m] : v.members()) n += tokensOf(m) + 1;
    return n;
}

json::Value trimmedHistory(const json::Value& messages, const std::vector<std::size_t>& turnStarts, const std::vector<std::string>& outcomes,
                           const TrimRoom& room) {
    if (turnStarts.empty() || turnStarts.front() != 0) return messages;
    auto turns = turnsOf(messages, turnStarts, outcomes);
    const auto whole = std::min(room.wholeTurns, turns.size());
    for (std::size_t t = 0; t + whole < turns.size(); ++t)
        for (std::size_t i = 0; i < turns[t].messages.size(); ++i) turns[t].messages[i] = olderMessage(turns[t].messages[i], i == 0, room);
    std::size_t first = 0;
    while (first + whole < turns.size() && tokensOfTurns(turns, first) > room.historyTokens) ++first;
    if (first > 0) {
        auto& opening = turns[first].messages.front();
        const std::vector<Turn> dropped(turns.begin(), turns.begin() + (std::ptrdiff_t) first);
        opening = message("user", json::Value::fromString(earlierSummary(dropped, room) + opening["content"].text()));
    }
    json::Value::Items out;
    for (std::size_t t = first; t < turns.size(); ++t) out.insert(out.end(), turns[t].messages.begin(), turns[t].messages.end());
    return json::Value::fromItems(std::move(out));
}

}
