// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <string>

namespace hum::integrations {

inline constexpr const char* kReadMeFile = "README.md";
inline constexpr const char* kBuiltInReadMePrefix = "integration-";

std::string readMeOf(const std::string& integrationFolder);

std::string readMeText(const std::string& integrationFolder);

}
