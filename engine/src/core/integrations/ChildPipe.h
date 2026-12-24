// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include <cstddef>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

namespace hum::integrations {

inline constexpr const char* kNoBytecodeVariable = "PYTHONDONTWRITEBYTECODE";

class ChildPipe {
public:
    static constexpr int kStillRunning = -1;

    ChildPipe();
    ~ChildPipe();
    ChildPipe(const ChildPipe&) = delete;
    ChildPipe& operator=(const ChildPipe&) = delete;

    static void quietBrokenPipes();

    bool start(const std::vector<std::string>& argv, const std::string& folder, std::string& error);
    bool write(std::string_view bytes);
    long readOutput(char* into, std::size_t size);
    long readErrors(char* into, std::size_t size);
    void closeInput();
    void terminate();
    void kill();
    int waitFor(int timeoutMs);

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}
