// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <algorithm>
#include <functional>
#include <memory>
#include <vector>

#include <juce_gui_basics/juce_gui_basics.h>

#include "gui/common/Localisation.h"
#include "gui/sheet/SheetButton.h"

namespace hum {

class ChatSuggestions : public juce::Component {
public:
    static constexpr int kRowH = 28;
    static constexpr int kGap = 6;

    std::function<void(const juce::String&)> onPick;

    ChatSuggestions() {
        for (const auto& text : {tr("assistant-pane.suggest-beat", "Make a techno beat at 128 BPM"),
                                 tr("assistant-pane.suggest-delay", "Add a tremolo delay on the master"),
                                 tr("assistant-pane.suggest-silent", "Why is this silent?")}) {
            auto b = std::make_unique<SheetButton>(text);
            b->onClick = [this, text] { if (onPick) onPick(text); };
            addAndMakeVisible(*b);
            buttons_.push_back(std::move(b));
        }
    }

    int preferredHeight(int width) const { return flow(width, false); }

    void resized() override { flow(getWidth(), true); }

    juce::String textForTest(int index) const { return buttons_[(size_t) index]->getButtonText(); }
    void pickForTest(int index) { buttons_[(size_t) index]->onClick(); }

private:
    int flow(int width, bool place) const {
        int x = 0, y = 0;
        for (const auto& b : buttons_) {
            const int w = std::min(width, b->bestWidth());
            if (x > 0 && x + w > width) { x = 0; y += kRowH + kGap; }
            if (place) b->setBounds(x, y, w, kRowH);
            x += w + kGap;
        }
        return buttons_.empty() ? 0 : y + kRowH;
    }

    std::vector<std::unique_ptr<SheetButton>> buttons_;
};

}
