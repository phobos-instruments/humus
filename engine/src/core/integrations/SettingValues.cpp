// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "core/integrations/SettingValues.h"

#include <cmath>
#include <cstddef>
#include <cstdlib>
#include <sstream>

namespace hum::integrations {

namespace {

constexpr const char* kTrue = "true";

bool parsedNumber(const std::string& text, double& out) {
    char* end = nullptr;
    out = std::strtod(text.c_str(), &end);
    return !text.empty() && end != text.c_str() && *end == '\0' && std::isfinite(out);
}

std::string fallbackText(const json::Value& v) {
    if (v.isNull()) return {};
    if (v.isBool()) return v.truthy() ? kTrue : "false";
    if (v.isString()) return v.text();
    return json::write(v);
}

bool listed(const SettingSpec& s, const std::string& value) {
    for (const auto& o : s.options)
        if (o.value == value) return true;
    return false;
}

bool matches(const json::Value& wanted, const std::string& text) {
    if (wanted.isBool()) return text == (wanted.truthy() ? kTrue : "false");
    double n = 0.0;
    if (wanted.isNumber()) return parsedNumber(text, n) && n == wanted.number();
    return wanted.text() == text;
}

const SettingSpec* named(const std::vector<SettingSpec>& all, const std::string& key) {
    for (const auto& s : all)
        if (s.key == key) return &s;
    return nullptr;
}

bool shownWithin(const SettingSpec& s, const std::vector<SettingSpec>& all, const StoredSetting& stored, std::size_t depth) {
    if (depth > all.size()) return false;
    for (const auto& [key, wanted] : s.when.members()) {
        const auto* other = named(all, key);
        if (other == nullptr || !shownWithin(*other, all, stored, depth + 1)) return false;
        const auto text = settingText(*other, stored(*other));
        const auto values = wanted.isArray() ? wanted.items() : json::Value::Items{wanted};
        bool any = false;
        for (const auto& v : values) any = any || matches(v, text);
        if (!any) return false;
    }
    return true;
}

}

std::string settingText(const SettingSpec& s, const std::string& stored) {
    return stored.empty() ? fallbackText(s.fallback) : stored;
}

json::Value settingValue(const SettingSpec& s, const std::string& stored) {
    const auto text = settingText(s, stored);
    if (s.type == kBooleanType) return json::Value::fromBool(text == kTrue);
    if (text.empty()) return {};
    double n = 0.0;
    if (s.type == kNumberType) return parsedNumber(text, n) ? json::Value::fromDouble(n) : json::Value();
    return json::Value::fromString(text);
}

bool settingShown(const SettingSpec& s, const std::vector<SettingSpec>& all, const StoredSetting& stored) {
    return shownWithin(s, all, stored, 0);
}

bool paidNow(const json::Value& paid, const std::vector<SettingSpec>& all, const StoredSetting& stored) {
    if (!paid.isObject()) return paid.truthy();
    SettingSpec with;
    with.when = paid;
    return settingShown(with, all, stored);
}

bool offerCosts(const ToolOfferSpec& offer, const std::vector<SettingSpec>& all, const StoredSetting& stored) {
    return paidNow(offer.paid, all, stored);
}

bool anythingCosts(const Manifest& m, const StoredSetting& stored) {
    for (const auto& o : m.toolOffers)
        if (offerCosts(o, m.settings, stored)) return true;
    for (const auto& c : m.contributes.commands)
        if (paidNow(c.paid, m.settings, stored)) return true;
    return false;
}

bool settingRequired(const Manifest& m, const SettingSpec& s) {
    return s.required || (m.runtime.kind == kProcessRuntime && s.key == m.runtime.program);
}

SettingFault settingFault(const SettingSpec& s, const std::string& typed) {
    if (typed.empty()) return s.required ? SettingFault::Needed : SettingFault::None;
    double n = 0.0;
    if (s.type == kNumberType) {
        if (!parsedNumber(typed, n)) return SettingFault::NotANumber;
        if ((s.minimum.isNumber() && n < s.minimum.number()) || (s.maximum.isNumber() && n > s.maximum.number()))
            return SettingFault::OutOfRange;
    }
    if (s.type == kUrlType && typed.rfind("http://", 0) != 0 && typed.rfind("https://", 0) != 0) return SettingFault::NotALink;
    if (s.type == kChoiceType && s.optionsFrom.empty() && !listed(s, typed)) return SettingFault::NotAnOption;
    return SettingFault::None;
}

std::vector<const SettingSpec*> missingSettings(const Manifest& m, const StoredSetting& stored) {
    std::vector<const SettingSpec*> out;
    for (const auto& s : m.settings)
        if (settingRequired(m, s) && settingShown(s, m.settings, stored) && settingText(s, stored(s)).empty()) out.push_back(&s);
    return out;
}

json::Value settingsObject(const Manifest& m, const StoredSetting& stored) {
    auto out = json::Value::fromMembers({});
    for (const auto& s : m.settings) out.set(s.key, settingValue(s, stored(s)));
    return out;
}

std::vector<Option> optionsFromAnswer(const json::Value& structured, const std::string& text) {
    std::vector<Option> out;
    if (structured["options"].isArray()) {
        for (const auto& o : structured["options"].items()) {
            if (out.size() >= kMostOptions) break;
            Option opt{o.isObject() ? o["value"].text() : o.text(), o["title"].text()};
            if (opt.title.empty()) opt.title = opt.value;
            if (o["downloaded"].isBool()) opt.downloaded = o["downloaded"].truthy() ? Downloaded::Yes : Downloaded::No;
            if (o["bytes"].isNumber() && o["bytes"].number() > 0.0) opt.bytes = o["bytes"].number();
            opt.inMemory = o["in_memory"].isBool() && o["in_memory"].truthy();
            opt.runs = !o["runs"].isBool() || o["runs"].truthy();
            opt.canDownload = !o["can_download"].isBool() || o["can_download"].truthy();
            if (o["page"].text().rfind("https://", 0) == 0) opt.page = o["page"].text();
            if (!opt.value.empty()) out.push_back(opt);
        }
        return out;
    }
    std::istringstream lines(text);
    for (std::string line; std::getline(lines, line) && out.size() < kMostOptions;) {
        while (!line.empty() && (line.back() == '\r' || line.back() == ' ')) line.pop_back();
        if (!line.empty()) out.push_back({line, line});
    }
    return out;
}

}
