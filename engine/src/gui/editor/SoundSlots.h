// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <cstddef>
#include <string>
#include <vector>

namespace hum::soundslots {

std::vector<std::string> paramsOf(const std::string& cls);
std::vector<std::string> shippedSounds(std::size_t most);

}
