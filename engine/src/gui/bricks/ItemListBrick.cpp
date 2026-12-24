// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/bricks/ItemListBrick.h"

#include <algorithm>
#include <cmath>

#include "gui/common/AskText.h"
#include "gui/common/Localisation.h"
#include "gui/style/LookAndFeel.h"

namespace hum {

namespace {
constexpr int kAddWidth = 86, kButton = 66;
}

ItemListBrick::ItemListBrick(BrickHost& host, std::string organism, const Bindings& bound,
                             const LayoutSpec::Control& spec)
    : PolledBrick(host, organism, 2),
      model_(host, {organism, bound(bind::kList), bound(bind::kView), spec.extraOr("item")},
             lists::runnerFor(spec.extraOr("runs"), host, organism)),
      label_(juce::String(spec.label)),
      detail_(makeListDetail(spec.extraOr("detail"), host, organism, bound(bind::kList))),
      detailHeight_(detail_ != nullptr ? juce::String(spec.extraOr("detail-height")).getIntValue() : 0),
      width_(spec.w), height_(spec.h) {
    const auto word = juce::String(model_.itemWord().empty() ? "item" : model_.itemWord()).toLowerCase();
    addButton_.setButtonText(capitalised(tr("item-list.add-item", "Add {item}", {{"item", word}})));
    addButton_.onClick = [this] { model_.add(); reloadValues(); };
    deleteButton_.onClick = [this] { model_.remove(model_.selected()); reloadValues(); };
    for (auto* b : {&addButton_, &deleteButton_}) addAndMakeVisible(b);
    if (detail_ != nullptr) {
        deleteButton_.setButtonText(juce::String::fromUTF8("\xc3\x97"));
        deleteButton_.setTooltip(capitalised(tr("item-list.delete-this", "Delete this {item}", {{"item", word}})));
        nameField_.setTextToShowWhenEmpty(tr("item-list.name", "Name"), Palette::textDim);
        nameField_.onReturnKey = nameField_.onFocusLost = [this] {
            if (model_.selected() >= 0) model_.rename(model_.selected(), nameField_.getText().toStdString());
        };
        addAndMakeVisible(nameField_);
        addAndMakeVisible(*detail_);
    } else {
        deleteButton_.setButtonText(tr("item-list.delete", "Delete"));
    }
    syncButtons();
    syncNameField();
}

void ItemListBrick::reloadValues() {
    syncButtons();
    syncNameField();
    showDetail();
    repaint();
}

juce::Rectangle<int> ItemListBrick::listCard() const {
    auto r = getLocalBounds();
    if (detail_ != nullptr) r.removeFromBottom(detailHeight_ + kGap);
    return r;
}

juce::Rectangle<int> ItemListBrick::selectedCard() const {
    if (detail_ == nullptr) return {};
    return getLocalBounds().removeFromBottom(detailHeight_);
}

juce::Rectangle<int> ItemListBrick::headerOf(juce::Rectangle<int> card) const {
    return card.withTrimmedTop(kTitle + 2).reduced(kInset, 0).removeFromTop(kHeader);
}

juce::Rectangle<int> ItemListBrick::body() const {
    auto r = listCard().reduced(kInset, 0);
    r.setTop(headerOf(listCard()).getBottom() + kGap);
    r.setBottom(listCard().getBottom() - kInset);
    return r;
}

juce::Rectangle<int> ItemListBrick::segment(bool pads) const {
    if (!model_.hasView()) return {};
    return headerOf(listCard()).withWidth(kSegment).translated(pads ? kSegment : 0, 0);
}

void ItemListBrick::resized() {
    auto header = headerOf(listCard());
    if (detail_ == nullptr) {
        deleteButton_.setBounds(header.removeFromRight(kButton));
        header.removeFromRight(kGap);
        addButton_.setBounds(header.removeFromRight(kButton));
        return;
    }
    addButton_.setBounds(header.removeFromRight(kAddWidth));
    auto top = headerOf(selectedCard());
    deleteButton_.setBounds(top.removeFromRight(kCross).withSizeKeepingCentre(kCross, kCross));
    top.removeFromRight(kGap);
    if (model_.runner() != nullptr) top.removeFromRight(kChip + kGap);
    nameField_.setBounds(top);
    auto rest = selectedCard().reduced(kInset, 0);
    rest.setTop(headerOf(selectedCard()).getBottom() + kGap);
    rest.setBottom(selectedCard().getBottom() - kInset);
    detail_->setBounds(rest);
}

juce::Rectangle<int> ItemListBrick::selectedChip() const {
    if (detail_ == nullptr || model_.runner() == nullptr) return {};
    auto top = headerOf(selectedCard());
    top.removeFromRight(kCross + kGap);
    return top.removeFromRight(kChip).withSizeKeepingCentre(kChip, kChipHeight);
}

void ItemListBrick::showDetail() {
    if (detail_ != nullptr) detail_->showItem(model_.selected());
}

void ItemListBrick::syncButtons() {
    const bool any = model_.selected() >= 0;
    deleteButton_.setEnabled(any);
    nameField_.setEnabled(any);
}

void ItemListBrick::syncNameField() {
    if (detail_ == nullptr || nameField_.hasKeyboardFocus(true)) return;
    const int item = model_.selected();
    nameField_.setText(item >= 0 ? juce::String(model_.name(item)) : juce::String(), false);
}

juce::String ItemListBrick::itemTitle(int item) const {
    const auto word = juce::String(model_.itemWord().empty() ? "Item" : model_.itemWord());
    if (item < 0) return word;
    return tr("item-list.title", "{item} {number}", {{"item", word}, {"number", juce::String(item + 1)}});
}

std::string ItemListBrick::signature() const {
    std::string s = model_.text();
    s += '|' + std::to_string(model_.padsShown()) + '|' + std::to_string(model_.selected());
    if (auto* r = model_.runner()) {
        s += '|' + std::to_string(r->next()) + '|' + std::to_string(r->learning());
        for (int i = 0, n = model_.count(); i < n; ++i) {
            const double p = r->progress(i);
            if (p >= 0.0) s += '|' + std::to_string(i) + ':' + std::to_string((int) std::lround(p * 100.0));
            if (r->flashing(i)) s += "|f" + std::to_string(i);
            s += '|' + mappedBy(i);
        }
    }
    return s;
}

void ItemListBrick::poll() {
    if (detail_ != nullptr) detail_->poll();
    auto now = signature();
    if (now == seen_) return;
    seen_ = std::move(now);
    reloadValues();
}

int ItemListBrick::visibleLines() const {
    if (model_.padsShown()) return juce::jmax(1, (body().getHeight() + kRowGap) / (kPadHeight + kRowGap));
    return juce::jmax(1, (body().getHeight() + kRowGap) / (kRow + kRowGap));
}

juce::Rectangle<int> ItemListBrick::itemBounds(int item) const {
    const auto area = body();
    if (model_.padsShown()) {
        const int col = item % kPadColumns, line = item / kPadColumns - scroll_;
        const int w = (area.getWidth() - kRowGap * 2 * (kPadColumns - 1)) / kPadColumns;
        return {area.getX() + col * (w + kRowGap * 2), area.getY() + line * (kPadHeight + kRowGap), w, kPadHeight};
    }
    return {area.getX(), area.getY() + (item - scroll_) * (kRow + kRowGap), area.getWidth(), kRow};
}

ItemListBrick::Hit ItemListBrick::hitAt(juce::Point<int> p) const {
    if (segment(false).contains(p)) return {-1, Part::ListView};
    if (segment(true).contains(p)) return {-1, Part::PadsView};
    if (!body().contains(p)) return {};
    for (int i = 0, n = model_.count(); i < n; ++i) {
        const auto r = itemBounds(i);
        if (!r.contains(p) || !r.intersects(body())) continue;
        if (model_.padsShown()) return {i, Part::Go};
        if (model_.runner() != nullptr && p.x >= r.getRight() - kGo - kInset / 2) return {i, Part::Go};
        if (model_.runner() != nullptr && p.x >= r.getRight() - kGo - kChip - kInset) return {i, Part::Chip};
        return {i, Part::Row};
    }
    return {};
}

void ItemListBrick::mouseDown(const juce::MouseEvent& e) {
    if (auto* focused = juce::Component::getCurrentlyFocusedComponent(); focused != nullptr && isParentOf(focused))
        focused->giveAwayKeyboardFocus();
    const auto hit = hitAt(e.getPosition());
    if (hit.part == Part::ListView || hit.part == Part::PadsView) {
        model_.showPads(hit.part == Part::PadsView);
        scroll_ = 0;
        reloadValues();
        return;
    }
    if (selectedChip().contains(e.getPosition()) && model_.selected() >= 0) {
        itemMenu(model_.selected(), e.getScreenPosition());
        return;
    }
    if (hit.item < 0) return;
    model_.select(hit.item);
    reloadValues();
    if (e.mods.isPopupMenu()) {
        itemMenu(hit.item, e.getScreenPosition());
        return;
    }
    if (hit.part == Part::Chip) {
        itemMenu(hit.item, e.getScreenPosition());
        return;
    }
    if (hit.part == Part::Go) model_.fire(hit.item);
    reloadValues();
}

void ItemListBrick::mouseDoubleClick(const juce::MouseEvent& e) {
    const auto hit = hitAt(e.getPosition());
    if (hit.item >= 0 && hit.part == Part::Row) askName(hit.item);
}

void ItemListBrick::mouseWheelMove(const juce::MouseEvent&, const juce::MouseWheelDetails& wheel) {
    const int perLine = model_.padsShown() ? kPadColumns : 1;
    const int lines = (model_.count() + perLine - 1) / perLine;
    const int step = wheel.deltaY < 0.0f ? 1 : (wheel.deltaY > 0.0f ? -1 : 0);
    scroll_ = juce::jlimit(0, juce::jmax(0, lines - visibleLines()), scroll_ + step);
    repaint();
}

void ItemListBrick::askName(int item) {
    askText(this, tr("item-list.rename-title", "Rename"), tr("item-list.rename-prompt", "A new name"),
            juce::String(model_.name(item)), [this, item](const std::string& text) {
                model_.rename(item, text);
                reloadValues();
            });
}

}
