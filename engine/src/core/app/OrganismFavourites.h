// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <algorithm>
#include <cctype>
#include <cstddef>
#include <functional>
#include <map>
#include <string>
#include <vector>

#include "core/packs/ClassString.h"

namespace hum::favourites {

inline constexpr std::size_t kListedMost = 20;

struct Shown {
    std::string cls;
    std::string label;
};

struct Group {
    std::string category;
    std::vector<Shown> members;
};

inline std::vector<std::string> parse(const std::string& text) {
    std::vector<std::string> out;
    std::size_t from = 0;
    while (from <= text.size()) {
        const auto end = text.find('\n', from);
        auto line = text.substr(from, end == std::string::npos ? std::string::npos : end - from);
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (!line.empty() && std::find(out.begin(), out.end(), line) == out.end()) out.push_back(line);
        if (end == std::string::npos) break;
        from = end + 1;
    }
    return out;
}

inline std::string join(const std::vector<std::string>& classes) {
    std::string out;
    for (const auto& cls : classes) {
        if (!out.empty()) out += '\n';
        out += cls;
    }
    return out;
}

inline std::vector<std::string> with(std::vector<std::string> classes, const std::string& cls, bool on) {
    const auto at = std::find(classes.begin(), classes.end(), cls);
    if (on && at == classes.end() && !cls.empty()) classes.push_back(cls);
    if (!on && at != classes.end()) classes.erase(at);
    return classes;
}

inline std::string folded(const std::string& s) {
    std::string out(s);
    for (auto& c : out) c = (char) std::tolower((unsigned char) c);
    return out;
}

inline std::vector<Shown> shown(const std::vector<std::string>& favourites, const std::vector<std::string>& offered) {
    std::vector<Shown> out;
    std::map<std::string, int> named;
    for (const auto& cls : favourites) {
        if (std::find(offered.begin(), offered.end(), cls) == offered.end()) continue;
        out.push_back({cls, parseClassString(cls).display});
        ++named[folded(out.back().label)];
    }
    for (auto& s : out) {
        const auto badge = pluginBadge(parseClassString(s.cls).kind);
        if (named[folded(s.label)] > 1 && !badge.empty()) s.label += " (" + badge + ")";
    }
    std::stable_sort(out.begin(), out.end(), [](const Shown& a, const Shown& b) {
        const auto fa = folded(a.label), fb = folded(b.label);
        return fa != fb ? fa < fb : a.cls < b.cls;
    });
    return out;
}

inline std::vector<Group> byCategory(const std::vector<Shown>& list,
                                     const std::function<std::string(const std::string&)>& categoryOf) {
    std::vector<Group> groups;
    for (const auto& s : list) {
        const auto category = categoryOf(s.cls);
        auto at = std::find_if(groups.begin(), groups.end(), [&](const Group& g) { return g.category == category; });
        if (at == groups.end()) at = groups.insert(groups.end(), Group{category, {}});
        at->members.push_back(s);
    }
    std::stable_sort(groups.begin(), groups.end(), [](const Group& a, const Group& b) {
        if (a.category.empty() != b.category.empty()) return b.category.empty();
        return folded(a.category) < folded(b.category);
    });
    return groups;
}
}
