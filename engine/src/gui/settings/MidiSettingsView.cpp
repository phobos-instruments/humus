// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/settings/MidiSettingsView.h"

#include <initializer_list>

#include <juce_audio_utils/juce_audio_utils.h>

#include "gui/app/AppSettings.h"
#include "gui/common/Localisation.h"
#include "gui/host/GamepadHost.h"
#include "gui/sheet/SheetCard.h"

namespace hum {

namespace {

constexpr int kTimerHz = 2;
constexpr int kSyncOffId = 1;
constexpr int kSyncSendId = 2;
constexpr int kSyncFollowId = 3;
constexpr double kFineLeast = 2.0;
constexpr double kFineMost = 50.0;
constexpr double kFineDefault = 10.0;
constexpr int kFineBoxW = 56;
constexpr int kFineBoxH = 22;

}

MidiSettingsView::MidiSettingsView(SettingsHost* host)
    : host_(host),
      btMidi_(tr("midi-settings.bluetooth-midi-devices", "Bluetooth MIDI devices..."), SheetButton::Weight::Quiet),
      oscInput_(host),
      oscSerial_(host),
      padEnable_(tr("midi-settings.game-controllers", "Game controllers")),
      mappings_(host) {
    title_.setText(tr("midi-settings.midi-and-osc", "MIDI & OSC"), juce::dontSendNotification);
    sheet::styleTitle(title_);
    addAndMakeVisible(title_);

    ports_.onChosen = [this] { applyToHost(); };
    ports_.onHeight = [this] { changedHeight(); };
    addAndMakeVisible(ports_);
    portsNote_.setText(tr("midi-settings.port-devices",
                          "A MidiIn organism receives its port's device; a MidiOut "
                          "organism sends to its port's device. Changes apply while "
                          "MIDI is enabled (the toolbar MIDI button)."),
                       juce::dontSendNotification);
    sheet::styleNote(portsNote_);
    portsNote_.setJustificationType(juce::Justification::topLeft);
    addAndMakeVisible(portsNote_);
    btMidi_.onClick = [] { juce::BluetoothMidiDevicePairingDialogue::open(); };
    addChildComponent(btMidi_);
    btMidi_.setVisible(juce::BluetoothMidiDevicePairingDialogue::isAvailable());

    setUpClock();
    addAndMakeVisible(oscInput_);
    addAndMakeVisible(oscOutput_);
    addAndMakeVisible(oscSerial_);
    setUpControllers();

    mapHead_.setText(tr("midi-settings.mappings", "Mappings"), juce::dontSendNotification);
    sheet::styleHead(mapHead_);
    mapNote_.setText(tr("midi-settings.mappings-how",
                        "Right-click any control and choose MIDI Learn or OSC Learn. Hold a mapped button while "
                        "learning to make a combo."),
                     juce::dontSendNotification);
    sheet::styleNote(mapNote_);
    mapNote_.setJustificationType(juce::Justification::topLeft);
    mappings_.onHeight = [this] { changedHeight(); };
    for (auto* c : std::initializer_list<juce::Component*>{&mapHead_, &mapNote_, &mappings_}) {
        addChildComponent(*c);
        c->setVisible(host_ != nullptr);
    }
    startTimerHz(kTimerHz);
}

void MidiSettingsView::setUpClock() {
    syncLabel_.setText(tr("midi-settings.clock-sync", "Clock sync"), juce::dontSendNotification);
    sheet::styleLabel(syncLabel_);
    addAndMakeVisible(syncLabel_);
    syncCombo_.addItem(tr("midi-settings.off", "Off"), kSyncOffId);
    syncCombo_.addItem(tr("midi-settings.generate-send-clock-to-midiout1", "Generate (send clock to MidiOut1)"), kSyncSendId);
    syncCombo_.addItem(tr("midi-settings.chase-follow-incoming-clock", "Chase (follow incoming clock)"), kSyncFollowId);
    const auto s = AppSettings::instance().getString("midi.sync", "off");
    syncCombo_.setSelectedId(s == "generate" ? kSyncSendId : s == "chase" ? kSyncFollowId : kSyncOffId,
                             juce::dontSendNotification);
    syncCombo_.onChange = [this] {
        const int id = syncCombo_.getSelectedId();
        const int mode = id == kSyncSendId     ? SettingsHost::kSyncGenerate
                         : id == kSyncFollowId ? SettingsHost::kSyncChase
                                               : SettingsHost::kSyncOff;
        if (host_ != nullptr) host_->setMidiSyncMode(mode);
        else AppSettings::instance().set("midi.sync", id == kSyncSendId ? "generate" : id == kSyncFollowId ? "chase" : "off");
    };
    addAndMakeVisible(syncCombo_);
}

void MidiSettingsView::setUpControllers() {
    padEnable_.setToggleState(AppSettings::instance().getInt("gamepad.enabled", 1) != 0, juce::dontSendNotification);
    padEnable_.onClick = [this] {
        const bool on = padEnable_.getToggleState();
        AppSettings::instance().set("gamepad.enabled", on ? 1 : 0);
        if (host_ != nullptr) host_->gamepads().setEnabled(on);
    };
    addAndMakeVisible(padEnable_);
    sheet::styleNote(padStatus_);
    padStatus_.getProperties().set("mayClip", true);
    addAndMakeVisible(padStatus_);

    fineLabel_.setText(tr("midi-settings.fine-drag-hold-shift", "Fine drag (hold Shift)"), juce::dontSendNotification);
    sheet::styleLabel(fineLabel_);
    addAndMakeVisible(fineLabel_);
    fine_.setSliderStyle(juce::Slider::LinearHorizontal);
    fine_.setTextBoxStyle(juce::Slider::TextBoxRight, false, kFineBoxW, kFineBoxH);
    fine_.setRange(kFineLeast, kFineMost, 1.0);
    fine_.setDoubleClickReturnValue(true, kFineDefault);
    fine_.setTextValueSuffix("x");
    fine_.setValue((double) AppSettings::instance().getInt("controls.fineDrag", (int) kFineDefault), juce::dontSendNotification);
    fine_.onValueChange = [this] { AppSettings::instance().set("controls.fineDrag", (int) fine_.getValue()); };
    addAndMakeVisible(fine_);
}

void MidiSettingsView::applyToHost() {
    if (host_ != nullptr && host_->midi().enabled()) host_->midi().refreshDevices();
}

void MidiSettingsView::timerCallback() {
    if (!isShowing() || host_ == nullptr) return;
    oscInput_.refresh();
    mappings_.refreshIfChanged();
    padStatus_.setText(host_->gamepads().enabled()
                           ? tr("midi-settings.gamepad-status", "{status} - OSC Learn + move an axis to map",
                                {{"status", juce::String::fromUTF8(host_->gamepads().statusText().c_str())}})
                           : tr("midi-settings.gamepads-off", "off"),
                       juce::dontSendNotification);
}

}
