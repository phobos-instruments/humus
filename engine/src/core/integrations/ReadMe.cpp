// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "core/integrations/ReadMe.h"

#include <cstdint>
#include <filesystem>
#include <system_error>
#include <vector>

#include "core/app/PageLanguage.h"
#include "hum/FileBytes.h"

namespace hum::integrations {

std::string readMeOf(const std::string& integrationFolder) {
    if (integrationFolder.empty()) return {};
    for (const auto& candidate : pageCandidates(kReadMeFile)) {
        const auto path = utf8Path(integrationFolder) / utf8Path(candidate);
        std::error_code error;
        if (std::filesystem::is_regular_file(path, error)) return utf8Text(path);
    }
    return {};
}

std::string readMeText(const std::string& integrationFolder) {
    std::vector<std::uint8_t> bytes;
    const auto path = readMeOf(integrationFolder);
    if (path.empty() || !readFileBytes(path, bytes)) return {};
    return withoutFrontMatter(std::string(bytes.begin(), bytes.end()));
}

}
