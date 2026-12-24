// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/assistant/SampleLabPanel.h"

#include <algorithm>
#include <utility>

#include "core/packs/Roles.h"
#include "gui/app/AppSettings.h"
#include "gui/assistant/SampleLabCard.h"
#include "gui/common/Localisation.h"
#include "gui/host/AssistantHost.h"
#include "gui/integrations/ModelWords.h"
#include "gui/integrations/ServiceCalls.h"
#include "gui/style/LookAndFeel.h"

namespace hum {

namespace {

using integrations::Maker;

constexpr const char* kOntoSetting = "sampleLab.onto";
constexpr const char* kOntoTrack = "track";
constexpr const char* kOntoSampler = "sampler";
constexpr const char* kCountSetting = "sampleLab.count";
constexpr int kWidth = 520;
constexpr int kHeight = 320;
constexpr int kPad = 16;
constexpr int kRowH = MakerPicker::kRowH;
constexpr int kLineH = 20;
constexpr int kGap = 8;
constexpr int kLabelW = 90;
constexpr int kIntroH = 48;
constexpr int kPromptH = 64;
constexpr int kCountW = 70;
constexpr int kOntoLabelW = 50;
constexpr int kButtonW = 100;
constexpr int kGenerateW = 240;
constexpr float kFont = 13.0f;

juce::String generateText(const Maker& m) {
    if (!m.needsFirstDownload() || m.offersDownload()) return tr("sample-lab.generate", "Generate");
    if (const auto* o = m.chosenModel(); o != nullptr && o->bytes > 0.0)
        return tr("sample-lab.download-and-generate", "Download {size} and generate", {{"size", integrations::downloadSize(o->bytes)}});
    return tr("sample-lab.download-then-generate", "Download and generate");
}

void style(juce::Label& l, float size, juce::Colour colour) {
    l.setFont(juce::FontOptions(size));
    l.setColour(juce::Label::textColourId, colour);
    l.setMinimumHorizontalScale(1.0f);
    l.setJustificationType(juce::Justification::topLeft);
}

}

SampleLabPanel::SampleLabPanel(AssistantHost& host, samplelab::Present present, std::function<void()> onChanged,
                               samplelab::Aim aim)
    : host_(host), present_(std::move(present)), onChanged_(std::move(onChanged)), aim_(std::move(aim)),
      madeBy_(host, integrations::Service::TextToSound, tr("sample-lab.made-by-label", "Made by:"), kLabelW) {
    intro_.setText(aimed() ? tr("sample-lab.intro-aimed", "Describe the sound. It loads into {box}, in one undo step.",
                                {{"box", juce::String(aim_.organism)}})
                           : tr("sample-lab.intro",
                                "Describe a family of sounds (\"dusty vinyl drum kit\", \"glass bell plucks\"). They land on a "
                                "Sampler as a kit, or one after another on a new track, in one undo step."),
                   juce::dontSendNotification);
    style(intro_, kFont, Palette::text);
    describe_.setText(tr("sample-lab.describe-the-sounds", "Describe the sounds:"), juce::dontSendNotification);
    countLabel_.setText(tr("sample-lab.how-many", "How many:"), juce::dontSendNotification);
    ontoLabel_.setText(tr("sample-lab.onto", "Onto:"), juce::dontSendNotification);
    for (auto* l : {&describe_, &countLabel_, &ontoLabel_}) style(*l, kFont, Palette::text);
    for (auto* c : std::initializer_list<juce::Component*>{&intro_, &describe_, &prompt_, &madeBy_, &countLabel_, &count_,
                                                         &ontoLabel_, &onto_, &generate_, &cancel_})
        addAndMakeVisible(c);
    prompt_.setMultiLine(true, true);
    prompt_.setReturnKeyStartsNewLine(false);
    prompt_.onReturnKey = [this] { generate(); };
    madeBy_.onOpenIntegrations = [this] { if (onOpenIntegrations) onOpenIntegrations(); };
    madeBy_.onChanged = [this] { showMaker(); };
    generate_.onClick = [this] { generate(); };
    cancel_.setButtonText(tr("sample-lab.cancel", "Cancel"));
    cancel_.onClick = [this] { if (onClose) onClose(); };
    fillCount();
    fillOnto();
    setSize(kWidth, kHeight);
    madeBy_.refresh();
}

void SampleLabPanel::showMaker() {
    generate_.setButtonText(generateText(madeBy_.maker()));
    const auto standing = madeBy_.standing();
    generate_.setEnabled(standing == MakerPicker::Standing::Ready || standing == MakerPicker::Standing::Unknown);
}

void SampleLabPanel::fillCount() {
    for (const int n : samplelab::kCounts) count_.addItem(juce::String(n), n);
    count_.setSelectedId(aimed() ? 1 : AppSettings::instance().getInt(kCountSetting, samplelab::kKitSize), juce::dontSendNotification);
    if (count_.getSelectedId() == 0) count_.setSelectedId(samplelab::kKitSize, juce::dontSendNotification);
    count_.setEnabled(!aimed());
}

void SampleLabPanel::fillOnto() {
    if (aimed()) {
        onto_.addItem(juce::String(aim_.organism), 1);
        onto_.setSelectedId(1, juce::dontSendNotification);
        onto_.setEnabled(false);
        return;
    }
    for (const auto& cm : host_.model().organisms)
        if (classHasRole(cm.classRaw, role::kSampleKit)) samplers_.add(juce::String(cm.name));
    juce::StringArray choices = samplers_;
    choices.add(tr("sample-lab.new-sampler", "New Sampler"));
    choices.add(tr("sample-lab.new-track", "New Track"));
    onto_.addItemList(choices, 1);
    const bool lastOnTrack = AppSettings::instance().getString(kOntoSetting) == kOntoTrack;
    onto_.setSelectedItemIndex(choices.size() - (lastOnTrack ? 1 : 2), juce::dontSendNotification);
}

void SampleLabPanel::generate() {
    const auto words = prompt_.getText().trim();
    if (!generate_.isEnabled()) return;
    if (words.isEmpty()) return prompt_.grabKeyboardFocus();
    if (aimed()) {
        if (auto* calls = host_.serviceCalls()) calls->makeSound(words.toStdString(), {aim_.organism, aim_.param});
    } else {
        samplelab::Order order;
        const int target = onto_.getSelectedItemIndex();
        order.onto.track = target == samplers_.size() + 1;
        if (target >= 0 && target < samplers_.size()) order.onto.sampler = samplers_[target].toStdString();
        order.count = std::max(1, count_.getSelectedId());
        AppSettings::instance().set(kOntoSetting, juce::String(order.onto.track ? kOntoTrack : kOntoSampler));
        AppSettings::instance().set(kCountSetting, order.count);
        auto card = std::make_unique<SampleLabCard>(host_, order, words, onChanged_);
        card->start();
        if (present_) present_(std::move(card));
    }
    if (onClose) onClose();
}

void SampleLabPanel::resized() {
    auto r = getLocalBounds().reduced(kPad);
    auto buttons = r.removeFromBottom(kRowH);
    generate_.setBounds(buttons.removeFromRight(kGenerateW));
    buttons.removeFromRight(kGap);
    cancel_.setBounds(buttons.removeFromRight(kButtonW));
    intro_.setBounds(r.removeFromTop(kIntroH));
    describe_.setBounds(r.removeFromTop(kLineH));
    prompt_.setBounds(r.removeFromTop(kPromptH));
    r.removeFromTop(kGap);
    madeBy_.setBounds(r.removeFromTop(MakerPicker::kRowH + MakerPicker::kStateH));
    r.removeFromTop(kGap);
    auto row = r.removeFromTop(kRowH);
    countLabel_.setBounds(row.removeFromLeft(kLabelW));
    count_.setBounds(row.removeFromLeft(kCountW));
    row.removeFromLeft(kGap * 2);
    ontoLabel_.setBounds(row.removeFromLeft(kOntoLabelW));
    onto_.setBounds(row);
}

}
