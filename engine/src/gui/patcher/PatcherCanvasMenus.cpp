// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/patcher/PatcherCanvas.h"

#include <cstddef>

#include "gui/host/EngineHostMidiControl.h"

#include "io/PatchFormat.h"

#include "core/packs/Categories.h"
#include "core/packs/ClassString.h"
#include "core/plugins/HostedPlugin.h"
#include "core/plugins/PluginHost.h"
#include "core/plugins/PluginNode.h"
#include "core/graph/PodModel.h"
#include "gui/patcher/ClassPickerMenu.h"
#include "gui/patcher/FavouriteMenu.h"
#include "gui/help/HelpView.h"
#include "gui/integrations/CommandMenu.h"
#include "gui/integrations/GetMenu.h"
#include "gui/patcher/NewPodPanel.h"
#include "gui/patcher/PickerLauncher.h"
#include "gui/patcher/QuickAddPalette.h"
#include "gui/common/CordStyleNames.h"
#include "gui/common/Dialogs.h"
#include "gui/common/Localisation.h"

namespace hum {

void PatcherCanvas::focusNewNode(const std::string& name) {
    if (name.empty()) return;
    select(name);
    notifySelection();
    if (onActivate) onActivate(name);
    refresh();
}

void PatcherCanvas::showCordMenu(const Edge& cord, juce::Point<int> at, juce::Point<int> screenPos,
                                 std::optional<std::size_t> dot) {
    enum { Delete_ = 1, SearchInsert, RemoveBend, RemoveBends, Style = 10 };
    static constexpr int kInsert = 100;
    static constexpr int kChan = 200;

    std::vector<std::string> classOrder;
    juce::PopupMenu menu;
    if (dot) {
        menu.addItem(RemoveBend, tr("patcher-canvas-menus.remove-bend", "Remove Bend"));
        menu.addSeparator();
    }
    if (!cord.midi && !cord.video && !cord.control) {
        if (modernMenusEnabled()) {
            menu.addItem(SearchInsert, tr("patcher-canvas-menus.insert-dots", "Insert..."));
        } else {
            juce::PopupMenu ins;
            ins.addItem(SearchInsert, tr("patcher-canvas-menus.search", "Search..."));
            ins.addSeparator();
            juce::PopupMenu picker = classPickerMenu(kInsert, classOrder);
            for (juce::PopupMenu::MenuItemIterator it(picker); it.next();)
                ins.addItem(it.getItem());
            menu.addSubMenu(tr("patcher-canvas-menus.insert", "Insert"), ins);
        }
        menu.addSeparator();
    } else if (cord.midi) {
        const int cur = host_.midiCordChannel(cord.src, cord.srcOutlet, cord.dst, cord.dstInlet);
        juce::PopupMenu chan;
        chan.addItem(kChan, tr("patcher-canvas-menus.omni-all-channels", "Omni (all channels)"), true, cur == 0);
        for (int c = 1; c <= 16; ++c)
            chan.addItem(kChan + c, tr("patcher-canvas-menus.channel", "Channel {n}", {{"n", juce::String(c)}}), true, cur == c);
        menu.addSubMenu(tr("patcher-canvas-menus.midi-channel", "MIDI Channel"), chan);
        menu.addSeparator();
    }
    const auto chosen = liveSelectedCords();
    const bool group = chosen.size() > 1 && isCordSelected(cord);
    const auto chosenCords = group ? chosen : std::vector<Edge>{cord};
    const auto looks = looksOf(chosenCords);
    juce::PopupMenu styles;
    for (const auto style : kCordStyles) styles.addItem(Style + (int) style, shownNameOf(style), true, looks.style == style);
    menu.addSubMenu(tr("patcher-canvas-menus.style", "Style"), styles);
    menu.addItem(RemoveBends, tr("patcher-canvas-menus.remove-bends", "Remove Bends"), looks.bent);
    menu.addItem(Delete_, group ? trn("patcher-canvas-menus.delete-cords", "Delete {n} Cord", "Delete {n} Cords",
                                      (long long) chosenCords.size())
                                : tr("patcher-canvas-menus.delete", "Delete"));

    menu.showMenuAsync(juce::PopupMenu::Options()
                           .withTargetScreenArea({screenPos.x, screenPos.y, 1, 1}),
                       [this, cord, at, classOrder, screenPos, chosenCords, dot](int r) {
        if (r == 0) return;
        if (!cord.midi && !cord.video && r == SearchInsert) {
            showCreatePicker({screenPos.x, screenPos.y, 1, 1},
                             [this, cord, at](const std::string& cls) {
                focusNewNode(host_.insertOnCord(cord.src, cord.srcOutlet,
                                                cord.dst, cord.dstInlet, cls, at, scope_));
            });
            return;
        }
        if (r == RemoveBend && dot) {
            removeBend(cord, *dot);
            return;
        }
        if (r == RemoveBends) {
            removeBends(chosenCords);
            return;
        }
        for (const auto style : kCordStyles)
            if (r == Style + (int) style) {
                setCordStyle(chosenCords, style);
                return;
            }
        if (r == Delete_) {
            removeCords(chosenCords);
            refresh();
            return;
        }
        if (cord.midi && r >= kChan && r <= kChan + 16) {
            host_.setMidiCordChannel(cord.src, cord.srcOutlet, cord.dst, cord.dstInlet, r - kChan);
            return;
        }
        if (r > kInsert && r <= kInsert + (int) classOrder.size()) {
            focusNewNode(host_.insertOnCord(cord.src, cord.srcOutlet, cord.dst, cord.dstInlet,
                                            classOrder[(size_t) (r - kInsert - 1)], at, scope_));
        }
    });
}

void PatcherCanvas::renameSelection() {
    if (primary_.empty()) return;
    if (isPodBox(primary_)) renamePodDialog(primary_);
    else renameNode(primary_);
}

void PatcherCanvas::renameNode(const std::string& node) {
    const auto leaf = pods::leafOf(node);
    const auto parent = pods::parentOf(node);
    auto* aw = dialogs::alert(tr("patcher-canvas-menus.rename-organism", "Rename Organism"),
                              tr("patcher-canvas-menus.new-name-for", "New name for \"{name}\":",
                                 {{"name", juce::String(leaf)}}),
                              juce::MessageBoxIconType::NoIcon, this);
    aw->addTextEditor("name", leaf);
    aw->addButton(tr("patcher-canvas-menus.ok", "OK"), 1, juce::KeyPress(juce::KeyPress::returnKey));
    aw->addButton(tr("patcher-canvas-menus.cancel", "Cancel"), 0, juce::KeyPress(juce::KeyPress::escapeKey));
    aw->enterModalState(true, juce::ModalCallbackFunction::create([this, aw, node, parent](int r) {
        if (r == 1) {
            const auto nl = aw->getTextEditorContents("name").trim()
                                .replaceCharacter('/', '-').toStdString();
            const auto nn = nl.empty() ? nl : (parent.empty() ? nl : parent + "/" + nl);
            if (!nn.empty() && nn != node && host_.renameOrganism(node, nn)) {
                select(nn); notifySelection(); refresh();
            }
        }
        delete aw;
    }), false);
}

}
