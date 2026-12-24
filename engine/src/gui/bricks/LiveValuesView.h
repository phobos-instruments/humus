// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <algorithm>
#include <string>

#include <juce_gui_basics/juce_gui_basics.h>

#include "gui/bricks/PolledBrick.h"
#include "gui/editor/readouts/LiveValueReadings.h"
#include "gui/host/BrickHost.h"
#include "gui/style/Colours.h"
#include "gui/style/LookAndFeel.h"

namespace hum {

class LiveValuesView : public PolledBrick {
public:
    LiveValuesView(BrickHost& host, std::string name, int from, int count, std::string ccParam, std::string strip)
        : PolledBrick(host, std::move(name), 2), reading_(from, count, std::move(ccParam), std::move(strip)),
          wanted_(std::max(1, count)) {
        reading_.poll(host_, name_);
    }

    int preferredContentWidth() const override { return 64 * wanted_; }
    int preferredContentHeight(int) const override { return kCellH; }

    void paint(juce::Graphics& g) override {
        const int n = reading_.count();
        if (n == 0) return;
        const float pitch = (float) getWidth() / (float) n;
        for (int i = 0; i < n; ++i) {
            const auto& cell = reading_.cell(i);
            auto r = juce::Rectangle<float>((float) i * pitch, 0.0f, pitch, (float) getHeight()).reduced(kGap, 0.0f);
            auto top = r.removeFromTop(kTextH);
            if (cell.cc >= 0) {
                g.setColour(Palette::textDim);
                g.setFont(juce::FontOptions(kSmallFont));
                g.drawText(juce::String(cell.cc), top, juce::Justification::centredRight, false);
            }
            g.setColour(Palette::text);
            g.setFont(juce::FontOptions(kLabelFont));
            g.drawText(juce::String(cell.label), top.withTrimmedRight(cell.cc >= 0 ? kCcRoom : 0.0f),
                       juce::Justification::centredLeft, true);
            const auto bar = r.withSizeKeepingCentre(r.getWidth(), kBarH);
            g.setColour(Palette::panelLight);
            g.fillRoundedRectangle(bar, kBarH * 0.5f);
            g.setColour(Palette::accent);
            g.fillRoundedRectangle(bar.withWidth(std::max(kBarH, bar.getWidth() * cell.unit)), kBarH * 0.5f);
        }
    }

private:
    static constexpr int kCellH = 28;
    static constexpr float kGap = 3.0f;
    static constexpr float kTextH = 15.0f;
    static constexpr float kBarH = 5.0f;
    static constexpr float kCcRoom = 18.0f;
    static constexpr float kLabelFont = 11.0f;
    static constexpr float kSmallFont = 9.5f;

    void poll() override {
        if (reading_.poll(host_, name_)) repaint();
    }

    readout::LiveValues reading_;
    const int wanted_;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(LiveValuesView)
};

}
