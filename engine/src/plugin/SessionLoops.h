// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <functional>
#include <string>

#include <juce_core/juce_core.h>

#include "plugin/PluginSession.h"

namespace hum {

class EngineHost;

class SessionLoops {
public:
    using DocumentSource = std::function<std::string()>;
    explicit SessionLoops(DocumentSource dawDocument);

    void restore(const PluginSession& session);
    void keep(EngineHost& host);
    void settle(EngineHost& host);
    void describe(PluginSession& session) const;
    std::string folder() const;

private:
    static constexpr juce::uint32 kSettleMs = 30000;

    DocumentSource dawDocument_;
    std::string instance_;
    std::string keptFor_;
    std::string movedFrom_;
    juce::uint32 restoredAt_ = 0;
};

}
