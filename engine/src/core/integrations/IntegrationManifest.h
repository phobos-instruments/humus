// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <string>
#include <string_view>
#include <vector>

#include "core/integrations/Contributes.h"
#include "core/integrations/Services.h"
#include "core/integrations/SettingFields.h"
#include "core/integrations/ToolOffers.h"

namespace hum::integrations {

inline constexpr const char* kManifestFile = "integration.json";
inline constexpr const char* kProtocolVersion = "1";
inline constexpr const char* kProcessRuntime = "process";
inline constexpr const char* kBuiltInRuntime = "built-in";
inline constexpr const char* kIntegrationSlot = "{integration}";
inline constexpr double kIdleSeconds = 300.0;
inline constexpr double kShortestIdleSeconds = 10.0;
inline constexpr double kLongestIdleSeconds = 3600.0;
inline constexpr const char* kLinkSlot = "{link}";
inline constexpr const char* kFolderSlot = "{folder}";
inline constexpr const char* kFileSlot = "{file}";
inline constexpr const char* kEndOfOptions = "--";
inline constexpr const char* kLastLine = "last-line";
inline constexpr const char* kNewestFile = "newest";
inline constexpr double kGetTimeoutSeconds = 1800.0;
inline constexpr double kHearTimeoutSeconds = 60.0;
inline constexpr double kLongestTimeoutSeconds = 14400.0;

struct ResultSpec {
    std::string file;
    std::string bpm;
    std::string key;
};

struct OfferSpec {
    Service service = Service::Get;
    Want want = Want::Any;
    std::string program;
    std::vector<std::string> args;
    std::string progress;
    ResultSpec result;
    double timeoutSeconds = 0.0;
};

struct RuntimeSpec {
    std::string kind;
    std::string program;
    std::vector<std::string> args;
    double idleSeconds = kIdleSeconds;
};

enum class ManifestFrom { Installed, App };

struct Manifest {
    std::string id;
    std::string name;
    std::string version;
    std::string description;
    std::string author;
    std::string homepage;
    std::string humus;
    std::string api;
    std::string protocol;
    std::vector<std::string> permissions;
    RuntimeSpec runtime;
    std::vector<SettingSpec> settings;
    std::vector<OfferSpec> offers;
    std::vector<ToolOfferSpec> toolOffers;
    Contributes contributes;

    const SettingSpec* setting(std::string_view key) const;
    bool allows(std::string_view permission) const;
    bool builtIn() const { return runtime.kind == kBuiltInRuntime; }
};

bool parseManifest(std::string_view text, Manifest& out, std::string& error, ManifestFrom from = ManifestFrom::Installed);
std::string permissionRefusal(const std::string& operation, const std::string& permission);
std::string permissionSwitchedOff(const std::string& operation, const std::string& permission);
std::string incompatibility(const Manifest& m, const std::string& appVersion);

}
