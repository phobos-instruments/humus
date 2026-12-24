// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <cstdint>
#include <functional>
#include <mutex>
#include <string>
#include <vector>

#include "core/integrations/Session.h"
#include "core/json/Json.h"

namespace hum::integrations {

inline constexpr const char* kNoRuntime = "integration programs run only in the Humus app";

class ToolCalls {
public:
    using Run = std::function<std::int64_t(const std::string& id, const std::string& tool, json::Value input,
                                           json::Value target, Session::Progress progress, Session::Done done)>;
    using Cancel = std::function<void(std::int64_t call)>;

    static ToolCalls& instance();

    int attach(Run run, Cancel cancel);
    void detach(int token);
    bool attached() const;
    std::int64_t run(const std::string& id, const std::string& tool, json::Value input, json::Value target,
                     Session::Progress progress, Session::Done done) const;
    void cancel(std::int64_t call) const;

private:
    struct Attached {
        int token = 0;
        Run run;
        Cancel cancel;
    };
    Attached current() const;

    mutable std::mutex lock_;
    int lastToken_ = 0;
    std::vector<Attached> attached_;
};

}
