// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <cstddef>
#include <functional>
#include <memory>
#include <string>
#include <thread>
#include <vector>

namespace hum::integrations {

class Program {
public:
    using Post = std::function<void(std::function<void()>)>;
    using Line = std::function<void(std::string line)>;
    using Ended = std::function<void(int exitCode, std::string why)>;

    struct Timing {
        int graceMs = 2000;
        int afterTerminateMs = 1000;
        int joinMs = 500;
    };

    static constexpr std::size_t kMostQueuedBytes = 8u << 20;
    static constexpr std::size_t kErrorLinesKept = 20;
    static constexpr std::size_t kLongestErrorLine = 500;

    Program(Post post, Line line, Ended ended, Timing timing);
    ~Program();
    Program(const Program&) = delete;
    Program& operator=(const Program&) = delete;

    bool start(const std::vector<std::string>& argv, const std::string& folder, std::string& error);
    void send(std::string line);
    void stop();
    std::string lastError() const;

private:
    struct Shared;
    std::shared_ptr<Shared> shared_;
    std::vector<std::thread> threads_;
};

}
