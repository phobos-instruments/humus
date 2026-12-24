// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <string>
#include <vector>

#include "core/packs/Categories.h"
#include "io/PatchDocument.h"

namespace hum::timelinerows {

template <class Host>
bool hasAutomationRow(Host& host, const OrganismModel& cm) {
    if (!cm.automation.empty()) return true;
    for (const auto& box : host.automation().boxes())
        if (box.organism == cm.name) return true;
    return false;
}

template <class Host>
bool isSoundRow(Host& host, const std::string& node, const std::vector<std::string>& arrangeable) {
    for (const auto& row : arrangeable)
        if (row == node) return true;
    const auto* cm = host.model().byName(node);
    return cm != nullptr && pseudoOwnerLabel(cm->displayClass).empty() && hasAutomationRow(host, *cm);
}

}
