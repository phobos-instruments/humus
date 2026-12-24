// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <cstddef>
#include <string>

namespace hum::project {

inline constexpr std::size_t kMaxPatchNameBytes = 100;

std::string patchNameProblem(const std::string& name);

}
