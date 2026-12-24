// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/editor/SizeChoices.h"

#include <algorithm>
#include <cctype>
#include <cstddef>

#include "core/packs/Categories.h"
#include "gui/editor/LayoutFor.h"

namespace hum::sizes {

namespace {

constexpr const char* kDigits = "0123456789";
constexpr const char* kUnnamedCount = "Size";
constexpr const char* kUnnamedMode = "Mode";

struct NumberRun {
    size_t at = std::string::npos;
    size_t length = 0;
};

NumberRun numberRun(const std::string& cls, int which) {
    size_t from = 0;
    for (int k = 0;; ++k) {
        const size_t at = cls.find_first_of(kDigits, from);
        if (at == std::string::npos) return {};
        const size_t end = cls.find_first_not_of(kDigits, at);
        const size_t length = (end == std::string::npos ? cls.size() : end) - at;
        if (k == which) return {at, length};
        if (end == std::string::npos) return {};
        from = end;
    }
}

std::string runText(const std::string& cls, int which) {
    const auto run = numberRun(cls, which);
    return run.length == 0 ? std::string() : cls.substr(run.at, run.length);
}

bool offered(const std::vector<std::string>& options, const std::string& option) {
    return std::find(options.begin(), options.end(), option) != options.end();
}

bool sameName(const std::string& a, const std::string& b) {
    return a.size() == b.size() && std::equal(a.begin(), a.end(), b.begin(), [](char x, char y) {
        return std::tolower((unsigned char) x) == std::tolower((unsigned char) y);
    });
}

std::string countResized(const std::string& cls, const std::string& option, const std::string& smallest,
                         const Known& known) {
    const auto run = numberRun(cls, 0);
    const std::string bare = run.length == 0 ? cls : cls.substr(0, run.at) + cls.substr(run.at + run.length);
    std::string next = run.length == 0 ? cls + option : cls.substr(0, run.at) + option + cls.substr(run.at + run.length);
    if (!known(next) && known(option + bare)) next = option + bare;
    if (!known(next) && option == smallest && known(bare)) next = bare;
    return next;
}

}

bool isCount(const std::string& key) { return key == kInputs || key == kOutputs; }

std::string currentOption(const std::string& cls, const std::string& key, const std::vector<std::string>& options,
                          const Known& known) {
    if (key == kOutputs) {
        const auto value = runText(cls, 1);
        return offered(options, value) ? value : std::string();
    }
    if (key == kInputs) {
        const auto value = runText(cls, 0);
        if (!value.empty()) return offered(options, value) ? value : std::string();
        if (options.empty() || known(options.front() + cls)) return {};
        return options.front();
    }
    const std::string head = cls.substr(0, 1);
    const bool bare = known("S" + cls)
                      && std::none_of(options.begin(), options.end(), [&](const std::string& o) { return o.substr(0, 1) == head; });
    for (const auto& o : options)
        if (bare ? o.substr(0, 1) == "M" : o.substr(0, 1) == head) return o;
    return {};
}

std::string resized(const std::string& cls, const std::string& key, const std::string& option,
                    const std::vector<std::string>& options, const Known& known) {
    if (option.empty() || cls.empty()) return {};
    std::string next;
    if (key == kOutputs) {
        const auto run = numberRun(cls, 1);
        if (run.length == 0) return {};
        next = cls.substr(0, run.at) + option + cls.substr(run.at + run.length);
    } else if (key == kInputs) {
        next = countResized(cls, option, options.empty() ? std::string() : options.front(), known);
    } else {
        next = option.substr(0, 1) + cls.substr(1);
        if (!known(next) && known(option.substr(0, 1) + cls)) next = option.substr(0, 1) + cls;
    }
    return known(next) ? next : std::string();
}

std::vector<Choice> choicesFor(const std::string& clsIn, const Known& known) {
    const std::string cls = canonicalClass(clsIn);
    std::vector<Choice> out;
    for (const auto& c : layoutSpecFor(cls).controls) {
        const auto key = c.extraOr("reclass");
        if (key.empty()) continue;
        Choice choice;
        choice.key = key;
        choice.name = !c.label.empty() ? c.label : c.extraOr("size-name", key == kMode ? kUnnamedMode : kUnnamedCount);
        choice.options = c.options;
        choice.current = currentOption(cls, key, c.options, known);
        out.push_back(std::move(choice));
    }
    return out;
}

bool asksOnAdd(const std::vector<Choice>& choices) {
    return std::any_of(choices.begin(), choices.end(), [](const Choice& c) { return isCount(c.key); });
}

Outcome withSizes(const std::string& clsIn, const std::vector<Pick>& picks, const Known& known) {
    std::string cls = canonicalClass(clsIn);
    const auto choices = choicesFor(cls, known);
    for (const auto& pick : picks) {
        const auto it = std::find_if(choices.begin(), choices.end(), [&](const Choice& c) { return sameName(c.name, pick.name); });
        if (it == choices.end()) {
            std::string names;
            for (const auto& c : choices) names += (names.empty() ? "" : ", ") + c.name;
            return {{}, choices.empty() ? "'" + clsIn + "' has no sizes to choose"
                                        : "'" + pick.name + "' is not a size of '" + clsIn + "' - its sizes are " + names};
        }
    }
    for (const auto& choice : choices) {
        const auto pick = std::find_if(picks.begin(), picks.end(), [&](const Pick& p) { return sameName(choice.name, p.name); });
        if (pick == picks.end()) continue;
        const auto option = std::find_if(choice.options.begin(), choice.options.end(),
                                         [&](const std::string& o) { return sameName(o, pick->option); });
        std::string listed;
        for (const auto& o : choice.options) listed += (listed.empty() ? "" : ", ") + o;
        if (option == choice.options.end())
            return {{}, choice.name + " can be " + listed + ", not '" + pick->option + "'"};
        if (*option == currentOption(cls, choice.key, choice.options, known)) continue;
        const auto next = resized(cls, choice.key, *option, choice.options, known);
        if (next.empty()) return {{}, choice.name + " " + *option + " does not go with the other sizes asked for"};
        cls = next;
    }
    return {cls, {}};
}

}
