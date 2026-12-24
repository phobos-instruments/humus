// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/app/FilePickWindow.h"

#include <cstdint>
#include <utility>

#include "gui/common/Localisation.h"
#include "gui/style/LookAndFeel.h"

namespace hum {

namespace {

constexpr int kWidth = 600;
constexpr int kHeight = 448;
constexpr int kPad = 16;
constexpr int kRowHeight = 26;
constexpr int kHeadingHeight = 40;
constexpr int kButtonHeight = 26;
constexpr int kButtonWidth = 104;
constexpr int kBoxSide = 13;
constexpr int kSizeColumn = 120;
constexpr float kNameShare = 0.42f;
constexpr float kCorner = 2.5f;

juce::String sizeText(std::uint64_t bytes) { return juce::File::descriptionOfSizeInBytes((juce::int64) bytes); }

void drawBox(juce::Graphics& g, juce::Rectangle<float> box, bool ticked, bool live) {
    if (!live) {
        g.setColour(Palette::border.withAlpha(alpha::dim));
        g.drawRoundedRectangle(box, kCorner, 1.0f);
        return;
    }
    if (!ticked) {
        g.setColour(Palette::textDim);
        g.drawRoundedRectangle(box, kCorner, 1.2f);
        return;
    }
    g.setColour(Palette::accent);
    g.fillRoundedRectangle(box, kCorner);
    juce::Path tick;
    tick.startNewSubPath(box.getRelativePoint(0.22f, 0.52f));
    tick.lineTo(box.getRelativePoint(0.42f, 0.74f));
    tick.lineTo(box.getRelativePoint(0.8f, 0.28f));
    g.setColour(Palette::background);
    g.strokePath(tick, juce::PathStrokeType(1.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

void styleButton(juce::Component& owner, juce::TextButton& b, const juce::String& text, std::function<void()> click) {
    b.setButtonText(text);
    b.onClick = std::move(click);
    owner.addAndMakeVisible(b);
}

}

FilePickWindow::FilePickWindow(PickOffer offer) : offer_(std::move(offer)) {
    heading_.setText(offer_.heading, juce::dontSendNotification);
    heading_.setFont(juce::FontOptions(13.0f));
    heading_.setColour(juce::Label::textColourId, Palette::text);
    heading_.setJustificationType(juce::Justification::topLeft);
    addAndMakeVisible(heading_);
    total_.setFont(juce::FontOptions(12.0f));
    total_.setColour(juce::Label::textColourId, Palette::textDim);
    addAndMakeVisible(total_);
    list_.setModel(this);
    list_.setRowHeight(kRowHeight);
    list_.setColour(juce::ListBox::backgroundColourId, Palette::panel);
    list_.setColour(juce::ListBox::outlineColourId, Palette::border);
    list_.setOutlineThickness(1);
    addAndMakeVisible(list_);
    styleButton(*this, all_, tr("pick.select-all", "Select All"), [this] { tickAll(true); });
    styleButton(*this, none_, tr("pick.select-none", "Select None"), [this] { tickAll(false); });
    styleButton(*this, cancel_, tr("main-files.cancel", "Cancel"), [this] { if (onCancel) onCancel(); });
    styleButton(*this, go_, offer_.action, [this] { confirm(); });
    setWantsKeyboardFocus(true);
    setSize(kWidth, kHeight);
    refresh();
}

void FilePickWindow::tickAll(bool ticked) {
    for (auto& r : offer_.rows)
        if (r.tickable()) r.ticked = ticked;
    refresh();
}

void FilePickWindow::toggle(int row) {
    if (row < 0 || row >= rowCount() || !offer_.rows[(size_t) row].tickable()) return;
    offer_.rows[(size_t) row].ticked = !offer_.rows[(size_t) row].ticked;
    refresh();
}

std::vector<std::string> FilePickWindow::sources(bool ticked) const {
    std::vector<std::string> out;
    for (const auto& r : offer_.rows)
        if (r.tickable() && r.ticked == ticked) out.push_back(r.source);
    return out;
}

juce::String FilePickWindow::totalText() const {
    int live = 0;
    int ticked = 0;
    std::uint64_t bytes = 0;
    for (const auto& r : offer_.rows) {
        if (!r.tickable()) continue;
        ++live;
        if (!r.ticked) continue;
        ++ticked;
        bytes += r.bytes;
    }
    return trn("pick.total", "{ticked} of {n} file ticked, {size}", "{ticked} of {n} files ticked, {size}",
               (long long) live, {{"ticked", juce::String(ticked)}, {"size", sizeText(bytes)}});
}

bool FilePickWindow::canConfirm() const { return offer_.goesWithNone || !sources(true).empty(); }

void FilePickWindow::confirm() {
    if (!canConfirm() || !onConfirm) return;
    onConfirm(sources(true), sources(false));
}

void FilePickWindow::refresh() {
    total_.setText(totalText(), juce::dontSendNotification);
    go_.setEnabled(canConfirm());
    list_.repaint();
}

void FilePickWindow::paint(juce::Graphics& g) { g.fillAll(Palette::background); }

void FilePickWindow::resized() {
    auto area = getLocalBounds().reduced(kPad);
    heading_.setBounds(area.removeFromTop(kHeadingHeight));
    auto buttons = area.removeFromBottom(kButtonHeight);
    area.removeFromBottom(kPad / 2);
    total_.setBounds(area.removeFromBottom(kButtonHeight));
    area.removeFromBottom(kPad / 4);
    list_.setBounds(area);
    all_.setBounds(buttons.removeFromLeft(kButtonWidth));
    buttons.removeFromLeft(kPad / 2);
    none_.setBounds(buttons.removeFromLeft(kButtonWidth));
    go_.setBounds(buttons.removeFromRight(kButtonWidth));
    buttons.removeFromRight(kPad / 2);
    cancel_.setBounds(buttons.removeFromRight(kButtonWidth));
}

bool FilePickWindow::keyPressed(const juce::KeyPress& key) {
    if (key == juce::KeyPress::spaceKey) {
        toggle(list_.getSelectedRow());
        return true;
    }
    if (key == juce::KeyPress::returnKey) {
        confirm();
        return true;
    }
    return false;
}

int FilePickWindow::getNumRows() { return rowCount(); }

void FilePickWindow::paintListBoxItem(int row, juce::Graphics& g, int width, int height, bool selected) {
    if (row < 0 || row >= rowCount()) return;
    const auto& r = offer_.rows[(size_t) row];
    if (selected) g.fillAll(Palette::panelLight);
    juce::Rectangle<int> area(0, 0, width, height);
    area.reduce(kPad / 2, 0);
    const auto boxArea = area.removeFromLeft(kBoxSide + kPad / 2);
    drawBox(g, boxArea.withSizeKeepingCentre(kBoxSide, kBoxSide).toFloat(), r.ticked, r.tickable());
    const auto right = area.removeFromRight(kSizeColumn);
    const auto name = area.removeFromLeft((int) ((float) area.getWidth() * kNameShare));
    g.setFont(juce::FontOptions(12.5f));
    g.setColour(r.tickable() ? Palette::text : Palette::textDim);
    g.drawFittedText(r.name, name.reduced(kPad / 4, 0), juce::Justification::centredLeft, 1, 1.0f);
    g.setFont(juce::FontOptions(11.5f));
    g.setColour(Palette::textDim);
    g.drawFittedText(r.where, area.reduced(kPad / 4, 0), juce::Justification::centredLeft, 1, 1.0f);
    g.drawFittedText(r.tickable() ? sizeText(r.bytes) : r.why, right, juce::Justification::centredRight, 1, 1.0f);
}

void FilePickWindow::listBoxItemClicked(int row, const juce::MouseEvent&) { toggle(row); }

}
