// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/bricks/ItemListBrick.h"

#include <functional>
#include <string>
#include <string_view>

#include "core/midi/MidiSource.h"
#include "core/net/KeyAddress.h"
#include "gui/common/Localisation.h"
#include "gui/editor/AutomateMenu.h"

namespace hum {

namespace {
constexpr std::string_view kOscWord = "OSC";
enum MenuItem { kRename = kAutomateMenuFirstOwnId, kMoveUp, kMoveDown, kDelete, kLearnNote, kClearNote };
}

std::string ItemListBrick::mappedBy(int item) const {
    const auto target = model_.target(item);
    if (target.empty()) return {};
    for (const auto& e : host_.midi().map().entries())
        if (e.organism == name_ && e.param == target) return midiSourceLabel(e.cc);
    for (const auto& e : host_.osc().map().entries())
        if (e.organism == name_ && e.param == target)
            return isKeyAddress(e.address) ? keyOfAddress(e.address) : std::string(kOscWord);
    for (const auto& e : host_.mod().map().entries())
        if (e.organism == name_ && e.param == target) return e.source;
    return {};
}

juce::String ItemListBrick::chipText(int item) const {
    if (model_.isLearning(item)) return tr("item-list.play-note", "Play");
    if (const auto note = model_.noteLabel(item); !note.empty()) return juce::String(note);
    if (const auto by = mappedBy(item); !by.empty()) return juce::String(by);
    return tr("item-list.map", "Map");
}

void ItemListBrick::itemMenu(int item, juce::Point<int> at) {
    juce::PopupMenu m;
    m.addItem(kRename, tr("item-list.rename", "Rename..."));
    m.addItem(kMoveUp, tr("item-list.move-up", "Move Up"), item > 0);
    m.addItem(kMoveDown, tr("item-list.move-down", "Move Down"), item < model_.count() - 1);
    m.addItem(kDelete, tr("item-list.delete", "Delete"));
    if (model_.runner() != nullptr) {
        m.addSeparator();
        m.addItem(kLearnNote, tr("item-list.learn-inlet-note", "Learn Inlet Note"));
        m.addItem(kClearNote, tr("item-list.clear-inlet-note", "Clear Inlet Note"), model_.note(item) >= 0);
    }
    juce::Component::SafePointer<ItemListBrick> self(this);
    std::function<void(int)> picked = [self, item](int r) {
        if (self == nullptr) return;
        auto& model = self->model_;
        switch (r) {
            case kRename: self->askName(item); return;
            case kLearnNote: model.learn(item); break;
            case kClearNote: model.clearNote(item); break;
            case kMoveUp: model.move(item, item - 1); break;
            case kMoveDown: model.move(item, item + 1); break;
            case kDelete: model.remove(item); break;
            default: return;
        }
        self->reloadValues();
    };
    const auto target = model_.target(item);
    if (target.empty()) {
        m.showMenuAsync(juce::PopupMenu::Options().withTargetScreenArea({at.x, at.y, 1, 1}), picked);
        return;
    }
    showAutomateMenu(host_, name_, target, at, [self] { if (self != nullptr) self->repaint(); }, false, {},
                     std::move(m), picked);
}

}
