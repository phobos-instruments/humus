// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once

#include "hum/Organism.h"
#include "hum/caps/Audio.h"
#include "hum/caps/Video.h"

namespace hum {

inline bool isVideoOutput(Organism* org) {
    if (auto* v = dynamic_cast<VideoNode*>(org))
        return v->numVideoOutputs() == 0 && v->numVideoInputs() > 0 && dynamic_cast<VisualSource*>(org) == nullptr
               && dynamic_cast<VideoFrameSink*>(org) == nullptr;
    return false;
}

inline bool makesPicture(Organism* org) {
    auto* v = dynamic_cast<VideoNode*>(org);
    return v != nullptr && (v->numVideoOutputs() > 0 || isVideoOutput(org));
}

}
