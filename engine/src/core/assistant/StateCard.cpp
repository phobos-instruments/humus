// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "core/assistant/StateCard.h"

#include <cctype>
#include <cmath>
#include <cstddef>
#include <sstream>

namespace hum::harness {

namespace {

std::string lower(std::string s) {
    for (auto& c : s) c = (char) std::tolower((unsigned char) c);
    return s;
}

std::string joined(const std::vector<std::string>& names) {
    std::string out;
    for (std::size_t i = 0; i < names.size(); ++i) out += (i == 0 ? "" : ", ") + names[i];
    return out;
}

std::string tempoText(double bpm) {
    std::ostringstream s;
    if (std::abs(bpm - std::round(bpm)) < 0.05) s << (long) std::lround(bpm);
    else s << std::round(bpm * 10.0) / 10.0;
    return s.str();
}

std::string playsText(const BoxFact& b) {
    if (!b.playedBy.empty()) return "played by " + joined(b.playedBy);
    switch (b.plays) {
        case Plays::Notes: return "plays its notes";
        case Plays::Steps: return "plays its step grid";
        case Plays::EmptySteps: return "its step grid is empty";
        case Plays::Itself: return "plays by itself";
        case Plays::Nothing: return "nothing plays it yet";
        case Plays::NotAnInstrument: break;
    }
    return {};
}

std::vector<std::string> wordsOf(const std::string& text) {
    std::vector<std::string> words;
    std::istringstream in(text);
    for (std::string w; in >> w;) words.push_back(w);
    return words;
}

bool endsKind(const std::string& word) {
    static const char* const joins[] = {"with", "that", "which", "in", "for", "from", "of", "to", "on", "by", "-", "and", "where", "whose"};
    for (const auto* j : joins)
        if (lower(word) == j) return true;
    return false;
}

std::string line(const BoxFact& b) {
    if (b.isOutput) return "- " + b.name + ": where the patch is heard";
    std::string out = "- " + b.name + " (";
    if (b.className != b.name) out += b.className + ", ";
    out += b.category.empty() ? std::string("box") : lower(b.category);
    if (!b.kind.empty()) out += ": " + b.kind;
    out += "): ";
    out += b.heard ? "heard" : "not heard";
    if (!b.soundFrom.empty()) out += "; sound from " + joined(b.soundFrom);
    if (const auto plays = playsText(b); !plays.empty()) out += "; " + plays;
    return out;
}

}

std::string kindOf(const std::string& blurb) {
    auto words = wordsOf(blurb);
    if (!words.empty() && (lower(words[0]) == "a" || lower(words[0]) == "an" || lower(words[0]) == "the")) words.erase(words.begin());
    std::string out;
    for (std::size_t i = 0; i < words.size() && i < kMostKindWords; ++i) {
        auto w = words[i];
        if (endsKind(w)) break;
        const bool last = w.back() == ',' || w.back() == '.' || w.back() == ':' || w.back() == ';';
        while (!w.empty() && (w.back() == ',' || w.back() == '.' || w.back() == ':' || w.back() == ';')) w.pop_back();
        if (!w.empty()) out += (out.empty() ? "" : " ") + w;
        if (last) break;
    }
    return out;
}

std::string stateCard(const PatchFacts& facts) {
    std::ostringstream s;
    s << "Patch now: " << tempoText(facts.tempo) << " BPM, " << facts.beatsPerBar << " beats a bar, "
      << (facts.playing ? "playing" : "stopped") << ", " << facts.boxes.size() << (facts.boxes.size() == 1 ? " box" : " boxes")
      << (facts.boxes.empty() ? "." : ":");
    for (std::size_t i = 0; i < facts.boxes.size() && i < kMostCardBoxes; ++i) s << "\n" << line(facts.boxes[i]);
    if (facts.boxes.size() > kMostCardBoxes) s << "\n- and " << facts.boxes.size() - kMostCardBoxes << " more: list_patch has every one";
    if (!facts.selected.empty()) s << "\nSelected: " << facts.selected << ".";
    return s.str();
}

std::string withCard(const std::string& card, const std::string& request) { return card + kAskedMark + request; }

std::string withoutCard(const std::string& message) {
    const auto at = message.find(kAskedMark);
    return at == std::string::npos ? message : message.substr(at + std::string(kAskedMark).size());
}

}
