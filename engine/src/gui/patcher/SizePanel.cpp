// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/patcher/SizePanel.h"

#include <algorithm>
#include <utility>

#include "core/packs/Categories.h"
#include "core/packs/ClassString.h"
#include "gui/common/Localisation.h"
#include "gui/host/CordSplice.h"
#include "gui/style/Colours.h"
#include "gui/style/LookAndFeel.h"
#include "hum/Registry.h"

namespace hum {

namespace {

constexpr int kWidth = 320, kPad = 14, kHeader = 44, kPreviewH = 96, kRowH = 26, kRowGap = 6, kLabelW = 96,
              kComboW = 120, kButtonsH = 28, kPin = 7, kPinGap = 5, kBoxH = 46, kBoxMinW = 120;

bool known(const std::string& cls) { return Registry::instance().isKnown(cls); }

}

SizePanel::SizePanel(std::string cls) : picked_(std::move(cls)) {
    for (auto& choice : sizes::choicesFor(picked_, known)) {
        Row row{std::move(choice), std::make_unique<juce::ComboBox>()};
        for (size_t i = 0; i < row.choice.options.size(); ++i) {
            row.combo->addItem(juce::String(row.choice.options[i]), (int) i + 1);
            if (row.choice.options[i] == row.choice.current) row.combo->setSelectedId((int) i + 1, juce::dontSendNotification);
        }
        row.combo->onChange = [this] { choose(); };
        addAndMakeVisible(*row.combo);
        rows_.push_back(std::move(row));
    }
    createBtn_.setButtonText(tr("size-panel.create", "Create"));
    cancelBtn_.setButtonText(tr("size-panel.cancel", "Cancel"));
    createBtn_.setColour(juce::TextButton::buttonColourId, Palette::accentDim);
    createBtn_.setColour(juce::TextButton::textColourOffId, Palette::text);
    createBtn_.onClick = [this] { create(); };
    cancelBtn_.onClick = [this] { dismiss(); };
    addAndMakeVisible(createBtn_);
    addAndMakeVisible(cancelBtn_);
    setWantsKeyboardFocus(true);
    choose();
    setSize(kWidth, kPad + kHeader + kPreviewH + (int) rows_.size() * (kRowH + kRowGap) + kRowGap + kButtonsH + kPad + 14);
}

bool SizePanel::offers(const std::string& cls) { return sizes::asksOnAdd(sizes::choicesFor(cls, known)); }

void SizePanel::show(juce::Rectangle<int> screenAnchor, const std::string& cls, Create onCreate) {
    auto content = std::make_unique<SizePanel>(cls);
    content->onCreate = std::move(onCreate);
    juce::CallOutBox::launchAsynchronously(std::move(content), screenAnchor, nullptr);
}

SizePanel* SizePanel::showing() {
    auto& desktop = juce::Desktop::getInstance();
    for (int i = desktop.getNumComponents() - 1; i >= 0; --i)
        if (auto* box = dynamic_cast<juce::CallOutBox*>(desktop.getComponent(i)); box != nullptr && box->isVisible())
            for (auto* kid : box->getChildren())
                if (auto* panel = dynamic_cast<SizePanel*>(kid)) return panel;
    return nullptr;
}

bool SizePanel::setOption(const std::string& name, const std::string& option) {
    auto* combo = comboForTest(name);
    if (combo == nullptr) return false;
    for (int i = 0; i < combo->getNumItems(); ++i)
        if (combo->getItemText(i) == juce::String(option)) {
            combo->setSelectedItemIndex(i, juce::sendNotificationSync);
            return true;
        }
    return false;
}

std::optional<juce::Rectangle<int>> SizePanel::optionScreenBounds(const std::string& name) {
    if (auto* combo = comboForTest(name)) return combo->getScreenBounds();
    return std::nullopt;
}

juce::ComboBox* SizePanel::comboForTest(const std::string& name) {
    for (auto& r : rows_)
        if (r.choice.name == name) return r.combo.get();
    return nullptr;
}

void SizePanel::choose() {
    std::vector<sizes::Pick> picks;
    for (const auto& r : rows_)
        if (r.combo->getSelectedId() > 0) picks.push_back({r.choice.name, r.combo->getText().toStdString()});
    const auto outcome = sizes::withSizes(picked_, picks, known);
    chosen_ = outcome.cls;
    problem_ = outcome.error;
    createBtn_.setEnabled(!chosen_.empty());
    repaint();
}

void SizePanel::create() {
    if (chosen_.empty()) return;
    const auto done = onCreate;
    const auto cls = chosen_;
    dismiss();
    if (done) done(cls);
}

void SizePanel::dismiss() {
    if (auto* box = findParentComponentOfClass<juce::CallOutBox>()) box->dismiss();
}

void SizePanel::resized() {
    auto r = getLocalBounds().reduced(kPad, kPad);
    r.removeFromTop(kHeader);
    preview_ = r.removeFromTop(kPreviewH);
    for (auto& row : rows_) {
        auto line = r.removeFromTop(kRowH);
        line.removeFromLeft(kLabelW);
        row.combo->setBounds(line.removeFromLeft(kComboW));
        r.removeFromTop(kRowGap);
    }
    r.removeFromTop(kRowGap);
    auto buttons = r.removeFromTop(kButtonsH);
    createBtn_.setBounds(buttons.removeFromRight(90));
    buttons.removeFromRight(8);
    cancelBtn_.setBounds(buttons.removeFromRight(80));
}

void SizePanel::paint(juce::Graphics& g) {
    g.fillAll(Palette::background);
    auto r = getLocalBounds().reduced(kPad, kPad);
    const juce::String name(parseClassString(picked_).display);
    g.setColour(Palette::text);
    g.setFont(juce::FontOptions(15.0f, juce::Font::bold));
    g.drawText(tr("size-panel.title", "New {name}", {{"name", name}}), r.removeFromTop(20), juce::Justification::centredLeft);
    g.setColour(Palette::textDim);
    g.setFont(juce::FontOptions(11.5f));
    g.drawText(tr("size-panel.later", "Its panel can change these later."), r.removeFromTop(18),
               juce::Justification::centredLeft);
    drawPreview(g, preview_);
    g.setColour(Palette::text);
    g.setFont(juce::FontOptions(12.5f));
    int y = preview_.getBottom();
    for (const auto& row : rows_) {
        g.drawText(juce::String(row.choice.name), r.getX(), y, kLabelW - 6, kRowH, juce::Justification::centredLeft);
        y += kRowH + kRowGap;
    }
    if (!problem_.empty()) {
        g.setColour(Palette::textDim);
        g.drawFittedText(juce::String(problem_), r.getX(), y, r.getWidth(), kRowH, juce::Justification::centredLeft, 2);
    }
}

void SizePanel::drawPreview(juce::Graphics& g, juce::Rectangle<int> area) const {
    if (chosen_.empty()) return;
    const auto audio = classIO(chosen_), midi = classMidiIO(chosen_), video = classVideoIO(chosen_);
    const int most = std::max({audio.first + midi.first + video.first, audio.second + midi.second + video.second, 1});
    const int pitch = std::max(kPin + 1, std::min(kPin + kPinGap, (area.getWidth() - 24) / most));
    const int w = std::max(kBoxMinW, 24 + most * pitch);
    const juce::Rectangle<int> box(area.getCentreX() - w / 2, area.getY() + 14, w, kBoxH);
    g.setColour(Palette::panel);
    g.fillRoundedRectangle(box.toFloat(), 7.0f);
    g.setColour(Palette::border);
    g.drawRoundedRectangle(box.toFloat(), 7.0f, 1.0f);
    g.setColour(Palette::accent);
    g.setFont(juce::FontOptions(12.5f));
    g.drawText(juce::String(parseClassString(picked_).display), box, juce::Justification::centred);

    auto row = [&](int y, std::initializer_list<std::pair<int, juce::Colour>> kinds) {
        int x = box.getX() + 12;
        for (const auto& [count, colour] : kinds) {
            g.setColour(colour);
            for (int i = 0; i < count; ++i, x += pitch)
                g.fillEllipse((float) x - kPin / 2.0f, (float) y - kPin / 2.0f, (float) kPin, (float) kPin);
        }
    };
    row(box.getY(), {{audio.first, Palette::textDim}, {midi.first, Palette::midiCord()}, {video.first, Palette::videoCord()}});
    row(box.getBottom(),
        {{audio.second, Palette::textDim}, {midi.second, Palette::midiCord()}, {video.second, Palette::videoCord()}});
    g.setColour(Palette::textDim);
    g.setFont(juce::FontOptions(11.5f));
    const int ins = audio.first + midi.first + video.first, outs = audio.second + midi.second + video.second;
    g.drawText(tr("size-panel.pins", "{ins} in, {outs} out", {{"ins", juce::String(ins)}, {"outs", juce::String(outs)}}),
               area.withTop(box.getBottom() + 10).withHeight(16), juce::Justification::centred);
}

bool SizePanel::keyPressed(const juce::KeyPress& k) {
    if (k.getKeyCode() == juce::KeyPress::returnKey) {
        create();
        return true;
    }
    if (k.getKeyCode() == juce::KeyPress::escapeKey) {
        dismiss();
        return true;
    }
    return false;
}

void SizePanel::parentHierarchyChanged() {
    juce::MessageManager::callAsync([safe = juce::Component::SafePointer<SizePanel>(this)] {
        if (safe != nullptr) safe->grabKeyboardFocus();
    });
}

}
