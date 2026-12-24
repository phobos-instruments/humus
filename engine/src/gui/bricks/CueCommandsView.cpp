// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/bricks/CueCommandsView.h"

#include <cstddef>
#include <utility>

#include "gui/bricks/CueCommandRow.h"
#include "gui/bricks/FamilyTint.h"
#include "gui/common/Localisation.h"
#include "core/params/ParamSchema.h"
#include "gui/editor/AutomateMenu.h"
#include "gui/editor/ChoiceModel.h"
#include "gui/editor/LayoutFor.h"
#include "gui/style/LookAndFeel.h"
#include "io/PatchDocument.h"

namespace hum {

namespace {
constexpr float kFont = 12.0f;
constexpr int kScrollbar = 6;
}

CueCommandsView::CueCommandsView(BrickHost& host, std::string organism, std::string listParam)
    : host_(host), organism_(organism), model_(host, std::move(organism), std::move(listParam)) {
    addButton_.setButtonText(tr("cue-commands.add", "Add command"));
    addButton_.onClick = [this] { model_.add(); };
    content_.addAndMakeVisible(addButton_);
    viewport_.setViewedComponent(&content_, false);
    viewport_.setScrollBarsShown(true, false);
    viewport_.setScrollBarThickness(kScrollbar);
    addAndMakeVisible(viewport_);
}

CueCommandsView::~CueCommandsView() = default;

juce::Colour CueCommandsView::tint() const { return familyTint(host_, organism_); }

juce::String CueCommandsView::boxLabel(const std::string& box) const {
    if (const auto* cm = host_.model().byName(box); cm != nullptr && isClockPseudo(cm->displayClass))
        return tr("cue-commands.transport", "Transport");
    return juce::String(box);
}

CueRange CueCommandsView::rangeOf(const std::string& box, const std::string& param) const {
    return cueRange(host_.model(), box, param);
}

bool CueCommandsView::isPseudo(const std::string& box) const {
    const auto* cm = host_.model().byName(box);
    return cm != nullptr && (isClockPseudo(cm->displayClass) || isMetapadPseudo(cm->displayClass));
}

std::vector<BoxChoice> CueCommandsView::boxChoices() const {
    std::vector<BoxChoice> boxes, pseudo;
    for (const auto& c : host_.model().organisms) {
        if (c.name == organism_ || controlTargets(host_, c.name).empty()) continue;
        (isPseudo(c.name) ? pseudo : boxes).push_back({c.name, boxLabel(c.name)});
    }
    boxes.insert(boxes.end(), pseudo.begin(), pseudo.end());
    return boxes;
}

std::vector<ValueChoice> CueCommandsView::choicesOf(const std::string& box, const std::string& param) const {
    std::vector<ValueChoice> out;
    const auto* cm = host_.model().byName(box);
    if (cm == nullptr || param.empty()) return out;
    for (const auto& c : layoutSpecFor(cm->classRaw).controls) {
        if (c.param != param || c.options.empty() || !choice::handles(c.type)) continue;
        const auto setup = choice::setupFor(c, box);
        for (int i = 0; i < (int) setup.options.size(); ++i)
            out.push_back({choice::valueForIndex(setup, i), juce::String(setup.options[(std::size_t) i].label)});
        return out;
    }
    for (const auto& d : schemaFor(cm->classRaw))
        if (d.name == param && d.isBool) {
            out.push_back({0.0, tr("cue-commands.off", "Off")});
            out.push_back({1.0, tr("cue-commands.on", "On")});
        }
    return out;
}

std::vector<lists::ControlGroup> CueCommandsView::controlGroups(const std::string& box) const {
    const auto* cm = host_.model().byName(box);
    if (cm == nullptr) return {};
    return lists::groupBySection(layoutSpecFor(cm->classRaw), controlTargets(host_, box));
}

void CueCommandsView::showItem(int item) {
    const bool other = item != model_.item();
    model_.setItem(item);
    if (other || model_.count() != rowCount()) rebuild();
    else sync();
}

void CueCommandsView::poll() {
    for (int i = 0; i < rowCount(); ++i) rows_[(std::size_t) i]->showLit(model_.lit(i));
}

void CueCommandsView::rebuild() {
    rows_.clear();
    for (int i = 0, n = model_.count(); i < n; ++i) {
        rows_.push_back(std::make_unique<CueCommandRow>(*this, i));
        content_.addAndMakeVisible(*rows_.back());
    }
    addButton_.setVisible(model_.item() >= 0);
    addButton_.setEnabled(!model_.full());
    layoutContent();
    sync();
}

void CueCommandsView::sync() {
    const auto all = model_.commands();
    for (std::size_t i = 0; i < rows_.size() && i < all.size(); ++i)
        rows_[i]->sync(all[i], model_.kind((int) i), model_.motion((int) i), model_.missing((int) i));
    repaint();
}

void CueCommandsView::layoutContent() {
    const int width = juce::jmax(0, viewport_.getWidth() - kScrollbar - 2);
    int y = 0;
    for (auto& row : rows_) {
        row->setBounds(0, y, width, kRow);
        y += kRow + kGap;
    }
    addButton_.setBounds(0, y, kAddWidth, kAddHeight);
    content_.setSize(juce::jmax(1, width), y + kAddHeight + 2);
}

void CueCommandsView::resized() {
    viewport_.setBounds(getLocalBounds());
    layoutContent();
}

void CueCommandsView::paint(juce::Graphics& g) {
    g.setColour(Palette::textDim);
    g.setFont(juce::FontOptions(kFont));
    if (model_.item() < 0) {
        g.drawText(tr("cue-commands.pick-cue", "Add a cue, then give it commands here."), getLocalBounds(),
                   juce::Justification::centred, true);
        return;
    }
    if (rows_.empty())
        g.drawText(tr("cue-commands.empty", "Nothing yet. Add a command to set or glide a control."),
                   getLocalBounds().withTrimmedLeft(kAddWidth + kGap * 2).removeFromTop(kAddHeight),
                   juce::Justification::centredLeft, true);
}

std::unique_ptr<ListDetail> makeListDetail(std::string_view kind, BrickHost& host, const std::string& organism,
                                           const std::string& listParam) {
    if (kind == kDetailCommands) return std::make_unique<CueCommandsView>(host, organism, listParam);
    return nullptr;
}

}
