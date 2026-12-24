// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "gui/host/EngineHost.h"
#include "gui/host/NewCords.h"

namespace hum {

namespace {

std::vector<ConnectionModel>& cordsOfKind(PatchDocumentModel& model, CordKind kind) {
    return kind == CordKind::Midi ? model.midiConnections
         : kind == CordKind::Video ? model.videoConnections : model.connections;
}

bool isCord(const ConnectionModel& c, const CordId& id) {
    return c.src == id.src && c.srcOutlet == id.srcOutlet && c.dst == id.dst && c.dstInlet == id.dstInlet;
}

}

void EngineHost::visitControlCord(CordId id, const std::function<void(CordShape&)>& visit) {
    if (!controlEndpoint(id.src, id.srcOutlet, false) || !controlEndpoint(id.dst, id.dstInlet, true)) return;
    const auto value = controlOutletValue(id.src, id.srcOutlet);
    const auto param = controlInletParam(id.dst, id.dstInlet);
    mod_.changeCords([&](const ModMapEntry& route, CordShape& shape) {
        if (route.source == id.src && route.value == value && route.organism == id.dst && route.param == param)
            visit(shape);
    });
}

CordShape EngineHost::cordShape(const CordId& cord) {
    CordShape found;
    if (cord.kind == CordKind::Control) {
        visitControlCord(cord, [&](const CordShape& shape) { found = shape; });
        return found;
    }
    for (const auto& c : cordsOfKind(model_, cord.kind))
        if (isCord(c, cord)) return c.shape;
    return found;
}

void EngineHost::setCordShape(const CordId& cord, const CordShape& shape) {
    if (cord.kind == CordKind::Control) {
        visitControlCord(cord, [&](CordShape& current) { current = shape; });
        return;
    }
    for (auto& c : cordsOfKind(model_, cord.kind))
        if (isCord(c, cord)) c.shape = shape;
}

std::optional<CordStyle> EngineHost::dressNewCords(std::optional<CordStyle> style) {
    return std::exchange(newCordStyle_, style);
}

CordShape EngineHost::newCordShape() const { return {newCordStyle_.value_or(chosenCordStyle()), {}}; }

void EngineHost::changeCordShapes(const Change& change) {
    for (auto* cords : {&model_.connections, &model_.midiConnections, &model_.videoConnections})
        for (auto& c : *cords) change(c.src, c.dst, c.shape);
    mod_.changeCords([&](const ModMapEntry& route, CordShape& shape) { change(route.source, route.organism, shape); });
}

}
