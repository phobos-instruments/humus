// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/integrations/SettingField.h"

#include <algorithm>
#include <cstddef>
#include <utility>

#include "core/app/AppPaths.h"
#include "core/integrations/SettingPaths.h"
#include "core/integrations/SettingValues.h"
#include "gui/common/Localisation.h"
#include "gui/integrations/FieldWords.h"
#include "gui/integrations/ModelWords.h"

namespace hum::integrations {

namespace {

constexpr juce::juce_wchar kHiddenCharacter = 0x2022;
constexpr float kLabelFont = 13.5f;
constexpr float kHeadFont = 11.5f;
constexpr int kGap = 6;
constexpr int kTextX = 8;
constexpr int kSegmentsW = 360;

bool typedIn(const std::string& type) {
    return type == kTextType || type == kUrlType || type == kNumberType || type == kSecretType || isPathType(type);
}

std::vector<Option> named(const SettingSpec& s) {
    std::vector<Option> out;
    for (const auto& k : s.known) out.push_back({k.value, k.value});
    return described(s, std::move(out));
}

juce::String placeholderOf(const SettingSpec& s) {
    if (s.type == kUrlType) return "https://";
    if (isPathType(s.type)) return tr("integrations.not-set", "Not set");
    if (s.type == kNumberType)
        return rangeText(s.minimum.isNumber(), s.minimum.number(), s.maximum.isNumber(), s.maximum.number());
    return {};
}

}

SettingField::SettingField(SettingSpec spec, const std::string& stored) : spec_(std::move(spec)) {
    const auto title = juce::String(spec_.title);
    const auto tip = juce::String(spec_.description);
    label_.setText(title, juce::dontSendNotification);
    label_.setColour(juce::Label::textColourId, Palette::text);
    label_.setFont(juce::FontOptions(kLabelFont));
    label_.setBorderSize({});
    label_.setTooltip(tip);
    if (spec_.type == kBooleanType) {
        flag_ = std::make_unique<SheetTick>(title);
        flag_->setTooltip(tip);
        flag_->onClick = [this] { commit(flag_->getToggleState() ? "true" : "false"); };
        addAndMakeVisible(*flag_);
    } else {
        addAndMakeVisible(label_);
    }
    if (typedIn(spec_.type)) {
        text_ = std::make_unique<juce::TextEditor>();
        text_->setJustification(juce::Justification::centredLeft);
        text_->setIndents(kTextX, 0);
        text_->setColour(juce::TextEditor::backgroundColourId, Palette::background);
        text_->setColour(juce::TextEditor::outlineColourId, Palette::border);
        text_->setTooltip(tip);
        text_->setTextToShowWhenEmpty(placeholderOf(spec_), Palette::textDim);
        if (spec_.type == kSecretType) text_->setPasswordCharacter(kHiddenCharacter);
        if (spec_.type == kNumberType) text_->setInputRestrictions(0, "-0123456789.");
        text_->onReturnKey = [this] { commit(text_->getText().trim().toStdString()); };
        text_->onFocusLost = [this] { commit(text_->getText().trim().toStdString()); };
        addAndMakeVisible(*text_);
    }
    if (spec_.type == kChoiceType) makeChoice();
    if (spec_.type == kSecretType) {
        side_ = std::make_unique<SheetButton>(tr("settings.forget", "Forget"), SheetButton::Weight::Quiet);
        side_->onClick = [this] {
            if (onCommit) onCommit({});
        };
        addChildComponent(*side_);
    }
    if (isPathType(spec_.type)) {
        side_ = std::make_unique<SheetButton>(tr("integrations.choose", "Choose..."), SheetButton::Weight::Quiet);
        side_->onClick = [this] { choose(); };
        addAndMakeVisible(*side_);
    }
    offerToAsk();
    setOptions(spec_.options);
    setStored(stored);
}

SettingField::~SettingField() = default;

void SettingField::makeChoice() {
    if (!spec_.download.empty()) {
        shelf_ = std::make_unique<ModelShelf>();
        shelf_->onPick = [this](const std::string& option) { commit(option); };
        shelf_->onDownload = [this](const std::string& option) { if (onDownload) onDownload(option); };
        shelf_->onStop = [this](const std::string& option) { if (onStop) onStop(option); };
        label_.setFont(juce::FontOptions(kLabelFont).withStyle("Bold"));
        head_ = std::make_unique<juce::Label>();
        head_->setFont(juce::FontOptions(kHeadFont));
        head_->setColour(juce::Label::textColourId, Palette::textDim);
        head_->setJustificationType(juce::Justification::centredRight);
        addAndMakeVisible(*head_);
        addAndMakeVisible(*shelf_);
        return;
    }
    const auto pick = [this](int i) {
        if (i >= 0 && i < (int) options_.size()) commit(options_[(std::size_t) i].value);
    };
    juce::StringArray titles;
    for (const auto& o : spec_.options) titles.add(juce::String(o.title));
    if (SegmentedChoice::suits(titles, kSegmentsW)) {
        segments_ = std::make_unique<SegmentedChoice>(titles);
        segments_->onPick = pick;
        addAndMakeVisible(*segments_);
        return;
    }
    choice_ = std::make_unique<juce::ComboBox>();
    choice_->setTooltip(juce::String(spec_.description));
    choice_->onChange = [this, pick] { pick(choice_->getSelectedItemIndex()); };
    addAndMakeVisible(*choice_);
}

int SettingField::chosenIndex() const {
    const auto shown = settingText(spec_, committed_);
    for (std::size_t i = 0; i < options_.size(); ++i)
        if (options_[i].value == shown) return (int) i;
    return -1;
}

void SettingField::setFree(double bytes) {
    free_ = bytes;
    showHead();
}

void SettingField::showHead() {
    if (shelf_ == nullptr) return;
    const auto words = asking_       ? tr("settings.asking-models", "Asking which models there are...")
                       : options_.empty() ? juce::String()
                       : free_ > 0.0      ? tr("model.free", "{size} free on this disk", {{"size", downloadSize(free_)}})
                                          : juce::String();
    head_->setText(words, juce::dontSendNotification);
    shelf_->setWaiting(asking_ ? juce::String() : tr("settings.no-models", "No list of models yet"));
}

int SettingField::preferredHeight() const { return shelf_ != nullptr ? kShelfHeadH + shelf_->preferredHeight() : kRowH; }

void SettingField::offerToAsk() {
    if (spec_.asks().empty()) return;
    const bool tests = !spec_.test.empty();
    side_ = std::make_unique<SheetButton>(tests ? tr("settings.test", "Test") : tr("settings.reload", "Reload"), SheetButton::Weight::Quiet);
    side_->setTooltip(tests ? tr("settings.test-tip", "Asks this address now, and says what came back")
                            : tr("settings.reload-tip", "Asks for the list again"));
    side_->onClick = [this] { ask(); };
    addAndMakeVisible(*side_);
}

void SettingField::ask() {
    if (text_ != nullptr) commit(text_->getText().trim().toStdString());
    if (problem_.isEmpty() && onAsk) onAsk();
}

void SettingField::setStored(const std::string& stored) {
    committed_ = stored;
    const auto shown = settingText(spec_, stored);
    if (spec_.type == kSecretType) {
        text_->clear();
        text_->setTextToShowWhenEmpty(stored.empty() ? juce::String()
                                                     : tr("settings.secret-kept", "Kept in the system's password store; type to replace"),
                                      Palette::textDim);
        side_->setVisible(!stored.empty());
    } else if (text_ != nullptr) {
        text_->setText(juce::String(shown), juce::dontSendNotification);
    }
    if (flag_ != nullptr) flag_->setToggleState(stored.empty() ? spec_.fallback.truthy() : stored == "true", juce::dontSendNotification);
    if (choice_ != nullptr) {
        choice_->setSelectedId(0, juce::dontSendNotification);
        if (const int i = chosenIndex(); i >= 0) choice_->setSelectedItemIndex(i, juce::dontSendNotification);
        else choice_->setText(juce::String(shown), juce::dontSendNotification);
    }
    if (segments_ != nullptr) segments_->setChosen(chosenIndex());
    if (shelf_ != nullptr) shelf_->setChosen(shown);
    if (isPathType(spec_.type)) {
        text_->setTooltip(stored.empty() ? juce::String(spec_.description) : juce::String(stored) + "\n" + juce::String(spec_.description));
        showEnd();
    }
}

void SettingField::showEnd() {
    if (isPathType(spec_.type) && !text_->hasKeyboardFocus(true)) text_->moveCaretToEnd();
}

void SettingField::setOptions(std::vector<Option> options) {
    if (spec_.type != kChoiceType) return;
    options_ = described(spec_, std::move(options));
    if (shelf_ != nullptr) {
        const auto chosen = settingText(spec_, committed_);
        if (!options_.empty() && !chosen.empty() && chosenIndex() < 0) options_.push_back({chosen, chosen});
        shelf_->setOptions(options_.empty() ? named(spec_) : options_, !options_.empty());
        showHead();
    }
    if (choice_ != nullptr) {
        choice_->clear(juce::dontSendNotification);
        for (std::size_t i = 0; i < options_.size(); ++i) {
            choice_->addItem(optionWords(options_[i]), (int) i + 1);
            choice_->setItemEnabled((int) i + 1, options_[i].runs);
        }
    }
    setStored(committed_);
}

std::vector<std::string> SettingField::optionValues() const {
    std::vector<std::string> out;
    for (const auto& o : options_) out.push_back(o.value);
    return out;
}

juce::StringArray SettingField::optionsShownForTest() const {
    juce::StringArray out;
    for (int i = 0; choice_ != nullptr && i < choice_->getNumItems(); ++i) out.add(choice_->getItemText(i));
    return out;
}

void SettingField::setProblem(const juce::String& problem) {
    problem_ = problem;
    mark();
}

void SettingField::setNeed(const juce::String& need) {
    need_ = need;
    mark();
}

void SettingField::letAsk(bool can) {
    mayAsk_ = can;
    if (side_ != nullptr && !spec_.asks().empty()) side_->setEnabled(can);
    if (shelf_ != nullptr) shelf_->letDownload(can);
}

void SettingField::setAsking(bool asking) {
    if (side_ != nullptr) side_->setEnabled(mayAsk_ && !asking);
    asking_ = asking;
    showHead();
}

void SettingField::mark() {
    const auto& wrong = problem_.isNotEmpty() ? problem_ : need_;
    label_.setColour(juce::Label::textColourId, wrong.isEmpty() ? Palette::text : Palette::warnAmber());
    label_.setTooltip(wrong.isEmpty() ? juce::String(spec_.description) : wrong);
}

void SettingField::commit(const std::string& text) {
    if (spec_.type == kSecretType && text.empty()) return;
    const auto kept = text_ != nullptr && text == settingText(spec_, {}) ? std::string() : text;
    if (problem_.isEmpty() && (text == committed_ || kept == committed_)) {
        if (text_ != nullptr && text.empty()) setStored(committed_);
        return;
    }
    if (onCommit) onCommit(kept);
}

void SettingField::commitForTest(const std::string& text) {
    if (spec_.type == kSecretType && text.empty()) {
        if (onCommit) onCommit({});
        return;
    }
    if (text_ != nullptr) text_->setText(juce::String(text), juce::dontSendNotification);
    if (flag_ != nullptr) flag_->setToggleState(text == "true", juce::dontSendNotification);
    commit(text);
}

void SettingField::typeForTest(const std::string& text) {
    if (text_ != nullptr) text_->setText(juce::String(text), juce::dontSendNotification);
}

void SettingField::choose() {
    const bool folder = spec_.type == kFolderType;
    const auto pattern = spec_.pattern.empty() ? juce::String("*") : juce::String(spec_.pattern);
    chooser_ = std::make_unique<juce::FileChooser>(
        tr("integrations.choose-title", "Choose where {program} is", {{"program", juce::String(spec_.title)}}),
        committed_.empty() ? juce::File() : fileAt(committed_), pattern);
    const int flags = juce::FileBrowserComponent::openMode
                      | (folder ? juce::FileBrowserComponent::canSelectDirectories : juce::FileBrowserComponent::canSelectFiles);
    chooser_->launchAsync(flags, [safe = SafePointer<SettingField>(this)](const juce::FileChooser& fc) {
        const auto f = fc.getResult();
        if (safe == nullptr || f == juce::File()) return;
        safe->commit(pathOf(f));
    });
}

void SettingField::resized() {
    auto row = getLocalBounds();
    if (shelf_ != nullptr) {
        auto head = row.removeFromTop(kShelfHeadH);
        side_->setBounds(head.removeFromRight(side_->bestWidth()).withSizeKeepingCentre(side_->bestWidth(), kControlH - 4));
        label_.setBounds(head.removeFromLeft(kLabelW));
        head_->setBounds(head);
        shelf_->setBounds(row);
        return;
    }
    row = row.withSizeKeepingCentre(row.getWidth(), kControlH);
    if (flag_ != nullptr) {
        flag_->setBounds(row);
        return;
    }
    label_.setBounds(row.removeFromLeft(kLabelW));
    const int sideW = side_ != nullptr && side_->isVisible() ? side_->bestWidth() : 0;
    if (text_ != nullptr) {
        if (spec_.type == kNumberType) row = row.withWidth(std::min(kNumberW, row.getWidth()));
        text_->setBounds(row);
        text_->setBorder({1, 0, 1, sideW + 2});
        if (sideW > 0) side_->setBounds(row.removeFromRight(sideW + 2).reduced(2));
        showEnd();
        return;
    }
    if (sideW > 0) {
        side_->setBounds(row.removeFromRight(sideW));
        row.removeFromRight(kGap);
    }
    if (choice_ != nullptr) choice_->setBounds(row);
    if (segments_ != nullptr) segments_->setBounds(row);
}

}
