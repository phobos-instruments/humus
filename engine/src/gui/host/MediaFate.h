// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <string>

#include "io/MediaRefs.h"
#include "io/PatchDocument.h"

namespace hum::share {

enum class Fate { Carry, Ships, Missing, LeftOut };

Fate fateOf(const media::Ref& ref);
void pointAt(PatchDocumentModel& model, const media::Ref& ref, const std::string& text);

}
