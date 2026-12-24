// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "core/integrations/SettingPaths.h"

#include <cctype>
#include <filesystem>
#include <system_error>

#include "core/integrations/ProgramSearch.h"
#include "core/integrations/Recipe.h"
#include "hum/FileBytes.h"

namespace hum::integrations {

namespace {

namespace fs = std::filesystem;

std::string trimmed(const std::string& text) {
    auto from = text.begin();
    auto to = text.end();
    while (from != to && std::isspace((unsigned char) *from)) ++from;
    while (to != from && std::isspace((unsigned char) *(to - 1))) --to;
    return {from, to};
}

std::string unquoted(const std::string& text) {
    const bool quoted = text.size() >= 2 && text.front() == text.back() && (text.front() == '"' || text.front() == '\'');
    return quoted ? text.substr(1, text.size() - 2) : text;
}

std::string fromHome(const std::string& path, const std::string& home) {
    const bool atHome = !home.empty() && !path.empty() && path.front() == '~' && (path.size() == 1 || path[1] == '/' || path[1] == '\\');
    return atHome ? home + path.substr(1) : path;
}

}

bool isPathType(const std::string& type) { return type == kProgramType || type == kFileType || type == kFolderType; }

std::string typedPath(const SettingSpec& s, const std::string& typed, const std::string& home, const std::vector<std::string>& programFolders) {
    auto path = fromHome(unquoted(trimmed(typed)), home);
    if (s.type != kProgramType) return path;
    const auto found = findProgram(path, programFolders, runnableProgram);
    return found.empty() ? path : found;
}

PathFault pathFault(const SettingSpec& s, const std::string& path) {
    const auto at = utf8Path(path);
    if (!at.is_absolute()) return s.type == kProgramType ? PathFault::NoSuchProgram : PathFault::NothingThere;
    std::error_code ec;
    if (!fs::exists(at, ec)) return PathFault::NothingThere;
    const bool fits = s.type == kProgramType  ? runnableProgram(path)
                      : s.type == kFolderType ? fs::is_directory(at, ec)
                                              : fs::is_regular_file(at, ec);
    return fits ? PathFault::None : PathFault::WrongKind;
}

}
