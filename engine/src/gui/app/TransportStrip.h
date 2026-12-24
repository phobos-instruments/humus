// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <functional>
#include <vector>

#include <juce_gui_basics/juce_gui_basics.h>

#include "gui/app/TempoSlider.h"
#include "gui/app/TransportControl.h"
#include "gui/app/TransportWidgets.h"
#include "gui/editor/Mappable.h"
#include "gui/style/IconButton.h"

namespace hum {

class EngineHost;

class TransportStrip : public juce::Component {
public:
    static constexpr int kHeight = 30;
    static constexpr int kMinWidth = 360;

    explicit TransportStrip(EngineHost& host);
    ~TransportStrip() override;

    std::function<void(TransportControl)> onPress;
    std::function<void(TransportControl, juce::Point<int>)> onMenu;
    std::function<void(juce::Point<int>)> onTempoMenu;

    void applyTexts();
    void paint(juce::Graphics& g) override;
    void resized() override;

    juce::Button& buttonForTest(TransportControl c) { return button(c); }
    bool foldedForTest(TransportControl c) const { return folded(c); }
    bool overflowShownForTest() const { return overflow_.isVisible(); }
    void tickForTest() { tick(); }

private:
    juce::Button& button(TransportControl c);
    Mappable<IconButton>* icon(TransportControl c);
    bool folded(TransportControl c) const;
    void press(TransportControl c) { if (onPress) onPress(c); }
    void fold(int width);
    void showOverflow();
    void tick();

    EngineHost& host_;
    Mappable<IconButton> goStart_{IconButton::Glyph::GoToStart, {}};
    Mappable<IconButton> fromStart_{IconButton::Glyph::PlayFromStart, {}};
    Mappable<IconButton> play_{IconButton::Glyph::Play, {}};
    Mappable<IconButton> stop_{IconButton::Glyph::Stop, {}};
    Mappable<IconButton> record_{IconButton::Glyph::Record, {}};
    Mappable<IconButton> loop_{IconButton::Glyph::Loop, {}};
    Mappable<juce::TextButton> click_;
    Mappable<IconButton> undo_{IconButton::Glyph::Undo, {}};
    Mappable<IconButton> redo_{IconButton::Glyph::Redo, {}};
    Mappable<IconButton> panic_{IconButton::Glyph::Panic, {}};
    IconButton overflow_{IconButton::Glyph::Overflow, {}};
    TempoSlider tempo_;
    TimeSigChip tsig_;
    ClockReadout clock_;
    std::vector<TransportControl> folded_;
    int tickId_ = 0;
    int blink_ = 0;
};

}
