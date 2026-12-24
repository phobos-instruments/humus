// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <functional>
#include <string>
#include <vector>

#include "core/integrations/Ask.h"
#include "core/integrations/Services.h"

namespace hum::integrations {

struct ProgramRun {
    bool started = false;
    bool timedOut = false;
    bool stopped = false;
    bool overflowed = false;
    int exitCode = -1;
};

class Context {
public:
    using LineSink = std::function<void(const std::string& line)>;
    virtual ~Context() = default;
    virtual bool stopped() const = 0;
    virtual void progress(double fraction) = 0;
    virtual ProgramRun runProgram(const std::vector<std::string>& argv, double timeoutSeconds,
                                  const LineSink& onLine) = 0;
};

struct ProviderInfo {
    std::string integration;
    std::string name;
    bool builtIn = false;
};

class Provider {
public:
    virtual ~Provider() = default;
    virtual ProviderInfo info() const = 0;
    virtual bool provides(Service service, Want want) const = 0;
    virtual std::vector<Service> leansOn() const { return {}; }
    virtual GetResult get(const GetRequest&, Context&) const { return {{}, Failure::NotOffered, {}}; }
    virtual HearResult hear(const HearRequest&, Context&) const {
        HearResult r;
        r.failure = Failure::NotOffered;
        return r;
    }
    virtual StopAsk ask(const Ask&, AskProgress, AskDone done) const {
        if (done) done(failedAnswer(Failure::NotOffered));
        return {};
    }
    virtual std::vector<std::string> hints(Service) const { return {}; }
    virtual void check(Service, StateDone done) const {
        if (done) done({});
    }
};

}
