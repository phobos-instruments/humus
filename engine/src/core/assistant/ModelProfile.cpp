// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "core/assistant/ModelProfile.h"

#include <algorithm>
#include <cctype>
#include <string>
#include <vector>

namespace hum::harness {

namespace {

struct Family {
    const char* prefix;
    const char* thinkOn;
    const char* thinkOff;
    Sampling sampling;
};

const std::vector<Family>& families() {
    static const std::vector<Family> all{
        {"qwen3", "on", "off", {0.6, 0.95, 20}},
        {"gpt-oss", "medium", "low", {1.0, 1.0, -1}},
        {"gemma4", "on", "off", {1.0, 0.95, 64}},
        {"gemma3", "", "", {1.0, 0.95, 64}},
        {"deepseek-r1", "on", "off", {0.6, 0.95, -1}},
    };
    return all;
}

std::string lower(std::string s) {
    for (auto& c : s) c = (char) std::tolower((unsigned char) c);
    return s;
}

}

int ModelProfile::historyTokens(int fixedTokens) const { return std::max(kLeastHistory, contextTokens - fixedTokens - replyTokens); }

ModelProfile profileFor(const std::string& model, int contextTokens, bool thinking) {
    ModelProfile p;
    p.contextTokens = contextTokens > 0 ? contextTokens : kDefaultContext;
    auto name = lower(model);
    if (const auto slash = name.rfind('/'); slash != std::string::npos) name.erase(0, slash + 1);
    for (const auto& f : families())
        if (name.rfind(f.prefix, 0) == 0) {
            p.family = f.prefix;
            p.think = thinking ? f.thinkOn : f.thinkOff;
            p.sampling = f.sampling;
            break;
        }
    const auto& o = overrides();
    if (!o.think.empty()) {
        p.thinkLeftToModel = o.think == "default";
        p.think = p.thinkLeftToModel ? std::string() : o.think;
    }
    if (!o.tools.empty()) p.routedTools = o.tools != "static";
    return p;
}

Overrides& overrides() {
    static Overrides chosen;
    return chosen;
}

}
