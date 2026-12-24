// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <memory>
#include <string>
#include <vector>

#include <juce_audio_utils/juce_audio_utils.h>

#include "core/graph/DeviceChannels.h"
#include "gui/host/GuardedDeviceType.h"
#include "gui/host/SettingsHost.h"
#include "gui/host/MidiState.h"
#include "gui/style/LookAndFeel.h"
#include "gui/common/Localisation.h"
#include "gui/sheet/CardFlow.h"
#include "gui/sheet/SheetCard.h"
#include "gui/sheet/TallPage.h"

namespace hum {

class AudioSettingsPanel : public TallPage, private juce::Timer, private juce::ComponentListener {
public:
    explicit AudioSettingsPanel(SettingsHost* host) : host_(host) {
        title_.setText(tr("audio-settings.audio", "Audio"), juce::dontSendNotification);
        sheet::styleTitle(title_);
        addAndMakeVisible(title_);
        about_.setText(tr("audio-settings.about", "The sound card Humus plays through and records from."),
                       juce::dontSendNotification);
        sheet::styleNote(about_);
        about_.setJustificationType(juce::Justification::topLeft);
        addAndMakeVisible(about_);

        sheet::styleNote(hint_);
        hint_.setJustificationType(juce::Justification::topLeft);
        addAndMakeVisible(hint_);

        if (host_) {
            selector_ = std::make_unique<juce::AudioDeviceSelectorComponent>(
                host_->audioDevices(),
 0, kMaxDeviceChannels, 2, kMaxDeviceChannels,
 false, false,
 false, false);
            selector_->addComponentListener(this);
            addAndMakeVisible(*selector_);
            cueLabel_.setText(tr("audio-settings.preview-output", "File previews play on"), juce::dontSendNotification);
            sheet::styleLabel(cueLabel_);
            addAndMakeVisible(cueLabel_);
            cue_.onChange = [this] {
                const int id = cue_.getSelectedId();
                host_->setPreviewOutput(id > kMainOutputsId ? id - kMainOutputsId - 1 : -1);
            };
            addAndMakeVisible(cue_);
            fillCueChoices();
            startTimer(1000);
        } else {
            hint_.setText(tr("audio-settings.no-engine-in-this-preview", "No engine in this preview."), juce::dontSendNotification);
        }
    }

    ~AudioSettingsPanel() override {
        stopTimer();
        if (selector_ != nullptr) selector_->removeComponentListener(this);
        if (host_) host_->persistAudioState();
    }

    void visibilityChanged() override {
        if (isVisible() && host_ && !ensured_) {
            ensured_ = true;
            host_->ensureAudio();
        }
    }

    int preferredHeight(int width) override { return arrange(width, false); }

    void resized() override { arrange(getWidth(), true); }

    void paint(juce::Graphics& g) override {
        g.fillAll(Palette::background);
        shapes_.paint(g);
    }

    bool showsAllForTest() const { return sheet::showsAllIn(*this); }

private:
    int arrange(int width, bool apply) {
        sheet::CardFlow flow(width, apply, &shapes_);
        flow.title(title_, &about_);
        if (selector_ == nullptr) {
            flow.open();
            flow.note(hint_);
            flow.close();
            return flow.end();
        }
        flow.open();
        flow.gap(kSelectorPad);
        const int selectorW = std::min(flow.inner(), kSelectorW);
        if (selector_->getWidth() != selectorW) selector_->setSize(selectorW, selector_->getHeight());
        const auto list = flow.take(selector_->getHeight());
        if (apply) selector_->setTopLeftPosition(list.getPosition());
        flow.gap(kSelectorPad);
        flow.close();
        flow.open();
        flow.labelled(cueLabel_, cue_, kCueW);
        if (hint_.getText().isNotEmpty()) {
            flow.rule();
            flow.note(hint_);
        }
        flow.close();
        hint_.setVisible(hint_.getText().isNotEmpty());
        return flow.end();
    }

