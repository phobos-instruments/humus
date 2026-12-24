// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/bricks/CueCommandRow.h"

#include <cmath>
#include <cstddef>
#include <initializer_list>

#include "gui/bricks/CueCommandsView.h"
#include "gui/common/Localisation.h"
#include "gui/style/IconGlyph.h"
#include "gui/style/LitPad.h"
#include "gui/style/LookAndFeel.h"

namespace hum {

namespace {

using lists::CommandKind;

constexpr float kFont = 12.0f;
constexpr int kStraightId = 1, kSmoothId = 2, kFastId = 3;

juce::String number(double v) {
    if (v == std::round(v)) return juce::String((juce::int64) std::llround(v));
    return juce::String(v, 3).trimCharactersAtEnd("0").trimCharactersAtEnd(".");
}

int curveId(cues::Curve c) {
    if (c == cues::Curve::Straight) return kStraightId;
    if (c == cues::Curve::FastIn) return kFastId;
    return kSmoothId;
}

cues::Curve curveOfId(int id) {
    if (id == kStraightId) return cues::Curve::Straight;
    if (id == kFastId) return cues::Curve::FastIn;
    return cues::Curve::Smooth;
}

int kindId(CommandKind k) { return (int) k + 1; }

bool onTransport(CommandKind k) { return k == CommandKind::Tempo || k == CommandKind::Play || k == CommandKind::Stop; }

void numeric(juce::TextEditor& e) {
    e.setInputRestrictions(0, "0123456789.-");
    e.setJustification(juce::Justification::centred);
}

}

CueCommandRow::CueCommandRow(CueCommandsView& owner, int index) : owner_(owner), index_(index) {
    kindBox_.addItem(tr("cue-commands.set", "Set"), kindId(CommandKind::Set));
    kindBox_.addItem(tr("cue-commands.tempo", "Tempo"), kindId(CommandKind::Tempo));
    kindBox_.addItem(tr("cue-commands.play", "Play"), kindId(CommandKind::Play));
    kindBox_.addItem(tr("cue-commands.stop", "Stop"), kindId(CommandKind::Stop));
    kindBox_.addItem(tr("cue-commands.recall", "Recall"), kindId(CommandKind::Snapshot));
    kindBox_.onChange = [this] {
        if (kindBox_.getSelectedId() > 0) owner_.model().setKind(index_, (CommandKind) (kindBox_.getSelectedId() - 1));
    };
    box_.setTextWhenNothingSelected(tr("cue-commands.choose-box", "Box..."));
    box_.setTooltip(tr("cue-commands.box-tip", "Choose the box this command sets."));
    box_.refill = [this] { fillBoxes(); };
    box_.onChange = [this] {
        const int id = box_.getSelectedId();
        if (id > 0 && id <= (int) boxNames_.size() && boxNames_[(std::size_t) id - 1] != command_.box)
            owner_.model().setBox(index_, boxNames_[(std::size_t) id - 1]);
    };
    control_.setTextWhenNothingSelected(tr("cue-commands.choose-param", "Control..."));
    control_.setTooltip(tr("cue-commands.param-tip", "Choose which of the box's controls it sets."));
    control_.refill = [this] { fillControls(); };
    control_.onChange = [this] { picked(control_.getSelectedId()); };
    numeric(to_);
    numeric(over_);
    to_.onTextChange = [this] {
        typed(to_, typingTo_, [this](double v, bool step) { owner_.model().setTo(index_, v, step); });
    };
    over_.onTextChange = [this] {
        typed(over_, typingOver_, [this](double v, bool step) { owner_.model().setSeconds(index_, v, step); });
    };
    to_.onFocusLost = to_.onReturnKey = [this] {
        typingTo_ = false;
        to_.setText(number(command_.to), false);
    };
    over_.onFocusLost = over_.onReturnKey = [this] {
        typingOver_ = false;
        over_.setText(number(command_.seconds), false);
    };
    curve_.addItem(tr("cue-commands.straight", "Straight"), kStraightId);
    curve_.addItem(tr("cue-commands.smooth", "Smooth"), kSmoothId);
    curve_.addItem(tr("cue-commands.fast-in", "Fast in"), kFastId);
    curve_.onChange = [this] { owner_.model().setCurve(index_, curveOfId(curve_.getSelectedId())); };
    choice_.onChange = [this] {
        const int id = choice_.getSelectedId();
        if (id > 0 && id <= (int) choiceValues_.size()) owner_.model().setTo(index_, choiceValues_[(std::size_t) id - 1]);
    };
    run_.setTooltip(tr("cue-commands.run", "Run just this command now. It lights while it runs."));
    run_.onClick = [this] { owner_.model().run(index_); };
    remove_.setButtonText(juce::String::fromUTF8("\xc3\x97"));
    remove_.setTooltip(tr("cue-commands.remove", "Remove this command"));
    remove_.onClick = [this] {
        const int at = index_;
        juce::MessageManager::callAsync([view = juce::Component::SafePointer<CueCommandsView>(&owner_), at] {
            if (view != nullptr) view->model().remove(at);
        });
    };
    for (juce::Component* c : std::initializer_list<juce::Component*>{&kindBox_, &box_, &control_, &to_, &choice_, &over_, &curve_, &run_, &remove_})
        addAndMakeVisible(c);
}

void CueCommandRow::typed(juce::TextEditor& field, bool& typing, std::function<void(double, bool)> commit) {
    const auto text = field.getText().trim();
    if (text.isEmpty() || text == "-" || text == ".") return;
    const bool step = !typing;
    typing = true;
    commit(text.getDoubleValue(), step);
}

void CueCommandRow::fillBoxes() {
    boxNames_.clear();
    box_.clear(juce::dontSendNotification);
    bool pseudo = false;
    for (const auto& choice : owner_.boxChoices()) {
        if (owner_.isPseudo(choice.box) && !pseudo && !boxNames_.empty()) box_.addSeparator();
        pseudo = pseudo || owner_.isPseudo(choice.box);
        boxNames_.push_back(choice.box);
        box_.addItem(choice.label, (int) boxNames_.size());
        if (choice.box == command_.box) box_.setSelectedId((int) boxNames_.size(), juce::dontSendNotification);
    }
}

void CueCommandRow::fillControls() {
    controlNames_.clear();
    control_.clear(juce::dontSendNotification);
    if (kind_ == CommandKind::Snapshot) {
        for (const auto& name : owner_.model().snapshotNames()) {
            controlNames_.push_back(name);
            control_.addItem(juce::String(name), (int) controlNames_.size());
        }
        control_.setSelectedId((int) std::lround(command_.to), juce::dontSendNotification);
        return;
    }
    const auto groups = owner_.controlGroups(command_.box);
    for (const auto& group : groups) {
        if (groups.size() > 1)
            control_.addSectionHeading(group.title.empty() ? tr("cue-commands.more", "More") : juce::String(group.title));
        for (const auto& p : group.params) {
            controlNames_.push_back(p);
            control_.addItem(juce::String(p), (int) controlNames_.size());
            if (p == command_.param) control_.setSelectedId((int) controlNames_.size(), juce::dontSendNotification);
        }
    }
}

void CueCommandRow::picked(int id) {
    if (id <= 0 || id > (int) controlNames_.size()) return;
    if (kind_ == CommandKind::Snapshot) {
        owner_.model().setTo(index_, (double) id);
        return;
    }
    const auto& param = controlNames_[(std::size_t) id - 1];
    if (param != command_.param) owner_.model().setTarget(index_, command_.box, param);
}

void CueCommandRow::showTarget() {
    const bool set = kind_ == CommandKind::Set;
    if (onTransport(kind_)) box_.setText(tr("cue-commands.transport", "Transport"), juce::dontSendNotification);
    else if (kind_ == CommandKind::Snapshot) box_.setText(tr("cue-commands.metapad", "Metapad"), juce::dontSendNotification);
    else if (command_.box.empty()) box_.setSelectedId(0, juce::dontSendNotification);
    else box_.setText(owner_.boxLabel(command_.box), juce::dontSendNotification);
    box_.setEnabled(set);
    box_.setColour(juce::ComboBox::textColourId, missing_ ? ink::state::danger : Palette::text);
    box_.setTooltip(missing_ ? tr("cue-commands.missing", "{box} is no longer in the patch.", {{"box", juce::String(command_.box)}})
                             : tr("cue-commands.box-tip", "Choose the box this command sets."));
    if (kind_ == CommandKind::Snapshot) {
        fillControls();
        if (control_.getSelectedId() == 0) control_.setSelectedId(0, juce::dontSendNotification);
    } else if (command_.param.empty()) {
        control_.setSelectedId(0, juce::dontSendNotification);
    } else {
        control_.setText(juce::String(command_.param), juce::dontSendNotification);
    }
    control_.setEnabled((set && !command_.box.empty() && !missing_) || kind_ == CommandKind::Snapshot);
}

void CueCommandRow::syncChoices() {
    const auto key = command_.box + "/" + command_.param;
    if (key != choicesFor_) {
        choicesFor_ = key;
        choiceValues_.clear();
        choice_.clear(juce::dontSendNotification);
        for (const auto& c : owner_.choicesOf(command_.box, command_.param)) {
            choiceValues_.push_back(c.value);
            choice_.addItem(c.label, (int) choiceValues_.size());
        }
    }
    int shown = 0;
    for (std::size_t i = 0; i < choiceValues_.size(); ++i)
        if (std::abs(choiceValues_[i] - command_.to) < 0.5) shown = (int) i + 1;
    choice_.setSelectedId(shown, juce::dontSendNotification);
}

void CueCommandRow::sync(const cues::Command& c, CommandKind kind, CueMotion motion, bool missing) {
    command_ = c;
    kind_ = kind;
    motion_ = motion;
    missing_ = missing;
    timed_ = c.seconds > 0.0;
    unset_ = c.box.empty() || c.param.empty();
    kindBox_.setSelectedId(kindId(kind), juce::dontSendNotification);
    kindBox_.setItemEnabled(kindId(CommandKind::Snapshot),
                            kind == CommandKind::Snapshot || !owner_.model().snapshotNames().empty());
    showTarget();
    if (!to_.hasKeyboardFocus(true)) to_.setText(number(c.to), false);
    if (!over_.hasKeyboardFocus(true)) over_.setText(number(c.seconds), false);
    curve_.setSelectedId(curveId(c.curve), juce::dontSendNotification);
    const auto range = owner_.rangeOf(c.box, c.param);
    to_.setTooltip(range.known ? tr("cue-commands.range", "From {min} to {max}",
                                    {{"min", number(range.min)}, {"max", number(range.max)}})
                               : juce::String());
    run_.tint = owner_.tint();
    run_.setEnabled(!unset_ || kind == CommandKind::Snapshot);
    syncChoices();
    const bool value = !unset_ && motion != CueMotion::Press && kind != CommandKind::Snapshot;
    choice_.setVisible(value && !choiceValues_.empty());
    to_.setVisible(value && choiceValues_.empty());
    over_.setVisible(!unset_ && motion == CueMotion::Glide);
    curve_.setVisible(over_.isVisible() && timed_);
    repaint();
}

void CueCommandRow::resized() {
    auto r = getLocalBounds();
    auto field = [](juce::Rectangle<int> area) { return area.withSizeKeepingCentre(area.getWidth(), kField); };
    remove_.setBounds(r.removeFromRight(kRemove).withSizeKeepingCentre(kRemove, kRemove));
    r.removeFromRight(kPair);
    run_.setBounds(r.removeFromRight(kRun).withSizeKeepingCentre(kRun, kRun));
    r.removeFromRight(kGap);
    kindBox_.setBounds(field(r.removeFromLeft(kKind)));
    r.removeFromLeft(kGap);
    box_.setBounds(field(r.removeFromLeft(kBox)));
    r.removeFromLeft(kPair);
    control_.setBounds(field(r.removeFromLeft(kControl)));
    r.removeFromLeft(kGap);
    values_ = r;
    toWord_ = r.removeFromLeft(kToWord);
    to_.setBounds(field(r.removeFromLeft(kTo)));
    choice_.setBounds(field(to_.getBounds().withWidth(kTo + kGap + kOverWord + kOver)));
    r.removeFromLeft(kGap);
    overWord_ = r.removeFromLeft(kOverWord);
    over_.setBounds(field(r.removeFromLeft(kOver)));
    secondsWord_ = r.removeFromLeft(kSeconds);
    r.removeFromLeft(kGap);
    tail_ = r;
    curve_.setBounds(field(r.withWidth(juce::jmin(kCurve, r.getWidth()))));
}

void CueCommandRow::showLit(bool lit) {
    run_.setEnabled(!unset_ || kind_ == CommandKind::Snapshot);
    if (run_.lit == lit && run_.tint == owner_.tint()) return;
    run_.lit = lit;
    run_.tint = owner_.tint();
    run_.repaint();
}

void CueCommandRow::RunLamp::paintButton(juce::Graphics& g, bool over, bool down) {
    const auto r = getLocalBounds().toFloat().reduced(1.5f).translated(0.0f, down ? 0.5f : 0.0f);
    const auto lamp = LitPad::lamp(tint);
    if (lit) {
        g.setColour(lamp.withAlpha(alpha::scrim));
        g.fillEllipse(r.expanded(1.5f));
        g.setGradientFill(juce::ColourGradient(lamp.brighter(0.3f), r.getX(), r.getY(), lamp.darker(0.1f), r.getX(), r.getBottom(), false));
        g.fillEllipse(r);
    } else {
        g.setColour(over && isEnabled() ? Palette::panelLight.brighter(0.08f) : Palette::panelLight);
        g.fillEllipse(r);
        g.setColour(Palette::border);
        g.drawEllipse(r, 1.0f);
    }
    const auto ink = lit ? LitPad::inkOn(lamp, lamp) : (isEnabled() ? tint : Palette::textDim);
    g.setColour(ink);
    drawIconGlyph(g, IconGlyph::Play, r.reduced(r.getWidth() * 0.22f), ink, isEnabled());
}

void CueCommandRow::paint(juce::Graphics& g) {
    g.setFont(juce::FontOptions(kFont));
    g.setColour(Palette::textDim);
    if (to_.isVisible() || choice_.isVisible())
        g.drawText(tr("cue-commands.to", "to"), toWord_, juce::Justification::centredLeft, false);
    if (over_.isVisible()) {
        g.drawText(tr("cue-commands.over", "over"), overWord_, juce::Justification::centredLeft, false);
        g.drawText(tr("cue-commands.seconds", "s"), secondsWord_, juce::Justification::centredLeft, false);
    }
    if (unset_ && kind_ != CommandKind::Snapshot) return;
    g.setColour(owner_.tint());
    if (motion_ == CueMotion::Press) {
        g.drawText(tr("cue-commands.presses", "presses it"), values_, juce::Justification::centredLeft, true);
        return;
    }
    if (kind_ == CommandKind::Snapshot) {
        g.drawText(tr("cue-commands.at-once", "at once"), values_, juce::Justification::centredLeft, true);
        return;
    }
    if (motion_ == CueMotion::Jump) {
        const auto after = choice_.isVisible() ? tail_ : overWord_.withRight(values_.getRight());
        g.drawText(tr("cue-commands.at-once", "at once"), after, juce::Justification::centredLeft, true);
        return;
    }
    if (!timed_) g.drawText(tr("cue-commands.jumps", "jumps"), tail_, juce::Justification::centredLeft, true);
}

}
