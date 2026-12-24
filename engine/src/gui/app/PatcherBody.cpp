// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/app/PatcherBody.h"

#include "gui/app/DockLayout.h"
#include "gui/common/Localisation.h"
#include "gui/style/Colours.h"
#include "gui/style/IconGlyph.h"

namespace hum {

PatcherBody::PatcherBody(juce::Component& canvas) : canvas_(canvas) {
    addAndMakeVisible(canvas_);
    addChildComponent(list_);
    addChildComponent(split_);
    addChildComponent(open_);
    open_.onClick = [this] { if (onUnfold) onUnfold(); };
    if (auto* view = dynamic_cast<juce::Viewport*>(&canvas_)) view->getHorizontalScrollBar().addComponentListener(this);
    list_.setFolds(true);
    list_.setSolid(true);
    list_.onClose = [this] { if (onFold) onFold(); };
    list_.onDetach = [this] { if (onDetachList) onDetachList(); };
    split_.onDrag = [this](int delta) {
        listW_ = listSpan() + delta;
        listW_ = listSpan();
        resized();
    };
    split_.onDragEnd = [this] { if (onWidthChosen) onWidthChosen(); };
    applyTexts();
}

PatcherBody::~PatcherBody() {
    if (auto* view = dynamic_cast<juce::Viewport*>(&canvas_)) view->getHorizontalScrollBar().removeComponentListener(this);
}

void PatcherBody::applyTexts() {
    list_.setTitle(tr("main-dock.organisms", "Organisms"));
    list_.applyTexts();
    open_.setTooltip(tr("patcher-body.show-organisms", "Show the Organisms list"));
}

void PatcherBody::setShelf(Shelf shelf) {
    shelf_ = shelf;
    resized();
}

void PatcherBody::setListWidth(int width) {
    listW_ = juce::jmax(kListLeast, width);
    resized();
}

void PatcherBody::setOpenerShown(bool shown) {
    if (openerShown_ == shown) return;
    openerShown_ = shown;
    resized();
}

int PatcherBody::visibleBottom() const {
    if (auto* view = dynamic_cast<juce::Viewport*>(&canvas_)) return canvas_.getY() + view->getMaximumVisibleHeight();
    return canvas_.getBottom();
}

int PatcherBody::listSpan() const {
    return docklayout::clampSpan({listW_, kListLeast, kCanvasLeast + SplitterBar::kThick}, getWidth());
}

void PatcherBody::setCover(int cover) {
    if (cover_ == cover) return;
    cover_ = cover;
    if (onCoverChanged) onCoverChanged(cover_);
}

void PatcherBody::resized() {
    const auto area = getLocalBounds();
    canvas_.setBounds(area);
    list_.setVisible(shelf_ == Shelf::Open);
    split_.setVisible(shelf_ == Shelf::Open);
    open_.setVisible(shelf_ == Shelf::Folded && openerShown_);
    if (shelf_ != Shelf::Open) {
        open_.setBounds(area.getX() + kOpenInset, visibleBottom() - kOpenInset - 1 - kOpenSide, kOpenSide, kOpenSide);
        open_.toFront(false);
        setCover(0);
        return;
    }
    const int span = listSpan();
    list_.setBounds(area.withWidth(span));
    split_.setBounds(area.getX() + span, area.getY(), SplitterBar::kThick, area.getHeight());
    list_.toFront(false);
    split_.toFront(false);
    setCover(span + SplitterBar::kThick);
}

void PatcherBody::ListEdge::paint(juce::Graphics& g) {
    if (isHot()) {
        SplitterBar::paint(g);
        return;
    }
    const auto r = getLocalBounds().toFloat();
    g.setGradientFill(juce::ColourGradient(juce::Colours::black.withAlpha(alpha::veil), r.getX(), r.getY(),
                                           juce::Colours::transparentBlack, r.getRight(), r.getY(), false));
    g.fillRect(r);
}

void PatcherBody::OpenButton::paintButton(juce::Graphics& g, bool over, bool down) {
    const auto r = getLocalBounds().toFloat().reduced(0.5f);
    g.setColour(down ? Palette::panel : over ? Palette::panelLight.brighter(0.08f) : Palette::panelLight);
    g.fillRoundedRectangle(r, 4.0f);
    g.setColour(over ? Palette::textDim : Palette::border);
    g.drawRoundedRectangle(r, 4.0f, 1.0f);
    const auto ink = over ? Palette::text : Palette::textDim;
    drawIconGlyph(g, IconGlyph::DockLeft, r.reduced(5.0f), ink, true, false);
}

}
