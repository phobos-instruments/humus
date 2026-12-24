// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/integrations/IntegrationSettings.h"

#include <utility>

#include "core/json/Json.h"
#include "gui/app/AppSettings.h"

namespace hum::integrations {

namespace {

constexpr const char* kOnKey = "integrations.on";
constexpr const char* kOptionsSuffix = ".options";
constexpr const char* kAiClientsKey = "ai-clients";
constexpr const char* kGrantedKey = "permissions-granted";

juce::String valueKey(const std::string& id, const std::string& key) {
    return "integrations." + juce::String(id) + "." + juce::String(key);
}

juce::String serviceKey(Service service) {
    return "services." + juce::String(std::string(serviceName(service))) + ".by";
}

std::set<std::string> idsIn(const char* key) {
    std::set<std::string> out;
    for (const auto& id : juce::StringArray::fromTokens(AppSettings::instance().getString(key), ",", {}))
        if (const auto t = id.trim(); t.isNotEmpty()) out.insert(t.toStdString());
    return out;
}

json::Value grantsOf(const std::string& id) {
    return json::parse(AppSettings::instance().getString(valueKey(id, kGrantedKey)).toStdString());
}

void keepGrants(const std::string& id, const std::vector<std::string>& granted) {
    json::Value::Items list;
    for (const auto& p : granted) list.push_back(json::Value::fromString(p));
    AppSettings::instance().set(valueKey(id, kGrantedKey), juce::String(json::write(json::Value::fromItems(std::move(list)))));
}

void keepId(const char* key, const std::string& id, bool kept) {
    auto ids = idsIn(key);
    if (kept) ids.insert(id);
    else ids.erase(id);
    juce::StringArray list;
    for (const auto& i : ids) list.add(juce::String(i));
    AppSettings::instance().set(key, list.joinIntoString(","));
}

}

std::set<std::string> IntegrationSettings::switchedOn() { return idsIn(kOnKey); }

bool IntegrationSettings::isOn(const std::string& id) { return switchedOn().count(id) != 0; }

void IntegrationSettings::setOn(const std::string& id, bool on) { keepId(kOnKey, id, on); }

std::string IntegrationSettings::value(const std::string& id, const std::string& key) {
    return AppSettings::instance().getString(valueKey(id, key)).toStdString();
}

void IntegrationSettings::setValue(const std::string& id, const std::string& key, const std::string& value) {
    AppSettings::instance().set(valueKey(id, key), juce::String(value));
}

std::vector<Option> IntegrationSettings::cachedOptions(const std::string& id, const std::string& key) {
    std::vector<Option> out;
    const auto saved = json::parse(AppSettings::instance().getString(valueKey(id, key) + kOptionsSuffix).toStdString());
    for (const auto& o : saved.items()) {
        Option opt{o["value"].text(), o["title"].text()};
        if (o["downloaded"].isBool()) opt.downloaded = o["downloaded"].truthy() ? Downloaded::Yes : Downloaded::No;
        if (o["bytes"].isNumber()) opt.bytes = o["bytes"].number();
        if (o["runs"].isBool()) opt.runs = o["runs"].truthy();
        if (o["can_download"].isBool()) opt.canDownload = o["can_download"].truthy();
        opt.page = o["page"].text();
        out.push_back(opt);
    }
    return out;
}

void IntegrationSettings::cacheOptions(const std::string& id, const std::string& key, const std::vector<Option>& options) {
    json::Value::Items list;
    for (const auto& o : options) {
        auto saved = json::Value::fromMembers({{"value", json::Value::fromString(o.value)}, {"title", json::Value::fromString(o.title)}});
        if (o.downloaded != Downloaded::Unknown) saved.set("downloaded", json::Value::fromBool(o.downloaded == Downloaded::Yes));
        if (o.bytes > 0.0) saved.set("bytes", json::Value::fromDouble(o.bytes));
        if (!o.runs) saved.set("runs", json::Value::fromBool(false));
        if (!o.canDownload) saved.set("can_download", json::Value::fromBool(false));
        if (!o.page.empty()) saved.set("page", json::Value::fromString(o.page));
        list.push_back(std::move(saved));
    }
    AppSettings::instance().set(valueKey(id, key) + kOptionsSuffix, juce::String(json::write(json::Value::fromItems(std::move(list)))));
}

bool IntegrationSettings::aiClientsMay(const std::string& id) {
    return AppSettings::instance().getInt(valueKey(id, kAiClientsKey), 0) != 0;
}

void IntegrationSettings::letAiClients(const std::string& id, bool may) {
    AppSettings::instance().set(valueKey(id, kAiClientsKey), may ? 1 : 0);
}

bool IntegrationSettings::grants(const std::string& id, const std::string& permission) {
    const auto granted = grantsOf(id);
    if (!granted.isArray()) return true;
    for (const auto& p : granted.items())
        if (p.text() == permission) return true;
    return false;
}

void IntegrationSettings::grant(const std::string& id, const std::vector<std::string>& asked, const std::string& permission, bool allowed) {
    std::vector<std::string> granted;
    for (const auto& p : asked)
        if (p == permission ? allowed : grants(id, p)) granted.push_back(p);
    keepGrants(id, granted);
}

void IntegrationSettings::grantNothingNew(const std::string& id, const std::vector<std::string>& askedBefore) {
    if (!grantsOf(id).isArray()) keepGrants(id, askedBefore);
}

void IntegrationSettings::forgetGrants(const std::string& id) { AppSettings::instance().set(valueKey(id, kGrantedKey), juce::String()); }

std::string IntegrationSettings::answeredBy(Service service) {
    return AppSettings::instance().getString(serviceKey(service)).toStdString();
}

void IntegrationSettings::setAnsweredBy(Service service, const std::string& id) {
    AppSettings::instance().set(serviceKey(service), juce::String(id));
}

}
