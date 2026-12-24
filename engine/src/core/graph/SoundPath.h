// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once

#include <set>
#include <string>

#include "io/PatchDocument.h"

namespace hum::soundpath {

std::set<std::string> through(const PatchDocumentModel& model, const std::set<std::string>& boxes);

}
