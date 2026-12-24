// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace hum::base64 {

std::string encode(const std::uint8_t* data, std::size_t size);
bool decode(std::string_view text, std::vector<std::uint8_t>& out, std::size_t maxBytes);
std::size_t decodedSizeAtMost(std::string_view text);

}
