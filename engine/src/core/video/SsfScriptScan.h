// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <algorithm>
#include <regex>
#include <string>
#include <vector>

namespace hum::ssf {

inline constexpr int kWidthUnknown = 0;

struct ScriptUniform {
    std::string name;
    int comps = kWidthUnknown;
};

inline int widthOfValue(const std::string& script, std::string expr) {
    expr.erase(0, expr.find_first_not_of(" \t"));
    expr.erase(expr.find_last_not_of(" \t;)") + 1);
    const std::regex vec("new\\s+Vec([234])\\s*\\(");
    std::smatch m;
    if (std::regex_search(expr, m, vec) && m.position(0) == 0) return m[1].str()[0] - '0';
    if (!expr.empty() && expr[0] == '[') return (int) std::count(expr.begin(), expr.end(), ',') + 1;
    if (std::regex_match(expr, std::regex("-?[0-9.]+(e-?[0-9]+)?"))) return 1;
    if (!std::regex_match(expr, std::regex("[A-Za-z_]\\w*"))) return kWidthUnknown;
    const std::regex made("\\b" + expr + "\\s*=\\s*(new\\s+Vec([234])\\s*\\(|\\[([^\\]]*)\\]|-?[0-9.]+\\s*[;\\n])");
    if (std::regex_search(script, m, made)) {
        if (m[2].matched) return m[2].str()[0] - '0';
        if (m[3].matched) return (int) std::count(m[3].first, m[3].second, ',') + 1;
        return 1;
    }
    return kWidthUnknown;
}

inline std::vector<ScriptUniform> scriptUniforms(const std::string& script) {
    std::vector<ScriptUniform> out;
    auto add = [&out](const std::string& name, int comps) {
        for (auto& u : out)
            if (u.name == name) {
                u.comps = std::max(u.comps, comps);
                return;
            }
        out.push_back({name, std::clamp(comps, kWidthUnknown, 4)});
    };
    const std::regex setter("setUniform\\s*\\(\\s*['\"](\\w+)['\"]\\s*,([^\\n]*)");
    for (std::sregex_iterator it(script.begin(), script.end(), setter), end; it != end; ++it)
        add((*it)[1].str(), widthOfValue(script, (*it)[2].str()));
    const std::regex member("\\buniforms\\.(\\w+)\\s*=(?!=)([^\\n]*)");
    for (std::sregex_iterator it(script.begin(), script.end(), member), end; it != end; ++it)
        add((*it)[1].str(), widthOfValue(script, (*it)[2].str()));
    return out;
}

}
