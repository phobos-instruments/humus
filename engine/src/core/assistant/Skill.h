// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <cstddef>
#include <optional>
#include <string>
#include <vector>

namespace hum::harness {

enum class SkillOrigin { Humus, Pack, User };

struct Skill {
    std::string name;
    std::string description;
    std::string area;
    std::string body;
    std::string from = "humus";
    SkillOrigin origin = SkillOrigin::Humus;
    std::vector<std::string> groups;
    std::vector<std::string> triggers;
    bool custom = false;

    std::string firstSentence() const;
    std::string title() const;
};

inline constexpr std::size_t kMostNameChars = 64;
inline constexpr std::size_t kMostDescriptionChars = 1024;
inline constexpr std::size_t kMostBodyChars = 6000;

std::optional<Skill> parseSkill(const std::string& text, std::string& problem);
bool validSkillName(const std::string& name);

struct SkillAsk {
    bool asked = false;
    std::string name;
    std::string rest;
};

SkillAsk skillAsked(const std::string& text);
std::string askFor(const SkillAsk& ask);
int bandOf(const std::string& area);
bool answersQuestions(const Skill& skill);

struct SkillClash {
    std::string name;
    std::string kept;
    std::string dropped;
};

class SkillCatalogue {
public:
    void add(Skill skill);
    const std::vector<Skill>& all() const { return skills_; }
    const Skill* find(const std::string& name) const;
    const std::vector<SkillClash>& clashes() const { return clashes_; }
    std::vector<const Skill*> sorted() const;
    bool empty() const { return skills_.empty(); }

private:
    std::vector<Skill> skills_;
    std::vector<SkillClash> clashes_;
};

}
