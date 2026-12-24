// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <string>
#include <vector>

#include <juce_core/juce_core.h>

namespace hum {

inline juce::File fileAt(const std::string& utf8Path) {
    return utf8Path.empty() ? juce::File() : juce::File(juce::String(utf8Path));
}

inline std::string pathOf(const juce::File& file) { return file.getFullPathName().toStdString(); }

inline juce::File runningBinary() {
#if JUCE_LINUX || JUCE_BSD
    if (const juce::File self("/proc/self/exe"); self.isSymbolicLink()) return self.getLinkedTarget();
#endif
    return {};
}

inline std::vector<juce::File> binaryDirsFor(const juce::File& reported, const juce::File& running) {
    std::vector<juce::File> dirs{reported.getParentDirectory()};
    if (running != juce::File() && running.getParentDirectory() != dirs.front())
        dirs.push_back(running.getParentDirectory());
    return dirs;
}

inline std::vector<juce::File> binaryDirs() {
    return binaryDirsFor(juce::File::getSpecialLocation(juce::File::currentExecutableFile), runningBinary());
}

inline juce::File sourceTreePacks() {
#ifdef HUM_PACKS_DIR
    if (juce::SystemStats::getEnvironmentVariable("HUMUS_BUNDLE_ONLY", {}).isEmpty())
        return juce::File(juce::String(HUM_PACKS_DIR));
#endif
    return {};
}

inline std::vector<juce::File> bundleCandidates(const std::vector<juce::File>& dirs, const juce::String& name) {
    std::vector<juce::File> out;
    for (const auto& dir : dirs) {
        out.push_back(dir.getParentDirectory().getChildFile("Resources").getChildFile(name));
        out.push_back(dir.getChildFile(name));
        out.push_back(dir.getParentDirectory().getChildFile(name));
    }
    return out;
}

inline juce::File appDataDir() {
    return juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory)
        .getChildFile("Humus");
}

inline juce::File installedHumusApp() {
#if JUCE_MAC
    for (const auto& apps : {juce::File("/Applications"),
                             juce::File::getSpecialLocation(juce::File::userHomeDirectory).getChildFile("Applications")})
        if (const auto exe = apps.getChildFile("Humus.app/Contents/MacOS/Humus"); exe.existsAsFile()) return exe;
#elif JUCE_WINDOWS
    if (const auto exe = juce::File::getSpecialLocation(juce::File::globalApplicationsDirectory)
                             .getChildFile("Humus/Humus.exe");
        exe.existsAsFile())
        return exe;
#endif
    return {};
}

inline juce::File& userRootForTesting() {
    static juce::File f;
    return f;
}

inline juce::File userLibraryRoot() {
    if (const auto& t = userRootForTesting(); t != juce::File()) return t;
    return juce::File::getSpecialLocation(juce::File::userDocumentsDirectory)
        .getChildFile("Humus");
}

inline juce::File patchHistoryDir() {
    if (const auto& t = userRootForTesting(); t != juce::File()) return t.getChildFile("history");
    return appDataDir().getChildFile("history");
}

inline juce::File integrationsDir() {
    if (const auto& t = userRootForTesting(); t != juce::File()) return t.getChildFile("integrations");
    return appDataDir().getChildFile("integrations");
}

inline juce::File userPatchesDir() { return userLibraryRoot().getChildFile("Patches"); }

inline juce::File userRecordingsDir() { return userLibraryRoot().getChildFile("Recordings"); }

inline juce::File userPresetsDir() { return userLibraryRoot().getChildFile("Presets"); }

inline void mergeUserFolderInto(const juce::File& from, const juce::File& to) {
    if (!from.exists()) return;
    if (!to.exists()) {
        to.getParentDirectory().createDirectory();
        from.moveFileTo(to);
        return;
    }
    if (!from.isDirectory() || !to.isDirectory()) return;
    for (const auto& c : from.findChildFiles(juce::File::findFilesAndDirectories, false))
        mergeUserFolderInto(c, to.getChildFile(c.getFileName()));
    from.deleteFile();
}

