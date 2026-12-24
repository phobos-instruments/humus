// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <functional>
#include <string>
#include <string_view>
#include <vector>

namespace hum::integrations {

std::vector<std::string> searchFolders(const std::string& pathEnv, const std::string& home);
std::string searchPathOf(const std::vector<std::string>& folders);
std::string findProgram(std::string_view name, const std::vector<std::string>& folders,
                        const std::function<bool(const std::string&)>& runnable);

}
