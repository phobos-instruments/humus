// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <string>

namespace hum::harness {

enum class Loader { HarnessRouted, ModelSearched };

struct Sampling {
    double temperature = -1.0;
    double topP = -1.0;
    int topK = -1;
    bool any() const { return temperature >= 0.0 || topP >= 0.0 || topK >= 0; }
};

struct ModelProfile {
    std::string family;
    int contextTokens = 16384;
    std::string think;
    bool thinkLeftToModel = false;
    Sampling sampling;
    Loader loader = Loader::HarnessRouted;
    bool nativeToolSearch = false;
    bool promptCaching = false;
    bool routedTools = true;
    int replyTokens = 3072;

    int historyTokens(int fixedTokens) const;
};

inline constexpr int kDefaultContext = 16384;
inline constexpr int kLeastHistory = 1500;

ModelProfile profileFor(const std::string& model, int contextTokens, bool thinking = false);
struct Overrides {
    std::string think;
    std::string tools;
    std::string skills;
};

Overrides& overrides();

}
