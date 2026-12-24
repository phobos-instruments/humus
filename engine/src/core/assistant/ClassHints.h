// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <cstddef>
#include <string>
#include <vector>

namespace hum::classhints {

struct Known {
    std::string name;
    std::string about;
};

std::vector<Known> closest(const std::string& asked, const std::vector<Known>& known, std::size_t most);
std::vector<Known> named(const std::string& request, const std::vector<Known>& known, std::size_t most);

}
