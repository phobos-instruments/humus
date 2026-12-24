// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <string>
#include <vector>

#include <juce_core/juce_core.h>

#include "core/assistant/Skill.h"

namespace hum {

struct SkillProblem {
    std::string where;
    std::string why;
};

juce::File userSkillsDir();
std::vector<juce::File> packSkillRootsIn(const std::vector<juce::File>& packFolders);
std::vector<juce::File> packSkillRoots();
void addBuiltInSkills(harness::SkillCatalogue& catalogue, std::vector<SkillProblem>& problems);
void addSkillsIn(harness::SkillCatalogue& catalogue, const juce::File& folder, harness::SkillOrigin origin, const std::string& from,
                 std::vector<SkillProblem>& problems);
harness::SkillCatalogue assistantSkills(std::vector<SkillProblem>& problems);
harness::SkillCatalogue assistantSkills();

}
