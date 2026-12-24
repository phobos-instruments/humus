// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/integrations/IntegrationPackage.h"

#include <algorithm>

#include <memory>

#include "core/app/AppPaths.h"
#include "core/integrations/IntegrationFiles.h"
#include "core/packs/PackLoader.h"
#include "gui/common/Languages.h"
#include "gui/integrations/IntegrationEdits.h"
#include "gui/integrations/IntegrationSettings.h"
#include "gui/integrations/IntegrationTrust.h"

namespace hum::integrations {

namespace {

constexpr const char* kStagingPrefix = ".incoming-";

juce::File freshStaging() {
    return IntegrationsStore::folder().getChildFile(kStagingPrefix + juce::String::toHexString(juce::Random::getSystemRandom().nextInt64()));
}

std::string relativeIn(const juce::File& f, const juce::File& root) {
    return f.getRelativePathFrom(root).replaceCharacter('\\', '/').toStdString();
}

}

IntegrationPackage::IntegrationPackage(const juce::File& zip) : source_(zip) {
    open();
    if (!ok()) contents_ = {};
}

IntegrationPackage::~IntegrationPackage() {
    if (staging_ != juce::File()) staging_.deleteRecursively();
}

void IntegrationPackage::open() {
    juce::ZipFile zip(source_);
    if (zip.getNumEntries() == 0) {
        error_ = "not a valid .zip (empty or unreadable)";
        return;
    }
    if (std::string bad; !PackLoader::humpackEntriesStayInside(zip, bad)) {
        error_ = "entry '" + bad + "' would land outside the integration folder";
        return;
    }
    for (int i = 0; i < zip.getNumEntries(); ++i)
        if (const auto* e = zip.getEntry(i); e != nullptr && e->isSymbolicLink) {
            error_ = e->filename.toStdString() + " is a link, and Humus installs only plain files";
            return;
        }
    if (!unpack(zip)) return;
    const auto root = rootIn();
    if (root == juce::File()) {
        error_ = "no integration.json at the top of the file or in its one folder";
        return;
    }
    leaveOutWhatInstallSkips(root);
    contents_.folder = pathOf(root);
    if (const auto why = IntegrationsStore::manifestIn(root, contents_.manifest); !why.empty()) {
        error_ = (why.rfind("this integration", 0) == 0 ? why : "integration.json: " + why);
        return;
    }
    if (IntegrationsStore::isBuiltIn(contents_.manifest.id)) {
        error_ = "'" + contents_.manifest.id + "' is built in and cannot be replaced";
        return;
    }
    if (const auto opaque = opaqueFiles(contents_.folder); !opaque.empty()) {
        error_ = opaqueRefusal(opaque.front());
        return;
    }
    fingerprint_ = fingerprintOf(contents_.folder, Counting::AsInstalled);
    files_ = filesOf(contents_.folder, Counting::AsInstalled);
    if (Installed now; IntegrationsStore::installed(contents_.manifest.id, now)) {
        replacing_ = now.manifest.version;
        askedBefore_ = now.manifest.permissions;
        const auto kept = IntegrationTrust::kept(now);
        if (kept == Kept::ModifiedByYou || kept == Kept::ChangedOutside) {
            replacesChanges_ = true;
            changed_ = IntegrationEdits::changed(now);
        }
    }
}

bool IntegrationPackage::unpack(juce::ZipFile& zip) {
    staging_ = freshStaging();
    if (!staging_.createDirectory()) {
        error_ = "cannot create the staging folder";
        return false;
    }
    if (const auto result = zip.uncompressTo(staging_, true); result.failed()) {
        error_ = result.getErrorMessage().toStdString();
        return false;
    }
    return true;
}

juce::File IntegrationPackage::rootIn() const {
    if (staging_.getChildFile(kManifestFile).existsAsFile()) return staging_;
    juce::File only;
    for (const auto& d : staging_.findChildFiles(juce::File::findDirectories, false, "*", juce::File::FollowSymlinks::no)) {
        if (leftOutOfInstall(d.getFileName().toStdString() + "/") || d.getFileName().startsWithChar('.')) continue;
        if (only != juce::File()) return {};
        only = d;
    }
    return only.getChildFile(kManifestFile).existsAsFile() ? only : juce::File();
}

void IntegrationPackage::leaveOutWhatInstallSkips(const juce::File& root) const {
    for (const auto& f : root.findChildFiles(juce::File::findFilesAndDirectories, true, "*", juce::File::FollowSymlinks::no)) {
        if (!f.exists()) continue;
        const auto relative = relativeIn(f, root) + (f.isDirectory() ? "/" : "");
        if (leftOutOfInstall(relative)) f.isDirectory() ? (void) f.deleteRecursively() : (void) f.deleteFile();
    }
}

bool IntegrationPackage::asksAnew(const std::string& permission) const {
    return !replacing_.empty() && std::find(askedBefore_.begin(), askedBefore_.end(), permission) == askedBefore_.end();
}

bool IntegrationPackage::install(std::string& id, std::string& error) {
    if (!ok()) {
        error = error_;
        return false;
    }
    const auto root = fileAt(contents_.folder);
    const auto dest = IntegrationsStore::folder().getChildFile(juce::String(contents_.manifest.id));
    const auto retired = dest.getSiblingFile("." + dest.getFileName() + ".old");
    retired.deleteRecursively();
    if (dest.exists() && !dest.moveFileTo(retired)) {
        error = "cannot move the old install aside";
        return false;
    }
    Manifest again;
    if (!root.moveFileTo(dest) || !IntegrationsStore::manifestIn(dest, again).empty() || again.id != contents_.manifest.id) {
        dest.deleteRecursively();
        retired.moveFileTo(dest);
        error = "cannot move the new install into place";
        return false;
    }
    retired.deleteRecursively();
    const auto& asked = contents_.manifest.permissions;
    if (std::any_of(asked.begin(), asked.end(), [this](const auto& p) { return asksAnew(p); }))
        IntegrationSettings::grantNothingNew(contents_.manifest.id, askedBefore_);
    Installed placed = contents_;
    placed.folder = pathOf(dest);
    IntegrationTrust::accept(placed, pathOf(source_));
    IntegrationEdits::keepOriginal(placed);
    i18n::refresh();
    IntegrationsStore::load();
    id = contents_.manifest.id;
    return true;
}

}
