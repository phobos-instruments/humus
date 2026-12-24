// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <string>
#include <utility>
#include <vector>

#include "core/cues/CueCommands.h"
#include "core/cues/CueMotion.h"
#include "gui/editor/Words.h"
#include "gui/host/BrickHost.h"

namespace hum::lists {

inline constexpr Words kNoCommands{"cue-commands.none", "no commands"};
inline constexpr Words kCommandsOver{"cue-commands.count-time", "{commands}, {seconds} s"};

enum class CommandKind { Set, Tempo, Play, Stop, Snapshot };

class CueCommandsModel {
public:
    CueCommandsModel(BrickHost& host, std::string organism, std::string listParam)
        : host_(host), organism_(std::move(organism)), listParam_(std::move(listParam)) {}

    void setItem(int item) { item_ = item; }
    int item() const { return item_; }
    std::vector<cues::Command> commands() const;
    int count() const { return (int) commands().size(); }

    CueMotion motion(int command) const;
    bool missing(int command) const;
    bool full() const { return count() >= cues::kMaxCommands; }

    void add();
    void remove(int command);
    void setTarget(int command, const std::string& box, const std::string& param);
    void setBox(int command, const std::string& box);
    void setTo(int command, double to, bool newStep = true);
    void setSeconds(int command, double seconds, bool newStep = true);
    CommandKind kind(int command) const;
    void setKind(int command, CommandKind kind);
    std::vector<std::string> snapshotNames() const;
    void setCurve(int command, cues::Curve curve);
    void run(int command);
    bool lit(int command) const;

    std::string summary(int item) const;

private:
    std::string text() const { return host_.liveParamText(organism_, listParam_); }
    template <class Edit> void change(int command, Edit edit, bool newStep = true);
    void write(const std::vector<cues::Command>& commands, bool newStep = true);

    BrickHost& host_;
    std::string organism_;
    std::string listParam_;
    int item_ = -1;
};

}
