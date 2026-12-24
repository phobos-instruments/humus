// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/editor/lists/ItemListModel.h"

#include <algorithm>
#include <cstddef>
#include <map>
#include <utility>

#include "core/lists/ItemList.h"
#include "core/midi/MidiFormat.h"

namespace hum::lists {

namespace {
using SelectionKey = std::pair<const void*, std::string>;

std::map<SelectionKey, int>& selections() {
    static std::map<SelectionKey, int> kept;
    return kept;
}
}

int ItemListModel::remembered() const {
    const auto it = selections().find({&host_, setup_.organism});
    return it != selections().end() ? it->second : 0;
}

void ItemListModel::select(int item) {
    selected_ = item;
    selections()[{&host_, setup_.organism}] = item;
}

std::vector<json::Value> ItemListModel::rows() const { return items::read(text()); }

std::string ItemListModel::nextLine() const {
    const int n = count();
    if (n == 0) return say(host_, kNothingYet);
    const int next = runner_ != nullptr ? runner_->next() : 0;
    if (next < 0 || next >= n) return say(host_, kEndOfList);
    return say(host_, kNextItem, {{"number", std::to_string(next + 1)}, {"name", name(next)}});
}

std::string ItemListModel::name(int item) const {
    const auto all = rows();
    return item >= 0 && item < (int) all.size() ? items::nameOf(all[(std::size_t) item]) : std::string();
}

int ItemListModel::note(int item) const {
    const auto all = rows();
    return item >= 0 && item < (int) all.size() ? items::noteOf(all[(std::size_t) item]) : items::kNoNote;
}

std::string ItemListModel::noteLabel(int item) const {
    const int n = note(item);
    return n == items::kNoNote ? std::string() : midiNoteName(n);
}

int ItemListModel::selected() const {
    const int n = count();
    return n == 0 ? -1 : std::clamp(selected_, 0, n - 1);
}

bool ItemListModel::padsShown() const {
    return hasView() && host_.liveParamValue(setup_.organism, setup_.viewParam) >= 0.5;
}

void ItemListModel::showPads(bool pads) {
    if (hasView()) host_.editParam(setup_.organism, setup_.viewParam, pads ? 1.0 : 0.0);
}

void ItemListModel::write(const std::string& text) {
    host_.pushUndo();
    host_.setParamText(setup_.organism, setup_.listParam, text);
}

std::string ItemListModel::freshName() const {
    const auto word = setup_.itemWord.empty() ? say(host_, kDefaultItem) : setup_.itemWord;
    return say(host_, kNewItem, {{"name", word}, {"number", std::to_string(count() + 1)}});
}

void ItemListModel::add() {
    if (count() >= items::kMaxItems) return;
    write(items::appended(text(), freshName()));
    select(count() - 1);
}

void ItemListModel::rename(int item, const std::string& name) {
    if (item < 0 || item >= count() || name.empty() || name == this->name(item)) return;
    write(items::renamed(text(), item, name));
}

void ItemListModel::remove(int item) {
    if (item < 0 || item >= count()) return;
    write(items::removed(text(), item));
    select(std::max(0, std::min(item, count() - 1)));
}

void ItemListModel::move(int from, int to) {
    const int n = count();
    if (from < 0 || from >= n || to < 0 || to >= n || from == to) return;
    write(items::moved(text(), from, to));
    select(to);
}

void ItemListModel::clearNote(int item) {
    if (note(item) == items::kNoNote) return;
    write(items::withNote(text(), item, items::kNoNote));
}

void ItemListModel::learn(int item) {
    if (runner_ == nullptr) return;
    runner_->learn(runner_->learning() == item ? -1 : item);
}

}
