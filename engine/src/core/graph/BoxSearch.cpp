// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "core/graph/BoxSearch.h"

#include <algorithm>
#include <cstddef>
#include <set>

#include "core/app/FuzzyMatch.h"
#include "core/graph/PodModel.h"
#include "core/packs/ClassString.h"

namespace hum {

namespace {

constexpr const char* kPodKind = "Pod";

std::string kindOf(const OrganismModel& o) {
    if (!o.displayClass.empty()) return o.displayClass;
    return parseClassString(o.classRaw).display;
}

std::string pathWords(const std::string& path) {
    std::string out = path;
    std::replace(out.begin(), out.end(), pods::kSep, ' ');
    return out;
}

void score(std::vector<BoxMatch>& out, const std::string& query, BoxMatch candidate) {
    const auto meta = candidate.kind + " " + pathWords(pods::parentOf(candidate.name));
    candidate.score = query.empty() ? 0 : fuzzyScoreNameMetaText(query, pods::leafOf(candidate.name), meta, "");
    if (candidate.score >= 0) out.push_back(std::move(candidate));
}

std::set<std::string> allPods(const PatchDocumentModel& m) {
    std::set<std::string> out;
    for (const auto& o : m.organisms)
        for (auto at = o.name.find(pods::kSep); at != std::string::npos; at = o.name.find(pods::kSep, at + 1))
            out.insert(o.name.substr(0, at));
    return out;
}

}

std::vector<BoxMatch> findBoxes(const PatchDocumentModel& m, const std::string& query) {
    std::vector<BoxMatch> out;
    for (const auto& o : m.organisms) {
        if (pods::isInletClass(o.classRaw) || pods::isOutletClass(o.classRaw)) continue;
        score(out, query, {o.name, kindOf(o), false, 0});
    }
    for (const auto& pod : allPods(m)) score(out, query, {pod, kPodKind, true, 0});
    std::stable_sort(out.begin(), out.end(), [](const BoxMatch& a, const BoxMatch& b) {
        return a.score != b.score ? a.score > b.score : a.name < b.name;
    });
    return out;
}

std::string nextBoxMatch(const PatchDocumentModel& m, const std::string& query,
                         const std::string& current, bool backwards) {
    const auto found = findBoxes(m, query);
    if (found.empty()) return {};
    const auto n = found.size();
    for (std::size_t i = 0; i < n; ++i)
        if (found[i].name == current) return found[backwards ? (i + n - 1) % n : (i + 1) % n].name;
    return found.front().name;
}

}
