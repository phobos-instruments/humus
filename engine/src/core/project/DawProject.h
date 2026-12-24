// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <string>

namespace hum::daw {

inline constexpr const char* kHumusFolder = "Humus";
inline constexpr const char* kLoopsFolder = "Loops";
inline constexpr const char* kUnsavedLoopsFolder = "Plug-in Loops";

std::string projectFolderOf(const std::string& document);
std::string loopsFolderIn(const std::string& projectFolder, const std::string& instance);

}
