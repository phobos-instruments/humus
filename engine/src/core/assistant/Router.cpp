// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "core/assistant/Router.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstddef>
#include <map>
#include <set>
#include <utility>

namespace hum::harness {

namespace {

constexpr double kK1 = 1.2;
constexpr double kB = 0.75;
constexpr double kFollowUp = 1.5;
constexpr double kMaking = 1.2;
constexpr double kListening = 0.6;
constexpr std::size_t kShortAsk = 6;

const std::set<std::string>& stopWords() {
    static const std::set<std::string> all{"a", "an", "the", "it", "its", "to", "of", "and", "or", "in", "on", "at", "for", "with",
                                           "me", "my", "i", "you", "this", "that", "is", "be", "can", "please", "some", "so", "do",
                                           "just", "into", "from", "by", "up", "as", "are", "was", "what", "how", "there", "all"};
    return all;
}

const std::set<std::string>& followUps() {
    static const std::set<std::string> all{"more", "less", "bit", "again", "too", "also", "now", "same", "instead", "back", "louder",
                                           "quieter", "faster", "slower", "higher", "lower", "brighter", "darker"};
    return all;
}

const std::set<std::string>& makingWords() {
    static const std::set<std::string> all{"make", "build", "create", "beat", "track", "groove", "patch", "song", "loop", "melody",
                                           "bassline", "pattern", "riff", "arpeggio", "chord"};
    return all;
}

const std::set<std::string>& listeningWords() {
    static const std::set<std::string> all{"mix", "loud", "level", "clip", "clipping", "balance", "quiet", "volume", "headroom", "peak"};
    return all;
}

std::string stem(std::string w) {
    if (w.size() > 4 && w.compare(w.size() - 3, 3, "ing") == 0) w.erase(w.size() - 3);
    else if (w.size() > 3 && w.back() == 's' && w[w.size() - 2] != 's') w.pop_back();
    return w;
}

std::vector<std::string> sentencesOf(const std::string& text) {
    std::vector<std::string> out;
    std::string sentence;
    for (std::size_t i = 0; i < text.size(); ++i) {
        sentence += text[i];
        if (text[i] == '.' && (i + 1 == text.size() || text[i + 1] == ' ')) {
            const auto first = sentence.find_first_not_of(' ');
            if (first != std::string::npos) out.push_back(sentence.substr(first));
            sentence.clear();
        }
    }
    if (sentence.find_first_not_of(' ') != std::string::npos) out.push_back(sentence.substr(sentence.find_first_not_of(' ')));
    return out;
}

const std::set<std::string>& questionWords() {
    static const std::set<std::string> all{
        "what", "whats", "how", "why", "which", "who", "where", "when", "is", "are", "does", "did",
        "cosa", "che", "come", "perch\xc3\xa9", "quale", "quali", "quanto", "dove", "chi", "\xc3\xa8",  // utf8-ok
        "qu", "quoi", "comment", "pourquoi", "quel", "quelle", "quels", "quelles", "o\xc3\xb9", "qui", "est",  // utf8-ok
        "was", "wie", "warum", "welche", "welcher", "welches", "wo", "wer", "ist", "sind"};
    return all;
}

const std::set<std::string>& politeOpeners() {
    static const std::set<std::string> all{"can", "could", "would", "will", "please",
                                           "puoi", "potresti", "pu\xc3\xb2", "potete", "riesci",  // utf8-ok
                                           "peux", "pourrais", "pouvez", "pourriez",
                                           "kannst", "k\xc3\xb6nntest", "k\xc3\xb6nnen", "k\xc3\xb6nnten", "bitte"};  // utf8-ok
    return all;
}

constexpr unsigned char kTwoByteLatin = 0xC3;
constexpr unsigned char kUpperFirst = 0x80;
constexpr unsigned char kUpperLast = 0x9E;
constexpr unsigned char kTimesSign = 0x97;
constexpr unsigned char kToLower = 0x20;

bool wordByte(unsigned char c) { return std::isalnum(c) != 0 || c >= kUpperFirst; }

std::vector<std::string> wordsOf(const std::string& text) {
    std::vector<std::string> out;
    std::string word;
    for (std::size_t i = 0; i <= text.size(); ++i) {
        const auto c = i < text.size() ? (unsigned char) text[i] : (unsigned char) ' ';
        if (!wordByte(c)) {
            if (!word.empty()) out.push_back(word);
            word.clear();
            continue;
        }
        word += (char) (c < kUpperFirst ? std::tolower(c) : c);
        const auto next = i + 1 < text.size() ? (unsigned char) text[i + 1] : 0;
        if (c == kTwoByteLatin && next >= kUpperFirst && next <= kUpperLast && next != kTimesSign) {
            word += (char) (next + kToLower);
            ++i;
        }
    }
    return out;
}

std::string firstWord(const std::string& text) {
    const auto words = wordsOf(text);
    return words.empty() ? std::string() : words.front();
}

std::vector<std::string> triggerWords(const std::string& trigger) {
    std::string spaced = trigger;
    std::replace(spaced.begin(), spaced.end(), '-', ' ');
    return termsOf(spaced);
}

bool saysTrigger(const std::vector<std::string>& terms, const std::string& trigger) {
    const auto words = triggerWords(trigger);
    if (words.empty() || words.size() > terms.size()) return false;
    for (std::size_t at = 0; at + words.size() <= terms.size(); ++at)
        if (std::equal(words.begin(), words.end(), terms.begin() + (std::ptrdiff_t) at)) return true;
    return false;
}

bool names(const Skill& skill, const std::vector<std::string>& terms) {
    return std::any_of(skill.triggers.begin(), skill.triggers.end(), [&](const std::string& t) { return saysTrigger(terms, t); });
}

bool holds(const std::vector<std::string>& terms, const std::set<std::string>& words) {
    return std::any_of(terms.begin(), terms.end(), [&](const std::string& t) { return words.count(t) > 0; });
}

std::set<std::string> stemmed(const std::set<std::string>& words) {
    std::set<std::string> out;
    for (const auto& w : words) out.insert(stem(w));
    return out;
}

}

std::vector<std::string> Route::names() const {
    std::vector<std::string> out;
    for (const auto& g : groups) out.push_back(g.name);
    return out;
}

std::vector<std::string> termsOf(const std::string& text) {
    std::vector<std::string> out;
    for (const auto& word : wordsOf(text))
        if (stopWords().count(word) == 0) out.push_back(stem(word));
    return out;
}

std::vector<std::pair<std::string, double>> bm25(const std::vector<std::string>& query, const std::vector<Document>& documents) {
    double total = 0.0;
    for (const auto& d : documents) total += (double) d.words.size();
    const double average = documents.empty() ? 1.0 : std::max(1.0, total / (double) documents.size());
    std::map<std::string, int> holding;
    for (const auto& d : documents)
        for (const auto& t : std::set<std::string>(d.words.begin(), d.words.end())) ++holding[t];
    std::vector<std::pair<std::string, double>> scores;
    for (const auto& d : documents) {
        double score = 0.0;
        for (const auto& t : std::set<std::string>(query.begin(), query.end())) {
            const auto f = (double) std::count(d.words.begin(), d.words.end(), t);
            if (f == 0.0) continue;
            const auto n = (double) holding[t];
            const double idf = std::log(1.0 + ((double) documents.size() - n + 0.5) / (n + 0.5));
            score += idf * f * (kK1 + 1.0) / (f + kK1 * (1.0 - kB + kB * (double) d.words.size() / average));
        }
        scores.emplace_back(d.name, score);
    }
    return scores;
}

std::vector<Document> groupDocuments(const ToolRegistry& tools) {
    std::vector<Document> out;
    for (const auto& group : tools.groups()) {
        Document d{group, termsOf(group + " " + groupAbout(group))};
        for (const auto& name : tools.membersOf(group)) {
            const auto* t = tools.find(name);
            for (const auto& w : termsOf(name + " " + t->keywords + " " + t->brief)) d.words.push_back(w);
        }
        out.push_back(std::move(d));
    }
    return out;
}

Route route(const RouteAsk& ask, const ToolRegistry& tools, std::size_t most) {
    const auto terms = termsOf(ask.request);
    std::map<std::string, Pick> picks;
    for (const auto& [group, score] : bm25(terms, groupDocuments(tools)))
        if (score > 0.0) picks[group] = {group, score, "words"};
    const auto offered = tools.groups();
    const auto boost = [&](const std::string& group, double by, const char* why) {
        if (std::find(offered.begin(), offered.end(), group) == offered.end()) return;
        auto& p = picks[group];
        p.name = group;
        p.score += by;
        p.why = p.why.empty() ? why : p.why + ", " + why;
    };
    if (terms.size() <= kShortAsk && holds(terms, stemmed(followUps())))
        for (const auto& g : ask.before) boost(g, kFollowUp, "follow-up");
    if (holds(terms, stemmed(makingWords())) && (ask.emptyPatch || !holds(terms, stemmed(listeningWords())))) boost("notes", kMaking, "making");
    if (ask.playing && holds(terms, stemmed(listeningWords()))) boost("measure", kListening, "playing");
    Route r;
    for (auto& [name, p] : picks) r.groups.push_back(p);
    std::sort(r.groups.begin(), r.groups.end(), [](const Pick& a, const Pick& b) { return a.score > b.score; });
    if (r.groups.size() > most) r.groups.resize(most);
    return r;
}

std::vector<Document> skillDocuments(const SkillCatalogue& skills) {
    std::vector<Document> out;
    for (const auto& s : skills.all()) {
        std::string about;
        for (const auto& sentence : sentencesOf(s.description))
            if (sentence.rfind("Use when", 0) == 0) about += sentence + " ";
        Document d{s.name, termsOf(about)};
        for (int twice = 0; twice < 2; ++twice)
            for (const auto& t : s.triggers)
                for (const auto& w : triggerWords(t)) d.words.push_back(w);
        out.push_back(std::move(d));
    }
    return out;
}

bool isQuestion(const std::string& request) {
    const auto first = firstWord(request);
    if (questionWords().count(first) > 0) return true;
    const auto last = request.find_last_not_of(" \t\n");
    return last != std::string::npos && request[last] == '?' && politeOpeners().count(first) == 0;
}

SkillPick routeSkill(const RouteAsk& ask, const SkillCatalogue& skills) {
    const auto terms = termsOf(ask.request);
    const auto asking = isQuestion(ask.request);
    std::vector<std::pair<const Skill*, double>> named;
    for (const auto& [name, score] : bm25(terms, skillDocuments(skills)))
        if (const auto* skill = skills.find(name); skill != nullptr && names(*skill, terms)) named.emplace_back(skill, score);
    const auto changes = std::any_of(named.begin(), named.end(), [](const auto& n) { return !answersQuestions(*n.first); });
    SkillPick best;
    double runnerUp = 0.0;
    for (const auto& [skill, score] : named) {
        if (answersQuestions(*skill) ? !asking && changes : asking) continue;
        if (score > best.score) {
            runnerUp = best.score;
            best = {skill, score};
        } else {
            runnerUp = std::max(runnerUp, score);
        }
    }
    if (best.skill == nullptr || best.score < kSkillLead * runnerUp) return {};
    return best;
}

}
