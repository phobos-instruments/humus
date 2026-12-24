// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <cmath>
#include <functional>
#include <string>
#include <utility>
#include <vector>

#include <juce_gui_basics/juce_gui_basics.h>

#include "core/params/ParamSchema.h"
#include "gui/common/Dialogs.h"
#include "gui/host/PropertiesHost.h"
#include "gui/host/PresetRecall.h"
#include "gui/app/CardDesk.h"
#include "gui/app/GenieCard.h"
#include "gui/host/NodeEvolve.h"
#include "gui/host/NodeRandomize.h"
#include "gui/integrations/Makers.h"
#include "gui/common/Localisation.h"

namespace hum {

namespace presets {

inline const std::vector<ParamDesc>& schemaOf(PropertiesHost& host, const std::string& node) {
    static const std::vector<ParamDesc> none;
    const auto* cm = host.model().byName(node);
    return cm ? schemaFor(cm->classRaw) : none;
}

inline juce::String answeredByText() {
    const auto maker = integrations::makers::chosen(integrations::Service::TextToText);
    if (maker.id.empty() || !maker.on)
        return tr("answers.no-text-writer-on", "Nothing that writes text is switched on. Choose what does in the AI Assistant.");
    return tr("preset-actions.answered-by", "Answered by {maker}, as chosen in the AI Assistant.", {{"maker", juce::String(maker.label())}});
}

inline void showGenie(PropertiesHost& host, const std::string& node,
                      std::function<void()> onChanged) {
    const auto* cm = host.model().byName(node);
    if (cm == nullptr) return;
    auto* const hostPtr = &host;
    const juce::String display(cm->displayClass);

    auto* w = dialogs::alert(
        tr("preset-actions.preset-genie-title", "Preset Genie - {name}", {{"name", juce::String(node)}}),
        tr("preset-actions.describe-the-sound", "Describe the sound; the model sets {organism}'s parameters (one undo step).",
           {{"organism", display}}) + "\n" + answeredByText(),
        juce::MessageBoxIconType::NoIcon, nullptr);
    w->addTextEditor("prompt", "", tr("preset-actions.describe-it", "Describe it:"));
    w->addButton(tr("preset-actions.generate", "Generate"), 1, juce::KeyPress(juce::KeyPress::returnKey));
    w->addButton(tr("preset-actions.cancel", "Cancel"), 0, juce::KeyPress(juce::KeyPress::escapeKey));
    w->enterModalState(true, juce::ModalCallbackFunction::create(
        [w, hostPtr, node, onChanged](int result) {
            const juce::String prompt = w->getTextEditorContents("prompt").trim();
            w->exitModalState(result);
            w->setVisible(false);
            delete w;
            if (result != 1 || prompt.isEmpty()) return;
            auto card = std::make_unique<GenieCard>(*hostPtr, node, prompt, onChanged);
            card->start();
            cards::present(*hostPtr, std::move(card));
        }), false);
}

}
}
