// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "core/integrations/IntegrationCopies.h"

#include <cstdint>
#include <filesystem>
#include <set>
#include <system_error>

#include "core/integrations/IntegrationFiles.h"
#include "hum/FileBytes.h"

namespace hum::integrations {

namespace {

namespace fs = std::filesystem;

std::string inside(const std::string& folder, const std::string& relative) { return folder + "/" + relative; }

bool copyOne(const std::string& from, const std::string& to, std::string& error) {
    std::error_code failed;
    fs::create_directories(utf8Path(to).parent_path(), failed);
    if (!failed) fs::copy_file(utf8Path(from), utf8Path(to), fs::copy_options::overwrite_existing, failed);
    if (failed) error = "cannot copy " + from + ": " + failed.message();
    return !failed;
}

bool sameBytes(const std::string& a, const std::string& b) {
    std::vector<std::uint8_t> left, right;
    return readFileBytes(a, left) && readFileBytes(b, right) && left == right;
}

}

bool copyInstalled(const std::string& from, const std::string& to, std::string& error) {
    std::error_code failed;
    fs::remove_all(utf8Path(to), failed);
    fs::create_directories(utf8Path(to), failed);
    if (failed) {
        error = "cannot make " + to + ": " + failed.message();
        return false;
    }
    for (const auto& relative : filesOf(from, Counting::AsInstalled))
        if (!copyOne(inside(from, relative), inside(to, relative), error)) return false;
    return true;
}

bool restoreInstalled(const std::string& original, const std::string& folder, std::string& error) {
    const auto wanted = filesOf(original, Counting::AsInstalled);
    if (wanted.empty()) {
        error = "nothing is kept of how it was installed";
        return false;
    }
    const std::set<std::string> keep(wanted.begin(), wanted.end());
    for (const auto& relative : filesOf(folder, Counting::AsInstalled)) {
        if (keep.count(relative) != 0) continue;
        std::error_code failed;
        fs::remove(utf8Path(inside(folder, relative)), failed);
        if (failed) {
            error = "cannot remove " + relative + ": " + failed.message();
            return false;
        }
    }
    for (const auto& relative : wanted)
        if (!copyOne(inside(original, relative), inside(folder, relative), error)) return false;
    return true;
}

std::vector<std::string> changedFiles(const std::string& original, const std::string& folder) {
    const auto before = filesOf(original, Counting::AsInstalled);
    const auto now = filesOf(folder, Counting::AsInstalled);
    std::set<std::string> all(before.begin(), before.end());
    all.insert(now.begin(), now.end());
    const std::set<std::string> was(before.begin(), before.end()), is(now.begin(), now.end());
    std::vector<std::string> out;
    for (const auto& relative : all)
        if (was.count(relative) == 0 || is.count(relative) == 0 || !sameBytes(inside(original, relative), inside(folder, relative)))
            out.push_back(relative);
    return out;
}

}
