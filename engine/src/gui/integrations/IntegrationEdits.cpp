// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/integrations/IntegrationEdits.h"

#include "core/app/AppPaths.h"
#include "core/integrations/IntegrationCopies.h"
#include "core/integrations/IntegrationManifest.h"
#include "gui/integrations/IntegrationTrust.h"

namespace hum::integrations {

namespace {

constexpr const char* kOriginals = "integration-originals";

bool installedHere(const std::string& id, Installed& out) { return IntegrationsStore::installed(id, out) && !out.builtIn; }

}

juce::File IntegrationEdits::originalOf(const std::string& id) {
    return IntegrationsStore::folder().getSiblingFile(kOriginals).getChildFile(juce::String(id));
}

bool IntegrationEdits::hasOriginal(const std::string& id) { return originalOf(id).getChildFile(kManifestFile).existsAsFile(); }

void IntegrationEdits::keepOriginal(const Installed& installed) {
    std::string error;
    if (!installed.builtIn && installed.usable()) copyInstalled(installed.folder, pathOf(originalOf(installed.manifest.id)), error);
}

void IntegrationEdits::keepMissingOriginal(const Installed& installed) {
    if (installed.builtIn || !installed.usable() || hasOriginal(installed.manifest.id)) return;
    const auto r = IntegrationTrust::record(installed.manifest.id);
    if (!r.fingerprint.empty() && IntegrationTrust::kept(installed) == Kept::Original) keepOriginal(installed);
}

void IntegrationEdits::forgetOriginal(const std::string& id) {
    if (!id.empty()) originalOf(id).deleteRecursively();
}

std::vector<std::string> IntegrationEdits::changed(const Installed& installed) {
    if (installed.builtIn || !hasOriginal(installed.manifest.id)) return {};
    return changedFiles(pathOf(originalOf(installed.manifest.id)), installed.folder);
}

bool IntegrationEdits::restore(const std::string& id, std::string& error) {
    Installed installed;
    if (!installedHere(id, installed) || !hasOriginal(id)) {
        error = "nothing is kept of how " + id + " was installed";
        return false;
    }
    if (!restoreInstalled(pathOf(originalOf(id)), installed.folder, error)) return false;
    const auto from = IntegrationTrust::record(id).from;
    IntegrationTrust::accept(installed, from);
    IntegrationsStore::load();
    return true;
}

}
