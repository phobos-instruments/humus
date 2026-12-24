// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/integrations/IntegrationCommands.h"

#include <cstddef>
#include <set>

#include "core/app/AppPaths.h"
#include "gui/app/AppSettings.h"
#include "gui/integrations/IntegrationFacts.h"
#include "gui/integrations/IntegrationPackage.h"
#include "gui/integrations/IntegrationSettings.h"
#include "gui/integrations/IntegrationTrust.h"
#include "gui/integrations/IntegrationsStore.h"

namespace hum::integrations {

namespace {

constexpr const char* kUserFolder = "--user-folder";
constexpr const char* kYes = "--yes";
constexpr const char* kOn = "--on";
constexpr const char* kReplaceMine = "--replace-mine";
constexpr const char* kTsv = "--tsv";
constexpr const char* kAcceptChange = "--accept-change";
constexpr std::size_t kIdColumn = 18, kVersionColumn = 10, kStateColumn = 5;

std::string padded(const std::string& text, std::size_t width) {
    return text + std::string(text.size() < width ? width - text.size() : 1, ' ');
}

struct Parsed {
    std::vector<std::string> words;
    std::set<std::string> flags;
    std::string userFolder;
};

Parsed parse(const std::vector<std::string>& args) {
    Parsed p;
    for (std::size_t i = 0; i < args.size(); ++i) {
        if (args[i] == kUserFolder && i + 1 < args.size()) p.userFolder = args[++i];
        else if (args[i].rfind("--", 0) == 0) p.flags.insert(args[i]);
        else p.words.push_back(args[i]);
    }
    return p;
}

void useUserFolder(const std::string& folder) {
    if (folder.empty()) return;
    const auto root = fileAt(folder);
    root.createDirectory();
    userRootForTesting() = root;
    AppSettings::instance().useFile(root.getChildFile("settings.xml"));
}

std::string keptWord(const Installed& i) {
    if (i.builtIn) return "built-in";
    switch (IntegrationTrust::kept(i)) {
        case Kept::ModifiedByYou: return "modified";
        case Kept::ChangedOutside: return "changed-outside";
        case Kept::Original: break;
    }
    return "original";
}

int list(const Parsed& p, std::ostream& out) {
    const auto on = IntegrationSettings::switchedOn();
    const bool tsv = p.flags.count(kTsv) != 0;
    for (const auto& i : IntegrationsStore::listed()) {
        if (!i.usable()) continue;
        const auto& m = i.manifest;
        const std::string state = on.count(m.id) != 0 ? "on" : "off";
        if (tsv) {
            out << m.id << '\t' << m.version << '\t' << state << '\t' << keptWord(i) << '\t' << m.name << '\n';
            continue;
        }
        out << padded(m.id, kIdColumn) << padded(m.version, kVersionColumn) << padded(state, kStateColumn) << keptWord(i)
            << '\n';
    }
    return 0;
}

bool switchOn(const std::string& id, bool acceptChange, std::ostream& out) {
    Installed installed;
    if (!IntegrationsStore::installed(id, installed)) {
        out << "no integration " << id << " is installed\n";
        return false;
    }
    if (!installed.builtIn && IntegrationTrust::kept(installed) == Kept::ChangedOutside && !acceptChange) {
        out << "cannot switch " << id << " on: its code changed outside Humus since it was accepted; add " << kAcceptChange
            << " to accept the change and switch it on\n";
        return false;
    }
    if (const auto why = IntegrationTrust::switchingOn(installed); !why.empty()) {
        out << "cannot switch " << id << " on: " << why << '\n';
        return false;
    }
    IntegrationSettings::setOn(id, true);
    out << "switched " << id << " on\n";
    return true;
}

int install(const Parsed& p, std::ostream& out) {
    if (p.words.size() < 2) return 2;
    const auto zip = fileAt(p.words[1]);
    IntegrationPackage package(zip);
    if (!package.ok()) {
        out << "cannot install " << p.words[1] << ": " << package.error() << '\n';
        return 1;
    }
    const auto& m = package.contents().manifest;
    out << summaryText(summaryForInstall(package)).toStdString() << '\n';
    if (package.replacesChanges() && p.flags.count(kReplaceMine) == 0) {
        out << "kept your changes to " << m.id << "; add " << kReplaceMine << " to replace them with " << m.version << '\n';
        return 0;
    }
    if (p.flags.count(kYes) == 0) {
        out << "not installed yet; add " << kYes << " to install " << m.name << ' ' << m.version << '\n';
        return 0;
    }
    std::string id, error;
    if (!package.install(id, error)) {
        out << "could not install " << m.id << ": " << error << '\n';
        return 1;
    }
    out << "installed " << id << ' ' << m.version << '\n';
    if (p.flags.count(kOn) != 0 && !switchOn(id, false, out)) return 1;
    return 0;
}

int switchTo(const Parsed& p, bool on, std::ostream& out) {
    if (p.words.size() < 2) return 2;
    const auto& id = p.words[1];
    if (on) return switchOn(id, p.flags.count(kAcceptChange) != 0, out) ? 0 : 1;
    Installed installed;
    if (!IntegrationsStore::installed(id, installed)) {
        out << "no integration " << id << " is installed\n";
        return 1;
    }
    IntegrationSettings::setOn(id, false);
    out << "switched " << id << " off\n";
    return 0;
}

int uninstall(const Parsed& p, std::ostream& out) {
    if (p.words.size() < 2) return 2;
    std::string error;
    if (!IntegrationsStore::uninstall(p.words[1], error)) {
        out << "could not uninstall " << p.words[1] << ": " << error << '\n';
        return 1;
    }
    out << "uninstalled " << p.words[1] << '\n';
    return 0;
}

}

bool isIntegrationCommand(const std::string& sub) {
    return sub == "list" || sub == "install" || sub == "on" || sub == "off" || sub == "uninstall";
}

int runIntegrationCommand(const std::vector<std::string>& args, std::ostream& out) {
    const auto p = parse(args);
    if (p.words.empty()) return 2;
    useUserFolder(p.userFolder);
    const auto& sub = p.words[0];
    if (sub == "list") return list(p, out);
    if (sub == "install") return install(p, out);
    if (sub == "on" || sub == "off") return switchTo(p, sub == "on", out);
    if (sub == "uninstall") return uninstall(p, out);
    return 2;
}

}
