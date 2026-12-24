// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once

#include <map>
#include <string>
#include <utility>
#include <vector>

#include "io/PatchDocument.h"

namespace hum::docchanges {

using Places = std::map<std::string, std::pair<int, int>>;

std::vector<std::string> describe(const PatchDocumentModel& before, const PatchDocumentModel& after,
                                  const Places& placedBefore, const Places& placedAfter);

}
