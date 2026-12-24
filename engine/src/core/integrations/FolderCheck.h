// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <string>
#include <vector>

namespace hum::integrations {

std::vector<std::string> folderProblems(const std::string& folder, const std::string& appVersion);
std::vector<std::string> builtInProblems(const std::string& appTemplate);

}
