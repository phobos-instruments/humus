// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "core/integrations/ManifestReading.h"

#include <cctype>
#include <cstddef>
#include <utility>

namespace hum::integrations::reading {

namespace {

constexpr std::size_t kLongestTitle = 80;

bool nameChar(char c) { return std::islower((unsigned char) c) || std::isdigit((unsigned char) c) || c == '-' || c == '.'; }

}

void fail(std::string why) { throw Broken{std::move(why)}; }

std::string textAt(const json::Value& v, std::string_view key, std::string_view where, bool required) {
    const auto& x = v[key];
    if (x.isNull()) {
        if (required) fail(std::string(where) + std::string(key) + " is missing");
        return {};
    }
    if (!x.isString()) fail(std::string(where) + std::string(key) + " must be text");
    return x.text();
}

std::vector<std::string> textList(const json::Value& v, std::string_view key, std::string_view where) {
    std::vector<std::string> out;
    for (const auto& item : listAt(v, key, where).items()) {
        if (!item.isString()) fail(std::string(where) + std::string(key) + " must hold text only");
        out.push_back(item.text());
    }
    return out;
}

void checkName(const std::string& id, const std::string& what) {
    if (id.empty() || id.size() > kLongestName || !std::isalnum((unsigned char) id.front()))
        fail(what + " must start with a letter or digit and be at most 64 characters");
    for (char c : id)
        if (!nameChar(c)) fail(what + " may only hold lower-case letters, digits, '-' and '.'");
}

void checkTitle(const std::string& title, const std::string& what) {
    if (title.empty() || title.size() > kLongestTitle) fail(what + " must be 1 to 80 characters");
}

const json::Value& objectAt(const json::Value& v, std::string_view key, std::string_view where) {
    const auto& x = v[key];
    if (!x.isNull() && !x.isObject()) fail(std::string(where) + std::string(key) + " must be an object");
    return x;
}

const json::Value& listAt(const json::Value& v, std::string_view key, std::string_view where) {
    const auto& x = v[key];
    if (!x.isNull() && !x.isArray()) fail(std::string(where) + std::string(key) + " must be a list");
    return x;
}

}
