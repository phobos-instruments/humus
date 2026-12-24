// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/properties/PaneMap.h"

#include "gui/common/Localisation.h"
#include "gui/style/Colours.h"
#include "gui/style/HandCursors.h"
#include "gui/style/LookAndFeel.h"

namespace hum {

BoxMap::BoxMap(PaneViewport& view, Axis axis, Boxes boxes) : view_(view), axis_(axis), boxes_(std::move(boxes)) {
    setTooltip(juce::String(tr("properties-pane.overview-map-drag-to-scroll", "Overview map - drag to scroll")));
    setMouseCursor(juce::MouseCursor::DraggingHandCursor);
}

float BoxMap::scaleAlong() const {
    const auto* surface = view_.getViewedComponent();
    const int length = surface == nullptr ? 1 : juce::jmax(1, across() ? surface->getWidth() : surface->getHeight());
    return (float) juce::jmax(1, (across() ? getWidth() : getHeight()) - 2 * kInset) / (float) length;
}

juce::Rectangle<float> BoxMap::toMap(juce::Rectangle<int> r) const {
    const auto* surface = view_.getViewedComponent();
    const int surfW = surface == nullptr ? 1 : juce::jmax(1, surface->getWidth());
    const int surfH = surface == nullptr ? 1 : juce::jmax(1, surface->getHeight());
    const float sx = (float) juce::jmax(1, getWidth() - 2 * kInset) / (float) surfW;
    const float sy = (float) juce::jmax(1, getHeight() - 2 * kInset) / (float) surfH;
    return {kInset + (float) r.getX() * sx, kInset + (float) r.getY() * sy,
            juce::jmax(across() ? 2.0f : 3.0f, (float) r.getWidth() * sx),
            juce::jmax(across() ? 3.0f : 2.0f, (float) r.getHeight() * sy)};
}

void BoxMap::paint(juce::Graphics& g) {
    g.fillAll(Palette::panel);
    g.setColour(Palette::border);
    if (across()) g.drawHorizontalLine(0, 0.0f, (float) getWidth());
    else g.drawVerticalLine(0, 0.0f, (float) getHeight());
    boxes_([&](juce::Rectangle<int> box, bool selected) {
        g.setColour(selected ? Palette::accent : Palette::textDim.withAlpha(alpha::dim));
        g.fillRoundedRectangle(toMap(box), 1.5f);
    });
    const auto held = lens();
    g.setColour(Palette::text.withAlpha(alpha::wash));
    g.fillRoundedRectangle(held, 2.0f);
    g.setColour(Palette::accent.withAlpha(alpha::heavy));
    g.drawRoundedRectangle(held.reduced(0.5f), 2.0f, 1.2f);
}

juce::Rectangle<float> BoxMap::lens() const { return toMap(view_.getViewArea()); }

void BoxMap::seekAlong(int surfacePos) {
    const auto view = view_.getViewArea();
    if (across()) view_.seekTo(juce::jmax(0, surfacePos), view.getY());
    else view_.seekTo(view.getX(), juce::jmax(0, surfacePos));
}

void BoxMap::pressAt(juce::Point<int> p) {
    const auto held = lens();
    const float at = (float) along(p);
    const float from = across() ? held.getX() : held.getY();
    const float to = across() ? held.getRight() : held.getBottom();
    if (at < from - kGrabSlack || at > to + kGrabSlack) {
        const auto view = view_.getViewArea();
        const int surfaceAt = (int) ((at - kInset) / scaleAlong());
        seekAlong(surfaceAt - (across() ? view.getWidth() : view.getHeight()) / 2);
    }
    grabMap_ = along(p);
    grabView_ = across() ? view_.getViewPositionX() : view_.getViewPositionY();
}

void BoxMap::dragAt(juce::Point<int> p) {
    seekAlong(grabView_ + juce::roundToInt((float) (along(p) - grabMap_) / scaleAlong()));
}

void BoxMap::mouseDown(const juce::MouseEvent& e) {
    setMouseCursor(grabbingHandCursor());
    juce::Desktop::getInstance().getMainMouseSource().forceMouseCursorUpdate();
    pressAt(e.getPosition());
}

void BoxMap::mouseDrag(const juce::MouseEvent& e) { dragAt(e.getPosition()); }

void BoxMap::mouseUp(const juce::MouseEvent&) {
    setMouseCursor(juce::MouseCursor::DraggingHandCursor);
    juce::Desktop::getInstance().getMainMouseSource().forceMouseCursorUpdate();
}

void BoxMap::mouseWheelMove(const juce::MouseEvent&, const juce::MouseWheelDetails& raw) {
    const auto w = scrolling::oriented(raw);
    if (!across()) {
        view_.smoothWheel(w.deltaY);
        return;
    }
    const float sideways = w.deltaX != 0.0f ? w.deltaX : w.deltaY;
    if (sideways != 0.0f) view_.scrollAcross(sideways);
}

}
