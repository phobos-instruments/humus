// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "core/assistant/ControlShortlist.h"

#include <algorithm>
#include <cctype>
#include <cstddef>

namespace hum::controls {

namespace {

std::string lower(std::string s) {
    for (auto& c : s) c = (char) std::tolower((unsigned char) c);
    return s;
}

std::string trimmed(const std::string& s) {
    const auto first = s.find_first_not_of(" \t");
    if (first == std::string::npos) return {};
    return s.substr(first, s.find_last_not_of(" \t") - first + 1);
}

bool allDigits(const std::string& s) {
    return std::all_of(s.begin(), s.end(), [](char c) { return std::isdigit((unsigned char) c) != 0; });
}

}

bool isPlaceholder(const std::string& name) {
    const auto n = lower(trimmed(name));
    if (n.empty() || n.rfind("midi cc", 0) == 0) return true;
    for (const std::string stem : {"parameter", "param"})
        if (n.rfind(stem, 0) == 0) {
            auto rest = trimmed(n.substr(stem.size()));
            if (!rest.empty() && rest.front() == '#') rest = trimmed(rest.substr(1));
            return allDigits(rest);
        }
    return false;
}

std::vector<std::string> wordsOf(const std::string& text) {
    std::vector<std::string> words;
    std::string word;
    for (const char c : lower(text) + " ") {
        if (c == ' ' || c == ',' || c == '\t') {
            if (!word.empty()) words.push_back(word);
            word.clear();
        } else {
            word += c;
        }
    }
    return words;
}

bool holdsAny(const std::string& name, const std::vector<std::string>& words) {
    if (words.empty()) return true;
    const auto n = lower(name);
    return std::any_of(words.begin(), words.end(), [&n](const std::string& w) { return n.find(w) != std::string::npos; });
}

Shortlist shortlist(const std::vector<std::string>& names, const std::string& filter, std::size_t cap) {
    Shortlist out;
    const auto words = wordsOf(filter);
    for (std::size_t i = 0; i < names.size(); ++i) {
        if (isPlaceholder(names[i])) continue;
        ++out.named;
        if (!holdsAny(names[i], words)) continue;
        ++out.matching;
        if (out.shown.size() < cap) out.shown.push_back(i);
    }
    return out;
}

}
