// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <functional>
#include <string>
#include <utility>
#include <vector>

namespace hum::sizes {

using Known = std::function<bool(const std::string&)>;

inline constexpr const char* kInputs = "inputs";
inline constexpr const char* kOutputs = "outputs";
inline constexpr const char* kMode = "mode";

struct Choice {
    std::string key;
    std::string name;
    std::vector<std::string> options;
    std::string current;
};

struct Pick {
    std::string name;
    std::string option;
};

struct Outcome {
    std::string cls;
    std::string error;
};

bool isCount(const std::string& key);
std::string currentOption(const std::string& cls, const std::string& key, const std::vector<std::string>& options,
                          const Known& known);
std::string resized(const std::string& cls, const std::string& key, const std::string& option,
                    const std::vector<std::string>& options, const Known& known);

std::vector<Choice> choicesFor(const std::string& cls, const Known& known);
bool asksOnAdd(const std::vector<Choice>& choices);
Outcome withSizes(const std::string& cls, const std::vector<Pick>& picks, const Known& known);

}
