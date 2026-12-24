// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "gui/integrations/ProgramRunner.h"

#include <atomic>
#include <chrono>
#include <cstddef>
#include <thread>

#include <juce_core/juce_core.h>

namespace hum::integrations {

namespace {

enum class Ended { Running, Stopped, TimedOut, Overflowed };

class Watch {
public:
    Watch(juce::ChildProcess& child, double timeoutSeconds, const std::function<bool()>& stopped)
        : child_(child), thread_([this, timeoutSeconds, stopped] { watch(timeoutSeconds, stopped); }) {}

    ~Watch() {
        finished_.store(true);
        thread_.join();
    }

    void end(Ended why) {
        auto running = Ended::Running;
        if (ended_.compare_exchange_strong(running, why)) child_.kill();
    }

    Ended ended() const { return ended_.load(); }

private:
    void watch(double timeoutSeconds, const std::function<bool()>& stopped) {
        const auto deadline = std::chrono::steady_clock::now() + std::chrono::duration<double>(timeoutSeconds);
        while (!finished_.load() && ended_.load() == Ended::Running) {
            if (stopped && stopped()) end(Ended::Stopped);
            else if (std::chrono::steady_clock::now() > deadline) end(Ended::TimedOut);
            else std::this_thread::sleep_for(std::chrono::milliseconds(kStopWatchMs));
        }
    }

    juce::ChildProcess& child_;
    std::atomic<bool> finished_{false};
    std::atomic<Ended> ended_{Ended::Running};
    std::thread thread_;
};

void readLines(juce::ChildProcess& child, Watch& watch, const Context::LineSink& onLine) {
    std::string line;
    std::size_t total = 0;
    char c = 0;
    while (child.readProcessOutput(&c, 1) == 1) {
        if (++total > kMostOutputBytes) {
            watch.end(Ended::Overflowed);
            break;
        }
        if (c == '\n' || c == '\r') {
            if (!line.empty() && onLine) onLine(line);
            line.clear();
        } else if (line.size() < kLongestOutputLine) {
            line += c;
        }
    }
    if (!line.empty() && onLine) onLine(line);
}

}

ProgramRun runChildProgram(const std::vector<std::string>& argv, double timeoutSeconds,
                           const std::function<bool()>& stopped, const Context::LineSink& onLine) {
    ProgramRun run;
    if (argv.empty()) return run;
    juce::StringArray args;
    for (const auto& a : argv) args.add(juce::String(a));
    juce::ChildProcess child;
    if (!child.start(args, juce::ChildProcess::wantStdOut | juce::ChildProcess::wantStdErr)) return run;
    run.started = true;
    Ended ended = Ended::Running;
    {
        Watch watch(child, timeoutSeconds, stopped);
        readLines(child, watch, onLine);
        while (child.isRunning() && watch.ended() == Ended::Running)
            std::this_thread::sleep_for(std::chrono::milliseconds(kStopWatchMs));
        ended = watch.ended();
    }
    if (ended != Ended::Running) child.waitForProcessToFinish(kExitWaitMs);
    run.stopped = ended == Ended::Stopped;
    run.timedOut = ended == Ended::TimedOut;
    run.overflowed = ended == Ended::Overflowed;
    run.exitCode = ended == Ended::Running ? (int) child.getExitCode() : -1;
    return run;
}

}
