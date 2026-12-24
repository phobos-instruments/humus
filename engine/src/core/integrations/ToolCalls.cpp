// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "core/integrations/ToolCalls.h"

#include <algorithm>
#include <cstdint>
#include <utility>

namespace hum::integrations {

ToolCalls& ToolCalls::instance() {
    static ToolCalls calls;
    return calls;
}

int ToolCalls::attach(Run run, Cancel cancel) {
    const std::lock_guard<std::mutex> g(lock_);
    attached_.push_back({++lastToken_, std::move(run), std::move(cancel)});
    return lastToken_;
}

void ToolCalls::detach(int token) {
    const std::lock_guard<std::mutex> g(lock_);
    attached_.erase(std::remove_if(attached_.begin(), attached_.end(), [token](const Attached& a) { return a.token == token; }),
                    attached_.end());
}

ToolCalls::Attached ToolCalls::current() const {
    const std::lock_guard<std::mutex> g(lock_);
    return attached_.empty() ? Attached{} : attached_.back();
}

bool ToolCalls::attached() const { return current().run != nullptr; }

std::int64_t ToolCalls::run(const std::string& id, const std::string& tool, json::Value input, json::Value target,
                            Session::Progress progress, Session::Done done) const {
    const auto now = current();
    if (now.run == nullptr) {
        Outcome o;
        o.error = kNoRuntime;
        if (done) done(std::move(o));
        return 0;
    }
    return now.run(id, tool, std::move(input), std::move(target), std::move(progress), std::move(done));
}

void ToolCalls::cancel(std::int64_t call) const {
    const auto now = current();
    if (now.cancel != nullptr && call != 0) now.cancel(call);
}

}
