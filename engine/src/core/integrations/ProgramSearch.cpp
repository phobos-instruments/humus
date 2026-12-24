// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "core/integrations/ProgramSearch.h"

#include <algorithm>
#include <cstddef>

#include "hum/FileBytes.h"

namespace hum::integrations {

namespace {

#if defined(_WIN32)
constexpr char kListSeparator = ';';
constexpr const char* kProgramSuffix = ".exe";
#else
constexpr char kListSeparator = ':';
constexpr const char* kProgramSuffix = "";
#endif

void addOnce(std::vector<std::string>& out, const std::string& folder) {
    if (folder.empty() || !utf8Path(folder).is_absolute()) return;
    if (std::find(out.begin(), out.end(), folder) == out.end()) out.push_back(folder);
}

}

std::vector<std::string> searchFolders(const std::string& pathEnv, const std::string& home) {
    std::vector<std::string> out;
#if !defined(_WIN32)
    addOnce(out, "/opt/homebrew/bin");
    addOnce(out, "/usr/local/bin");
    if (!home.empty()) addOnce(out, utf8Text(utf8Path(home) / ".local" / "bin"));
#endif
    std::size_t start = 0;
    while (start <= pathEnv.size()) {
        const auto end = pathEnv.find(kListSeparator, start);
        addOnce(out, pathEnv.substr(start, end == std::string::npos ? std::string::npos : end - start));
        if (end == std::string::npos) break;
        start = end + 1;
    }
#if !defined(_WIN32)
    addOnce(out, "/usr/bin");
    addOnce(out, "/bin");
#endif
    return out;
}

std::string searchPathOf(const std::vector<std::string>& folders) {
    std::string out;
    for (const auto& f : folders) out += (out.empty() ? "" : std::string(1, kListSeparator)) + f;
    return out;
}

std::string findProgram(std::string_view name, const std::vector<std::string>& folders,
                        const std::function<bool(const std::string&)>& runnable) {
    if (name.empty() || name.find_first_of("/\\") != std::string_view::npos) return {};
    const std::string file = std::string(name) + kProgramSuffix;
    for (const auto& folder : folders)
        if (const auto candidate = utf8Text(utf8Path(folder) / utf8Path(file)); runnable(candidate)) return candidate;
    return {};
}

}
