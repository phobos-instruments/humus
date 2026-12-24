// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/editor/lists/CueCommandsModel.h"

#include <algorithm>
#include <cmath>
#include <cstddef>

#include "io/PatchDocument.h"

namespace hum::lists {

std::vector<cues::Command> CueCommandsModel::commands() const {
    return item_ < 0 ? std::vector<cues::Command>{} : cues::commandsAt(text(), item_);
}

CueMotion CueCommandsModel::motion(int command) const {
    const auto all = commands();
    if (command < 0 || command >= (int) all.size()) return CueMotion::Jump;
    const auto& c = all[(std::size_t) command];
    return cueMotion(host_.model(), c.box, c.param);
}

bool CueCommandsModel::missing(int command) const {
    const auto all = commands();
    if (command < 0 || command >= (int) all.size()) return false;
    const auto& box = all[(std::size_t) command].box;
    return !box.empty() && host_.model().byName(box) == nullptr;
}

void CueCommandsModel::write(const std::vector<cues::Command>& commands, bool newStep) {
    if (newStep) host_.pushUndo();
    host_.setParamText(organism_, listParam_, cues::withCommands(text(), item_, commands));
}

template <class Edit> void CueCommandsModel::change(int command, Edit edit, bool newStep) {
    auto all = commands();
    if (command < 0 || command >= (int) all.size()) return;
    const auto before = all[(std::size_t) command];
    edit(all[(std::size_t) command]);
    if (!(all[(std::size_t) command] == before)) write(all, newStep);
}

void CueCommandsModel::add() {
    if (item_ < 0 || full()) return;
    auto all = commands();
    all.push_back({});
    write(all);
}

void CueCommandsModel::remove(int command) {
    auto all = commands();
    if (command < 0 || command >= (int) all.size()) return;
    all.erase(all.begin() + command);
    write(all);
}

void CueCommandsModel::setTarget(int command, const std::string& box, const std::string& param) {
    const double now = host_.liveParamValue(box, param);
    change(command, [&](cues::Command& c) {
        c.box = box;
        c.param = param;
        if (std::isfinite(now)) c.to = now;
    });
}

void CueCommandsModel::setBox(int command, const std::string& box) {
    change(command, [&](cues::Command& c) {
        c.box = box;
        c.param.clear();
    });
}

void CueCommandsModel::setTo(int command, double to, bool newStep) {
    if (!std::isfinite(to)) return;
    change(command, [&](cues::Command& c) { c.to = cueRange(host_.model(), c.box, c.param).clamp(to); }, newStep);
}

void CueCommandsModel::setSeconds(int command, double seconds, bool newStep) {
    if (std::isfinite(seconds)) change(command, [&](cues::Command& c) { c.seconds = seconds; }, newStep);
}

void CueCommandsModel::run(int command) {
    if (auto* edits = host_.cues(); edits != nullptr && item_ >= 0) edits->fireCommand(organism_, item_, command);
}

bool CueCommandsModel::lit(int command) const {
    const auto* edits = host_.cues();
    return edits != nullptr && item_ >= 0 && edits->commandLit(organism_, item_, command);
}

void CueCommandsModel::setCurve(int command, cues::Curve curve) {
    change(command, [&](cues::Command& c) { c.curve = curve; });
}

CommandKind CueCommandsModel::kind(int command) const {
    const auto all = commands();
    if (command < 0 || command >= (int) all.size()) return CommandKind::Set;
    const auto& c = all[(std::size_t) command];
    const auto* cm = host_.model().byName(c.box);
    if (cm == nullptr) return CommandKind::Set;
    if (isClockPseudo(cm->displayClass)) {
        if (c.param == kTempoParam) return CommandKind::Tempo;
        if (c.param == kPlayAction) return CommandKind::Play;
        if (c.param == kStopAction) return CommandKind::Stop;
    }
    if (isMetapadPseudo(cm->displayClass) && c.param == kMetaRecallParam) return CommandKind::Snapshot;
    return CommandKind::Set;
}

void CueCommandsModel::setKind(int command, CommandKind kind) {
    if (kind == this->kind(command)) return;
    auto* edits = host_.cues();
    if (edits == nullptr) return;
    std::string box, param;
    double to = 0.0;
    switch (kind) {
        case CommandKind::Set: break;
        case CommandKind::Tempo:
            box = edits->transportBox();
            param = kTempoParam;
            to = host_.liveParamValue(box, param);
            break;
        case CommandKind::Play: case CommandKind::Stop:
            box = edits->transportBox();
            param = kind == CommandKind::Play ? kPlayAction : kStopAction;
            to = 1.0;
            break;
        case CommandKind::Snapshot:
            box = edits->metapadBox();
            param = kMetaRecallParam;
            to = 1.0;
            break;
    }
    change(command, [&](cues::Command& c) {
        c.box = box;
        c.param = param;
        c.to = std::isfinite(to) ? to : 0.0;
        c.seconds = 0.0;
    });
}

std::vector<std::string> CueCommandsModel::snapshotNames() const {
    std::vector<std::string> out;
    for (const auto& s : host_.model().metapad.snapshots) out.push_back(s.name);
    return out;
}

std::string CueCommandsModel::summary(int item) const {
    const auto all = cues::commandsAt(text(), item);
    if (all.empty()) return say(host_, kNoCommands);
    double longest = 0.0;
    for (const auto& c : all) longest = std::max(longest, c.seconds);
    const auto count = trn("cue-commands.count", "{n} command", "{n} commands", (long long) all.size(), host_);
    if (longest <= 0.0) return count;
    return say(host_, kCommandsOver, {{"commands", count}, {"seconds", std::to_string((int) std::lround(longest))}});
}

}
