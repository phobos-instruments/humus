// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <juce_core/juce_core.h>

#include "core/integrations/Ask.h"
#include "gui/common/Localisation.h"

namespace hum::integrations {

inline juce::String readinessWord(Readiness readiness) {
    switch (readiness) {
        case Readiness::Ready: return tr("integrations.state-ready", "Ready");
        case Readiness::NotAnswering: return tr("integrations.state-not-answering", "Not answering");
        case Readiness::NoProgram: return tr("integrations.state-no-program", "Program not found");
        case Readiness::NeedsKey: return tr("integrations.state-needs-key", "Needs a key");
        case Readiness::NoModel: return tr("integrations.state-no-model", "No model");
        case Readiness::Off: return tr("integrations.state-off", "Off");
        case Readiness::Failed: return tr("integrations.state-failed", "Failed");
    }
    return {};
}

inline juce::String stateInWords(const State& state) {
    const auto word = readinessWord(state.readiness);
    if (state.detail.empty()) return word;
    return tr("integrations.state-with-detail", "{state}: {detail}", {{"state", word}, {"detail", juce::String(state.detail)}});
}

}
