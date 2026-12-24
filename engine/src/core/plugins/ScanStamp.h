// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <algorithm>
#include <cstdint>

namespace hum::scanstamp {

constexpr std::int64_t kInstallSpreadMs = 5000;

struct OnDisk {
    std::int64_t bundle = 0;
    std::int64_t content = 0;
    std::int64_t newest() const { return std::max(bundle, content); }
};

inline bool upToDate(std::int64_t stored, const OnDisk& disk) {
    if (stored == disk.newest()) return true;
    return stored == disk.bundle && disk.content <= disk.bundle + kInstallSpreadMs;
}

}
