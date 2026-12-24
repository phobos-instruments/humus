// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/properties/PropertiesPane.h"
#include "gui/style/Colours.h"
#include "gui/style/LookAndFeel.h"

namespace hum {

void PropertiesPane::setSelected(const std::string& name) {
    if (!group_.count(name)) group_.clear();
    select(name, true);
}

void PropertiesPane::select(const std::string& name, bool reveal) {
    selected_ = name;
    if (!group_.count(name)) group_ = {name};
    showGroup();
    auto it = windows_.find(name);
    if (it == windows_.end()) return;
    if (auto fit = floating_.find(name); fit != floating_.end()) { fit->second->toFront(true); return; }
    it->second->toFront(true);
    viewport_.cancelGlide();
    if (!reveal) return;
    {
        const auto b = it->second->getBounds();
        const auto view = viewport_.getViewArea();
        if (b.getX() < view.getX())
            viewport_.setViewPosition(juce::jmax(0, b.getX() - 4),
                                      viewport_.getViewPositionY());
        else if (b.getRight() > view.getRight())
            viewport_.setViewPosition(juce::jmax(0, b.getRight() - view.getWidth() + 4),
                                      viewport_.getViewPositionY());
    }
    viewport_.glideTo([this, name] { return revealYFor(name); });
}

int PropertiesPane::revealYFor(const std::string& name) {
    const auto view = viewport_.getViewArea();
    auto it = windows_.find(name);
    if (it == windows_.end()) return view.getY();
    const auto b = it->second->getBounds();
    if (b.getY() < view.getY() || b.getHeight() + 8 > view.getHeight())
        return juce::jmax(0, b.getY() - 4);
    if (b.getBottom() > view.getBottom())
        return juce::jmax(0, b.getBottom() - view.getHeight() + 4);
    return view.getY();
}

void PropertiesPane::showGroup() {
    for (auto& [n, w] : windows_) w->setSelected(group_.count(n) > 0);
    map_.repaint();
    mapAcross_.repaint();
}

void PropertiesPane::toggleInGroup(const std::string& name) {
    if (mode_ != LayoutMode::Blocks) {
        select(name, false);
        return;
    }
    if (group_.count(name) && group_.size() > 1) {
        group_.erase(name);
        if (selected_ == name) selected_ = *group_.begin();
    } else {
        group_.insert(name);
        selected_ = name;
    }
    showGroup();
    if (onSelect) onSelect(selected_);
}

void PropertiesPane::BandOverlay::paint(juce::Graphics& g) {
    const auto r = getLocalBounds().toFloat().reduced(0.5f);
    g.setColour(Palette::accent.withAlpha(alpha::mist));
    g.fillRect(r);
    g.setColour(Palette::accent.withAlpha(alpha::nearOpaque));
    g.drawRect(r, 1.0f);
}

void PropertiesPane::Surface::mouseDrag(const juce::MouseEvent& e) { owner_.dragBand(e.getScreenPosition()); }

void PropertiesPane::Surface::mouseUp(const juce::MouseEvent& e) { owner_.endBand(e.mouseWasDraggedSinceMouseDown()); }

void PropertiesPane::beginBand(juce::Point<int> screen, bool adding) {
    if (mode_ != LayoutMode::Blocks) return;
    banding_ = true;
    bandFrom_ = surface_.getLocalPoint(nullptr, screen);
    bandBase_ = adding ? group_ : std::set<std::string>{};
    surface_.beginDragAutoRepeat(kBandRepeatMs);
}

void PropertiesPane::dragBand(juce::Point<int> screen) {
    if (!banding_) return;
    const auto at = viewport_.getLocalPoint(nullptr, screen);
    viewport_.autoScroll(at.x, at.y, kDragEdge, kDragSpeed);
    const juce::Rectangle<int> r(bandFrom_, surface_.getLocalPoint(nullptr, screen));
    band_.setBounds(r);
    band_.setVisible(true);
    band_.toFront(false);
    group_ = bandBase_;
    for (auto& [n, w] : windows_)
        if (!floating_.count(n) && w->getBounds().intersects(r)) group_.insert(n);
    showGroup();
}

void PropertiesPane::endBand(bool dragged) {
    if (!banding_) return;
    banding_ = false;
    band_.setVisible(false);
    if (!dragged && bandBase_.empty()) group_.clear();
    if (!group_.count(selected_)) selected_ = group_.empty() ? std::string() : *group_.begin();
    showGroup();
    if (!selected_.empty() && onSelect) onSelect(selected_);
}

}
