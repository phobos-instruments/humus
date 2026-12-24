// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "core/assistant/ClassHints.h"

#include <algorithm>
#include <cctype>
#include <cstddef>
#include <map>
#include <set>
#include <utility>

namespace hum::classhints {

namespace {

constexpr std::size_t kShortestWord = 3;
constexpr std::size_t kShortestPart = 4;
constexpr std::size_t kRareAtLeast = 3;
constexpr std::size_t kRareShare = 12;
constexpr int kSameName = 200;
constexpr int kLikeName = 100;
constexpr int kSameWord = 10;
constexpr std::size_t kRequestWord = 4;

bool upper(char c) { return std::isupper((unsigned char) c) != 0; }
bool letter(char c) { return std::isalpha((unsigned char) c) != 0; }
bool lower(char c) { return std::islower((unsigned char) c) != 0; }

std::string plain(const std::string& text) {
    std::string out;
    for (char c : text)
        if (letter(c)) out += (char) std::tolower((unsigned char) c);
    return out;
}

std::vector<std::string> wordsOfName(const std::string& name) {
    std::vector<std::string> words;
    std::string word;
    const auto close = [&] {
        if (word.size() >= kShortestWord) words.push_back(plain(word));
        word.clear();
    };
    for (std::size_t i = 0; i < name.size(); ++i) {
        const char c = name[i];
        if (!letter(c)) {
            close();
            continue;
        }
        const bool afterLower = i > 0 && lower(name[i - 1]);
        const bool beforeLower = i + 1 < name.size() && lower(name[i + 1]);
        if (upper(c) && (afterLower || beforeLower)) close();
        word += c;
    }
    close();
    return words;
}

std::string joined(const std::vector<std::string>& words) {
    std::string out;
    for (const auto& w : words) out += w;
    return out;
}

std::set<std::string> wordsOfText(const std::string& text) {
    std::set<std::string> words;
    std::string part, whole;
    const auto keep = [&](std::string& w) {
        if (w.size() >= kShortestWord) words.insert(w);
        w.clear();
    };
    for (char c : text + " ") {
        if (letter(c)) {
            part += (char) std::tolower((unsigned char) c);
            whole += (char) std::tolower((unsigned char) c);
        } else {
            keep(part);
            if (c != '-') keep(whole);
        }
    }
    return words;
}

std::set<std::string> compoundsOf(const std::string& text) {
    std::set<std::string> out;
    std::string whole;
    bool joined = false;
    for (char c : text + " ") {
        if (letter(c)) whole += (char) std::tolower((unsigned char) c);
        else if (c == '-' && !whole.empty()) joined = true;
        else {
            if (joined && whole.size() >= kRequestWord) out.insert(whole);
            whole.clear();
            joined = false;
        }
    }
    return out;
}

int likeness(const std::string& name, const std::string& whole) {
    if (name.size() < kShortestWord || whole.size() < kShortestWord) return 0;
    if (name == whole) return kSameName;
    return name.find(whole) != std::string::npos || whole.find(name) != std::string::npos ? kLikeName : 0;
}

int wordScore(const std::string& word, const std::vector<std::string>& asked, const std::string& whole) {
    if (std::find(asked.begin(), asked.end(), word) != asked.end()) return kSameWord + (int) word.size();
    if (word.size() >= kShortestPart && whole.find(word) != std::string::npos) return (int) word.size();
    for (const auto& a : asked)
        if (a.size() >= kShortestPart && word.find(a) != std::string::npos) return (int) a.size();
    return 0;
}

}

std::vector<Known> closest(const std::string& asked, const std::vector<Known>& known, std::size_t most) {
    const auto words = wordsOfName(asked);
    const auto whole = joined(words);
    std::vector<std::set<std::string>> texts;
    std::map<std::string, std::size_t> uses;
    for (const auto& k : known) {
        texts.push_back(wordsOfText(k.about));
        for (const auto& w : texts.back()) ++uses[w];
    }
    const auto rare = std::max(kRareAtLeast, known.size() / kRareShare);
    std::vector<std::pair<int, std::size_t>> scored;
    for (std::size_t i = 0; i < known.size(); ++i) {
        int score = likeness(plain(known[i].name), whole);
        for (const auto& w : texts[i])
            if (uses[w] <= rare) score += wordScore(w, words, whole);
        if (score > 0) scored.emplace_back(score, i);
    }
    std::stable_sort(scored.begin(), scored.end(), [](const auto& a, const auto& b) { return a.first > b.first; });
    std::vector<Known> out;
    for (const auto& s : scored)
        if (out.size() < most) out.push_back(known[s.second]);
    return out;
}

std::vector<Known> named(const std::string& request, const std::vector<Known>& known, std::size_t most) {
    std::set<std::string> asked;
    for (const auto& w : wordsOfText(request))
        if (w.size() >= kRequestWord) asked.insert(w);
    std::vector<std::set<std::string>> terms;
    std::map<std::string, std::size_t> uses;
    for (const auto& k : known) {
        terms.push_back(compoundsOf(k.about));
        for (const auto& w : terms.back()) ++uses[w];
    }
    std::vector<std::pair<int, std::size_t>> scored;
    for (std::size_t i = 0; i < known.size(); ++i) {
        int score = asked.count(plain(known[i].name)) != 0 ? kSameName : 0;
        for (const auto& w : terms[i])
            if (uses[w] <= kRareAtLeast && asked.count(w) != 0) score += kSameWord + (int) w.size();
        if (score > 0) scored.emplace_back(score, i);
    }
    std::stable_sort(scored.begin(), scored.end(), [](const auto& a, const auto& b) { return a.first > b.first; });
    std::vector<Known> out;
    for (const auto& s : scored)
        if (out.size() < most) out.push_back(known[s.second]);
    return out;
}

}
