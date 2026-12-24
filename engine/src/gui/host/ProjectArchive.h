// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <cstdint>
#include <string>
#include <vector>

#include "core/project/ShareRules.h"

namespace hum::share {

struct Carried {
    std::string source;
    std::string stored;
    std::uint64_t bytes = 0;
};

struct CarryPlan {
    std::vector<Carried> files;
    std::vector<std::string> leftOut;
    std::vector<std::string> missing;

    std::uint64_t bytes() const {
        std::uint64_t total = 0;
        for (const auto& f : files) total += f.bytes;
        return total;
    }
};

struct ArchivePlan {
    std::string folder;
    std::string patchName;
    std::string patchText;
    CarryPlan carried;

    std::uint64_t bytes() const { return patchText.size() + carried.bytes(); }
};

bool writeArchive(const ArchivePlan& plan, const std::string& target, std::string& error);

}
