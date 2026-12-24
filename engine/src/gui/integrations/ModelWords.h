// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <juce_core/juce_core.h>

#include "core/integrations/SettingFields.h"
#include "gui/common/Localisation.h"

namespace hum::integrations {

inline juce::String downloadSize(double bytes) {
    constexpr double kGigabyte = 1e9;
    constexpr double kMegabyte = 1e6;
    if (bytes >= kGigabyte) return tr("sample-lab.gigabytes", "{size} GB", {{"size", juce::String(bytes / kGigabyte, 1)}});
    return tr("sample-lab.megabytes", "{size} MB", {{"size", juce::String(juce::roundToInt(bytes / kMegabyte))}});
}

inline juce::String failedWords(const std::string& model, const std::string& reason) {
    return tr("model.failed", "{model} did not download: {reason}", {{"model", juce::String(model)}, {"reason", juce::String(reason)}});
}

inline juce::String optionWords(const Option& o) {
    const auto name = juce::String(o.title);
    if (!o.runs)
        return tr("model.cannot-run", "{model}: {why}", {{"model", name}, {"why", o.needs.empty() ? tr("model.not-here", "Does not run here") : juce::String(o.needs)}});
    if (o.inMemory) return tr("model.in-memory", "{model}, in memory", {{"model", name}});
    if (o.downloaded == Downloaded::Yes) return tr("model.downloaded", "{model}, downloaded", {{"model", name}});
    if (o.downloaded == Downloaded::No && o.bytes > 0.0)
        return tr("model.to-download", "{model}, {size} to download", {{"model", name}, {"size", downloadSize(o.bytes)}});
    if (o.downloaded == Downloaded::No) return tr("model.not-downloaded", "{model}, not downloaded yet", {{"model", name}});
    return name;
}

}
