// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <cstdint>
#include <map>
#include <string>

#include <juce_events/juce_events.h>

#include "core/integrations/Runtimes.h"
#include "gui/api/ApiDesk.h"
#include "gui/host/AssistantHost.h"
#include "gui/integrations/BuiltIn.h"
#include "gui/integrations/ModelDownloads.h"

namespace hum::integrations {

class IntegrationRuntime final : private juce::Timer {
public:
    static constexpr int kTickMs = 1000;

    IntegrationRuntime(AssistantHost& host, Runtimes::Resolve resolve, Runtimes::Limits limits = {});
    ~IntegrationRuntime() override;

    static bool resolveInstalled(const std::string& id, Launch& launch, std::string& error);

    std::int64_t run(const std::string& id, const std::string& command, json::Value input, json::Value target,
                     Session::Progress progress, Session::Done done);
    void cancel(std::int64_t call) { runtimes_.cancel(call); }
    void stop(const std::string& id);
    void wake(const std::string& id);
    void settingsChanged(const std::string& id);
    void addBuiltIn(const std::string& id, BuiltIn& builtIn) { builtIns_[id] = &builtIn; }
    void removeBuiltIn(const std::string& id) { builtIns_.erase(id); }
    BuiltIn* builtIn(const std::string& id) const;
    bool running(const std::string& id) const { return runtimes_.running(id); }
    bool resting(const std::string& id) const { return runtimes_.resting(id); }
    ModelDownloads& downloads() { return downloads_; }
    bool ticking() const { return isTimerRunning(); }
    void setOnPatchEdited(std::function<void()> refresh) { desk_.setOnPatchEdited(std::move(refresh)); }

private:
    void timerCallback() override { runtimes_.tick(); }
    void changed();

    ApiDesk desk_;
    Runtimes runtimes_;
    std::map<std::string, BuiltIn*> builtIns_;
    ModelDownloads downloads_{*this};
};

}
