// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/integrations/CommandPrompt.h"

#include <cstddef>
#include <utility>

#include "gui/common/Localisation.h"
#include "gui/integrations/FieldWords.h"
#include "gui/style/LookAndFeel.h"

namespace hum::integrations {

namespace {

constexpr const char* kBoolean = "boolean";
constexpr const char* kInteger = "integer";
constexpr const char* kNumber = "number";

juce::String fallbackText(const json::Value& v) {
    if (v.isNull()) return {};
    if (v.isString()) return juce::String(v.text());
    if (v.isBool()) return v.truthy() ? "true" : "false";
    return juce::String(json::write(v));
}

juce::String rangeOf(const InputField& f) { return rangeText(f.hasMinimum, f.minimum, f.hasMaximum, f.maximum); }

}

struct CommandPrompt::Row {
    InputField field;
    juce::Label label;
    std::unique_ptr<juce::TextEditor> text;
    std::unique_ptr<juce::ComboBox> choice;
    std::unique_ptr<juce::ToggleButton> flag;

    juce::Component& editor() {
        if (text != nullptr) return *text;
        if (choice != nullptr) return *choice;
        return *flag;
    }
};

void CommandPrompt::show(juce::Rectangle<int> anchor, const MenuEntry& entry, Run onRun) {
    auto owned = std::make_unique<CommandPrompt>(entry, std::move(onRun));
    auto* raw = owned.get();
    auto& box = juce::CallOutBox::launchAsynchronously(std::move(owned), anchor, nullptr);
    raw->box_ = &box;
}

CommandPrompt::CommandPrompt(const MenuEntry& entry, Run onRun) : schema_(entry.command.input), onRun_(std::move(onRun)) {
    title_.setText(juce::String(entry.command.title) + " - " + juce::String(entry.integrationName), juce::dontSendNotification);
    title_.setColour(juce::Label::textColourId, Palette::textDim);
    title_.setTooltip(juce::String(entry.command.description));
    addAndMakeVisible(title_);
    for (auto& f : inputFields(schema_)) addRow(std::move(f));
    problem_.setColour(juce::Label::textColourId, Palette::textDim);
    problem_.setFont(juce::FontOptions(12.0f));
    addAndMakeVisible(problem_);
    runBtn_.setButtonText(tr("command-prompt.run", "Run"));
    runBtn_.onClick = [this] { run(); };
    addAndMakeVisible(runBtn_);
    int height = kMargin * 2 + kTitleH + kGap + kFieldH;
    for (const auto& r : rows_) height += (r->flag != nullptr ? 0 : kLabelH) + kFieldH + kGap;
    setSize(kWidth, height);
    changed();
}

CommandPrompt::~CommandPrompt() = default;

void CommandPrompt::addRow(InputField field) {
    auto row = std::make_unique<Row>();
    row->field = std::move(field);
    const auto& f = row->field;
    const auto title = juce::String(f.title) + (f.required ? " *" : "");
    const auto initial = fallbackText(f.fallback);
    if (f.type == kBoolean) {
        row->flag = std::make_unique<juce::ToggleButton>(title);
        row->flag->setToggleState(f.fallback.truthy(), juce::dontSendNotification);
        row->flag->onClick = [this] { changed(); };
    } else if (!f.choices.empty()) {
        row->choice = std::make_unique<juce::ComboBox>();
        for (int i = 0; i < (int) f.choices.size(); ++i) row->choice->addItem(juce::String(f.choices[(std::size_t) i]), i + 1);
        row->choice->setText(initial, juce::dontSendNotification);
        row->choice->onChange = [this] { changed(); };
    } else {
        row->text = std::make_unique<juce::TextEditor>();
        row->text->setText(initial, juce::dontSendNotification);
        if (f.type == kInteger || f.type == kNumber) {
            row->text->setInputRestrictions(0, f.type == kInteger ? "-0123456789" : "-0123456789.");
            row->text->setTextToShowWhenEmpty(rangeOf(f), Palette::textDim);
        }
        row->text->onTextChange = [this] { changed(); };
        row->text->onReturnKey = [this] { run(); };
    }
    row->label.setText(title, juce::dontSendNotification);
    row->label.setColour(juce::Label::textColourId, Palette::text);
    const auto tip = juce::String(f.description);
    if (row->text != nullptr) row->text->setTooltip(tip);
    if (row->choice != nullptr) row->choice->setTooltip(tip);
    if (row->flag != nullptr) row->flag->setTooltip(tip);
    row->label.setTooltip(tip);
    if (row->flag == nullptr) addAndMakeVisible(row->label);
    addAndMakeVisible(row->editor());
    rows_.push_back(std::move(row));
}

std::string CommandPrompt::typed(const Row& row) const {
    if (row.flag != nullptr) return row.flag->getToggleState() ? "true" : "false";
    if (row.choice != nullptr) return row.choice->getText().toStdString();
    return row.text->getText().trim().toStdString();
}

json::Value CommandPrompt::input() const {
    auto out = json::Value::fromMembers({});
    for (const auto& r : rows_)
        if (auto v = fieldValue(r->field, typed(*r)); !v.isNull()) out.set(r->field.key, std::move(v));
    return out;
}

std::string CommandPrompt::problem() const {
    for (const auto& r : rows_) {
        const auto& f = r->field;
        const auto v = fieldValue(f, typed(*r));
        const auto name = juce::String(f.title);
        if (v.isNull()) {
            if (f.required) return tr("command-prompt.needed", "{field} is needed", {{"field", name}}).toStdString();
            continue;
        }
        if (f.type != kInteger && f.type != kNumber) continue;
        if (!v.isNumber()) return tr("command-prompt.not-a-number", "{field} must be a number", {{"field", name}}).toStdString();
        if (f.type == kInteger && v.kind() != json::Value::Kind::Int)
            return tr("command-prompt.not-whole", "{field} must be a whole number", {{"field", name}}).toStdString();
        if ((f.hasMinimum && v.number() < f.minimum) || (f.hasMaximum && v.number() > f.maximum))
            return tr("command-prompt.out-of-range", "{field} must be {range}", {{"field", name}, {"range", rangeOf(f)}}).toStdString();
    }
    const auto problems = inputProblems(schema_, input());
    if (problems.empty()) return {};
    const auto& first = problems.front();
    if (first.rfind("$: ", 0) == 0) return first.substr(3);
    return first.rfind("$.", 0) == 0 ? first.substr(2) : first;
}

void CommandPrompt::changed() {
    const auto p = problem();
    runBtn_.setEnabled(p.empty());
    problem_.setText(juce::String(p), juce::dontSendNotification);
}

bool CommandPrompt::run() {
    if (!problem().empty()) return false;
    auto cb = onRun_;
    const auto value = input();
    if (box_ != nullptr) box_->dismiss();
    if (cb) cb(value);
    return true;
}

void CommandPrompt::typeForTest(const std::string& key, const std::string& text) {
    for (auto& r : rows_) {
        if (r->field.key != key) continue;
        if (r->flag != nullptr) r->flag->setToggleState(text == "true", juce::dontSendNotification);
        else if (r->choice != nullptr) r->choice->setText(juce::String(text), juce::dontSendNotification);
        else r->text->setText(juce::String(text), juce::dontSendNotification);
    }
    changed();
}

void CommandPrompt::visibilityChanged() {
    if (!isShowing()) return;
    for (auto& r : rows_)
        if (r->text != nullptr) {
            r->text->grabKeyboardFocus();
            return;
        }
}

void CommandPrompt::resized() {
    auto r = getLocalBounds().reduced(kMargin);
    title_.setBounds(r.removeFromTop(kTitleH));
    r.removeFromTop(kGap);
    for (auto& row : rows_) {
        if (row->flag == nullptr) row->label.setBounds(r.removeFromTop(kLabelH));
        row->editor().setBounds(r.removeFromTop(kFieldH));
        r.removeFromTop(kGap);
    }
    auto bottom = r.removeFromTop(kFieldH);
    runBtn_.setBounds(bottom.removeFromRight(kButtonW));
    problem_.setBounds(bottom);
}

}
