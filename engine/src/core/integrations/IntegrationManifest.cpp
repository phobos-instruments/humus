// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "core/integrations/IntegrationManifest.h"

#include <cctype>
#include <cstddef>
#include <regex>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "core/api/HumusApi.h"
#include "core/app/Versions.h"
#include "core/integrations/Ask.h"
#include "core/integrations/ManifestReading.h"
#include "core/json/Json.h"

namespace hum::integrations {

namespace {

using reading::fail;
using reading::textAt;
using reading::textList;

void checkPattern(const std::string& pattern, const std::string& what) {
    if (pattern.empty()) return;
    try {
        const std::regex re(pattern);
        if (re.mark_count() < 1) fail(what + " needs one ( ) group around the value");
    } catch (const std::regex_error&) {
        fail(what + " is not a valid pattern");
    }
}

bool namesPlaceholder(const std::string& arg, std::size_t& at, std::string& name) {
    at = arg.find('{', at);
    if (at == std::string::npos) return false;
    const auto close = arg.find('}', at);
    if (close == std::string::npos) return false;
    name = arg.substr(at, close - at + 1);
    at = close + 1;
    return true;
}

bool wordPlaceholder(const std::string& name) {
    if (name.size() < 3) return false;
    for (std::size_t i = 1; i + 1 < name.size(); ++i)
        if (!std::islower((unsigned char) name[i])) return false;
    return true;
}

void checkArgs(const OfferSpec& o, const Manifest& m, const std::string& where) {
    const std::set<std::string> needed = o.service == Service::Get ? std::set<std::string>{kLinkSlot, kFolderSlot}
                                                                   : std::set<std::string>{kFileSlot};
    auto allowed = needed;
    for (const auto& s : m.settings)
        if (s.fillsArgs()) allowed.insert("{" + s.key + "}");
    std::set<std::string> seen;
    for (std::size_t i = 0; i < o.args.size(); ++i) {
        const auto& arg = o.args[i];
        std::size_t at = 0;
        std::string name;
        while (namesPlaceholder(arg, at, name)) {
            if (!wordPlaceholder(name)) continue;
            if (allowed.count(name) == 0) fail(where + "args use " + name + ", which this service does not fill");
            seen.insert(name);
        }
        const bool input = arg == kLinkSlot || arg == kFileSlot;
        if (input && (i == 0 || o.args[i - 1] != kEndOfOptions))
            fail(where + "args must put -- right before " + arg);
        if (!input && (arg.find(kLinkSlot) != std::string::npos || arg.find(kFileSlot) != std::string::npos))
            fail(where + "args must give the input as an argument of its own");
    }
    for (const auto& slot : needed)
        if (seen.count(slot) == 0) fail(where + "args must use " + slot);
}

void readResult(const json::Value& v, OfferSpec& o, const std::string& where) {
    const auto& r = v["result"];
    if (!r.isObject()) fail(where + "result is missing");
    if (o.service == Service::Get) {
        o.result.file = textAt(r, "file", where + "result ", true);
        if (o.result.file != kLastLine && o.result.file != kNewestFile)
            fail(where + "result file must be last-line or newest");
        return;
    }
    o.result.bpm = textAt(r, "bpm", where + "result ", false);
    o.result.key = textAt(r, "key", where + "result ", false);
    if (o.result.bpm.empty() && o.result.key.empty()) fail(where + "result needs bpm or key");
    checkPattern(o.result.bpm, where + "result bpm");
    checkPattern(o.result.key, where + "result key");
}

OfferSpec offerFrom(const json::Value& v, const Manifest& m) {
    if (!v.isObject()) fail("each entry of provides must be an object");
    OfferSpec o;
    const auto serviceText = textAt(v, "service", "provides ", true);
    const auto service = serviceNamed(serviceText);
    if (!service) fail("provides names an unknown service: " + serviceText);
    o.service = *service;
    const std::string where = "provides " + serviceText + " ";
    const auto wantText = textAt(v, "want", where, o.service == Service::Get);
    if (o.service == Service::Get) {
        const auto want = wantNamed(wantText);
        if (!want || *want == Want::Any) fail(where + "want must be sound or video");
        o.want = *want;
    } else if (!wantText.empty() && wantText != wantName(Want::Any)) {
        fail(where + "takes no want");
    }
    const auto& run = v["run"];
    if (!run.isObject()) fail(where + "run is missing");
    o.program = textAt(run, "program", where + "run ", true);
    const auto* setting = m.setting(o.program);
    if (setting == nullptr || setting->type != kProgramType)
        fail(where + "run program must name a program setting");
    o.args = textList(run, "args", where + "run ");
    checkArgs(o, m, where);
    o.progress = textAt(v, "progress", where, false);
    checkPattern(o.progress, where + "progress");
    readResult(v, o, where);
    const auto& timeout = v["timeout"];
    o.timeoutSeconds = o.service == Service::Get ? kGetTimeoutSeconds : kHearTimeoutSeconds;
    if (!timeout.isNull()) {
        if (!timeout.isNumber() || timeout.number() < 1.0 || timeout.number() > kLongestTimeoutSeconds)
            fail(where + "timeout must be between 1 and 14400 seconds");
        o.timeoutSeconds = timeout.number();
    }
    return o;
}

bool dottedNumbers(const std::string& v, std::size_t fewest, std::size_t most) {
    std::size_t parts = 1, digits = 0;
    for (char c : v) {
        if (c == '.') {
            if (digits == 0) return false;
            ++parts;
            digits = 0;
        } else if (std::isdigit((unsigned char) c)) {
            ++digits;
        } else {
            return false;
        }
    }
    return digits > 0 && parts >= fewest && parts <= most;
}

void readSettings(const json::Value& root, Manifest& m) {
    const auto& flat = reading::listAt(root, "settings", "");
    const auto& inside = reading::listAt(reading::objectAt(root, "contributes", ""), "settings", "contributes ");
    if (!flat.isNull() && !inside.isNull()) fail("settings appear twice; keep them in contributes");
    std::set<std::string> keys;
    for (const auto& s : (flat.isNull() ? inside : flat).items()) {
        m.settings.push_back(settingFrom(s));
        if (!keys.insert(m.settings.back().key).second) fail("setting " + m.settings.back().key + " appears twice");
    }
    checkSettingWhens(m.settings);
    for (const auto& s : m.settings)
        if (!s.asks().empty() && m.contributes.command(s.asks()) == nullptr)
            fail("setting " + s.key + (s.test.empty() ? " options_from" : " test") + " names no command of this integration");
    for (const auto& s : m.settings)
        if (!s.download.empty() && m.contributes.command(s.download) == nullptr)
            fail("setting " + s.key + " download names no command of this integration");
    checkSections(m.contributes.sections, m.settings);
    checkCommandsPaid(m.contributes.commands, m.settings);
}

void readBuiltIn(const json::Value& r, Manifest& m, ManifestFrom from) {
    if (from != ManifestFrom::App) fail("runtime kind must be process");
    for (const char* key : {"program", "args", "idle_seconds"})
        if (!r[key].isNull()) fail(std::string("a built-in runtime takes no ") + key);
    if (!m.contributes.menus.empty() || !m.contributes.buttons.empty()) fail("a built-in integration contributes no menus or buttons");
}

void readRuntime(const json::Value& root, Manifest& m, ManifestFrom from) {
    const auto& r = reading::objectAt(root, "runtime", "");
    const bool commands = !m.contributes.commands.empty() || providesTools(root["provides"]);
    if (r.isNull()) {
        if (commands) fail("commands and tools need a runtime to run them");
        return;
    }
    m.runtime.kind = textAt(r, "kind", "runtime ", true);
    if (m.runtime.kind == kBuiltInRuntime) {
        readBuiltIn(r, m, from);
        return;
    }
    if (!commands) fail("a runtime with no commands and no tools never runs");
    if (m.runtime.kind != kProcessRuntime) fail("runtime kind must be process");
    m.runtime.program = textAt(r, "program", "runtime ", true);
    const auto* setting = m.setting(m.runtime.program);
    if (setting == nullptr || setting->type != kProgramType) fail("runtime program must name a program setting");
    m.runtime.args = textList(r, "args", "runtime ");
    for (const auto& arg : m.runtime.args) {
        std::size_t at = 0;
        std::string name;
        while (namesPlaceholder(arg, at, name))
            if (wordPlaceholder(name) && name != kIntegrationSlot) fail("runtime args use " + name + "; only {integration} is filled");
    }
    const auto& idle = r["idle_seconds"];
    if (!idle.isNull()) {
        if (!idle.isNumber() || idle.number() < kShortestIdleSeconds || idle.number() > kLongestIdleSeconds)
            fail("runtime idle_seconds must be between 10 and 3600");
        m.runtime.idleSeconds = idle.number();
    }
}

void readVersions(const json::Value& root, Manifest& m) {
    m.humus = textAt(root, "humus", "", false);
    m.api = textAt(root, "api", "", !m.runtime.kind.empty());
    m.protocol = textAt(root, "protocol", "", !m.runtime.kind.empty());
    if (!m.humus.empty() && !dottedNumbers(m.humus, 2, 3)) fail("humus must be a version such as 0.7.0");
    if (!m.api.empty() && !dottedNumbers(m.api, 2, 2)) fail("api must be a version such as 1.1");
    if (!m.protocol.empty() && m.protocol != kProtocolVersion) fail("protocol must be " + std::string(kProtocolVersion));
}

void readPermissions(const json::Value& root, Manifest& m) {
    m.permissions = textList(root, "permissions", "");
    if (!m.permissions.empty() && m.runtime.kind.empty()) fail("only an integration with a runtime calls Humus, so only it takes permissions");
    std::set<std::string> seen;
    for (const auto& p : m.permissions) {
        if (api::humusApi().permission(p) == nullptr) fail("permissions names " + p + ", which the Humus API does not have");
        if (!seen.insert(p).second) fail("permission " + p + " appears twice");
    }
}

Manifest manifestFrom(const json::Value& root, ManifestFrom from) {
    if (!root.isObject()) fail("integration.json is not a JSON object");
    Manifest m;
    m.id = textAt(root, "id", "", true);
    reading::checkName(m.id, "id");
    m.name = textAt(root, "name", "", true);
    reading::checkTitle(m.name, "name");
    m.version = textAt(root, "version", "", true);
    m.description = textAt(root, "description", "", false);
    m.author = textAt(root, "author", "", false);
    m.homepage = textAt(root, "homepage", "", false);
    if (!m.homepage.empty() && m.homepage.rfind("https://", 0) != 0) fail("homepage must be an https:// address");
    m.contributes = contributesFrom(root["contributes"]);
    readSettings(root, m);
    readRuntime(root, m, from);
    readVersions(root, m);
    readPermissions(root, m);
    const auto& provides = reading::listAt(root, "provides", "");
    if (provides.items().empty() && m.contributes.commands.empty() && !m.builtIn())
        fail("an integration must provide a service or contribute a command");
    std::set<std::pair<Service, Want>> offered;
    std::vector<std::string> unknown;
    for (const auto& p : provides.items()) {
        if (const auto service = p.isObject() ? textAt(p, "service", "provides ", true) : std::string(); p.isObject() && !serviceNamed(service)) {
            unknown.push_back(service);
            continue;
        }
        const auto service = *serviceNamed(textAt(p, "service", "provides ", true));
        if (isPair(service)) {
            m.toolOffers.push_back(toolOfferFrom(p, service, m.builtIn() ? AnsweredBy::App : AnsweredBy::Tool));
            checkOfferSettings(m.toolOffers.back(), m.settings);
            if (!offered.insert({service, Want::Any}).second) fail("provides offers the same service twice");
            continue;
        }
        m.offers.push_back(offerFrom(p, m));
        if (!offered.insert({m.offers.back().service, m.offers.back().want}).second)
            fail("provides offers the same service twice");
    }
    if (!m.offers.empty() && !m.toolOffers.empty()) fail("provides answers services by recipes and by tools; use one");
    if (!unknown.empty() && m.offers.empty() && m.toolOffers.empty() && m.contributes.commands.empty() && !m.builtIn())
        fail("provides only services this Humus does not know (" + unknown.front() + "); a newer Humus answers them");
    return m;
}

}

const SettingSpec* Manifest::setting(std::string_view key) const {
    for (const auto& s : settings)
        if (s.key == key) return &s;
    return nullptr;
}

bool Manifest::allows(std::string_view permission) const {
    for (const auto& p : permissions)
        if (p == permission) return true;
    return false;
}

bool parseManifest(std::string_view text, Manifest& out, std::string& error, ManifestFrom from) {
    try {
        out = manifestFrom(json::parse(text), from);
        error.clear();
        return true;
    } catch (const reading::Broken& b) {
        error = b.why;
        return false;
    }
}

std::string incompatibility(const Manifest& m, const std::string& appVersion) {
    if (!m.humus.empty() && compareVersions(appVersion, m.humus) < 0) return "needs Humus " + m.humus + " or later";
    const auto& ours = api::humusApi().version;
    if (!m.api.empty()) {
        const auto want = versionParts(m.api), have = versionParts(ours);
        if (want.empty() || have.empty() || want[0] != have[0]) return "is written for the Humus API " + m.api + "; this Humus offers " + ours;
        if (compareVersions(m.api, ours) > 0) return "needs the Humus API " + m.api + "; this Humus offers " + ours;
    }
    if (!m.protocol.empty() && m.protocol != kProtocolVersion) return "speaks protocol " + m.protocol;
    return {};
}

std::string permissionRefusal(const std::string& operation, const std::string& permission) {
    return "error: " + operation + " needs the " + permission
           + " permission, and this integration does not ask for it in its integration.json";
}

std::string permissionSwitchedOff(const std::string& operation, const std::string& permission) {
    return "error: " + operation + " needs the " + permission
           + " permission, and the person using Humus switched it off for this integration; they can tick it again in Settings > "
             "Integrations, behind the integration's i button";
}

}
