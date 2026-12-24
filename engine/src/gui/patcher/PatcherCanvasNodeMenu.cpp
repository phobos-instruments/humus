// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/patcher/PatcherCanvas.h"

#include <string>
#include <vector>

#include "core/plugins/HostedPlugin.h"
#include "core/plugins/PluginHost.h"
#include "core/plugins/PluginNode.h"
#include "gui/common/Dialogs.h"
#include "gui/common/Localisation.h"
#include "gui/help/HelpView.h"
#include "gui/host/EngineHostMidiControl.h"
#include "gui/integrations/CommandMenu.h"
#include "gui/integrations/GetMenu.h"
#include "gui/patcher/ClassPickerMenu.h"
#include "gui/patcher/FavouriteMenu.h"
#include "gui/patcher/PickerLauncher.h"

namespace hum {

namespace {
enum Id { Edit = 1, Rename, Cut, Copy, Delete_, Swap, Bypass, Disconnect, Help, ParamControl, PluginUI, RestartPlugin, RecordOut, VisualUI, MakePod, Print,
          ArrangeSelection, Favourite, Detach };
constexpr int kReplace = 1000000, kSubstitute = 2000000, kInsBefore = 3000000, kInsAfter = 4000000;
constexpr int kSearchBase = 8000000;
enum { SearchReplace = 1, SearchSubstitute, SearchInsBefore, SearchInsAfter };
constexpr int kFirstGetItem = 9400000;
constexpr int kFirstCommandItem = 9410000;
constexpr int kPrintTo = 9200000;
constexpr int kAudioTo = 9300000;
constexpr int kRecv = 9000000;
}

struct PatcherCanvas::NodeMenu {
    juce::PopupMenu menu;
    std::string node;
    std::vector<std::string> classOrder, two, printTargets;
    bool canSwap = false;
    integrations::GetOffer get;
    integrations::CommandOffer commands;
    std::string favouriteClass;
    int takeCount = 0;
};

PatcherCanvas::NodeMenu PatcherCanvas::buildNodeMenu(const std::string& node) {
    NodeMenu built;
    built.node = node;
    const auto groups = classPickerGroups();
    auto pickerSubmenu = [&](int base, int searchId, bool capture) {
        std::vector<std::string> scratch;
        juce::PopupMenu m;
        m.addItem(kSearchBase + searchId, tr("patcher-canvas-menus.search", "Search..."));
        m.addSeparator();
        juce::PopupMenu picker = classPickerMenu(groups, base, capture ? built.classOrder : scratch);
        for (juce::PopupMenu::MenuItemIterator it(picker); it.next();)
            m.addItem(it.getItem());
        return m;
    };

    built.two.assign(selection_.begin(), selection_.end());
    built.canSwap = built.two.size() == 2;

    auto& menu = built.menu;
    const bool canSwap = built.canSwap;
    menu.addItem(Edit, tr("patcher-canvas-menus.edit", "Edit"));
    menu.addItem(Detach, tr("patcher-canvas-menus.detach", "Detach"));
    {
        auto* hp = host_.hostedPluginFor(node);
        if (hp) menu.addItem(PluginUI, tr("patcher-canvas-menus.open-plugin-ui", "Open Plugin UI"), hp->instance()->hasEditor());
        if (dynamic_cast<VideoNode*>(host_.liveOrganism(node)) != nullptr
            && dynamic_cast<VisualSource*>(host_.liveOrganism(node)) == nullptr)
            menu.addItem(VisualUI, tr("patcher-canvas-menus.open-visuals", "Open Visuals"));
        if (auto* pn = host_.pluginNodeFor(node); pn != nullptr && !pn->responding())
            menu.addItem(RestartPlugin, tr("patcher-canvas-menus.restart-plugin", "Restart Plugin"));
    }
    menu.addItem(Help, tr("patcher-canvas-menus.help", "Help"));
    const auto* favouriteOf = host_.model().byName(node);
    built.favouriteClass = favourites::offeredClassFor(favouriteOf != nullptr ? favouriteOf->classRaw : std::string());
    if (!built.favouriteClass.empty()) menu.addItem(favourites::toggleItem(Favourite, built.favouriteClass));
    menu.addItem(ParamControl, tr("patcher-canvas-menus.parameter-control", "Parameter Control"), false);
    built.get = integrations::boxGetOffer(host_, node);
    integrations::addGetItems(menu, built.get, kFirstGetItem);
    built.commands = integrations::boxCommandOffer(host_, node);
    integrations::addCommandItems(menu, built.commands, kFirstCommandItem);
    menu.addSeparator();
    menu.addItem(Cut, tr("patcher-canvas-menus.cut", "Cut"));
    menu.addItem(Copy, tr("patcher-canvas-menus.copy", "Copy"));
    menu.addSeparator();
    menu.addItem(Delete_, tr("patcher-canvas-menus.delete", "Delete"));
    menu.addItem(Rename, tr("patcher-canvas-menus.rename", "Rename... (F2)"));
    menu.addSeparator();
    if (modernMenusEnabled()) {
        menu.addItem(kSearchBase + SearchReplace, tr("patcher-canvas-menus.replace-dots", "Replace..."));
        menu.addItem(kSearchBase + SearchSubstitute, tr("patcher-canvas-menus.substitute-dots", "Substitute..."));
        menu.addItem(kSearchBase + SearchInsBefore, tr("patcher-canvas-menus.insert-before-dots", "Insert Before..."));
        menu.addItem(kSearchBase + SearchInsAfter, tr("patcher-canvas-menus.insert-after-dots", "Insert After..."));
    } else {
        menu.addSubMenu(tr("patcher-canvas-menus.replace", "Replace"), pickerSubmenu(kReplace, SearchReplace, true));
        menu.addSubMenu(tr("patcher-canvas-menus.substitute", "Substitute"), pickerSubmenu(kSubstitute, SearchSubstitute, false));
        menu.addSubMenu(tr("patcher-canvas-menus.insert-before", "Insert Before"), pickerSubmenu(kInsBefore, SearchInsBefore, false));
        menu.addSubMenu(tr("patcher-canvas-menus.insert-after", "Insert After"), pickerSubmenu(kInsAfter, SearchInsAfter, false));
    }
    menu.addSeparator();
    menu.addItem(Swap, canSwap ? tr("patcher-canvas-menus.swap", "Swap") : tr("patcher-canvas-menus.swap-select-two-nodes", "Swap (select two nodes)"), canSwap);
    menu.addItem(MakePod, tr("patcher-canvas-menus.make-pod", "Make Pod"));
    if (arrangesSelection()) menu.addItem(ArrangeSelection, tr("patcher-canvas-menus.auto-arrange-selection", "Auto-arrange Selection"));
    menu.addItem(Bypass, tr("patcher-canvas-menus.bypass", "Bypass"), true, host_.bypassed(node));
    menu.addItem(Disconnect, tr("patcher-canvas-menus.disconnect", "Disconnect"));
    built.printTargets = host_.midiOutletsOf(node) > 0 ? host_.noteTargets(node)
                                                            : std::vector<std::string>{};
    if (host_.midiOutletsOf(node) > 0) {
        const auto& printTargets = built.printTargets;
        if (printTargets.size() > 1) {
            juce::PopupMenu to;
            for (int i = 0; i < (int) printTargets.size(); ++i)
                to.addItem(kPrintTo + i, juce::String(printTargets[(size_t) i]));
            menu.addSubMenu(tr("patcher-canvas-menus.midi-to-track", "MIDI to Track"), to);
        } else {
            menu.addItem(Print, tr("patcher-canvas-menus.midi-to-track", "MIDI to Track"));
        }
    }
    const auto audioTakes = host_.audioTakesOf(node);
    built.takeCount = (int) audioTakes.size();
    if (!audioTakes.empty()) {
        juce::PopupMenu to;
        bool anyReady = false;
        for (const auto& t : audioTakes) anyReady = anyReady || t.ready;
        to.addItem(kAudioTo, tr("patcher-canvas-menus.all-takes", "All"), anyReady);
        to.addSeparator();
        for (const auto& t : audioTakes)
            to.addItem(kAudioTo + 1 + t.index, juce::String(t.name), t.ready);
        menu.addSubMenu(tr("patcher-canvas-menus.audio-to-track", "Audio to Track"), to, anyReady);
    }

    const auto* cmNode = host_.model().byName(node);
    if (cmNode && host_.midiInletsOf(node) > 0) {
        juce::PopupMenu recv;
        recv.addItem(kRecv + 0, tr("patcher-canvas-menus.omni", "Omni"), true,
                     cmNode->midiReceiveMode == OrganismModel::kMidiOmni);
        recv.addItem(kRecv + 1, tr("patcher-canvas-menus.patch-cords-only", "Patch cords only"), true,
                     cmNode->midiReceiveMode == OrganismModel::kMidiCordsOnly);
        juce::PopupMenu chans;
        for (int ch = 1; ch <= 16; ++ch)
            chans.addItem(kRecv + 1 + ch, tr("patcher-canvas-menus.channel", "Channel {n}", {{"n", juce::String(ch)}}), true,
                          cmNode->midiReceiveMode == OrganismModel::kMidiChannel
                              && cmNode->midiReceiveChannel == ch);
        recv.addSubMenu(tr("patcher-canvas-menus.channel-2", "Channel"), chans);
        menu.addSeparator();
        menu.addSubMenu(tr("patcher-canvas-menus.midi-receive", "MIDI Receive"), recv);
    }
    return built;
}

void PatcherCanvas::runNodeMenuItem(const NodeMenu& built, int r, juce::Point<int> screenPos) {
    const auto& node = built.node;
    if (r == 0) return;
    if (integrations::runGetItem(host_, built.get, r, kFirstGetItem, {screenPos.x, screenPos.y, 1, 1})) return;
    if (integrations::runCommandItem(host_, built.commands, r, kFirstCommandItem, {screenPos.x, screenPos.y, 1, 1})) return;
    if (r >= kAudioTo && r <= kAudioTo + built.takeCount) {
        std::string err;
        host_.audioToTimeline(node, r == kAudioTo ? -1 : r - kAudioTo - 1, err);
        if (!err.empty())
            dialogs::message(juce::MessageBoxIconType::InfoIcon,
                             tr("patcher-canvas-menus.audio-to-track", "Audio to Track"),
                             juce::String(err), this);
        return;
    }
    if (r >= kRecv && r <= kRecv + 17) {
        if (r == kRecv)          host_.midi().setReceiveMode(node, OrganismModel::kMidiOmni, 1);
        else if (r == kRecv + 1) host_.midi().setReceiveMode(node, OrganismModel::kMidiCordsOnly, 1);
        else                     host_.midi().setReceiveMode(node, OrganismModel::kMidiChannel, r - kRecv - 1);
        return;
    }
    if (r == RestartPlugin) {
        host_.restartPluginNode(node);
        refresh();
        return;
    }
    if (r == PluginUI) {
        if (onOpenPluginUI) onOpenPluginUI(node);
        return;
    }
    if (r == VisualUI) {
        if (onOpenVisuals) onOpenVisuals(node);
        return;
    }
    if (r == Print || (r >= kPrintTo && r < kPrintTo + (int) built.printTargets.size())) {
        std::string err;
        const std::string pref = r >= kPrintTo ? built.printTargets[(size_t) (r - kPrintTo)] : std::string();
        host_.printToTimeline(node, err, -1, pref);
        if (!err.empty())
            dialogs::message(juce::MessageBoxIconType::InfoIcon,
                             tr("patcher-canvas-menus.midi-to-track", "MIDI to Track"),
                             juce::String(err), this);
        return;
    }
    if (r == Favourite) {
        favourites::setFavourite(built.favouriteClass, !favourites::isFavourite(built.favouriteClass));
        return;
    }
    if (r == Help) {
        const auto* cm = host_.model().byName(node);
        HelpView::show(cm ? cm->displayClass : node, {screenPos.x, screenPos.y, 1, 1});
        return;
    }
    if (r == Swap) {
        if (built.canSwap) { host_.swapOrganisms(built.two[0], built.two[1]); refresh(); }
        return;
    }
    if (r == ArrangeSelection) {
        autoArrange();
        return;
    }
    if (r == MakePod) {
        juce::Point<int> at = host_.position(node);
        for (const auto& n : built.two) {
            const auto p = host_.position(n);
            at = {juce::jmin(at.x, p.x), juce::jmin(at.y, p.y)};
        }
        const auto pod = host_.makePod(built.two, at, scope_, {noteSelection_.begin(), noteSelection_.end()});
        if (!pod.empty()) { selection_.clear(); noteSelection_.clear(); selection_.insert(pod); primary_ = pod; }
        notifySelection();
        refresh();
        return;
    }
    if (r > kSearchBase && r <= kSearchBase + SearchInsAfter) {
        const int which = r - kSearchBase;
        showCreatePicker({screenPos.x, screenPos.y, 1, 1},
                         [this, node, which](const std::string& cls) {
            switch (which) {
                case SearchReplace:    focusNewNode(host_.replaceOrganism(node, cls)); break;
                case SearchSubstitute: focusNewNode(host_.substituteOrganism(node, cls)); break;
                case SearchInsBefore:  focusNewNode(host_.insertBefore(node, cls)); break;
                case SearchInsAfter:   focusNewNode(host_.insertAfter(node, cls)); break;
                default: break;
            }
        });
        return;
    }
    auto classAt = [&](int base) -> const std::string& { return built.classOrder[(size_t) (r - base - 1)]; };
    const int sz = (int) built.classOrder.size();
    if (r > kReplace    && r <= kReplace    + sz) { focusNewNode(host_.replaceOrganism(node, classAt(kReplace)));       return; }
    if (r > kSubstitute && r <= kSubstitute + sz) { focusNewNode(host_.substituteOrganism(node, classAt(kSubstitute))); return; }
    if (r > kInsBefore  && r <= kInsBefore  + sz) { focusNewNode(host_.insertBefore(node, classAt(kInsBefore)));            return; }
    if (r > kInsAfter   && r <= kInsAfter   + sz) { focusNewNode(host_.insertAfter(node, classAt(kInsAfter)));              return; }

    select(node); notifySelection();
    switch (r) {
        case Edit:    if (onActivate) onActivate(node); break;
        case Detach:  if (onDetach) onDetach(node); break;
        case Rename:  renameNode(node); break;
        case Cut:     cutSelection(); break;
        case Copy:    copySelection(); break;
        case Delete_: deleteSelection(); break;
        case Bypass:  host_.setBypass(node, !host_.bypassed(node)); refresh(); break;
        case Disconnect: host_.disconnectOrganism(node); refresh(); break;
        default: break;
    }
}

void PatcherCanvas::showNodeMenu(const std::string& node, juce::Point<int> screenPos) {
    auto built = std::make_shared<NodeMenu>(buildNodeMenu(node));
    built->menu.showMenuAsync(juce::PopupMenu::Options().withTargetScreenArea({screenPos.x, screenPos.y, 1, 1}),
                              [this, built, screenPos](int r) { runNodeMenuItem(*built, r, screenPos); });
}

juce::PopupMenu PatcherCanvas::nodeMenuForTest(const std::string& node) { return buildNodeMenu(node).menu; }

void PatcherCanvas::pickFromNodeMenuForTest(const std::string& node, int itemId) {
    const auto built = buildNodeMenu(node);
    runNodeMenuItem(built, itemId, {});
}

}
