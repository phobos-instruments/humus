// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <map>
#include <string>
#include <vector>

#include <juce_core/juce_core.h>

#include "core/integrations/IntegrationManifest.h"
#include "core/integrations/SettingValues.h"

namespace hum::integrations {

struct Installed {
    std::string folder;
    Manifest manifest;
    std::string error;
    bool builtIn = false;

    bool usable() const { return error.empty(); }
};

inline constexpr const char* kSecretKept = "kept";

struct ProgramChoice {
    std::string path;
    bool found = false;
};

class IntegrationsStore {
public:
    static juce::File folder();
    static std::vector<Installed> scan();
    static std::vector<Installed> listed();
    static void load();
    static bool install(const juce::File& zip, std::string& id, std::string& error);
    static std::string manifestIn(const juce::File& dir, Manifest& manifest);
    static bool isBuiltIn(const std::string& id);
    static bool uninstall(const std::string& id, std::string& error);

    static std::vector<std::string> programFolders();
    using FoundPrograms = std::map<std::string, std::string>;

    static ProgramChoice programFor(const Manifest& manifest, const SettingSpec& setting,
                                    const std::vector<std::string>& folders, FoundPrograms* found = nullptr);
    static std::map<std::string, std::string> settingsFor(const Manifest& manifest,
                                                          const std::vector<std::string>& folders,
                                                          FoundPrograms* found = nullptr);
    enum class Secrets { Kept, Values };
    static std::string storedSetting(const Manifest& manifest, const SettingSpec& setting, const std::vector<std::string>& folders,
                                     FoundPrograms* found = nullptr, Secrets secrets = Secrets::Kept);
    static StoredSetting readerFor(const Manifest& manifest, Secrets secrets = Secrets::Kept);
    static bool keepSecret(const std::string& id, const std::string& key, const std::string& value);
    static bool installed(const std::string& id, Installed& out);
    static std::string builtInValue(const std::string& id, const std::string& key);
};

}
