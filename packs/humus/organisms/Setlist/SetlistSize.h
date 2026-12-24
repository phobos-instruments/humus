// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <string>

#include "hum/ParseInt.h"

namespace hum::setlist {

inline constexpr int kMaxSongs = 16;
inline constexpr int kMaxStems = 8;
inline constexpr const char* kFamily = "Setlist";
inline constexpr char kMixOnly = 'M';
inline constexpr char kColumnsAndMix = 'C';

struct Size {
    int songs = 0;
    int columns = 0;
    bool columnOuts = false;

    bool valid() const { return songs >= 1 && columns >= 1 && songs <= kMaxSongs && columns <= kMaxStems; }
};

inline constexpr Size kPickerSize{8, 8, false};

inline std::string classFor(Size s) {
    return std::string(1, s.columnOuts ? kColumnsAndMix : kMixOnly) + std::to_string(s.songs) + "x"
           + std::to_string(s.columns) + kFamily;
}

inline Size sizeOf(const std::string& cls) {
    const std::string family = kFamily;
    if (cls == family) return kPickerSize;
    if (cls.size() <= family.size() + 1 || cls.compare(cls.size() - family.size(), family.size(), family) != 0)
        return {};
    const char mode = cls.front();
    if (mode != kMixOnly && mode != kColumnsAndMix) return {};
    const std::string dims = cls.substr(1, cls.size() - family.size() - 1);
    const auto x = dims.find('x');
    if (x == std::string::npos) return {};
    Size s{parseBoundedInt(dims.substr(0, x)), parseBoundedInt(dims.substr(x + 1)), mode == kColumnsAndMix};
    return s.valid() ? s : Size{};
}

}
