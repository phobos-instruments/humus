// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "core/integrations/Contributes.h"

#include <algorithm>
#include <set>

#include "core/api/SchemaCheck.h"
#include "core/integrations/ManifestReading.h"
#include "core/integrations/SettingFields.h"

namespace hum::integrations {

namespace {

using reading::fail;
using reading::textAt;

const std::set<std::string>& popupKeys() {
    static const std::set<std::string> keys{"type", "title", "description", "default", "enum", "minimum", "maximum"};
    return keys;
}

const std::set<std::string>& popupTypes() {
    static const std::set<std::string> types{"string", "number", "integer", "boolean"};
    return types;
}

void checkField(const std::string& name, const json::Value& field, const std::string& where) {
    if (!field.isObject()) fail(where + name + " must be an object");
    const auto type = textAt(field, "type", where + name + " ", true);
    if (popupTypes().count(type) == 0) fail(where + name + " type must be string, number, integer or boolean; the popup draws only those");
    for (const auto& [key, value] : field.members())
        if (popupKeys().count(key) == 0)
            fail(where + name + " uses " + key + ", which the popup does not draw; it takes type, title, description, default, enum, minimum and maximum");
    if (field.has("enum") && (type != "string" || !field["enum"].isArray() || field["enum"].items().empty()))
        fail(where + name + " enum must be a list of words on a string");
    if (field.has("default") && !api::schemaProblems(field, field["default"]).empty())
        fail(where + name + " default must fit its own type, minimum, maximum and enum");
}

void checkInput(const json::Value& input, const std::string& where) {
    if (input.isNull()) return;
    if (!input.isObject() || input["type"].text() != "object") fail(where + "input must be a JSON Schema of type object");
    const auto& props = reading::objectAt(input, "properties", where + "input ");
    for (const auto& [name, field] : props.members()) checkField(name, field, where + "input ");
    for (const auto& r : reading::textList(input, "required", where + "input "))
        if (!props.has(r)) fail(where + "input requires " + r + " but never describes it");
}

CommandSpec commandFrom(const json::Value& v) {
    if (!v.isObject()) fail("each command must be an object");
    CommandSpec c;
    c.id = textAt(v, "id", "command ", true);
    reading::checkName(c.id, "command id");
    const std::string where = "command " + c.id + " ";
    c.title = textAt(v, "title", where, true);
    reading::checkTitle(c.title, where + "title");
    c.description = textAt(v, "description", where, false);
    c.input = v["input"];
    checkInput(c.input, where);
    const auto result = textAt(v, "result", where, false);
    if (!result.empty()) c.result = result;
    if (c.result != kNoResult && c.result != kFileResult && c.result != kTextResult)
        fail(where + "result must be none, file or text");
    c.paid = v["paid"];
    if (!c.paid.isNull() && !c.paid.isBool() && !c.paid.isObject()) fail(where + "paid must be true, or the settings it is paid with");
    return c;
}

const std::set<std::string>& whenKeysOn(const std::string& on) {
    static const std::set<std::string> slot{"slot", "class", "role"};
    static const std::set<std::string> box{"class", "role", "param", "action"};
    static const std::set<std::string> canvas{};
    return on == kOnSlot ? slot : on == kOnBox ? box : canvas;
}

MenuSpec menuFrom(const json::Value& v, const Contributes& c) {
    if (!v.isObject()) fail("each menu must be an object");
    MenuSpec m;
    m.command = textAt(v, "command", "menu ", true);
    const std::string where = "menu " + m.command + " ";
    const auto* command = c.command(m.command);
    if (command == nullptr) fail(where + "names no command of this integration");
    m.on = textAt(v, "on", where, true);
    if (m.on != kOnSlot && m.on != kOnBox && m.on != kOnCanvas) fail(where + "on must be slot, box or canvas");
    if (command->result == kFileResult && m.on != kOnSlot) fail(where + "puts a file somewhere, so it can only sit on a slot");
    m.group = textAt(v, "group", where, false);
    if (!m.group.empty() && m.group != kGenerateGroup) fail(where + "group must be generate or left out");
    for (const auto& [key, wanted] : reading::objectAt(v, "when", where).members()) {
        if (whenKeysOn(m.on).count(key) == 0) fail(where + "when cannot ask for " + key + " on a " + m.on);
        std::vector<std::string> values;
        for (const auto& w : wanted.isArray() ? wanted.items() : json::Value::Items{wanted}) {
            if (!w.isString() || w.text().empty()) fail(where + "when " + key + " must be a word or a list of words");
            if (key == "slot" && w.text() != "sound" && w.text() != "video" && w.text() != "picture")
                fail(where + "when slot must be sound, video or picture");
            values.push_back(w.text());
        }
        m.when.emplace_back(key, values);
    }
    if (m.on == kOnSlot && m.when.empty()) fail(where + "on a slot must say which slots in when");
    return m;
}

ButtonSpec buttonFrom(const json::Value& v, const Contributes& c) {
    if (!v.isObject()) fail("each settings action must be an object");
    ButtonSpec b{textAt(v, "id", "settings action ", true), textAt(v, "title", "settings action ", true),
                 textAt(v, "command", "settings action ", true)};
    reading::checkName(b.id, "settings action id");
    if (c.command(b.command) == nullptr) fail("settings action " + b.id + " names no command of this integration");
    return b;
}

SectionSpec sectionFrom(const json::Value& v) {
    if (!v.isObject()) fail("each section must be an object");
    SectionSpec s;
    s.page = textAt(v, "page", "section ", true);
    if (std::find(kSectionPages.begin(), kSectionPages.end(), s.page) == kSectionPages.end())
        fail("section page must be audio, graphics, midi or video, not " + s.page);
    const std::string where = "section on " + s.page + " ";
    s.title = textAt(v, "title", where, true);
    reading::checkTitle(s.title, where + "title");
    s.settings = reading::textList(v, "settings", where);
    if (s.settings.empty()) fail(where + "must list the settings it shows");
    return s;
}

}

const CommandSpec* Contributes::command(std::string_view id) const {
    for (const auto& c : commands)
        if (c.id == id) return &c;
    return nullptr;
}

Contributes contributesFrom(const json::Value& v) {
    Contributes c;
    if (v.isNull()) return c;
    if (!v.isObject()) fail("contributes must be an object");
    std::set<std::string> seen;
    for (const auto& cv : reading::listAt(v, "commands", "contributes ").items()) {
        c.commands.push_back(commandFrom(cv));
        if (!seen.insert(c.commands.back().id).second) fail("command " + c.commands.back().id + " appears twice");
    }
    for (const auto& mv : reading::listAt(v, "menus", "contributes ").items()) c.menus.push_back(menuFrom(mv, c));
    for (const auto& bv : reading::listAt(v, "actions", "contributes ").items()) c.buttons.push_back(buttonFrom(bv, c));
    std::set<std::string> pages;
    for (const auto& sv : reading::listAt(v, "sections", "contributes ").items()) {
        c.sections.push_back(sectionFrom(sv));
        if (!pages.insert(c.sections.back().page).second) fail("two sections on " + c.sections.back().page + "; an integration has one to a page");
    }
    return c;
}

void checkCommandsPaid(const std::vector<CommandSpec>& commands, const std::vector<SettingSpec>& settings) {
    for (const auto& c : commands)
        if (c.paid.isObject()) checkWhen(c.paid, "command " + c.id + " paid ", settings);
}

void checkSections(const std::vector<SectionSpec>& sections, const std::vector<SettingSpec>& settings) {
    for (const auto& s : sections) {
        std::set<std::string> seen;
        for (const auto& key : s.settings) {
            if (std::none_of(settings.begin(), settings.end(), [&key](const SettingSpec& spec) { return spec.key == key; }))
                fail("section on " + s.page + " shows " + key + ", which is no setting of this integration");
            if (!seen.insert(key).second) fail("section on " + s.page + " shows " + key + " twice");
        }
    }
}

}
