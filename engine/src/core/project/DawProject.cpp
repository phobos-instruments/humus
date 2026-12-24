// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "core/project/DawProject.h"

#include <filesystem>

#include "hum/FileBytes.h"

namespace hum::daw {

namespace {

bool isLiveSet(const std::filesystem::path& document) {
    auto ext = utf8Text(document.extension());
    for (auto& ch : ext)
        if (ch >= 'A' && ch <= 'Z') ch = (char) (ch - 'A' + 'a');
    return ext == ".als";
}

}

std::string projectFolderOf(const std::string& document) {
    if (document.empty()) return {};
    const auto path = utf8Path(document).lexically_normal();
    if (!isLiveSet(path) || !path.has_parent_path()) return {};
    return utf8Text(path.parent_path());
}

std::string loopsFolderIn(const std::string& projectFolder, const std::string& instance) {
    if (projectFolder.empty() || instance.empty()) return {};
    return utf8Text(utf8Path(projectFolder) / kHumusFolder / kLoopsFolder / utf8Path(instance));
}

}
