// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <string>

#include <juce_core/juce_core.h>

#include "core/integrations/Ask.h"
#include "core/integrations/Session.h"

namespace hum::integrations {

class BuiltIn {
public:
    virtual ~BuiltIn() = default;
    virtual void apply(bool on) = 0;
    virtual juce::String status() const = 0;
    virtual bool working() const = 0;
    virtual juce::String address() const { return {}; }
    virtual bool check(StateDone) const { return false; }
    virtual void run(const std::string& command, Session::Done done) {
        Outcome o;
        o.error = "it has no command named " + command;
        if (done) done(std::move(o));
    }
};

}
