// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <functional>
#include <string>
#include <vector>

#include "core/integrations/IntegrationManifest.h"

namespace hum::integrations {

inline constexpr const char* kStringsFile = "integration.po";

struct ManifestString {
    std::string key;
    std::string english;
};

using Translate = std::function<std::string(const std::string& key, const std::string& written)>;

std::vector<ManifestString> manifestStrings(const Manifest& m);
void localise(Manifest& m, const Translate& translate);
std::string stringsPath(const std::string& integrationFolder, const std::string& code);

}
