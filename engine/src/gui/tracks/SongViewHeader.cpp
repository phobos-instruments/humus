// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/editor/AutomateMenu.h"
#include "gui/host/AutomationSwitch.h"
#include "gui/tracks/SongView.h"
#include "core/timeline/ClipDrag.h"
#include "core/packs/Roles.h"
#include <cstdio>
#include <cstdlib>
#include <cmath>
#include "gui/tracks/AutoPointPopup.h"
#include "gui/app/QwertyPiano.h"
#include "gui/common/Dialogs.h"
#include "gui/common/Localisation.h"

namespace hum {

namespace {
constexpr int kBlockLaneItem = 1000;
}

bool SongView::hasAutoSwitch(int row) const {
    if (row < 0 || row >= (int) rows_.size() || autoSwitchBox(row).isEmpty()) return false;
    return autoswitch::stateOf(host(), rows_[(size_t) row]) != autoswitch::Lanes::None;
}

const char* SongView::headerMapTarget(int row, juce::Point<int> p) const {
    if (row < 0 || row >= (int) rows_.size()) return nullptr;
    const auto& node = rows_[(size_t) row];
    if (hasAutoSwitch(row) && autoSwitchBox(row).contains(p)) return kAutomationOffParam;
    if (!hasChannel(node)) return nullptr;
    if (muteBox(row).contains(p)) return kTrackMuteParam;
    if (soloBox(row).contains(p)) return kSoloParam;
    if (recBox(row).contains(p) && recordable(node)) return kArmParam;
    return nullptr;
}

void SongView::mouseDownHeader(const juce::MouseEvent& e, int row, juce::Point<int> p) {
    const auto& node = rows_[(size_t) row];
        if (e.mods.isPopupMenu()) {
            if (const char* target = headerMapTarget(row, p)) {
                showAutomateMenu(host(), node, target, paneToScreen(p), [this] { repaintAll(); }, false);
                return;
            }
            const auto* cm = host().model().byName(node);
            bool hasBoxes = false;
            for (const auto& b : host().automation().boxes())
                if (b.organism == node) { hasBoxes = true; break; }
            const bool has = (cm != nullptr && !cm->automation.empty()) || hasBoxes;
            juce::PopupMenu m;
            m.addItem(1, tr("tracks-pane-input.clear-automation-points", "Clear Automation Points"), has);
            m.addItem(2, tr("tracks-pane-input.delete-automation-lanes", "Delete Automation Lanes"), has);
            const auto blockParams = blockLaneCandidates(node);
            if (!blockParams.empty()) {
                juce::PopupMenu blocks;
                for (int i = 0; i < (int) blockParams.size(); ++i)
                    blocks.addItem(kBlockLaneItem + i, juce::String(blockParams[(size_t) i]));
                m.addSubMenu(tr("tracks-blocks.add-lane", "Add Blocks Lane"), blocks);
            }
            double from = 0.0, to = 0.0;
            const int bpb = juce::jmax(1, host().automation().timeSigNumerator());
            const bool canBounce = consolidateRange(row, from, to)
                                   && !host().bounceSourceOf(node).empty();
            m.addSeparator();
            m.addItem(3, canBounce
                             ? tr("tracks-pane-input.consolidate-to-audio-bars", "Consolidate to Audio (bars {from}-{to})",
                                  {{"from", juce::String((int) (from / bpb) + 1)},
                                   {"to", juce::String((int) std::ceil(to / bpb))}})
                             : tr("tracks-pane-input.consolidate-to-audio", "Consolidate to Audio"),
                      canBounce);
            std::vector<std::string> targets;
            if (host().midiOutletsOf(node) == 1) {
                for (const auto& other : host().model().organisms) {
                    if (other.name == node) continue;
                    if (isHiddenOrganism(other.displayClass)) continue;
                    if (host().midiInletsOf(other.name) < 1) continue;
                    targets.push_back(other.name);
                }
                juce::PopupMenu send;
                for (int i = 0; i < (int) targets.size(); ++i) {
                    bool corded = false;
                    for (const auto& c : host().model().midiConnections)
                        if (c.src == node && c.dst == targets[(size_t) i]) corded = true;
                    send.addItem(100 + i, juce::String(targets[(size_t) i]), true, corded);
                }
                m.addSeparator();
                m.addSubMenu(tr("tracks-pane-input.send-midi-to", "Send MIDI to"), send, !targets.empty());
            }
            const bool ownsTheRow = ownsRow(node);
            std::vector<std::string> group;
            if (selTracks_.count(node) != 0 && selTracks_.size() > 1) group = selectedTracks();
            m.addSeparator();
            m.addItem(5, tr("tracks-pane-input.rename-track", "Rename Track..."));
            m.addItem(4, group.size() > 1
                             ? trn("tracks-pane-input.delete-tracks", "Delete {n} Track", "Delete {n} Tracks",
                                   (long long) group.size())
                             : (ownsTheRow ? tr("tracks-pane-input.delete-track", "Delete Track")
                                           : tr("tracks-pane-input.remove-track", "Remove Track")));
            const auto sp = e.getScreenPosition();
            m.showMenuAsync(juce::PopupMenu::Options().withTargetScreenArea({sp.x, sp.y, 1, 1}),
                            [this, node, row, targets, group, blockParams](int r) {
                if (r >= kBlockLaneItem && r - kBlockLaneItem < (int) blockParams.size()) {
                    host().automation().add(node, blockParams[(size_t) (r - kBlockLaneItem)]);
                    rebuild();
                    return;
                }
                if (r >= 100 && r - 100 < (int) targets.size()) {
                    host().pushUndo();
                    std::vector<ConnectionModel> old;
                    for (const auto& c : host().model().midiConnections)
                        if (c.src == node && c.srcOutlet == 0) old.push_back(c);
                    for (const auto& c : old)
                        host().removeMidiConnection(c.src, c.srcOutlet, c.dst, c.dstInlet);
                    host().connectMidi(node, 0, targets[(size_t) (r - 100)], 0);
                    ctx_.patchChanged();
                    return;
                }
                if (r == 3) { consolidateRow(row); return; }
                if (r == 5) {
                    const auto slash = node.rfind('/');
                    const auto prefix =
                        slash == std::string::npos ? std::string() : node.substr(0, slash + 1);
                    const auto leaf =
                        slash == std::string::npos ? node : node.substr(slash + 1);
                    auto* aw = dialogs::alert(
                        tr("tracks-pane-input.rename-track-title", "Rename Track"),
                        tr("tracks-pane-input.new-name-for", "New name for") + " \""
                            + juce::String(leaf) + "\":",
                        juce::MessageBoxIconType::NoIcon, this);
                    aw->addTextEditor("name", juce::String(leaf));
                    aw->addButton(tr("tracks-pane-input.rename", "Rename"), 1, juce::KeyPress(juce::KeyPress::returnKey));
                    aw->addButton(tr("tracks-pane-input.cancel", "Cancel"), 0, juce::KeyPress(juce::KeyPress::escapeKey));
                    aw->enterModalState(true, juce::ModalCallbackFunction::create(
                        [this, aw, node, prefix](int ok) {
                            const auto text = aw->getTextEditorContents("name")
                                                  .replaceCharacter('/', '-')
                                                  .trim();
                            aw->exitModalState(ok);
                            aw->setVisible(false);
                            delete aw;
                            if (ok != 1 || text.isEmpty()) return;
                            if (host().renameOrganism(node, prefix + text.toStdString())) {
                                rebuild();
                                repaintAll();
                                ctx_.patchChanged();
                            }
                        }));
                    return;
                }
                if (r == 4) {
                    deleteRows(group.size() > 1 ? group : std::vector<std::string>{node});
                    return;
                }
                if (r > 0) host().automation().clearOrganism(node, r == 2);
                if (r > 0) rebuild();
            });
            return;
        }
        if (heldBox(row).contains(p) && host().automation().anyHeld(node)) {
            if (const auto* cm = host().model().byName(node))
                for (const auto& l : cm->automation)
                    host().automation().release(node, l.propertyName);
            repaintAll();
            return;
        }
        if (const auto* cmIn = host().model().byName(node);
            cmIn != nullptr && classHasRole(cmIn->classRaw, role::kMidiTrack) && inputBox(row).contains(p)
            && !e.mods.isPopupMenu()) {
            showInputMenu(node, e.getScreenPosition());
            return;
        }
        if (const auto* cmDest = host().model().byName(node);
            cmDest != nullptr && classHasRole(cmDest->classRaw, role::kMidiTrack)
            && destBox(row, node).contains(p) && !e.mods.isPopupMenu()) {
            double current = 1.0;
            for (const auto& prm : cmDest->properties)
                if (prm.name == "Target") { current = prm.value; break; }
            juce::PopupMenu m;
            for (const auto& item : host().choiceItems("midi-targets", node))
                m.addItem(item.first, juce::String::fromUTF8(item.second.c_str()), true,
                          item.first == (int) current);
            const auto sp = e.getScreenPosition();
            m.showMenuAsync(juce::PopupMenu::Options().withTargetScreenArea({sp.x, sp.y, 1, 1}),
                            [this, node](int r) {
                if (r <= 0) return;
                host().editParam(node, "Target", (double) r);
                repaintAll();
                ctx_.patchChanged();
            });
            return;
        }
        if (p.x > 18 && p.x < kStripW - 84) {
            selectFromHeader(e, row, p);
            return;
        }
        if (hasAutoSwitch(row) && autoSwitchBox(row).contains(p)) {
            host().pushUndo();
            const bool allOff = autoswitch::stateOf(host(), node) == autoswitch::Lanes::AllOff;
            host().setParam(node, kAutomationOffParam, allOff ? 0.0 : 1.0);
            repaintAll();
            ctx_.patchChanged();
            return;
        }
        if (foldBox(row).contains(p) && hasLanes(row) && !wantsBoxRow(row)) {
            if (!expanded_.insert(node).second) expanded_.erase(node);
            rebuildSlots();
            repaintAll();
            return;
        }
        if (soloBox(row).contains(p) && hasChannel(node)) {
            soloClick(node, !host().soloed(node), e.mods.isAltDown(), e.mods.isCommandDown());
            return;
        }
        if (muteBox(row).contains(p) && hasChannel(node)) {
            muteClick(node, !nodeMuted(node), e.mods.isAltDown());
            return;
        }
        if (recBox(row).contains(p) && recordable(node)) {
            if (host().nodeRecordsMedia(node)) {
                bool armed = false;
                if (const auto* cm = host().model().byName(node))
                    for (const auto& pr : cm->properties)
                        if (pr.name == "Record") { armed = pr.value >= 0.5; break; }
                host().setParam(node, "Record", armed ? 0.0 : 1.0);
                repaintRow(row);
                return;
            }
            host().midi().armInlet(node, !host().midi().inletArmed(node));
            repaintRow(row);
            return;
        }
        selectFromHeader(e, row, p);
}

void SongView::selectFromHeader(const juce::MouseEvent& e, int row, juce::Point<int> p) {
    const auto& node = rows_[(size_t) row];
    const bool plain = !e.mods.isShiftDown() && !e.mods.isCommandDown();
    const bool grabsGroup = plain && selTracks_.count(node) != 0 && selTracks_.size() > 1;
    if (!grabsGroup) selectTrack(row, e.mods.isShiftDown(), e.mods.isCommandDown());
    if (plain) armRowDrag(row, p);
}

bool SongView::recordable(const std::string& node) const {
    const auto* cm = host().model().byName(node);
    return host().nodeRecordsMedia(node) || (cm != nullptr && classHasRole(cm->classRaw, role::kMidiTrack));
}

bool SongView::ownsRow(const std::string& node) const {
    const auto* cm = host().model().byName(node);
    return host().nodeRecordsAudio(node) || host().nodeArrangesVideo(node)
           || (cm != nullptr && classHasRole(cm->classRaw, role::kMidiTrack));
}

void SongView::selectTrack(int row, bool range, bool toggle) {
    if (row < 0 || row >= (int) rows_.size()) return;
    const auto node = rows_[(size_t) row];
    if (range && selClipRow_ >= 0 && selClipRow_ < (int) rows_.size()) {
        const int a = std::min(selClipRow_, row);
        const int b = std::max(selClipRow_, row);
        for (int i = a; i <= b; ++i) selTracks_.insert(rows_[(size_t) i]);
    } else if (toggle) {
        if (!selTracks_.insert(node).second) selTracks_.erase(node);
    } else {
        selTracks_.clear();
    }
    selectClip(row, -1);
    repaintAll();
    ctx_.nodeSelected(node);
}

std::vector<std::string> SongView::selectedTracks() const {
    std::vector<std::string> out;
    for (const auto& n : rows_)
        if (selTracks_.count(n) != 0) out.push_back(n);
    if (out.empty() && selClip_ < 0 && selClipRow_ >= 0 && selClipRow_ < (int) rows_.size())
        out.push_back(rows_[(size_t) selClipRow_]);
    return out;
}

void SongView::deleteRows(const std::vector<std::string>& nodes) {
    int first = (int) rows_.size();
    for (const auto& n : nodes)
        for (int r = 0; r < (int) rows_.size(); ++r)
            if (rows_[(size_t) r] == n) first = std::min(first, r);
    clearClipSel();
    host().beginTransaction();
    for (const auto& n : nodes) deleteRow(n);
    host().endTransaction();
    selTracks_.clear();
    rebuild();
    if (!rows_.empty()) selectClip(std::min(first, (int) rows_.size() - 1), -1);
    repaintAll();
    ctx_.patchChanged();
}

bool SongView::deleteSelectedTracks() {
    const auto tracks = selectedTracks();
    if (tracks.empty()) return false;
    deleteRows(tracks);
    return true;
}

void SongView::deleteRow(const std::string& node) {
    if (ownsRow(node)) {
        host().removeOrganism(node);
    } else if (arrangeable_.count(node) != 0) {
        host().pushUndo();
        host().clips().removeTrack(node);
    } else {
        host().automation().clearOrganism(node, true);
    }
}

}
