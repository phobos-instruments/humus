// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/integrations/IntegrationTrust.h"

#include "core/integrations/IntegrationFiles.h"
#include "core/json/Json.h"
#include "gui/app/AppSettings.h"
#include "gui/integrations/IntegrationSettings.h"

namespace hum::integrations {

namespace {

constexpr const char* kChanged = "changed";
constexpr const char* kOpaque = "opaque";
constexpr const char* kTrustKey = "integrations.trust";

json::Value allRecords() {
    auto all = json::parse(AppSettings::instance().getString(kTrustKey).toStdString());
    return all.isObject() ? all : json::Value::fromMembers({});
}

void keepAll(const json::Value::Members& members) {
    AppSettings::instance().set(kTrustKey, juce::String(json::write(json::Value::fromMembers(members))));
}

json::Value::Members without(const std::string& id) {
    json::Value::Members out;
    const auto all = allRecords();
    for (const auto& m : all.members())
        if (m.first != id) out.push_back(m);
    return out;
}

std::string heldName(Held held) {
    switch (held) {
        case Held::Changed: return kChanged;
        case Held::Opaque: return kOpaque;
        case Held::No: break;
    }
    return {};
}

Held heldNamed(const std::string& name) {
    if (name == kChanged) return Held::Changed;
    if (name == kOpaque) return Held::Opaque;
    return Held::No;
}

void keep(const std::string& id, const TrustRecord& r) {
    auto members = without(id);
    members.emplace_back(id, json::Value::fromMembers({{"fingerprint", json::Value::fromString(r.fingerprint)},
                                                       {"from", json::Value::fromString(r.from)},
                                                       {"at", json::Value::fromString(r.at)},
                                                       {"held", json::Value::fromString(heldName(r.held))},
                                                       {"code", json::Value::fromString(r.code)},
                                                       {"original", json::Value::fromString(r.original)}}));
    keepAll(members);
}

void hold(const std::string& id, TrustRecord r, Held why) {
    r.held = why;
    keep(id, r);
    IntegrationSettings::setOn(id, false);
}

std::string changedRefusal() {
    return "its code changed outside Humus since it was accepted, so Humus switched it off; switching it on again in the "
           "Integrations settings accepts the change";
}

TrustRecord withCode(const Installed& installed, TrustRecord r) {
    if (!r.code.empty() || r.fingerprint.empty()) return r;
    if (fingerprintOf(installed.folder, Counting::AsInstalled) != r.fingerprint) return r;
    r.code = codeFingerprintOf(installed.folder);
    if (r.original.empty()) r.original = r.fingerprint;
    keep(installed.manifest.id, r);
    return r;
}

}

TrustRecord IntegrationTrust::record(const std::string& id) {
    const auto all = allRecords();
    const auto& saved = all[id];
    return {saved["fingerprint"].text(), saved["from"].text(), saved["at"].text(), heldNamed(saved["held"].text()),
            saved["code"].text(), saved["original"].text()};
}

std::string IntegrationTrust::fingerprintNow(const Installed& installed) {
    return installed.builtIn ? std::string() : fingerprintOf(installed.folder, Counting::AsInstalled);
}

std::string IntegrationTrust::accept(const Installed& installed, const std::string& from) { return acceptAs(installed, from, false); }

std::string IntegrationTrust::acceptAs(const Installed& installed, const std::string& from, bool sameInstall) {
    if (installed.builtIn) return {};
    const auto id = installed.manifest.id;
    auto r = record(id);
    if (const auto opaque = opaqueFiles(installed.folder); !opaque.empty()) {
        hold(id, r, Held::Opaque);
        return opaqueRefusal(opaque.front());
    }
    const auto all = fingerprintNow(installed);
    keep(id, {all, from, juce::Time::getCurrentTime().toISO8601(true).toStdString(), Held::No, codeFingerprintOf(installed.folder),
              sameInstall && !r.original.empty() ? r.original : all});
    return {};
}

Kept IntegrationTrust::kept(const Installed& installed) {
    if (installed.builtIn || !installed.usable()) return Kept::Original;
    const auto r = withCode(installed, record(installed.manifest.id));
    if (r.held == Held::Changed || (!r.code.empty() && codeFingerprintOf(installed.folder) != r.code)) return Kept::ChangedOutside;
    if (r.original.empty() || fingerprintNow(installed) == r.original) return Kept::Original;
    return Kept::ModifiedByYou;
}

std::string IntegrationTrust::switchingOn(const Installed& installed) {
    if (installed.builtIn) return {};
    const auto r = withCode(installed, record(installed.manifest.id));
    if (r.held == Held::No && !r.code.empty() && codeFingerprintOf(installed.folder) == r.code) return {};
    return acceptAs(installed, r.from, true);
}

std::string IntegrationTrust::enforce(const Installed& installed) {
    if (installed.builtIn || !installed.usable() || !IntegrationSettings::isOn(installed.manifest.id)) return {};
    const auto id = installed.manifest.id;
    const auto r = withCode(installed, record(id));
    if (r.fingerprint.empty()) return accept(installed, r.from);
    if (!r.code.empty() && codeFingerprintOf(installed.folder) == r.code) return {};
    hold(id, r, Held::Changed);
    return changedRefusal();
}

void IntegrationTrust::forget(const std::string& id) { keepAll(without(id)); }

void IntegrationTrust::forgetMissing(const std::set<std::string>& present) {
    json::Value::Members kept;
    const auto all = allRecords();
    for (const auto& m : all.members()) {
        if (present.count(m.first) != 0) kept.push_back(m);
        else IntegrationSettings::setOn(m.first, false);
    }
    if (kept.size() != all.members().size()) keepAll(kept);
}

}
