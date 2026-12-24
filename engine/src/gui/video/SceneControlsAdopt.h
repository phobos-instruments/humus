// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <algorithm>
#include <cstddef>
#include <string>
#include <vector>

#include "core/video/SceneControls.h"
#include "gui/host/BrickHost.h"

namespace hum {

inline const Parameter* sceneParamOf(const ModelHost& host, const std::string& node, const char* param) {
    if (const auto* cm = host.model().byName(node))
        for (const auto& p : cm->properties)
            if (p.name == param) return &p;
    return nullptr;
}

inline scenecontrols::Source sceneSourceOf(const ModelHost& host, const std::string& node, const std::string& scene) {
    const auto* owner = sceneParamOf(host, node, scenecontrols::kOwnerParam);
    return scenecontrols::sourceFor(owner != nullptr, owner != nullptr ? owner->text : std::string(), scene);
}

inline void keepSavedSlots(const ModelHost& host, const std::string& node, const std::string& scene,
                           std::vector<scenecontrols::Control>& controls) {
    if (sceneSourceOf(host, node, scene) != scenecontrols::Source::Slots) return;
    if (const auto* layout = sceneParamOf(host, node, scenecontrols::kLayoutParam))
        scenecontrols::keepSlots(controls, scenecontrols::layoutFrom(layout->text));
}

inline void forgetSlotUses(BrickHost& host, const std::string& node, const std::vector<std::string>& params) {
    if (params.empty()) return;
    for (const auto& param : params)
        if (host.automation().isAutomated(node, param)) host.automation().remove(node, param);
    host.retargetParams(node, [&params](const std::string& param) {
        return std::find(params.begin(), params.end(), param) != params.end() ? std::string() : param;
    });
}

inline bool noteSceneLayout(BrickHost& host, const std::string& node,
                            const std::vector<scenecontrols::Control>& controls) {
    using namespace scenecontrols;
    const auto* layout = sceneParamOf(host, node, kLayoutParam);
    const auto saved = layoutFrom(layout != nullptr ? layout->text : std::string());
    const auto now = layoutText(mergedLayout(saved, controls));
    if (layout != nullptr && layout->text == now) return false;
    std::vector<std::string> reused;
    bool reset = false;
    if (!saved.empty())
        for (const auto& c : controls) {
            if (c.slot < 0 || heldBefore(saved, c)) continue;
            if (!reset) host.pushParamStep();
            reset = true;
            const auto units = startingUnits(c);
            for (std::size_t i = 0; i < units.size(); ++i) host.setParam(node, slotParam(c.slot + (int) i), units[i]);
            for (const int slot : reusedSlots(saved, c)) reused.push_back(slotParam(slot));
        }
    forgetSlotUses(host, node, reused);
    host.setParamText(node, kLayoutParam, now);
    return reset;
}

inline bool adoptSceneControls(BrickHost& host, const std::string& node,
                               const std::vector<scenecontrols::Control>& controls, scenecontrols::Source source,
                               const std::string& scene) {
    using namespace scenecontrols;
    if (source == Source::Slots) return noteSceneLayout(host, node, controls);
    const auto read = [&host, &node](const std::string& param) { return host.liveParamValue(node, param); };
    host.pushParamStep();
    for (const auto& c : controls) {
        if (c.slot < 0) continue;
        const auto units = unitsFrom(c, source, read);
        for (std::size_t i = 0; i < units.size(); ++i) host.setParam(node, slotParam(c.slot + (int) i), units[i]);
    }
    host.setParamText(node, kOwnerParam, ownerOf(scene));
    host.setParamText(node, kLayoutParam, layoutText(layoutOf(controls)));
    return true;
}

}
