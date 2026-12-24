// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "core/integrations/ToolOffers.h"

#include <set>
#include <string>

#include "core/integrations/Ask.h"
#include "core/integrations/ManifestReading.h"

namespace hum::integrations {

namespace {

using reading::fail;
using reading::textAt;

constexpr const char* kRecipeOnly[] = {"run", "want", "progress", "result", "timeout"};

void readTool(const json::Value& entry, ToolOfferSpec& o, AnsweredBy by, const std::string& where) {
    if (by == AnsweredBy::App) {
        for (const char* key : {"tool", "check"})
            if (!entry[key].isNull()) fail(where + "is answered inside Humus, so it takes no " + key);
        return;
    }
    o.tool = textAt(entry, "tool", where, true);
    reading::checkName(o.tool, where + "tool");
    o.check = textAt(entry, "check", where, false);
    if (!o.check.empty()) reading::checkName(o.check, where + "check");
}

}

bool providesTools(const json::Value& provides) {
    if (!provides.isArray()) return false;
    for (const auto& p : provides.items()) {
        if (!p.isObject() || !p["service"].isString()) continue;
        if (const auto s = serviceNamed(p["service"].text()); s && isPair(*s)) return true;
    }
    return false;
}

ToolOfferSpec toolOfferFrom(const json::Value& entry, Service service, AnsweredBy by) {
    const std::string where = "provides " + std::string(serviceName(service)) + " ";
    for (const char* key : kRecipeOnly)
        if (!entry[key].isNull()) fail(where + "is answered by a tool, so it takes no " + key);
    ToolOfferSpec o;
    o.service = service;
    readTool(entry, o, by, where);
    o.model = textAt(entry, "model", where, false);
    o.paid = entry["paid"];
    if (!o.paid.isNull() && !o.paid.isBool() && !o.paid.isObject()) fail(where + "paid must be true, or the settings it is paid with");
    std::set<std::string> seen;
    for (const auto& hint : reading::textList(entry, "hints", where)) {
        if (!seen.insert(hint).second) fail(where + "names the hint " + hint + " twice");
        if (knownHint(service, hint)) o.hints.push_back(hint);
    }
    return o;
}

void checkOfferSettings(const ToolOfferSpec& offer, const std::vector<SettingSpec>& settings) {
    const std::string where = "provides " + std::string(serviceName(offer.service)) + " ";
    if (offer.paid.isObject()) checkWhen(offer.paid, where + "paid ", settings);
    if (offer.model.empty()) return;
    for (const auto& s : settings)
        if (s.key == offer.model && s.type == kChoiceType) return;
    fail(where + "model names no choice setting of this integration");
}

}
