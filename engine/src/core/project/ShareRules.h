// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <cstdint>
#include <string>
#include <vector>

namespace hum::project {

bool travels(const std::string& path);

}

namespace hum::project::share {

inline constexpr const char* kExtension = "zip";
inline constexpr std::uint64_t kMostBytes = 4000000000ull;

std::string storedName(const std::string& wanted, std::vector<std::string>& taken);

}
