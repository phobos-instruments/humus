// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <vector>

#include <juce_gui_basics/juce_gui_basics.h>

namespace hum::sheet {

struct CardShapes {
    std::vector<juce::Rectangle<int>> cards, rules;

    void paint(juce::Graphics& g) const;
};

class CardFlow {
public:
    CardFlow(int width, bool apply, CardShapes* shapes = nullptr);

    void title(juce::Label& title, juce::Label* about = nullptr);
    void open();
    void close();
    void rule();
    void gap(int h) { y_ += h; }
    void head(juce::Label& head);
    void labelled(juce::Component& label, juce::Component& control, int controlW = 0);
    void beside(juce::Component& label, juce::Component& control, int controlW, juce::Component& after, int afterW);
    void wide(juce::Component& c, int h);
    void note(juce::Label& note);

    juce::Rectangle<int> take(int h);
    bool applies() const { return apply_; }
    int x() const { return x_; }
    int inner() const { return inner_; }
    int y() const { return y_; }
    int end() const;

private:
    void put(juce::Component& c, juce::Rectangle<int> r) const;

    bool apply_;
    CardShapes* shapes_;
    int width_, x_, inner_, y_ = 0, top_ = 0;
    bool inCard_ = false;
};

bool showsAllIn(const juce::Component& page);

juce::Rectangle<int> placePageHead(juce::Rectangle<int> page, juce::Label& title, juce::Label& about);

void stylePageHead(juce::Label& title, juce::Label& about);

}
