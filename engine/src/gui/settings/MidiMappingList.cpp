// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/settings/MidiMappingList.h"

#include <cstddef>
#include <utility>

#include "gui/common/Localisation.h"
#include "gui/host/EngineHostMidiControl.h"
#include "gui/properties/ControlModeText.h"
#include "gui/sheet/SheetCard.h"

namespace hum {

namespace {

constexpr int kRemoveGap = 8;
constexpr int kTickW = 104;
constexpr int kTicksGap = 12;

juce::String rangeText(double min, double max) {
    return "(" + juce::String(min, 2) + " .. " + juce::String(max, 2) + ")";
}

}

MidiMappingList::MidiMappingList(SettingsHost* host) : host_(host) { rebuild(); }

std::size_t MidiMappingList::mappingCount() const {
    if (host_ == nullptr) return 0;
    return host_->midi().map().entries().size() + host_->osc().map().entries().size();
}

void MidiMappingList::refreshIfChanged() {
    if (mappingCount() != lastCount_) rebuild();
}

void MidiMappingList::rebuild() {
    const int before = preferredHeight();
    rows_.clear();
    lastCount_ = mappingCount();
    if (host_ != nullptr) {
        for (const auto& m : host_->midi().map().modifiers()) addModifierRow(m);
        for (const auto& e : host_->midi().map().entries())
            addRow(juce::String(midiSourceLabel(e.source())) + "   [" + behaviourText(e.shape) + "]   "
                       + juce::String(e.organism) + " / " + juce::String(e.param) + "   " + rangeText(e.min, e.max),
                   [this, src = e.source(), c = e.organism, p = e.param] {
                       if (host_ != nullptr) host_->midi().clearCC(src, c, p);
                   });
        for (const auto& e : host_->osc().map().entries())
            addRow("OSC " + juce::String(e.address) + "   [" + behaviourText(e.shape) + "]   "
                       + juce::String(e.organism) + " / " + juce::String(e.param) + "   " + rangeText(e.min, e.max),
                   [this, a = e.address, c = e.organism, p = e.param] {
                       if (host_ != nullptr) host_->osc().clearAddress(a, c, p);
                   });
    }
    if (lastCount_ == 0) addEmptyRow();
    resized();
    repaint();
    if (preferredHeight() != before && onHeight) onHeight();
}

void MidiMappingList::addRow(const juce::String& text, std::function<void()> remove) {
    Row row;
    row.text = std::make_unique<juce::Label>();
    row.text->setText(text, juce::dontSendNotification);
    sheet::styleLabel(*row.text);
    row.text->setTooltip(text);
    row.text->getProperties().set("mayClip", true);
    addAndMakeVisible(*row.text);
    row.remove = std::make_unique<SheetButton>(tr("midi-settings.remove", "Remove"), SheetButton::Weight::Quiet);
    row.remove->onClick = [safe = juce::Component::SafePointer<MidiMappingList>(this), remove = std::move(remove)] {
        remove();
        juce::MessageManager::callAsync([safe] {
            if (safe != nullptr) safe->rebuild();
        });
    };
    addAndMakeVisible(*row.remove);
    rows_.push_back(std::move(row));
}

void MidiMappingList::addModifierRow(const MidiModifier& m) {
    Row row;
    row.text = std::make_unique<juce::Label>();
    row.text->setText(tr("midi-settings.combo-key", "{source}   combo key", {{"source", juce::String(midiSourceLabel(m.source))}}),
                      juce::dontSendNotification);
    sheet::styleLabel(*row.text);
    addAndMakeVisible(*row.text);
    row.latching = std::make_unique<SheetTick>(tr("midi-settings.latching", "Latching"));
    row.latching->setToggleState(m.latching, juce::dontSendNotification);
    row.latching->setTooltip(tr("midi-settings.tap-once-to-switch-the", "Tap once to switch the bank on, tap again to switch it off"));
    row.ownAction = std::make_unique<SheetTick>(tr("midi-settings.own-action", "Own action"));
    row.ownAction->setToggleState(m.ownAction, juce::dontSendNotification);
    row.ownAction->setTooltip(tr("midi-settings.also-fire-this-button-s", "Also fire this button's own mapping when it is pressed"));
    auto apply = [this, source = m.source, latch = row.latching.get(), own = row.ownAction.get()] {
        if (host_ != nullptr) host_->midi().setModifier(source, latch->getToggleState(), own->getToggleState());
    };
    row.latching->onClick = apply;
    row.ownAction->onClick = apply;
    addAndMakeVisible(*row.latching);
    addAndMakeVisible(*row.ownAction);
    rows_.push_back(std::move(row));
}

void MidiMappingList::addEmptyRow() {
    Row row;
    row.text = std::make_unique<juce::Label>();
    row.text->setText(tr("midi-settings.no-mappings", "Nothing is mapped yet"), juce::dontSendNotification);
    sheet::styleNote(*row.text);
    addAndMakeVisible(*row.text);
    rows_.push_back(std::move(row));
}

int MidiMappingList::preferredHeight() const { return (int) rows_.size() * kRowH; }

void MidiMappingList::paint(juce::Graphics& g) {
    for (std::size_t i = 1; i < rows_.size(); ++i) sheet::paintRule(g, {0, (int) i * kRowH, getWidth(), 1});
}

void MidiMappingList::resized() {
    auto r = getLocalBounds();
    for (auto& row : rows_) {
        auto line = r.removeFromTop(kRowH).withSizeKeepingCentre(r.getWidth(), sheet::kControlH);
        if (row.latching != nullptr) {
            row.ownAction->setBounds(line.removeFromRight(kTickW));
            line.removeFromRight(kTicksGap);
            row.latching->setBounds(line.removeFromRight(kTickW));
            line.removeFromRight(kTicksGap);
        } else if (row.remove != nullptr) {
            row.remove->setBounds(line.removeFromRight(row.remove->bestWidth()));
            line.removeFromRight(kRemoveGap);
        }
        row.text->setBounds(line);
    }
}

}
