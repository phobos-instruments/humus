// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <string>

namespace hum {

class CueEdits {
public:
    virtual ~CueEdits() = default;

    virtual void fire(const std::string& director, int cue) = 0;
    virtual void fireCommand(const std::string& director, int cue, int command) = 0;
    virtual void go(const std::string& director) = 0;
    virtual void back(const std::string& director) = 0;
    virtual void stopGlides(const std::string& director) = 0;
    virtual void learn(const std::string& director, int cue) = 0;
    virtual bool hasCues(const std::string& box) = 0;
    virtual std::string transportBox() = 0;
    virtual std::string metapadBox() = 0;

    virtual int nextCue(const std::string& director) const = 0;
    virtual int learning(const std::string& director) const = 0;
    virtual double progress(const std::string& director, int cue) const = 0;
    virtual bool flashing(const std::string& director, int cue) const = 0;
    virtual bool commandLit(const std::string& director, int cue, int command) const = 0;
};

}
