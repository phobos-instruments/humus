// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "core/integrations/Ask.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <string>
#include <utility>

namespace hum::integrations {

namespace {

constexpr std::array<std::pair<Readiness, std::string_view>, 7> kReadiness{{
    {Readiness::Ready, "ready"},
    {Readiness::NotAnswering, "not-answering"},
    {Readiness::NoProgram, "no-program"},
    {Readiness::NeedsKey, "needs-key"},
    {Readiness::NoModel, "no-model"},
    {Readiness::Off, "off"},
    {Readiness::Failed, "failed"},
}};

std::string tempoText(double bpm) {
    const auto whole = std::llround(bpm);
    if (std::fabs(bpm - (double) whole) < 0.005) return std::to_string(whole);
    return json::numberText(std::round(bpm * 100.0) / 100.0);
}

}

std::optional<Pair> pairOf(Service service) {
    switch (service) {
        case Service::TextToText: return Pair{Kind::Text, Kind::Text};
        case Service::TextToSound: return Pair{Kind::Text, Kind::Sound};
        case Service::Get:
        case Service::Hear: return std::nullopt;
    }
    return std::nullopt;
}

bool isPair(Service service) { return pairOf(service).has_value(); }

bool answersFiles(Service service) {
    const auto p = pairOf(service);
    return p && p->to != Kind::Text;
}

bool takesFiles(Service service) {
    const auto p = pairOf(service);
    return p && p->from != Kind::Text;
}

std::vector<std::string_view> hintsOf(Service service) {
    switch (service) {
        case Service::TextToText: return {kHintInstructions};
        case Service::TextToSound: return {kHintSeconds, kHintLyrics, kHintTempo, kHintKey, kHintSeed, kHintCount};
        case Service::Get:
        case Service::Hear: return {};
    }
    return {};
}

bool knownHint(Service service, std::string_view hint) {
    const auto known = hintsOf(service);
    return std::find(known.begin(), known.end(), hint) != known.end();
}

Answer failedAnswer(Failure failure, std::string detail) {
    Answer a;
    a.failure = failure;
    a.detail = std::move(detail);
    return a;
}

Ask foldUndeclared(const Ask& ask, const std::vector<std::string>& declared) {
    const auto honoured = [&](std::string_view hint) {
        return std::find(declared.begin(), declared.end(), hint) != declared.end();
    };
    Ask out = ask;
    out.hints = json::Value::fromMembers({});
    if (!ask.hints.isObject()) return out;
    std::string words;
    for (const auto& [name, value] : ask.hints.members()) {
        if (honoured(name)) {
            out.hints.set(name, value);
            continue;
        }
        if (name == kHintInstructions && value.isString() && !value.text().empty())
            out.text = value.text() + "\n\n" + out.text;
        else if (name == kHintTempo && value.isNumber() && value.number() > 0.0)
            words += ", " + tempoText(value.number()) + " BPM";
        else if (name == kHintKey && value.isString() && !value.text().empty())
            words += ", " + value.text();
    }
    out.text += words;
    return out;
}

std::string_view readinessName(Readiness readiness) {
    for (const auto& [r, name] : kReadiness)
        if (r == readiness) return name;
    return {};
}

std::optional<Readiness> readinessNamed(std::string_view name) {
    for (const auto& [r, n] : kReadiness)
        if (n == name) return r;
    return std::nullopt;
}

}
