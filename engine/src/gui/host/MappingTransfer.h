// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <cstddef>

#include "io/MappingFile.h"

namespace hum {

class EngineHost;

struct MappingImport {
    std::size_t added = 0;
    std::size_t kept = 0;
};

MappingSet patchMappings(EngineHost& host);
std::size_t mappingConflicts(EngineHost& host, const MappingSet& set, const MappingPlan& plan);
MappingImport importMappings(EngineHost& host, const MappingSet& set, const MappingPlan& plan, bool replace);

}
