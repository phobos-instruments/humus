// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/assistant/SkillSources.h"

#include <algorithm>
#include <cstddef>

#include <BinaryData.h>

#include "core/app/AppPaths.h"

namespace hum {

namespace {

constexpr const char* kEmbeddedSuffix = ".skill.md";
constexpr const char* kSkillFile = "SKILL.md";
constexpr int kDeepestSkill = 2;

void addParsed(harness::SkillCatalogue& catalogue, const std::string& text, const std::string& where, harness::SkillOrigin origin,
               const std::string& from, std::vector<SkillProblem>& problems) {
    std::string problem;
    auto skill = harness::parseSkill(text, problem);
    if (!skill) {
        problems.push_back({where, problem});
        return;
    }
    skill->origin = origin;
    skill->from = from;
    catalogue.add(std::move(*skill));
}

void addPackSkillsUnder(const juce::File& root, std::vector<juce::File>& out) {
    if (!root.isDirectory()) return;
    for (const auto& pack : root.findChildFiles(juce::File::findDirectories, false)) {
        const auto seen = std::any_of(out.begin(), out.end(), [&pack](const juce::File& f) {
            return f.getParentDirectory().getFileName() == pack.getFileName();
        });
        if (!seen && pack.getChildFile("pack.json").existsAsFile() && pack.getChildFile("skills").isDirectory())
            out.push_back(pack.getChildFile("skills"));
    }
}

}

juce::File userSkillsDir() { return userLibraryRoot().getChildFile("Skills"); }

std::vector<juce::File> packSkillRootsIn(const std::vector<juce::File>& packFolders) {
    std::vector<juce::File> out;
    for (const auto& folder : packFolders) addPackSkillsUnder(folder, out);
    return out;
}

std::vector<juce::File> packSkillRoots() {
    auto folders = bundleCandidates(binaryDirs(), "packs");
    if (const auto repo = sourceTreePacks(); repo != juce::File()) folders.push_back(repo);
    folders.push_back(appDataDir().getChildFile("packs"));
    return packSkillRootsIn(folders);
}

void addBuiltInSkills(harness::SkillCatalogue& catalogue, std::vector<SkillProblem>& problems) {
    for (int i = 0; i < BinaryData::namedResourceListSize; ++i) {
        const auto* resource = BinaryData::namedResourceList[i];
        const juce::String file(BinaryData::getNamedResourceOriginalFilename(resource));
        if (!file.endsWith(kEmbeddedSuffix)) continue;
        int size = 0;
        const auto* data = BinaryData::getNamedResource(resource, size);
        addParsed(catalogue, std::string(data, (std::size_t) size), file.toStdString(), harness::SkillOrigin::Humus, "humus", problems);
    }
}

void addSkillsIn(harness::SkillCatalogue& catalogue, const juce::File& folder, harness::SkillOrigin origin, const std::string& from,
                 std::vector<SkillProblem>& problems) {
    if (!folder.isDirectory()) return;
    auto found = folder.findChildFiles(juce::File::findFiles, true, kSkillFile);
    found.sort();
    for (const auto& f : found) {
        if (f.getRelativePathFrom(folder).retainCharacters("/\\").length() > kDeepestSkill) continue;
        addParsed(catalogue, f.loadFileAsString().toStdString(), pathOf(f), origin, from, problems);
    }
}

harness::SkillCatalogue assistantSkills(std::vector<SkillProblem>& problems) {
    harness::SkillCatalogue catalogue;
    addBuiltInSkills(catalogue, problems);
    for (const auto& root : packSkillRoots())
        addSkillsIn(catalogue, root, harness::SkillOrigin::Pack, root.getParentDirectory().getFileName().toStdString(), problems);
    addSkillsIn(catalogue, userSkillsDir(), harness::SkillOrigin::User, "user", problems);
    return catalogue;
}

harness::SkillCatalogue assistantSkills() {
    std::vector<SkillProblem> problems;
    return assistantSkills(problems);
}

}
