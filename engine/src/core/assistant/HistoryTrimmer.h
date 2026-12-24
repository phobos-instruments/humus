// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <cstddef>
#include <string>
#include <vector>

#include "core/json/Json.h"

namespace hum::harness {

struct TrimRoom {
    int historyTokens = 6000;
    std::size_t wholeTurns = 2;
    std::size_t keptResultChars = 240;
    std::size_t keptAskChars = 160;
};

int tokensOf(const json::Value& v);
int tokensOf(const std::string& text);

json::Value trimmedHistory(const json::Value& messages, const std::vector<std::size_t>& turnStarts,
                           const std::vector<std::string>& outcomes, const TrimRoom& room);

}
