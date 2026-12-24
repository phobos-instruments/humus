// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <filesystem>
#include <iterator>
#include <set>
#include <sstream>
#include <string>
#include <system_error>
#include <vector>

#include "hum/FileBytes.h"

namespace hum::glslinclude {

inline constexpr int kDeepest = 16;
inline constexpr const char* kLibraryFolder = "lib";

struct Expanded {
    std::string text;
    std::vector<std::string> missing;
};

inline std::string includedName(const std::string& line) {
    const auto a = line.find_first_not_of(" \t");
    if (a == std::string::npos || line.compare(a, 8, "#include") != 0) return {};
    const auto open = line.find_first_of("\"<", a + 8);
    if (open == std::string::npos) return {};
    const auto close = line.find(line[open] == '"' ? '"' : '>', open + 1);
    return close == std::string::npos ? std::string() : line.substr(open + 1, close - open - 1);
}

inline std::filesystem::path located(const std::string& name, const std::filesystem::path& besideFile,
                                     const std::filesystem::path& sceneFolder) {
    std::error_code ec;
    const auto relative = utf8Path(name);
    for (const auto& dir : {besideFile, sceneFolder})
        if (std::filesystem::is_regular_file(dir / relative, ec)) return dir / relative;
    for (auto dir = sceneFolder; !dir.empty(); dir = dir.parent_path()) {
        if (std::filesystem::is_regular_file(dir / kLibraryFolder / relative, ec)) return dir / kLibraryFolder / relative;
        if (dir == dir.parent_path()) break;
    }
    return {};
}

inline std::string textOf(const std::filesystem::path& file) {
    auto in = openForReading(utf8Text(file));
    return std::string(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
}

inline void expandInto(const std::string& src, const std::filesystem::path& besideFile,
                       const std::filesystem::path& sceneFolder, std::set<std::filesystem::path>& seen, int depth,
                       Expanded& out) {
    std::istringstream lines(src);
    std::string line;
    while (std::getline(lines, line)) {
        const auto name = includedName(line);
        if (name.empty()) {
            out.text += line + "\n";
            continue;
        }
        const auto file = located(name, besideFile, sceneFolder);
        if (file.empty() || depth >= kDeepest) {
            out.missing.push_back(name);
            continue;
        }
        std::error_code ec;
        const auto canonical = std::filesystem::weakly_canonical(file, ec);
        if (!seen.insert(ec ? file : canonical).second) continue;
        expandInto(textOf(file), file.parent_path(), sceneFolder, seen, depth + 1, out);
    }
}

inline Expanded expand(const std::string& src, const std::string& sceneFolder) {
    Expanded out;
    std::set<std::filesystem::path> seen;
    const auto folder = utf8Path(sceneFolder);
    expandInto(src, folder, folder, seen, 0, out);
    return out;
}

}
