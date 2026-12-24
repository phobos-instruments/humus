// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <array>
#include <string>
#include <juce_gui_basics/juce_gui_basics.h>
#include "gui/editor/grids/LoopEditModel.h"
#include "gui/host/BrickHost.h"

namespace hum {

class LoopEditView : public juce::Component, private juce::Timer {
public:
    static constexpr int kWidth = 720, kHeight = 300;
    enum class Grab { None, Start, End, Body };

    LoopEditView(BrickHost& host, launch::LoopSlot slot);
    ~LoopEditView() override;

    launch::LoopEditModel& model() { return model_; }
    double seconds() const;
    juce::Rectangle<float> waveArea() const;
    float xAt(double beat) const;
    double beatAt(float x) const;
    Grab grabAt(juce::Point<float> p) const;
    void refresh();

    void paint(juce::Graphics& g) override;
    void resized() override;
    void mouseMove(const juce::MouseEvent& e) override;
    void mouseExit(const juce::MouseEvent& e) override;
    void mouseDown(const juce::MouseEvent& e) override;
    void mouseDrag(const juce::MouseEvent& e) override;
    void mouseUp(const juce::MouseEvent& e) override;

private:
    void timerCallback() override;
    void dragTo(float x, bool fine);
    void paintRuler(juce::Graphics& g, juce::Rectangle<float> r, double total) const;
    void paintWave(juce::Graphics& g, juce::Rectangle<float> r, const launch::LoopSpan& span, double total) const;
    void paintLoop(juce::Graphics& g, juce::Rectangle<float> r, const launch::LoopSpan& span) const;
    juce::String spanWords() const;
    juce::String lengthWords(double beats) const;
    static juce::String plainNumber(double v);

    std::string path_;
    launch::LoopEditModel model_;
    juce::Label title_, loopIs_, tempo_, words_;
    std::array<juce::TextButton, launch::kLoopBars.size()> bars_;
    juce::TextButton found_;
    Grab grab_ = Grab::None, hover_ = Grab::None;
    launch::LoopSpan from_;
    double grabBeat_ = 0.0;
    std::string seen_;
};

}
