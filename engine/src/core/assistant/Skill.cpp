// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "core/assistant/Skill.h"

#include <algorithm>
#include <cctype>
#include <cstddef>
#include <map>
#include <sstream>
#include <utility>

namespace hum::harness {

namespace {

const std::vector<std::string>& areasInOrder() {
    static const std::vector<std::string> all{"explain", "listen", "design", "drums", "bass", "chords", "melody",
                                              "arrange", "make", "visual", "mix", "master", "live"};
    return all;
}

std::string trimmed(const std::string& s) {
    const auto first = s.find_first_not_of(" \t");
    if (first == std::string::npos) return {};
    return s.substr(first, s.find_last_not_of(" \t") - first + 1);
}

std::string unquoted(std::string v) {
    v = trimmed(v);
    if (v.size() >= 2 && (v.front() == '"' || v.front() == '\'') && v.back() == v.front()) return v.substr(1, v.size() - 2);
    return v;
}

std::vector<std::string> wordsIn(const std::string& s, bool lower) {
    std::vector<std::string> out;
    std::istringstream in(s);
    for (std::string w; in >> w;) {
        if (lower)
            for (auto& c : w) c = (char) std::tolower((unsigned char) c);
        out.push_back(w);
    }
    return out;
}

bool indented(const std::string& line) { return !line.empty() && (line[0] == ' ' || line[0] == '\t'); }

struct Front {
    std::map<std::string, std::string> top;
    std::map<std::string, std::string> metadata;
};

Front frontOf(const std::vector<std::string>& lines) {
    Front f;
    for (std::size_t i = 0; i < lines.size(); ++i) {
        const auto& line = lines[i];
        if (trimmed(line).empty() || trimmed(line)[0] == '#' || indented(line)) continue;
        const auto colon = line.find(':');
        if (colon == std::string::npos) continue;
        const auto key = trimmed(line.substr(0, colon));
        const auto value = trimmed(line.substr(colon + 1));
        if (value == ">" || value == "|" || value == ">-" || value == "|-") {
            std::string joined;
            for (; i + 1 < lines.size() && (indented(lines[i + 1]) || trimmed(lines[i + 1]).empty()); ++i)
                joined += (joined.empty() ? "" : (value[0] == '>' ? " " : "\n")) + trimmed(lines[i + 1]);
            f.top[key] = trimmed(joined);
        } else if (key == "metadata" && value.empty()) {
            for (; i + 1 < lines.size() && indented(lines[i + 1]); ++i) {
                const auto& m = lines[i + 1];
                const auto c = m.find(':');
                if (c != std::string::npos) f.metadata[trimmed(m.substr(0, c))] = unquoted(m.substr(c + 1));
            }
        } else {
            f.top[key] = unquoted(value);
        }
    }
    return f;
}

}

std::string Skill::title() const {
    std::istringstream in(body);
    for (std::string line; std::getline(in, line);) {
        if (line.rfind("# ", 0) != 0) continue;
        const auto from = line.find_first_not_of(' ', 2);
        const auto to = line.find_last_not_of(" \r");
        if (from != std::string::npos && to >= from) return line.substr(from, to - from + 1);
    }
    return name;
}

std::string Skill::firstSentence() const {
    const auto end = description.find(". ");
    return end == std::string::npos ? description : description.substr(0, end + 1);
}

bool validSkillName(const std::string& name) {
    if (name.empty() || name.size() > kMostNameChars || name.front() == '-' || name.back() == '-') return false;
    if (name.find("--") != std::string::npos) return false;
    return std::all_of(name.begin(), name.end(), [](char c) { return (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-'; });
}

SkillAsk skillAsked(const std::string& text) {
    SkillAsk out;
    if (text.empty() || text.front() != '/') return out;
    const auto end = text.find_first_of(" \t\n", 1);
    out.name = text.substr(1, end == std::string::npos ? std::string::npos : end - 1);
    if (!out.name.empty() && !validSkillName(out.name)) return {};
    out.asked = true;
    if (end != std::string::npos) {
        const auto from = text.find_first_not_of(" \t\n", end);
        if (from != std::string::npos) out.rest = text.substr(from);
    }
    return out;
}

std::string askFor(const SkillAsk& ask) {
    return ask.rest.empty() ? "Follow the skill " + ask.name + " for this patch." : ask.rest;
}

bool answersQuestions(const Skill& skill) { return skill.area == "explain" || skill.area == "listen"; }

int bandOf(const std::string& area) {
    const auto& all = areasInOrder();
    const auto at = std::find(all.begin(), all.end(), area);
    return at == all.end() ? (int) all.size() : (int) (at - all.begin());
}

std::optional<Skill> parseSkill(const std::string& raw, std::string& problem) {
    std::string text;
    for (const char c : raw)
        if (c != '\r') text += c;
    if (text.rfind("---\n", 0) != 0) {
        problem = "it does not start with a --- frontmatter line";
        return std::nullopt;
    }
    const auto close = text.find("\n---", 3);
    if (close == std::string::npos) {
        problem = "its frontmatter has no closing --- line";
        return std::nullopt;
    }
    std::vector<std::string> lines;
    std::istringstream in(text.substr(4, close - 3));
    for (std::string line; std::getline(in, line);) lines.push_back(line);
    const auto front = frontOf(lines);
    Skill s;
    s.name = front.top.count("name") > 0 ? front.top.at("name") : std::string();
    s.description = front.top.count("description") > 0 ? front.top.at("description") : std::string();
    const auto afterClose = text.find('\n', close + 1);
    s.body = afterClose == std::string::npos ? std::string() : trimmed(text.substr(afterClose + 1));
    const auto firstWord = s.body.find_first_not_of("\n \t");
    s.body = firstWord == std::string::npos ? std::string() : s.body.substr(firstWord);
    while (!s.body.empty() && (s.body.back() == '\n' || s.body.back() == ' ')) s.body.pop_back();
    if (!validSkillName(s.name)) problem = "its name is not lowercase letters, digits and single hyphens, at most 64";
    else if (s.description.empty() || s.description.size() > kMostDescriptionChars) problem = "its description is empty or over 1024 characters";
    else if (s.body.empty()) problem = "it has no instructions under the frontmatter";
    else if (s.body.size() > kMostBodyChars) problem = "its instructions are over 6000 characters";
    if (!problem.empty()) return std::nullopt;
    const auto meta = [&front](const char* key) { return front.metadata.count(key) > 0 ? front.metadata.at(key) : std::string(); };
    s.area = meta("humus-area");
    if (s.area.empty()) s.area = s.name.substr(0, s.name.find('-'));
    s.groups = wordsIn(meta("humus-groups"), true);
    s.triggers = wordsIn(meta("humus-triggers"), true);
    return s;
}

void SkillCatalogue::add(Skill skill) {
    for (auto& s : skills_) {
        if (s.name != skill.name) continue;
        if (skill.origin == SkillOrigin::User && s.origin != SkillOrigin::User) {
            skill.custom = true;
            s = std::move(skill);
            return;
        }
        clashes_.push_back({skill.name, s.from, skill.from});
        return;
    }
    skills_.push_back(std::move(skill));
}

const Skill* SkillCatalogue::find(const std::string& name) const {
    for (const auto& s : skills_)
        if (s.name == name) return &s;
    return nullptr;
}

std::vector<const Skill*> SkillCatalogue::sorted() const {
    std::vector<const Skill*> out;
    for (const auto& s : skills_) out.push_back(&s);
    std::sort(out.begin(), out.end(), [](const Skill* a, const Skill* b) {
        const auto ba = bandOf(a->area), bb = bandOf(b->area);
        return ba != bb ? ba < bb : a->name < b->name;
    });
    return out;
}

}
