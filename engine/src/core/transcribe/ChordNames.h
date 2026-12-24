// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace hum::transcribe {

std::uint16_t pitchClassesOf(const std::vector<int>& notes);
int pitchClassCount(std::uint16_t classes);
std::string chordName(const std::vector<int>& notes);

}
