// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "core/mcp/CallQueue.h"

#include <algorithm>
#include <cstdint>
#include <utility>

namespace hum::mcp {

namespace {

constexpr const char* kTooSlow = "error: Humus did not answer in time - try again in a moment";
constexpr const char* kHungUp = "error: the client hung up before the answer";

}

CallQueue::CallQueue(std::function<void()> wake) : wake_(std::move(wake)) {}

ToolAnswer CallQueue::call(const std::string& tool, const json::Value& arguments, std::chrono::milliseconds patience,
                           const std::function<bool()>& callerStillThere) {
    std::uint64_t id = 0;
    {
        const std::lock_guard<std::mutex> held(lock_);
        if (closed_) return {*closed_, true};
        id = nextId_++;
        queue_.push_back({id, tool, arguments});
        waiting_[id] = std::nullopt;
    }
    wake_();
    const auto deadline = std::chrono::steady_clock::now() + patience;
    const auto settled = [&] { return closed_.has_value() || waiting_[id].has_value(); };
    std::unique_lock<std::mutex> held(lock_);
    bool hungUp = false;
    while (!settled()) {
        const auto now = std::chrono::steady_clock::now();
        if (now >= deadline) break;
        const auto slice = std::min<std::chrono::steady_clock::duration>(kHangUpCheck, deadline - now);
        if (answered_.wait_for(held, slice, settled) || !callerStillThere) continue;
        held.unlock();
        hungUp = !callerStillThere();
        held.lock();
        if (hungUp) break;
    }
    auto reply = waiting_[id];
    waiting_.erase(id);
    if (reply) return *reply;
    if (closed_) return {*closed_, true};
    const auto before = queue_.size();
    queue_.erase(std::remove_if(queue_.begin(), queue_.end(), [id](const Call& c) { return c.id == id; }), queue_.end());
    if (!hungUp) return {kTooSlow, true};
    if (queue_.size() == before) {
        abandoned_.push_back(id);
        held.unlock();
        wake_();
    }
    return {kHungUp, true};
}

std::vector<std::uint64_t> CallQueue::takeAbandoned() {
    const std::lock_guard<std::mutex> held(lock_);
    return std::exchange(abandoned_, {});
}

std::optional<CallQueue::Call> CallQueue::next() {
    const std::lock_guard<std::mutex> held(lock_);
    if (queue_.empty()) return std::nullopt;
    auto front = std::move(queue_.front());
    queue_.pop_front();
    return front;
}

void CallQueue::answer(std::uint64_t id, ToolAnswer reply) {
    {
        const std::lock_guard<std::mutex> held(lock_);
        const auto found = waiting_.find(id);
        if (found == waiting_.end()) return;
        found->second = std::move(reply);
    }
    answered_.notify_all();
}

void CallQueue::close(std::string reason) {
    {
        const std::lock_guard<std::mutex> held(lock_);
        closed_ = std::move(reason);
        queue_.clear();
    }
    answered_.notify_all();
}

}
