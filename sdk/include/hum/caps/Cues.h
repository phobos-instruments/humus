// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once

namespace hum {

class CueSource {
public:
    enum class Press { Go, Back, Stop, Note };
    struct Event {
        Press press = Press::Go;
        int note = -1;
    };
    virtual ~CueSource() = default;
    virtual const char* cueListParam() const = 0;
    virtual int takeCueEvents(Event* out, int capacity) = 0;
};

}
