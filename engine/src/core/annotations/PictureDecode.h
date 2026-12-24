// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <cstddef>
#include <cstdint>
#include <vector>

namespace hum::picture {

struct Limits {
    int maxSide = 0;
    std::uint64_t maxPixels = 0;
    std::size_t maxBytes = 0;
};

inline constexpr Limits kImportLimits{16384, 64ull * 1000 * 1000, std::size_t{64} << 20};
inline constexpr Limits kStoredLimits{1600, 1600ull * 1600, std::size_t{8} << 20};

enum class Format { Unknown, Png, Gif, Jpeg };
enum class Refusal { None, TooManyBytes, NotAPicture, TooLarge, Unreadable };

struct Decoded {
    std::vector<std::uint8_t> bgraPremultiplied;
    int width = 0;
    int height = 0;
    Format format = Format::Unknown;
    Refusal refusal = Refusal::None;

    bool ok() const { return refusal == Refusal::None && width > 0 && height > 0; }
};

Format sniff(const std::uint8_t* data, std::size_t size);
Decoded decode(const std::uint8_t* data, std::size_t size, const Limits& limits);

}
