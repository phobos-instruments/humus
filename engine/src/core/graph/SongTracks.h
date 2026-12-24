// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once

#include "core/graph/AudioGraph.h"
#include "io/PatchDocument.h"

namespace hum {

void primeNoteTracks(AudioGraph& g, const PatchDocumentModel& model);

}
