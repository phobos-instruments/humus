// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <functional>
#include <string>
#include <utility>

#include <juce_gui_basics/juce_gui_basics.h>

#include "gui/common/Dialogs.h"
#include "gui/common/Localisation.h"

namespace hum {

inline void askText(juce::Component* owner, const juce::String& title, const juce::String& prompt,
                    const juce::String& initial, std::function<void(const std::string&)> done) {
    auto* w = dialogs::alert(title, prompt, juce::MessageBoxIconType::NoIcon, owner);
    w->addTextEditor("text", initial);
    w->addButton(tr("ask-text.ok", "OK"), 1, juce::KeyPress(juce::KeyPress::returnKey));
    w->addButton(tr("ask-text.cancel", "Cancel"), 0, juce::KeyPress(juce::KeyPress::escapeKey));
    w->enterModalState(true, juce::ModalCallbackFunction::create(
        [safe = juce::Component::SafePointer<juce::Component>(owner), w, done = std::move(done)](int r) {
            const auto text = w->getTextEditorContents("text").trim().toStdString();
            if (r == 1 && !text.empty() && safe != nullptr) done(text);
        }), true);
}

}
