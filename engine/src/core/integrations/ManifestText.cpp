// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "core/integrations/ManifestText.h"

#include <utility>

#include "hum/FileBytes.h"

namespace hum::integrations {

namespace {

using Visit = std::function<void(const std::string& key, std::string& text)>;

void visitOptional(const std::string& key, std::string& text, const Visit& visit) {
    if (!text.empty()) visit(key, text);
}

void visitInput(json::Value& input, const std::string& at, const Visit& visit) {
    if (!input["properties"].isObject()) return;
    json::Value::Members fields;
    for (const auto& [name, original] : input["properties"].members()) {
        auto field = original;
        for (const char* part : {"title", "description"}) {
            if (!field[part].isString()) continue;
            auto text = field[part].text();
            visit(at + name + "." + part, text);
            field.set(part, json::Value::fromString(text));
        }
        fields.emplace_back(name, std::move(field));
    }
    input.set("properties", json::Value::fromMembers(std::move(fields)));
}

void walk(Manifest& m, const Visit& visit) {
    const auto base = "integration." + m.id + ".";
    visit(base + "name", m.name);
    visitOptional(base + "description", m.description, visit);
    for (auto& c : m.contributes.commands) {
        const auto at = base + "command." + c.id + ".";
        visit(at + "title", c.title);
        visitOptional(at + "description", c.description, visit);
        visitInput(c.input, at + "input.", visit);
    }
    for (auto& s : m.settings) {
        const auto at = base + "setting." + s.key + ".";
        visit(at + "title", s.title);
        visitOptional(at + "description", s.description, visit);
        for (auto& o : s.options) visit(at + "option." + o.value, o.title);
        for (auto& o : s.known) {
            visitOptional(at + "known." + o.value + ".about", o.about, visit);
            visitOptional(at + "known." + o.value + ".needs", o.needs, visit);
        }
    }
    for (auto& b : m.contributes.buttons) visit(base + "action." + b.id + ".title", b.title);
    for (auto& s : m.contributes.sections) visit(base + "section." + s.page + ".title", s.title);
}

}

std::vector<ManifestString> manifestStrings(const Manifest& m) {
    auto copy = m;
    std::vector<ManifestString> out;
    walk(copy, [&out](const std::string& key, std::string& text) { out.push_back({key, text}); });
    return out;
}

void localise(Manifest& m, const Translate& translate) {
    walk(m, [&translate](const std::string& key, std::string& text) { text = translate(key, text); });
}

std::string stringsPath(const std::string& integrationFolder, const std::string& code) {
    return utf8Text(utf8Path(integrationFolder) / "translations" / utf8Path(code) / kStringsFile);
}

}
