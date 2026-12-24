// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <string>
#include <vector>

#include "io/PatchDocument.h"

namespace hum {

struct BoxMatch {
    std::string name;
    std::string kind;
    bool pod = false;
    int score = 0;
};

std::vector<BoxMatch> findBoxes(const PatchDocumentModel& m, const std::string& query);
std::string nextBoxMatch(const PatchDocumentModel& m, const std::string& query,
                         const std::string& current, bool backwards = false);

}
