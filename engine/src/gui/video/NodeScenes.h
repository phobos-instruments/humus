// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <string>
#include <utility>
#include <vector>

#include "core/video/SceneControls.h"
#include "gui/editor/BankSlotSpec.h"
#include "gui/host/BrickHost.h"
#include "gui/video/SceneControlsAdopt.h"
#include "gui/video/SceneControlsOf.h"
#include "gui/video/VideoDeckPool.h"

namespace hum {

struct NodeScene {
    std::string scene;
    std::vector<scenecontrols::Control> controls;
};

inline std::vector<NodeScene> scenesOfNode(const BrickHost& host, const std::string& node) {
    std::vector<NodeScene> out;
    const auto* cm = host.model().byName(node);
    if (cm == nullptr) return out;
    for (const auto& brick : layoutSpecFor(cm->classRaw).controls) {
        if (brick.type != LayoutSpec::ControlType::SceneControls) continue;
        NodeScene s;
        for (const auto& p : cm->properties)
            if (p.name == brick.param) s.scene = p.text;
        const auto file = VideoDeckPool::resolveTape(host.documentPath(), juce::String(s.scene));
        s.controls = controlsOfScene(juce::String(s.scene), file).controls;
        keepSavedSlots(host, node, s.scene, s.controls);
        out.push_back(std::move(s));
    }
    return out;
}

}
