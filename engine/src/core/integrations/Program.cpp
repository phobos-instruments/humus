// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "core/integrations/Program.h"

#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstddef>
#include <deque>
#include <mutex>
#include <utility>

#include "core/integrations/ChildPipe.h"
#include "core/integrations/Wire.h"

namespace hum::integrations {

namespace {

constexpr std::size_t kReadChunk = 64 * 1024;
constexpr int kReapAfterEndMs = 60000;
constexpr int kLastWordsMs = 200;

void trimReturn(std::string& line) {
    if (!line.empty() && line.back() == '\r') line.pop_back();
}

}

struct Program::Shared {
    Post post;
    Line line;
    Ended ended;
    Timing timing;
    ChildPipe pipe;
    std::atomic<bool> ownerAlive{true};

    mutable std::mutex lock;
    std::condition_variable wake;
    std::deque<std::string> queue;
    std::size_t queuedBytes = 0;
    bool stopping = false;
    std::string why;
    std::deque<std::string> errors;
    int threadsLeft = 0;
    bool errorsDone = false;
    std::condition_variable finished;

    void fault(const std::string& reason) {
        {
            const std::lock_guard<std::mutex> l(lock);
            if (why.empty()) why = reason;
        }
        pipe.kill();
    }

    void deliver(std::string text) {
        post([self = this, keep = keepAlive(), text = std::move(text)]() mutable {
            if (self->ownerAlive) self->line(std::move(text));
        });
    }

    std::shared_ptr<Shared> keepAlive();
    std::weak_ptr<Shared> me;

    void threadDone() {
        const std::lock_guard<std::mutex> l(lock);
        --threadsLeft;
        finished.notify_all();
    }

    void readOutput() {
        std::string pending;
        std::vector<char> chunk(kReadChunk);
        bool overflowing = false;
        for (;;) {
            const long got = pipe.readOutput(chunk.data(), chunk.size());
            if (got <= 0) break;
            for (long i = 0; i < got; ++i) {
                const char c = chunk[(std::size_t) i];
                if (c != '\n') {
                    if (!overflowing) pending.push_back(c);
                    if (pending.size() > wire::kLongestMessage && !overflowing) {
                        overflowing = true;
                        pending.clear();
                        fault("it sent a message longer than 1 MB");
                    }
                    continue;
                }
                if (!overflowing) {
                    trimReturn(pending);
                    if (!pending.empty()) deliver(std::move(pending));
                }
                pending.clear();
            }
        }
        int code = pipe.waitFor(timing.graceMs);
        if (code == ChildPipe::kStillRunning) {
            pipe.kill();
            code = pipe.waitFor(kReapAfterEndMs);
        }
        std::string reason;
        {
            std::unique_lock<std::mutex> l(lock);
            finished.wait_for(l, std::chrono::milliseconds(kLastWordsMs), [this] { return errorsDone; });
            reason = why;
        }
        post([self = this, keep = keepAlive(), code, reason] {
            if (self->ownerAlive) self->ended(code, reason);
        });
    }

    void readErrors() {
        std::string pending;
        std::vector<char> chunk(kReadChunk);
        for (;;) {
            const long got = pipe.readErrors(chunk.data(), chunk.size());
            if (got <= 0) return;
            for (long i = 0; i < got; ++i) {
                const char c = chunk[(std::size_t) i];
                if (c != '\n') {
                    if (pending.size() < kLongestErrorLine) pending.push_back(c);
                    continue;
                }
                trimReturn(pending);
                if (!pending.empty()) {
                    const std::lock_guard<std::mutex> l(lock);
                    errors.push_back(std::move(pending));
                    if (errors.size() > kErrorLinesKept) errors.pop_front();
                }
                pending.clear();
            }
        }
    }

    void writeInput() {
        ChildPipe::quietBrokenPipes();
        for (;;) {
            std::string next;
            {
                std::unique_lock<std::mutex> l(lock);
                wake.wait(l, [this] { return stopping || !queue.empty(); });
                if (queue.empty()) break;
                next = std::move(queue.front());
                queue.pop_front();
                queuedBytes -= next.size();
            }
            if (!pipe.write(next)) break;
        }
        pipe.closeInput();
        {
            std::unique_lock<std::mutex> l(lock);
            wake.wait(l, [this] { return stopping; });
        }
        if (pipe.waitFor(timing.graceMs) != ChildPipe::kStillRunning) return;
        pipe.terminate();
        if (pipe.waitFor(timing.afterTerminateMs) != ChildPipe::kStillRunning) return;
        pipe.kill();
    }
};

std::shared_ptr<Program::Shared> Program::Shared::keepAlive() { return me.lock(); }

Program::Program(Post post, Line line, Ended ended, Timing timing) : shared_(std::make_shared<Shared>()) {
    shared_->post = std::move(post);
    shared_->line = std::move(line);
    shared_->ended = std::move(ended);
    shared_->timing = timing;
    shared_->me = shared_;
}

Program::~Program() {
    auto& s = *shared_;
    s.ownerAlive = false;
    {
        const std::lock_guard<std::mutex> l(s.lock);
        s.stopping = true;
        s.queue.clear();
    }
    s.wake.notify_all();
    s.pipe.kill();
    bool allDone = false;
    {
        std::unique_lock<std::mutex> l(s.lock);
        allDone = s.finished.wait_for(l, std::chrono::milliseconds(s.timing.joinMs), [&s] { return s.threadsLeft == 0; });
    }
    for (auto& t : threads_) {
        if (allDone) t.join();
        else t.detach();
    }
}

bool Program::start(const std::vector<std::string>& argv, const std::string& folder, std::string& error) {
    if (!shared_->pipe.start(argv, folder, error)) return false;
    shared_->threadsLeft = 3;
    auto s = shared_;
    threads_.emplace_back([s] { s->readOutput(); s->threadDone(); });
    threads_.emplace_back([s] {
        s->readErrors();
        {
            const std::lock_guard<std::mutex> l(s->lock);
            s->errorsDone = true;
        }
        s->threadDone();
    });
    threads_.emplace_back([s] { s->writeInput(); s->threadDone(); });
    return true;
}

void Program::send(std::string line) {
    auto& s = *shared_;
    {
        const std::lock_guard<std::mutex> l(s.lock);
        if (s.stopping) return;
        if (s.queuedBytes + line.size() <= kMostQueuedBytes) {
            s.queuedBytes += line.size();
            s.queue.push_back(std::move(line));
            s.wake.notify_all();
            return;
        }
    }
    s.fault("it stopped reading what Humus sends");
}

void Program::stop() {
    auto& s = *shared_;
    {
        const std::lock_guard<std::mutex> l(s.lock);
        s.stopping = true;
    }
    s.wake.notify_all();
}

std::string Program::lastError() const {
    const std::lock_guard<std::mutex> l(shared_->lock);
    return shared_->errors.empty() ? std::string() : shared_->errors.back();
}

}