    void componentMovedOrResized(juce::Component&, bool, bool wasResized) override {
        if (wasResized && selector_ != nullptr && selector_->getHeight() != lastSelectorH_) {
            lastSelectorH_ = selector_->getHeight();
            changedHeight();
        }
    }

    void filterBufferSizes() {
        auto* dev = host_->audioDevices().getCurrentAudioDevice();
        if (dev == nullptr || selector_ == nullptr) return;
        auto* combo = findBufferCombo(*selector_);
        if (combo == nullptr) return;

        const auto avail = dev->getAvailableBufferSizes();
        const int current = dev->getCurrentBufferSizeSamples();
        juce::Array<int> wanted;
        for (int bs : {32, 64, 128, 256, 512, 1024, 2048})
            if (avail.contains(bs)) wanted.add(bs);
        if (current > 0 && !wanted.contains(current)) wanted.add(current);
        wanted.sort();
        if (wanted.isEmpty()) return;

        bool alreadyTrimmed = combo->getNumItems() == wanted.size();
        for (int i = 0; alreadyTrimmed && i < wanted.size(); ++i)
            alreadyTrimmed = combo->getItemId(i) == wanted[i];
        if (alreadyTrimmed) return;

        const double rate = dev->getCurrentSampleRate();
        combo->clear(juce::dontSendNotification);
        for (int bs : wanted)
            combo->addItem(tr("audio-settings.samples", "{n} samples ({ms} ms)",
                              {{"n", juce::String(bs)}, {"ms", juce::String(bs * 1000.0 / rate, 1)}}), bs);
        combo->setSelectedId(current, juce::dontSendNotification);
    }

    static juce::ComboBox* findBufferCombo(juce::Component& root) {
        for (auto* child : root.getChildren()) {
            if (auto* cb = dynamic_cast<juce::ComboBox*>(child))
                if (cb->getNumItems() > 0 && cb->getItemText(0).contains("samples"))
                    return cb;
            if (auto* found = findBufferCombo(*child)) return found;
        }
        return nullptr;
    }

    void fillCueChoices() {
        const auto pairs = host_->choiceItems("audio-out-pairs");
        if (cue_.getNumItems() == (int) pairs.size() + 1) return;
        cue_.clear(juce::dontSendNotification);
        cue_.addItem(tr("audio-settings.main-outputs", "Main outputs"), kMainOutputsId);
        for (const auto& [first, label] : pairs)
            if (first > 1) cue_.addItem(juce::String::fromUTF8(label.c_str()), kMainOutputsId + first);
        const int current = host_->previewOutput();
        cue_.setSelectedId(current >= 2 ? kMainOutputsId + current + 1 : kMainOutputsId, juce::dontSendNotification);
    }

    juce::String hiddenDriversNote() const {
        auto* type = dynamic_cast<GuardedDeviceType*>(host_->audioDevices().getCurrentDeviceTypeObject());
        if (type == nullptr || type->hiddenDrivers().isEmpty()) return {};
        return tr("audio-settings.hidden-drivers",
                  "Not listed because they crashed or froze when Humus tried them on their own: {drivers}",
                  {{"drivers", type->hiddenDrivers().joinIntoString(", ")}});
    }

    void timerCallback() override {
        if (!host_ || !isShowing()) return;
        filterBufferSizes();
        fillCueChoices();
        if (const auto note = hiddenDriversNote(); note != hint_.getText()) {
            hint_.setText(note, juce::dontSendNotification);
            changedHeight();
        }
    }

    static constexpr int kSelectorW = 572;
    static constexpr int kSelectorPad = 6;
    static constexpr int kCueW = 280;
    static constexpr int kMainOutputsId = 1;

    SettingsHost* host_;
    bool ensured_ = false;
    juce::Label title_, about_, hint_, cueLabel_;
    juce::ComboBox cue_;
    std::unique_ptr<juce::AudioDeviceSelectorComponent> selector_;
    sheet::CardShapes shapes_;
    int lastSelectorH_ = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(AudioSettingsPanel)
};

}
