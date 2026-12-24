// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include <algorithm>
#include <string>

#include "core/integrations/SettingValues.h"
#include "gui/common/Localisation.h"
#include "gui/sheet/FoldHeader.h"
#include "gui/integrations/SettingFieldList.h"
#include "gui/style/Colours.h"
#include "gui/style/LookAndFeel.h"

namespace hum::integrations {

namespace {

constexpr float kCardCorner = 8.0f;

}

bool SettingFieldList::folds(const SettingField& f) const { return shape_ == Shape::Sheet && f.spec().type == kProgramType; }

bool SettingFieldList::needsPrograms() const {
    for (const auto& f : fields_)
        if (folds(*f) && f->isVisible() && (f->problem().isNotEmpty() || f->need().isNotEmpty())) return true;
    return false;
}

void SettingFieldList::showFold() {
    int programs = 0, others = 0;
    for (const auto& f : fields_)
        if (settingShown(f->spec(), manifest_.settings, stored_)) ++(folds(*f) ? programs : others);
    const bool needed = needsPrograms();
    fold_->setVisible(programs > 0 && others > 0);
    fold_->show(fold_->open() || needed, needed ? tr("settings.program-missing", "One is missing") : tr("settings.programs-found", "Found"), needed);
    for (const auto& f : fields_)
        if (folds(*f) && f->isVisible()) f->setVisible(fold_->open() || !fold_->isVisible());
}

SettingFieldList::Layout SettingFieldList::layOut(int width) const {
    Layout out;
    const int inset = shape_ == Shape::Sheet ? kCardInset : 0, pad = shape_ == Shape::Sheet ? kCardPad : 0;
    const auto stack = [&](auto&& wanted, int from) {
        for (const auto& f : fields_) {
            if (!f->isVisible() || !wanted(*f)) continue;
            out.fields.push_back({f.get(), {inset, from, width - 2 * inset, f->preferredHeight()}});
            from += f->preferredHeight();
        }
        return from;
    };
    const auto close = [&](int top, int bottom) {
        out.cards.push_back({0, top, width, bottom + pad - top});
        out.height = bottom + pad + kBlockGap;
    };
    if (const int end = stack([this](const SettingField& f) { return !f.isShelf() && !folds(f); }, pad); end > pad) close(0, end);
    for (const auto& f : fields_) {
        if (!f->isShelf() || !f->isVisible()) continue;
        out.fields.push_back({f.get(), {0, out.height, width, f->preferredHeight()}});
        out.height += f->preferredHeight() + kBlockGap;
    }
    const int top = out.height;
    int y = top + pad;
    if (fold_ != nullptr && fold_->isVisible()) {
        out.fold = {inset, y, width - 2 * inset, SettingField::kRowH - 2};
        y = out.fold.getBottom();
    }
    if (const int end = stack([this](const SettingField& f) { return folds(f); }, y); end > top + pad) close(top, end);
    out.height = std::max(0, out.height - kBlockGap);
    return out;
}

int SettingFieldList::preferredHeight() const { return layOut(getWidth()).height; }

void SettingFieldList::paint(juce::Graphics& g) {
    if (shape_ != Shape::Sheet) return;
    const auto now = layOut(getWidth());
    g.setColour(Palette::panel);
    for (const auto& card : now.cards) g.fillRoundedRectangle(card.toFloat(), kCardCorner);
    g.setColour(Palette::border.withAlpha(alpha::dim));
    for (const auto& [f, where] : now.fields)
        for (const auto& card : now.cards)
            if (card.contains(where) && where.getY() > card.getY() + kCardPad) g.fillRect(where.getX(), where.getY(), where.getWidth(), 1);
}

void SettingFieldList::resized() {
    const auto now = layOut(getWidth());
    for (const auto& [f, where] : now.fields) f->setBounds(where);
    fold_->setBounds(now.fold);
}

ModelShelf* SettingFieldList::shelfForTest(const std::string& key) const {
    const auto* f = field(key);
    return f != nullptr ? f->shelf() : nullptr;
}

bool SettingFieldList::programsShownForTest() const { return fold_->open() || !fold_->isVisible(); }

void SettingFieldList::openProgramsForTest() {
    if (!programsShownForTest()) fold_->onClick();
}

}
