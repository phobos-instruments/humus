// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <string>

#include "io/PatchDocument.h"

namespace hum {

enum class CueMotion { Glide, Jump, Press };

struct CueRange {
    double min = 0.0, max = 0.0;
    bool known = false;
    double clamp(double v) const;
};

CueMotion cueMotion(const PatchDocumentModel& model, const std::string& box, const std::string& param);
CueRange cueRange(const PatchDocumentModel& model, const std::string& box, const std::string& param);

}
