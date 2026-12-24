// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <functional>
#include <string>
#include <string_view>
#include <vector>

namespace hum::integrations {

enum class Counting { AsInstalled, AsPacked };

struct OpaqueFile {
    std::string path;
    std::string why;
};

bool madeByTheSystem(const std::string& relative);
bool leftOutOfInstall(const std::string& relative);
std::vector<std::string> filesOf(const std::string& folder, Counting counting);
std::string fingerprintOf(const std::string& folder, Counting counting);
bool isCode(const std::string& relative);
std::string codeFingerprintOf(const std::string& folder);
std::string fingerprintWhere(const std::string& folder, Counting counting, const std::function<bool(const std::string&)>& counted);
std::string opaqueKind(const std::string& relative, std::string_view head);
std::vector<OpaqueFile> opaqueFiles(const std::string& folder);
std::string opaqueRefusal(const OpaqueFile& file);

}
