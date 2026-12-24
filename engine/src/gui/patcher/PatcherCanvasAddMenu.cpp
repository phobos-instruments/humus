// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/patcher/PatcherCanvas.h"

#include <memory>
#include <string>
#include <vector>

#include "core/graph/PodModel.h"
#include "gui/common/Localisation.h"
#include "gui/integrations/CommandMenu.h"
#include "gui/patcher/ClassPickerMenu.h"
#include "gui/patcher/FavouriteMenu.h"
#include "gui/patcher/PickerLauncher.h"

namespace hum {

namespace {
enum AddMenuId { kNewPod = 900001, kPodFromPatch, kAddInlet, kAddOutlet,
                 kAddMidiInlet, kAddMidiOutlet, kAddVideoInlet, kAddVideoOutlet,
                 kAddControlInlet, kAddControlOutlet,
                 kArrange, kSearch, kAddNote, kAddPicture, kFitToScreen };
constexpr int kFirstCanvasCommand = 9410000;
constexpr int kFirstFavourite = 9500000;

juce::PopupMenu podPortMenu(bool inlet) {
    juce::PopupMenu kinds;
    kinds.addItem(inlet ? kAddInlet : kAddOutlet, tr("patcher-canvas-menus.pod-port-audio", "Audio"));
    kinds.addItem(inlet ? kAddMidiInlet : kAddMidiOutlet, tr("patcher-canvas-menus.pod-port-midi", "MIDI"));
    kinds.addItem(inlet ? kAddVideoInlet : kAddVideoOutlet, tr("patcher-canvas-menus.pod-port-video", "Video"));
    kinds.addItem(inlet ? kAddControlInlet : kAddControlOutlet, tr("patcher-canvas-menus.pod-port-control", "Control"));
    return kinds;
}

}

struct PatcherCanvas::AddMenu {
    juce::PopupMenu menu;
    std::vector<std::string> ids, favourites, under;
    std::string backdrop;
    integrations::CommandOffer commands;
};

PatcherCanvas::AddMenu PatcherCanvas::buildAddMenu(const std::vector<std::string>& under) {
    AddMenu built;
    built.under = under;
    built.backdrop = backdropInScope();
    auto& menu = built.menu;
    menu.addItem(kSearch, tr("patcher-canvas-menus.new-organism", "New Organism..."));
    built.favourites = favourites::addSubmenu(menu, kFirstFavourite);
    if (!modernMenusEnabled()) {
        menu.addSeparator();
        juce::PopupMenu picker = classPickerMenu(0, built.ids);
        for (juce::PopupMenu::MenuItemIterator it(picker); it.next();)
            menu.addItem(it.getItem());
    }
    menu.addSeparator();
    menu.addItem(kNewPod, tr("patcher-canvas-menus.new-pod", "New Pod..."));
    menu.addItem(kPodFromPatch, tr("patcher-canvas-menus.pod-from-patch", "Pod from Patch..."));
    if (!scope_.empty()) {
        menu.addSubMenu(tr("patcher-canvas-menus.add-pod-inlet", "Add Pod Inlet"), podPortMenu(true));
        menu.addSubMenu(tr("patcher-canvas-menus.add-pod-outlet", "Add Pod Outlet"), podPortMenu(false));
    }
    menu.addSeparator();
    menu.addItem(kAddNote, tr("canvas-notes.add-note", "Add Note"));
    menu.addItem(kAddPicture, tr("canvas-pictures.add-picture", "Add Picture..."));
    addThingUnderPointer(menu, under);
    if (built.backdrop.empty()) addBackgroundSubmenu(menu);
    else addBackdropSubmenu(menu, built.backdrop);
    menu.addSeparator();
    menu.addItem(kArrange, arrangesSelection() ? tr("patcher-canvas-menus.auto-arrange-selection", "Auto-arrange Selection")
                                               : tr("patcher-canvas-menus.auto-arrange", "Auto-arrange"));
    menu.addItem(kFitToScreen, tr("patcher-canvas-menus.fit-to-screen", "Fit to Screen"));
    built.commands = integrations::canvasCommandOffer(host_);
    integrations::addCommandItems(menu, built.commands, kFirstCanvasCommand);
    return built;
}

void PatcherCanvas::runAddMenuItem(const AddMenu& built, int result, juce::Point<int> at, juce::Point<int> screenPos) {
    if (runAnnotationSubmenuItem(built.under, result)) return;
    if (runBackdropItem(built.backdrop, result)) return;
    if (built.backdrop.empty() && runBackgroundItem(result, at)) return;
    if (integrations::runCommandItem(host_, built.commands, result, kFirstCanvasCommand, {screenPos.x, screenPos.y, 1, 1})) return;
    if (result == kSearch) { openQuickAdd(at, screenPos); return; }
    if (result == kNewPod) { showNewPodDialog(at); return; }
    if (result == kPodFromPatch) { podFromPatchDialog(at); return; }
    if (result == kAddNote) { startNewNote(at); return; }
    if (result == kAddPicture) { choosePicture(at, false); return; }
    if (result == kArrange) { autoArrange(); return; }
    if (result == kFitToScreen) { frameContent(); return; }
    if (result == kAddInlet || result == kAddOutlet
        || result == kAddMidiInlet || result == kAddMidiOutlet
        || result == kAddVideoInlet || result == kAddVideoOutlet
        || result == kAddControlInlet || result == kAddControlOutlet) {
        const char* cls = result == kAddInlet         ? pods::kInletClass
                        : result == kAddOutlet        ? pods::kOutletClass
                        : result == kAddMidiInlet     ? pods::kMidiInletClass
                        : result == kAddMidiOutlet    ? pods::kMidiOutletClass
                        : result == kAddVideoInlet    ? pods::kVideoInletClass
                        : result == kAddVideoOutlet   ? pods::kVideoOutletClass
                        : result == kAddControlInlet  ? pods::kControlInletClass
                                                      : pods::kControlOutletClass;
        host_.addOrganism(cls, at, scope_);
        refresh();
        return;
    }
    if (const auto favourite = favourites::pickedFrom(built.favourites, kFirstFavourite, result); !favourite.empty()) {
        if (onAddRequest) onAddRequest(favourite, at);
        return;
    }
    if (result >= 1 && result <= (int) built.ids.size() && onAddRequest)
        onAddRequest(built.ids[(size_t) (result - 1)], at);
}

void PatcherCanvas::showAddMenu(juce::Point<int> at, juce::Point<int> screenPos) {
    ++addMenusShown_;
    lastAddMenuAt_ = at;
    auto built = std::make_shared<AddMenu>(buildAddMenu(annotationsUnder(at)));
    built->menu.showMenuAsync(juce::PopupMenu::Options()
                                  .withTargetScreenArea({screenPos.x, screenPos.y, 1, 1}),
                              [this, built, at, screenPos](int result) { runAddMenuItem(*built, result, at, screenPos); });
}

juce::PopupMenu PatcherCanvas::addMenuForTest() { return buildAddMenu({}).menu; }

juce::PopupMenu PatcherCanvas::addMenuForTest(juce::Point<int> at) { return buildAddMenu(annotationsUnder(at)).menu; }

void PatcherCanvas::pickFromAddMenuForTest(int itemId, juce::Point<int> at) {
    const auto built = buildAddMenu(annotationsUnder(at));
    runAddMenuItem(built, itemId, at, {});
}

void PatcherCanvas::openQuickAdd(juce::Point<int> at, juce::Point<int> screenPos) {
    showCreatePicker({screenPos.x, screenPos.y, 1, 1},
                     [this, at](const std::string& cls) {
                         if (onAddRequest) onAddRequest(cls, at);
                     });
}

}
