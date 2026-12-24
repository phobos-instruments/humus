// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <string>

#include "core/params/ParamSchema.h"

namespace hum::rowmute {

constexpr const char* kOwnMute = "Mute";

template <class Host>
bool hasOwnMute(Host& host, const std::string& node) {
    const auto* cm = host.model().byName(node);
    if (cm == nullptr || host.liveOrganism(node) == nullptr) return false;
    for (const auto& d : schemaFor(cm->classRaw))
        if (d.name == kOwnMute) return true;
    return false;
}

template <class Host>
bool muted(Host& host, const std::string& node) {
    if (!hasOwnMute(host, node)) return host.trackMuted(node);
    if (const auto* cm = host.model().byName(node))
        for (const auto& pr : cm->properties)
            if (pr.name == kOwnMute) return pr.value >= 0.5;
    return false;
}

template <class Host>
void setMuted(Host& host, const std::string& node, bool on) {
    if (hasOwnMute(host, node)) host.setParam(node, kOwnMute, on ? 1.0 : 0.0);
    else host.setTrackMuted(node, on);
}

}
