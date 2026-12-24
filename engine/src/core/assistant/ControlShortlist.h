// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <cstddef>
#include <string>
#include <vector>

namespace hum::controls {

bool isPlaceholder(const std::string& name);
std::vector<std::string> wordsOf(const std::string& text);
bool holdsAny(const std::string& name, const std::vector<std::string>& words);

struct Shortlist {
    std::vector<std::size_t> shown;
    int named = 0;
    int matching = 0;
};

Shortlist shortlist(const std::vector<std::string>& names, const std::string& filter, std::size_t cap);

}
