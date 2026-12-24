// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <string>
#include <vector>

#include "core/integrations/SettingFields.h"

namespace hum::integrations {

enum class PathFault { None, NothingThere, WrongKind, NoSuchProgram };

bool isPathType(const std::string& type);
std::string typedPath(const SettingSpec& s, const std::string& typed, const std::string& home, const std::vector<std::string>& programFolders);
PathFault pathFault(const SettingSpec& s, const std::string& path);

}
