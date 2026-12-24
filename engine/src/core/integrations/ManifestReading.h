// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

#include "core/json/Json.h"

namespace hum::integrations::reading {

inline constexpr std::size_t kLongestName = 64;

struct Broken {
    std::string why;
};

[[noreturn]] void fail(std::string why);

std::string textAt(const json::Value& v, std::string_view key, std::string_view where, bool required);
std::vector<std::string> textList(const json::Value& v, std::string_view key, std::string_view where);
void checkName(const std::string& id, const std::string& what);
void checkTitle(const std::string& title, const std::string& what);
const json::Value& objectAt(const json::Value& v, std::string_view key, std::string_view where);
const json::Value& listAt(const json::Value& v, std::string_view key, std::string_view where);

}
