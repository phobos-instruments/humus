// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <map>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "core/cues/CueCommands.h"
#include "core/cues/Glides.h"
#include "gui/host/CueEdits.h"
#include "hum/caps/Cues.h"

namespace hum {

class BrickHost;
class HostCore;

class CueRunner : public CueEdits {
public:
    static constexpr int kEventsPerTick = 32;
    static constexpr double kFlashSeconds = 1.2;

    CueRunner(BrickHost& host, HostCore& core) : host_(host), core_(core) {}

    void tick(double now);
    void renameBox(const std::string& from, const std::string& to);
    void reset();

    void fire(const std::string& director, int cue) override;
    void fireCommand(const std::string& director, int cue, int command) override;
    void go(const std::string& director) override;
    void back(const std::string& director) override;
    void stopGlides(const std::string& director) override;
    void learn(const std::string& director, int cue) override;
    bool hasCues(const std::string& box) override { return sourceOf(box) != nullptr; }
    std::string transportBox() override;
    std::string metapadBox() override;

    int nextCue(const std::string& director) const override;
    int learning(const std::string& director) const override;
    double progress(const std::string& director, int cue) const override;
    bool flashing(const std::string& director, int cue) const override;
    bool commandLit(const std::string& director, int cue, int command) const override;
    bool drives(const std::string& box, const std::string& param) const { return driven_.count({box, param}) > 0; }

private:
    struct Show {
        cues::Glides glides;
        int next = 0;
        int learning = -1;
        int fired = -1;
        double firedAt = 0.0;
        std::map<std::pair<int, int>, std::pair<cues::Target, double>> ran;
        std::vector<int> ids;
        bool idsKnown = false;
    };

    CueSource* sourceOf(const std::string& director);
    std::string listOf(const std::string& director);
    void take(const std::string& director, CueSource& source);
    void follow(const std::string& director);
    void heard(const std::string& director, int note);
    void run(Show& show, const cues::Command& command, int cue, int index);
    void write(const cues::Target& target, double value);
    void glide(Show& show);
    void releasePresses();
    void forgetGone();

    BrickHost& host_;
    HostCore& core_;
    std::map<std::string, Show> shows_;
    std::vector<cues::Target> pressed_;
    std::set<cues::Target> driven_;
    double now_ = 0.0;
};

}