inline void migrateLegacyUserFolders(const juce::File& musicDir,
                                     const juce::File& docsDir,
                                     const juce::File& appData) {
    const auto root = docsDir.getChildFile("Humus");
    mergeUserFolderInto(musicDir.getChildFile("Humus"), root);
    mergeUserFolderInto(musicDir.getChildFile("Humus Library"), root.getChildFile("Library"));
    mergeUserFolderInto(musicDir.getChildFile("Humus Recordings"), root.getChildFile("Recordings"));
    mergeUserFolderInto(musicDir.getChildFile("Humus Samples"),
                        root.getChildFile("Library").getChildFile("Samples"));
    mergeUserFolderInto(appData.getChildFile("presets"), root.getChildFile("Presets"));
    mergeUserFolderInto(appData.getChildFile("banks"),
                        root.getChildFile("Library").getChildFile("Banks"));

    const auto legacy = root.getChildFile("assets");
    const auto lib = root.getChildFile("Library");
    mergeUserFolderInto(legacy.getChildFile("scales"), lib.getChildFile("Scales"));
    mergeUserFolderInto(legacy.getChildFile("shaders"), lib.getChildFile("Shaders"));
    mergeUserFolderInto(legacy.getChildFile("banks").getChildFile("Verbatim"),
                        lib.getChildFile("Impulses"));
    mergeUserFolderInto(legacy.getChildFile("banks").getChildFile("Sampler"),
                        lib.getChildFile("Samples"));
    mergeUserFolderInto(legacy.getChildFile("banks").getChildFile("pH"),
                        lib.getChildFile("Banks"));
}

inline std::string& configuredContentRoot() {
    static std::string r;
    return r;
}

inline juce::File userContentRoot() {
    if (!configuredContentRoot().empty())
        return juce::File(juce::String(configuredContentRoot()));
    return userLibraryRoot().getChildFile("Library");
}

inline juce::File userDownloadsDir() { return userContentRoot().getChildFile("Downloads"); }

inline juce::File bundledAssetsDir() {
    for (const auto& c : bundleCandidates(binaryDirs(), "assets"))
        if (c.isDirectory()) return c;
    return {};
}

inline juce::File assetKindDir(const juce::File& parent, const juce::String& kind) {
    if (const auto exact = parent.getChildFile(kind); exact.isDirectory()) return exact;
    for (const auto& d : parent.findChildFiles(juce::File::findDirectories, false))
        if (d.getFileName().equalsIgnoreCase(kind)) return d;
    return {};
}

inline std::vector<juce::File> packAssetRoots(const juce::String& kind) {
    std::vector<juce::File> out;
    const auto addPacksUnder = [&](const juce::File& root) {
        if (!root.isDirectory()) return;
        for (const auto& pack : root.findChildFiles(juce::File::findDirectories, false))
            if (pack.getChildFile("pack.json").existsAsFile())
                if (const auto d = assetKindDir(pack.getChildFile("assets"), kind);
                    d != juce::File())
                    out.push_back(d);
    };
    for (const auto& c : bundleCandidates(binaryDirs(), "packs")) addPacksUnder(c);
    if (const auto repo = sourceTreePacks(); repo != juce::File()) addPacksUnder(repo);
    addPacksUnder(appDataDir().getChildFile("packs"));
    return out;
}

inline std::vector<juce::File> assetSearchPath(const juce::String& kind) {
    std::vector<juce::File> out;
    if (const auto mine = assetKindDir(userContentRoot(), kind); mine != juce::File())
        out.push_back(mine);
    if (const auto shipped = bundledAssetsDir(); shipped != juce::File())
        if (const auto d = assetKindDir(shipped, kind); d != juce::File()) out.push_back(d);
    if (const auto repo = sourceTreePacks(); repo != juce::File())
        if (const auto d = assetKindDir(repo.getParentDirectory().getChildFile("assets"), kind); d != juce::File())
            out.push_back(d);
    for (const auto& d : packAssetRoots(kind)) out.push_back(d);
    return out;
}

inline constexpr const char* kAssetScheme = "asset:";

inline juce::File resolveAssetRef(const juce::String& ref) {
    if (!ref.startsWithIgnoreCase(kAssetScheme)) return {};
    const auto rel = ref.substring((int) juce::String(kAssetScheme).length())
                        .trimCharactersAtStart("/");
    const auto kind = rel.upToFirstOccurrenceOf("/", false, false);
    const auto name = rel.fromFirstOccurrenceOf("/", false, false);
    if (kind.isEmpty() || name.isEmpty()) return {};
    for (const auto& dir : assetSearchPath(kind))
        if (const auto f = dir.getChildFile(name); f.exists()) return f;
    return {};
}

}
