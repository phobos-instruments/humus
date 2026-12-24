// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <string>
#include <vector>

namespace hum::integrations {

bool copyInstalled(const std::string& from, const std::string& to, std::string& error);
bool restoreInstalled(const std::string& original, const std::string& folder, std::string& error);
std::vector<std::string> changedFiles(const std::string& original, const std::string& folder);

}
