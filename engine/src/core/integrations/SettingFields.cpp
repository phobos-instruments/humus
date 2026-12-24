// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "core/integrations/SettingFields.h"

#include <cctype>
#include <cstddef>
#include <set>

#include "core/integrations/ManifestReading.h"

namespace hum::integrations {

namespace {

using reading::fail;
using reading::textAt;

constexpr std::size_t kLongestKey = 32;

const std::set<std::string>& knownTypes() {
    static const std::set<std::string> types{kProgramType, kTextType, kUrlType, kNumberType, kBooleanType,
                                             kChoiceType, kFileType, kFolderType, kSecretType};
    return types;
}

void checkKey(const std::string& key) {
    if (key.empty() || key.size() > kLongestKey || !std::isalpha((unsigned char) key.front()))
        fail("a setting key must start with a letter and be at most 32 characters");
    for (char c : key)
        if (!std::isalnum((unsigned char) c) && c != '_') fail("setting key '" + key + "' may only hold letters, digits and _");
    if (key == "link" || key == "folder" || key == "file" || key == "integration") fail("setting key '" + key + "' is one Humus fills");
}

void readLegacy(const json::Value& v, SettingSpec& s, const std::string& where) {
    s.type = textAt(v, "kind", where, true);
    if (s.type != kProgramType && s.type != kTextType) fail(where + "kind must be program or text");
    s.title = textAt(v, "label", where, false);
}

void readKnown(const json::Value& v, SettingSpec& s, const std::string& where) {
    for (const auto& o : reading::listAt(v, "known", where).items()) {
        if (!o.isObject()) fail(where + "each known option must be an object");
        Option opt;
        opt.value = textAt(o, "value", where + "known option ", true);
        opt.about = textAt(o, "about", where + "known option ", false);
        opt.needs = textAt(o, "needs", where + "known option ", false);
        s.known.push_back(opt);
    }
    if (!s.known.empty() && s.optionsFrom.empty()) fail(where + "known goes with options_from");
}

void readOptions(const json::Value& v, SettingSpec& s, const std::string& where) {
    s.optionsFrom = textAt(v, "options_from", where, false);
    if (!s.optionsFrom.empty()) reading::checkName(s.optionsFrom, where + "options_from");
    for (const auto& o : reading::listAt(v, "options", where).items()) {
        if (!o.isObject()) fail(where + "each option must be an object");
        Option opt{textAt(o, "value", where + "option ", true), textAt(o, "title", where + "option ", false)};
        if (opt.title.empty()) opt.title = opt.value;
        s.options.push_back(opt);
    }
    if (s.options.empty() == s.optionsFrom.empty()) fail(where + "needs options or options_from, one of the two");
    s.download = textAt(v, "download", where, false);
    if (!s.download.empty()) reading::checkName(s.download, where + "download");
    if (!s.download.empty() && s.optionsFrom.empty()) fail(where + "download goes with options_from");
    readKnown(v, s, where);
}

bool optionListed(const SettingSpec& s, const std::string& value) {
    for (const auto& o : s.options)
        if (o.value == value) return true;
    return false;
}

void checkFallback(const SettingSpec& s, const std::string& where) {
    const auto& d = s.fallback;
    if (d.isNull()) return;
    if (s.type == kSecretType || s.type == kProgramType) fail(where + "a " + s.type + " takes no default");
    if (s.type == kBooleanType && !d.isBool()) fail(where + "default must be true or false");
    if (s.type == kNumberType) {
        if (!d.isNumber()) fail(where + "default must be a number");
        if ((s.minimum.isNumber() && d.number() < s.minimum.number()) || (s.maximum.isNumber() && d.number() > s.maximum.number()))
            fail(where + "default lies outside minimum and maximum");
    }
    const bool textual = s.type != kBooleanType && s.type != kNumberType;
    if (textual && !d.isString()) fail(where + "default must be text");
    if (s.type == kUrlType && d.text().rfind("http://", 0) != 0 && d.text().rfind("https://", 0) != 0)
        fail(where + "default must start with http:// or https://");
    if (s.type == kChoiceType && !s.options.empty() && !optionListed(s, d.text())) fail(where + "default is not one of its options");
}

void readTyped(const json::Value& v, SettingSpec& s, const std::string& where) {
    s.type = textAt(v, "type", where, true);
    if (knownTypes().count(s.type) == 0)
        fail(where + "type must be text, url, number, boolean, choice, file, folder, program or secret");
    s.title = textAt(v, "title", where, false);
    s.description = textAt(v, "description", where, false);
    s.fallback = v["default"];
    s.minimum = v["minimum"];
    s.maximum = v["maximum"];
    if (s.type == kChoiceType) readOptions(v, s, where);
    else if (v.has("download") || v.has("known")) fail(where + "only a choice takes download and known");
    s.test = textAt(v, "test", where, false);
    if (!s.test.empty() && s.type != kUrlType) fail(where + "only a url takes test");
    if (!s.test.empty()) reading::checkName(s.test, where + "test");
    if (s.type == kFileType) s.pattern = textAt(v, "pattern", where, false);
    if ((!s.minimum.isNull() || !s.maximum.isNull()) && s.type != kNumberType) fail(where + "only a number takes minimum and maximum");
    if ((!s.minimum.isNull() && !s.minimum.isNumber()) || (!s.maximum.isNull() && !s.maximum.isNumber()))
        fail(where + "minimum and maximum must be numbers");
    checkFallback(s, where);
}

}

SettingSpec settingFrom(const json::Value& v) {
    if (!v.isObject()) fail("each setting must be an object");
    SettingSpec s;
    s.key = textAt(v, "key", "setting ", true);
    checkKey(s.key);
    const std::string where = "setting " + s.key + " ";
    if (v.has("kind") && v.has("type")) fail(where + "has both kind and type; type is the current name");
    if (v.has("kind")) readLegacy(v, s, where);
    else readTyped(v, s, where);
    if (s.title.empty()) s.title = s.key;
    reading::checkTitle(s.title, where + "title");
    s.look = reading::textList(v, "look", where);
    if (!s.look.empty() && s.type != kProgramType) fail(where + "only a program takes look");
    for (const auto& name : s.look)
        if (name.empty() || name.find_first_of("/\\") != std::string::npos) fail(where + "look must name programs, not paths");
    s.when = reading::objectAt(v, "when", where);
    if (v.has("required") && !v["required"].isBool()) fail(where + "required must be true or false");
    s.required = v["required"].truthy();
    return s;
}

std::vector<Option> described(const SettingSpec& s, std::vector<Option> options) {
    for (auto& o : options)
        for (const auto& k : s.known)
            if (k.value == o.value) {
                o.about = k.about;
                o.needs = k.needs;
            }
    return options;
}

void checkWhen(const json::Value& when, const std::string& where, const std::vector<SettingSpec>& settings, const SettingSpec* self) {
    for (const auto& [key, wanted] : when.members()) {
        const SettingSpec* other = nullptr;
        for (const auto& o : settings)
            if (o.key == key) other = &o;
        if (other == nullptr || other == self) fail(where + "names " + key + ", which is not " + (self == nullptr ? "a" : "another") + " setting");
        if (other->type == kSecretType) fail(where + "cannot depend on a secret");
        const auto values = wanted.isArray() ? wanted.items() : json::Value::Items{wanted};
        for (const auto& value : values) {
            if (!value.isString() && !value.isBool() && !value.isNumber()) fail(where + key + " must be a value or a list of values");
            if (other->type == kChoiceType && !other->options.empty() && !optionListed(*other, value.text()))
                fail(where + key + " names '" + value.text() + "', which is not one of its options");
        }
    }
}

void checkSettingWhens(const std::vector<SettingSpec>& settings) {
    for (const auto& s : settings) checkWhen(s.when, "setting " + s.key + " when ", settings, &s);
}

}
