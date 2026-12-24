// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/integrations/IntegrationsStore.h"

#include <memory>
#include <set>

#include <HumBuildId.h>

#include "core/app/AppPaths.h"
#include "core/integrations/BuiltInManifests.h"
#include "core/integrations/CommandMenus.h"
#include "core/integrations/ManifestText.h"
#include "core/integrations/ProgramSearch.h"
#include "core/integrations/Recipe.h"
#include "core/integrations/ServiceRegistry.h"
#include "core/integrations/ToolProvider.h"
#include "gui/common/Languages.h"
#include "gui/integrations/BuiltInSound.h"
#include "gui/integrations/ChatProvider.h"
#include "gui/integrations/Hearing.h"
#include "gui/integrations/IntegrationEdits.h"
#include "gui/integrations/IntegrationPackage.h"
#include "gui/integrations/IntegrationSettings.h"
#include "gui/integrations/IntegrationsLoaded.h"
#include "gui/integrations/IntegrationTrust.h"
#include "gui/integrations/SecretStore.h"

namespace hum::integrations {

namespace {

std::vector<Installed> builtIns() {
    std::vector<Installed> out;
    for (const auto text : builtInManifests()) {
        Installed i;
        i.builtIn = true;
        if (std::string why; !parseManifest(text, i.manifest, why, ManifestFrom::App)) i.error = "its built-in integration.json: " + why;
        out.push_back(std::move(i));
    }
    return out;
}

bool builtInNamed(const std::string& id) {
    for (const auto& p : ServiceRegistry::instance().all())
        if (const auto info = p->info(); info.builtIn && info.integration == id) return true;
    for (const auto& i : builtIns())
        if (i.manifest.id == id) return true;
    return false;
}

std::string localText(const std::string& key, const std::string& written) { return trKey(key, juce::String(written)).toStdString(); }

}

std::string IntegrationsStore::manifestIn(const juce::File& dir, Manifest& manifest) {
    const auto file = dir.getChildFile(kManifestFile);
    if (!file.existsAsFile()) return "the folder has no integration.json";
    std::string why;
    if (!parseManifest(file.loadFileAsString().toStdString(), manifest, why)) return why;
    if (const auto older = incompatibility(manifest, HUM_VERSION); !older.empty()) return "this integration " + older;
    return {};
}

bool IntegrationsStore::isBuiltIn(const std::string& id) { return builtInNamed(id); }

juce::File IntegrationsStore::folder() { return integrationsDir(); }

std::vector<Installed> IntegrationsStore::listed() {
    auto out = builtIns();
    std::set<std::string> ids;
    for (auto& i : out)
        if (i.usable()) {
            ids.insert(i.manifest.id);
            localise(i.manifest, localText);
        }
    for (auto& i : scan()) {
        if (i.usable() && ids.count(i.manifest.id) != 0) i.error = "another integration already uses the id " + i.manifest.id;
        out.push_back(std::move(i));
    }
    return out;
}

std::vector<Installed> IntegrationsStore::scan() {
    std::vector<Installed> out;
    std::set<std::string> ids;
    auto dirs = folder().findChildFiles(juce::File::findDirectories, false);
    dirs.sort();
    for (const auto& d : dirs) {
        if (d.getFileName().startsWithChar('.')) continue;
        Installed i;
        i.folder = pathOf(d);
        i.error = manifestIn(d, i.manifest);
        if (i.usable() && !ids.insert(i.manifest.id).second)
            i.error = "another integration already uses the id " + i.manifest.id;
        if (i.usable()) localise(i.manifest, localText);
        out.push_back(std::move(i));
    }
    return out;
}

std::vector<std::string> IntegrationsStore::programFolders() {
    const auto home = juce::File::getSpecialLocation(juce::File::userHomeDirectory);
    return searchFolders(juce::SystemStats::getEnvironmentVariable("PATH", {}).toStdString(), pathOf(home));
}

ProgramChoice IntegrationsStore::programFor(const Manifest& manifest, const SettingSpec& setting,
                                            const std::vector<std::string>& folders, FoundPrograms* found) {
    if (auto chosen = IntegrationSettings::value(manifest.id, setting.key); !chosen.empty())
        return {std::move(chosen), false};
    for (const auto& name : setting.look) {
        if (found != nullptr)
            if (const auto it = found->find(name); it != found->end()) {
                if (!it->second.empty()) return {it->second, true};
                continue;
            }
        auto path = findProgram(name, folders, runnableProgram);
        if (found != nullptr) (*found)[name] = path;
        if (!path.empty()) return {std::move(path), true};
    }
    return {};
}

std::map<std::string, std::string> IntegrationsStore::settingsFor(const Manifest& manifest,
                                                                  const std::vector<std::string>& folders,
                                                                  FoundPrograms* found) {
    std::map<std::string, std::string> out;
    for (const auto& s : manifest.settings)
        if (s.type != kSecretType) out[s.key] = settingText(s, storedSetting(manifest, s, folders, found));
    return out;
}

std::string IntegrationsStore::storedSetting(const Manifest& manifest, const SettingSpec& setting,
                                             const std::vector<std::string>& folders, FoundPrograms* found, Secrets secrets) {
    if (setting.type == kProgramType) return programFor(manifest, setting, folders, found).path;
    if (setting.type == kSecretType && secrets == Secrets::Values) return SecretStore::read(manifest.id, setting.key);
    return IntegrationSettings::value(manifest.id, setting.key);
}

StoredSetting IntegrationsStore::readerFor(const Manifest& manifest, Secrets secrets) {
    auto found = std::make_shared<FoundPrograms>();
    return [manifest, found, secrets, folders = programFolders()](const SettingSpec& s) {
        return storedSetting(manifest, s, folders, found.get(), secrets);
    };
}

bool IntegrationsStore::keepSecret(const std::string& id, const std::string& key, const std::string& value) {
    if (!SecretStore::write(id, key, value)) return false;
    IntegrationSettings::setValue(id, key, value.empty() ? std::string() : std::string(kSecretKept));
    return true;
}

bool IntegrationsStore::installed(const std::string& id, Installed& out) {
    for (auto& i : listed())
        if (i.manifest.id == id && i.usable()) {
            out = std::move(i);
            return true;
        }
    return false;
}

std::string IntegrationsStore::builtInValue(const std::string& id, const std::string& key) {
    for (const auto& i : builtIns()) {
        const auto* s = i.manifest.id == id ? i.manifest.setting(key) : nullptr;
        if (s != nullptr) return settingText(*s, storedSetting(i.manifest, *s, {}, nullptr, Secrets::Values));
    }
    return {};
}

void IntegrationsStore::load() {
    builtInHear();
    builtInSound();
    auto& registry = ServiceRegistry::instance();
    for (const auto& p : registry.all())
        if (const auto info = p->info(); !info.builtIn) registry.removeIntegration(info.integration);
    const auto folders = programFolders();
    const auto searchPath = searchPathOf(folders);
    auto installed = scan();
    std::set<std::string> present;
    for (const auto& i : installed) {
        if (i.usable()) present.insert(i.manifest.id);
        IntegrationTrust::enforce(i);
        IntegrationEdits::keepMissingOriginal(i);
    }
    IntegrationTrust::forgetMissing(present);
    const auto on = IntegrationSettings::switchedOn();
    registerChats(on);
    FoundPrograms found;
    std::vector<Contributor> contributors;
    for (auto& i : installed) {
        if (!i.usable() || builtInNamed(i.manifest.id)) continue;
        const auto id = i.manifest.id;
        registry.setOn(id, on.count(id) != 0);
        if (on.count(id) != 0 && i.manifest.runtime.kind == kProcessRuntime && !i.manifest.contributes.menus.empty())
            contributors.push_back({id, i.manifest.name, i.manifest.contributes});
        if (!i.manifest.toolOffers.empty()) {
            const auto* program = i.manifest.setting(i.manifest.runtime.program);
            const bool programFound = program != nullptr && !programFor(i.manifest, *program, folders, &found).path.empty();
            registry.add(std::make_shared<ToolProvider>(ProviderInfo{id, i.manifest.name, false}, i.manifest.toolOffers, programFound));
        }
        if (i.manifest.offers.empty()) continue;
        auto settings = settingsFor(i.manifest, folders, &found);
        registry.add(std::make_shared<RecipeProvider>(std::move(i.manifest), std::move(settings), searchPath));
    }
    for (const auto service : kAllServices) registry.choose(service, IntegrationSettings::answeredBy(service));
    CommandMenus::instance().set(std::move(contributors));
    loaded::announce();
}

bool IntegrationsStore::install(const juce::File& zip, std::string& id, std::string& error) {
    IntegrationPackage package(zip);
    return package.install(id, error);
}

bool IntegrationsStore::uninstall(const std::string& id, std::string& error) {
    if (builtInNamed(id)) {
        error = "'" + id + "' is built in and cannot be removed";
        return false;
    }
    juce::File dir;
    for (const auto& i : scan())
        if (i.manifest.id == id || fileAt(i.folder).getFileName() == juce::String(id)) dir = fileAt(i.folder);
    if (id.empty() || !dir.isDirectory() || !dir.isAChildOf(folder())) {
        error = "no such integration: " + id;
        return false;
    }
    if (!dir.deleteRecursively()) {
        error = "could not remove " + pathOf(dir);
        return false;
    }
    IntegrationSettings::setOn(id, false);
    IntegrationSettings::forgetGrants(id);
    IntegrationTrust::forget(id);
    IntegrationEdits::forgetOriginal(id);
    ServiceRegistry::instance().removeIntegration(id);
    load();
    return true;
}

}
