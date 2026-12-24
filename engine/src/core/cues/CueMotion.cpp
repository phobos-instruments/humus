// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "core/cues/CueMotion.h"

#include <algorithm>

#include "core/params/ParamSchema.h"

namespace hum {

namespace {

CueMotion clockMotion(const std::string& param) {
    if (param == kTempoParam || param == kGrooveParam) return CueMotion::Glide;
    if (isTransportAction(param) || markerOfAction(param) > 0 || isMarkerStepAction(param)
        || param == kRandomAction)
        return CueMotion::Press;
    return CueMotion::Jump;
}

CueMotion metapadMotion(const std::string& param) {
    if (param == kMetaXParam || param == kMetaYParam || param == kMetaTemperatureParam) return CueMotion::Glide;
    if (param == kMetaSnapshotAction) return CueMotion::Press;
    return CueMotion::Jump;
}

bool isHostAction(const std::string& param) {
    return param == kRandomAction || param == kEvolveAction || rollscope::isPodAction(param)
        || isPresetStepAction(param) || isBankStepAction(param);
}

}

CueMotion cueMotion(const PatchDocumentModel& model, const std::string& box, const std::string& param) {
    const auto* cm = model.byName(box);
    if (cm == nullptr) return CueMotion::Jump;
    if (isClockPseudo(cm->displayClass)) return clockMotion(param);
    if (isMetapadPseudo(cm->displayClass)) return metapadMotion(param);
    if (isHostAction(param)) return CueMotion::Press;
    if (isHostSwitchTarget(param)) return CueMotion::Jump;
    for (const auto& d : schemaFor(cm->classRaw)) {
        if (d.name != param) continue;
        if (d.isTrigger) return CueMotion::Press;
        if (d.isBool || d.isEnum || d.isInt || d.isText) return CueMotion::Jump;
        return CueMotion::Glide;
    }
    return CueMotion::Jump;
}

double CueRange::clamp(double v) const { return known ? std::clamp(v, min, max) : v; }

CueRange cueRange(const PatchDocumentModel& model, const std::string& box, const std::string& param) {
    const auto* cm = model.byName(box);
    if (cm == nullptr) return {};
    if (isClockPseudo(cm->displayClass))
        return param == kTempoParam ? CueRange{kTempoMin, kTempoMax, true} : CueRange{};
    if (isMetapadPseudo(cm->displayClass))
        return param == kMetaXParam || param == kMetaYParam ? CueRange{0.0, 1.0, true} : CueRange{};
    for (const auto& d : schemaFor(cm->classRaw))
        if (d.name == param && !d.isText && d.max > d.min) return {d.min, d.max, true};
    return {};
}

}
