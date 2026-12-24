// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <cstdlib>
#include <functional>
#include <utility>

#include <juce_gui_basics/juce_gui_basics.h>

#include "gui/common/ScrollDirection.h"

namespace hum {

struct PaneViewport : juce::Viewport, private juce::Timer {
    std::function<void()> onScrolled;
    std::function<void()> onContentResized;
    void componentMovedOrResized(juce::Component& c, bool moved, bool resized) override {
        juce::Viewport::componentMovedOrResized(c, moved, resized);
        if (resized && onContentResized) onContentResized();
    }
    void visibleAreaChanged(const juce::Rectangle<int>&) override {
        if (onScrolled) onScrolled();
    }
    void mouseWheelMove(const juce::MouseEvent&, const juce::MouseWheelDetails& raw) override {
        const auto w = scrolling::oriented(raw);
        if (w.deltaX != 0.0f) scrollAcross(w.deltaX);
        if (w.deltaY != 0.0f) smoothWheel(w.deltaY);
    }
    void seekTo(int x, int y) {
        cancelGlide();
        setViewPosition(x, y);
    }
    void glideTo(std::function<int()> target) {
        glideTarget_ = std::move(target);
        animating_ = true;
        if (!isTimerRunning()) startTimerHz(60);
    }
    void cancelGlide() {
        glideTarget_ = nullptr;
        animating_ = false;
        stopTimer();
    }
    void cancelReveal() {
        if (glideTarget_ != nullptr) cancelGlide();
    }
    void scrollAcross(float deltaX) {
        auto* vc = getViewedComponent();
        const int maxX = vc != nullptr ? juce::jmax(0, vc->getWidth() - getViewWidth()) : 0;
        if (maxX <= 0) return;
        setViewPosition(juce::jlimit(0, maxX, getViewPositionX() - juce::roundToInt(deltaX * getViewWidth() * 0.9)),
                        getViewPositionY());
    }
    void smoothWheel(float deltaY) {
        auto* vc = getViewedComponent();
        if (vc == nullptr) return;
        const int maxY = juce::jmax(0, vc->getHeight() - getViewHeight());
        if (maxY <= 0) return;
        const int from = animating_ ? targetY_ : getViewPositionY();
        glideTarget_ = nullptr;
        targetY_ = juce::jlimit(0, maxY,
                                from - juce::roundToInt(deltaY * getViewHeight() * 0.9));
        animating_ = true;
        if (!isTimerRunning()) startTimerHz(60);
    }
private:
    void timerCallback() override {
        if (glideTarget_ != nullptr) {
            auto* vc = getViewedComponent();
            const int maxY = vc != nullptr
                                 ? juce::jmax(0, vc->getHeight() - getViewHeight()) : 0;
            targetY_ = juce::jlimit(0, maxY, glideTarget_());
        }
        const int cur = getViewPositionY();
        if (std::abs(targetY_ - cur) <= 1) {
            setViewPosition(getViewPositionX(), targetY_);
            glideTarget_ = nullptr;
            animating_ = false;
            stopTimer();
            return;
        }
        int step = juce::roundToInt((targetY_ - cur) * 0.3);
        if (step == 0) step = targetY_ > cur ? 1 : -1;
        setViewPosition(getViewPositionX(), cur + step);
    }
    int targetY_ = 0;
    bool animating_ = false;
    std::function<int()> glideTarget_;
};

class BoxMap : public juce::Component, public juce::SettableTooltipClient {
public:
    enum class Axis { Down, Across };
    using Visit = std::function<void(juce::Rectangle<int> box, bool selected)>;
    using Boxes = std::function<void(const Visit&)>;

    BoxMap(PaneViewport& view, Axis axis, Boxes boxes);
    void paint(juce::Graphics&) override;
    void mouseDown(const juce::MouseEvent&) override;
    void mouseDrag(const juce::MouseEvent&) override;
    void mouseUp(const juce::MouseEvent&) override;
    void mouseWheelMove(const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    void pressAt(juce::Point<int>);
    void dragAt(juce::Point<int>);
    juce::Rectangle<float> lens() const;

private:
    bool across() const { return axis_ == Axis::Across; }
    int along(juce::Point<int> p) const { return across() ? p.x : p.y; }
    float scaleAlong() const;
    juce::Rectangle<float> toMap(juce::Rectangle<int> surfaceRect) const;
    void seekAlong(int surfacePos);

    PaneViewport& view_;
    Axis axis_;
    Boxes boxes_;
    int grabMap_ = 0, grabView_ = 0;
    static constexpr int kInset = 3;
    static constexpr float kGrabSlack = 2.0f;
};

}
