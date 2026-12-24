// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/patcher/FindBoxPalette.h"

#include "core/graph/PodModel.h"
#include "gui/common/CallOut.h"
#include "gui/common/Localisation.h"
#include "gui/help/TextHighlight.h"
#include "gui/style/Colours.h"
#include "gui/style/LookAndFeel.h"

namespace hum {

namespace {

FindBoxPalette*& openSeat() {
    static FindBoxPalette* seat = nullptr;
    return seat;
}

juce::String podPath(const std::string& pod) {
    auto text = juce::String::fromUTF8(pod.c_str());
    return text.replace("/", juce::String::fromUTF8(" \xe2\x80\xba "));
}

}

FindBoxPalette::FindBoxPalette(ModelSource model, const std::string& lastQuery, Pick onPick)
    : model_(std::move(model)), onPick_(std::move(onPick)) {
    openSeat() = this;
    search_.onNav = [this](const juce::KeyPress& k) { return navigate(k); };
    search_.setFont(juce::FontOptions(14.5f));
    search_.setTextToShowWhenEmpty(tr("find-box.search", "Find a box..."), Palette::textDim);
    search_.setColour(juce::TextEditor::backgroundColourId, Palette::panelLight);
    search_.setColour(juce::TextEditor::textColourId, Palette::text);
    search_.setColour(juce::TextEditor::outlineColourId, Palette::border);
    search_.setColour(juce::TextEditor::focusedOutlineColourId, Palette::accentDim);
    search_.setText(juce::String::fromUTF8(lastQuery.c_str()), false);
    search_.selectAll();
    search_.onTextChange = [this] { refilter(); };
    search_.onEscapeKey = [this] { dismiss(); };
    search_.onReturnKey = [this] { pick(list_.getSelectedRow()); };
    addAndMakeVisible(search_);

    list_.setModel(this);
    list_.setRowHeight(kRowH);
    list_.setColour(juce::ListBox::backgroundColourId, juce::Colours::transparentBlack);
    list_.setWantsKeyboardFocus(false);
    addAndMakeVisible(list_);
    refilter();
}

FindBoxPalette::~FindBoxPalette() {
    if (openSeat() == this) openSeat() = nullptr;
}

void FindBoxPalette::show(juce::Rectangle<int> screenAnchor, ModelSource model,
                          const std::string& lastQuery, Pick onPick) {
    launchCallOut(std::make_unique<FindBoxPalette>(std::move(model), lastQuery, std::move(onPick)),
                  screenAnchor, nullptr);
}

FindBoxPalette* FindBoxPalette::open() { return openSeat(); }

void FindBoxPalette::resized() {
    auto r = getLocalBounds().reduced(8);
    search_.setBounds(r.removeFromTop(28));
    r.removeFromTop(6);
    list_.setBounds(r);
}

void FindBoxPalette::parentHierarchyChanged() {
    juce::MessageManager::callAsync([safe = juce::Component::SafePointer<FindBoxPalette>(this)] {
        if (safe != nullptr) safe->search_.grabKeyboardFocus();
    });
}

void FindBoxPalette::typeForTest(const juce::String& text) {
    search_.setText(text, false);
    refilter();
}

bool FindBoxPalette::keyForTest(const juce::KeyPress& k) {
    if (k == juce::KeyPress::returnKey) { pick(list_.getSelectedRow()); return true; }
    if (k == juce::KeyPress::escapeKey) { dismiss(); return true; }
    return navigate(k);
}

std::vector<std::string> FindBoxPalette::shownForTest() const {
    std::vector<std::string> out;
    for (const auto& m : shown_) out.push_back(m.name);
    return out;
}

bool FindBoxPalette::navigate(const juce::KeyPress& k) {
    const int n = (int) shown_.size();
    if (n == 0) return false;
    int row = list_.getSelectedRow();
    if (k.getKeyCode() == juce::KeyPress::downKey) row = (row + 1) % n;
    else if (k.getKeyCode() == juce::KeyPress::upKey) row = (row + n - 1) % n;
    else return false;
    list_.selectRow(row);
    return true;
}

void FindBoxPalette::refilter() {
    shown_ = findBoxes(model_(), search_.getText().toStdString());
    list_.updateContent();
    list_.selectRow(0);
    const int rows = juce::jlimit(1, kMaxRows, (int) shown_.size());
    setSize(kWidth, 8 + 28 + 6 + rows * kRowH + 8);
    list_.repaint();
}

void FindBoxPalette::pick(int row) {
    if (row < 0 || row >= (int) shown_.size()) return;
    const auto name = shown_[(size_t) row].name;
    const auto query = search_.getText().toStdString();
    auto chosen = onPick_;
    dismiss();
    if (chosen) chosen(name, query);
}

void FindBoxPalette::dismiss() {
    if (openSeat() == this) openSeat() = nullptr;
    if (auto* box = findParentComponentOfClass<juce::CallOutBox>()) box->dismiss();
}

juce::String FindBoxPalette::tagOf(const BoxMatch& m) const {
    const auto kind = m.pod ? tr("find-box.pod", "Pod") : juce::String::fromUTF8(m.kind.c_str());
    const auto home = pods::parentOf(m.name);
    if (home.empty()) return kind;
    return tr("find-box.kind-in-pod", "{kind} in {pod}", {{"kind", kind}, {"pod", podPath(home)}});
}

int FindBoxPalette::getNumRows() { return std::max(1, (int) shown_.size()); }

void FindBoxPalette::paintListBoxItem(int row, juce::Graphics& g, int w, int h, bool selected) {
    if (shown_.empty()) {
        g.setColour(Palette::textDim);
        g.setFont(juce::FontOptions(12.0f));
        g.drawText(tr("find-box.no-matches", "No box matches - Esc to close"),
                   10, 0, w - 20, h, juce::Justification::centredLeft);
        return;
    }
    const auto& m = shown_[(size_t) row];
    if (selected) {
        g.setColour(Palette::accent.withAlpha(alpha::scrim));
        g.fillRoundedRectangle(2.0f, 1.0f, (float) w - 4.0f, (float) h - 2.0f, 4.0f);
    }
    g.setFont(juce::FontOptions(11.0f));
    g.setColour(Palette::textDim);
    const int tagW = juce::jmin(w / 2, 180);
    g.drawText(tagOf(m), w - tagW - 8, 0, tagW, h, juce::Justification::centredRight);
    drawMatchLit(g, juce::FontOptions(13.5f), juce::String::fromUTF8(pods::leafOf(m.name).c_str()),
                 search_.getText(), {10, 0, w - tagW - 26, h}, Palette::text, Palette::accent);
}

}
