// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/host/NodeRandomize.h"
#include "gui/patcher/PatcherCanvas.h"
#include "io/PatchFormat.h"
#include "core/packs/Categories.h"
#include "core/packs/ClassString.h"
#include "core/plugins/HostedPlugin.h"
#include "core/plugins/PluginHost.h"
#include "core/plugins/PluginNode.h"
#include "core/graph/PodModel.h"
#include "gui/patcher/ClassPickerMenu.h"
#include "gui/help/HelpView.h"
#include "gui/patcher/NewPodPanel.h"
#include "gui/patcher/PickerLauncher.h"
#include "gui/patcher/QuickAddPalette.h"
#include "gui/common/Dialogs.h"
#include "gui/common/Localisation.h"

namespace hum {

void PatcherCanvas::podFromPatchDialog(juce::Point<int> at) {
    chooser_ = std::make_unique<juce::FileChooser>(tr("patcher-canvas-pod-menus.pod-from-patch", "Pod from Patch"), juce::File(),
                                                   kPatchOpenFilter);
    chooser_->launchAsync(juce::FileBrowserComponent::openMode
                              | juce::FileBrowserComponent::canSelectFiles,
                          [this, at](const juce::FileChooser& fc) {
        if (fc.getResult() == juce::File()) return;
        std::string err;
        const auto pod = host_.importPatchAsPod(
            fc.getResult().getFullPathName().toStdString(), at, scope_, err);
        if (pod.empty()) {
            dialogs::message(juce::MessageBoxIconType::WarningIcon,
                             tr("patcher-canvas-pod-menus.pod-from-patch", "Pod from Patch"),
                             juce::String(err), this);
            return;
        }
        select(pod);
        notifySelection();
        refresh();
    });
}

void PatcherCanvas::showNewPodDialog(juce::Point<int> at) {
    const auto screen = newPodAnchor(at);
    NewPodPanel::show({screen.x, screen.y, 1, 1},
                      [this, at](int ins, int outs, int midiIns, int midiOuts, bool stereo) {
        createPodHere(ins, outs, midiIns, midiOuts, stereo, at);
    });
}

std::string PatcherCanvas::createPodHere(int ins, int outs, int midiIns, int midiOuts, bool stereo, juce::Point<int> at) {
    const auto pod = host_.createPod(ins, outs, at, scope_, stereo, midiIns, midiOuts);
    centrePodInside(pod);
    select(pod);
    notifySelection();
    refresh();
    return pod;
}

void PatcherCanvas::centrePodInside(const std::string& pod) {
    auto* vp = findParentComponentOfClass<juce::Viewport>();
    if (vp == nullptr || pod.empty()) return;
    const auto prefix = pod + "/";
    std::vector<std::string> inside;
    juce::Rectangle<int> box;
    for (const auto& o : host_.model().organisms)
        if (o.name.rfind(prefix, 0) == 0) {
            inside.push_back(o.name);
            box = box.isEmpty() ? nodeBounds(o.name) : box.getUnion(nodeBounds(o.name));
        }
    if (box.isEmpty()) return;
    const int cover = coverWithin(*vp);
    const auto want = modelPos(juce::Point<int>{cover + (vp->getMaximumVisibleWidth() - cover) / 2,
                                                vp->getMaximumVisibleHeight() / 2});
    const juce::Point<int> shift{juce::jmax(0, want.x - box.getCentreX()), juce::jmax(0, want.y - box.getCentreY())};
    for (const auto& n : inside) host_.setPosition(n, host_.position(n) + shift);
    host_.changeCordShapes([&](const std::string& src, const std::string& dst, CordShape& shape) {
        if (pods::isUnder(src, pod) && pods::isUnder(dst, pod)) shape.shift(shift.x, shift.y);
    });
}

void PatcherCanvas::showPodMenu(const std::string& pod, juce::Point<int> screenPos) {
    enum { Open = 1, Rename, Duplicate, Cut, Copy, Delete_, Disconnect, Ungroup, Randomise, Protect, MapRandom };
    static constexpr int kInsBefore = 3000000, kInsAfter = 4000000;
    static constexpr int kSearchBase = 8000000;

    const auto groups = classPickerGroups();
    std::vector<std::string> classOrder;
    auto pickerSubmenu = [&](int base, int searchId, bool capture) {
        std::vector<std::string> scratch;
        juce::PopupMenu m;
        m.addItem(kSearchBase + searchId, tr("patcher-canvas-menus.search", "Search..."));
        m.addSeparator();
        juce::PopupMenu picker = classPickerMenu(groups, base, capture ? classOrder : scratch);
        for (juce::PopupMenu::MenuItemIterator it(picker); it.next();)
            m.addItem(it.getItem());
        return m;
    };

    juce::PopupMenu menu;
    menu.addItem(Open, tr("patcher-canvas-menus.open-pod", "Open Pod"));
    menu.addSeparator();
    menu.addItem(Cut, tr("patcher-canvas-menus.cut", "Cut"));
    menu.addItem(Copy, tr("patcher-canvas-menus.copy", "Copy"));
    menu.addItem(Duplicate, tr("patcher-canvas-menus.duplicate", "Duplicate"));
    menu.addSeparator();
    menu.addItem(Delete_, tr("patcher-canvas-menus.delete", "Delete"));
    menu.addItem(Ungroup, tr("patcher-canvas-menus.ungroup", "Ungroup"));
    menu.addItem(Rename, tr("patcher-canvas-menus.rename", "Rename... (F2)"));
    menu.addSeparator();
    if (modernMenusEnabled()) {
        menu.addItem(kSearchBase + 1, tr("patcher-canvas-menus.insert-before-dots", "Insert Before..."));
        menu.addItem(kSearchBase + 2, tr("patcher-canvas-menus.insert-after-dots", "Insert After..."));
    } else {
        menu.addSubMenu(tr("patcher-canvas-menus.insert-before", "Insert Before"), pickerSubmenu(kInsBefore, 1, true));
        menu.addSubMenu(tr("patcher-canvas-menus.insert-after", "Insert After"), pickerSubmenu(kInsAfter, 2, false));
    }
    menu.addSeparator();
    const auto rollers = rollCandidates(host_);
    const bool rolls = !rollscope::members(rollers, pod).empty();
    const bool guarded = rollscope::allGuarded(rollers, pod);
    menu.addItem(Randomise, tr("patcher-canvas-menus.randomise-pod", "Randomise This Pod"),
                 !rollscope::targets(rollers, pod).empty());
    menu.addItem(Protect, tr("patcher-canvas-menus.protect-pod", "Protect From Random"), rolls, guarded);
    menu.addItem(MapRandom, tr("patcher-canvas-menus.map-pod-random", "Map Randomise This Pod..."), rolls);
    menu.addSeparator();
    menu.addItem(Disconnect, tr("patcher-canvas-menus.disconnect", "Disconnect"));
    menu.showMenuAsync(juce::PopupMenu::Options()
                           .withTargetScreenArea({screenPos.x, screenPos.y, 1, 1}),
                       [this, pod, classOrder, screenPos, guarded](int r) {
        if (r == 0) return;
        const int sz = (int) classOrder.size();
        auto classAt = [&](int base) -> const std::string& {
            return classOrder[(size_t) (r - base - 1)];
        };
        if (r == kSearchBase + 1 || r == kSearchBase + 2) {
            const bool before = r == kSearchBase + 1;
            showCreatePicker({screenPos.x, screenPos.y, 1, 1},
                             [this, pod, before](const std::string& cls) {
                focusNewNode(before ? host_.insertBeforePod(pod, cls)
                                    : host_.insertAfterPod(pod, cls));
            });
            return;
        }
        if (r > kInsBefore && r <= kInsBefore + sz) {
            focusNewNode(host_.insertBeforePod(pod, classAt(kInsBefore)));
            return;
        }
        if (r > kInsAfter && r <= kInsAfter + sz) {
            focusNewNode(host_.insertAfterPod(pod, classAt(kInsAfter)));
            return;
        }
        switch (r) {
            case Open:      enterPod(pod); break;
            case Rename:    renamePodDialog(pod); break;
            case Duplicate: select(pod); duplicateSelection(); break;
            case Cut:       select(pod); cutSelection(); break;
            case Copy:      select(pod); copySelection(); break;
            case Delete_:   select(pod); deleteSelection(); break;
            case Disconnect: host_.disconnectPod(pod); refresh(); break;
            case Randomise: if (onRandomisePod) onRandomisePod(pod); break;
            case Protect:   protectPod(host_, pod, !guarded); refresh(); break;
            case MapRandom:
                if (onMapPodRandom) onMapPodRandom(pod, screenPos);
                break;
            case Ungroup:
                host_.ungroupPod(pod);
                selection_.clear();
                primary_.clear();
                notifySelection();
                refresh();
                break;
            default: break;
        }
    });
}

void PatcherCanvas::renamePodDialog(const std::string& pod) {
    auto* aw = dialogs::alert(tr("patcher-canvas-menus.rename-pod", "Rename Pod"),
                              tr("patcher-canvas-menus.new-name-for", "New name for \"{name}\":",
                                 {{"name", juce::String(pods::leafOf(pod))}}),
                              juce::MessageBoxIconType::NoIcon, this);
    aw->addTextEditor("name", pods::leafOf(pod));
    aw->addButton(tr("patcher-canvas-menus.ok", "OK"), 1, juce::KeyPress(juce::KeyPress::returnKey));
    aw->addButton(tr("patcher-canvas-menus.cancel", "Cancel"), 0, juce::KeyPress(juce::KeyPress::escapeKey));
    aw->enterModalState(true, juce::ModalCallbackFunction::create([this, aw, pod](int r) {
        if (r == 1) {
            const auto leaf = aw->getTextEditorContents("name").trim()
                                  .replaceCharacter('/', '-').toStdString();
            if (host_.renamePod(pod, leaf)) {
                const auto parent = pods::parentOf(pod);
                select(parent.empty() ? leaf : parent + "/" + leaf);
                notifySelection();
                refresh();
            }
        }
        delete aw;
    }), false);
}

}
