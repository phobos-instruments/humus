// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "core/integrations/ChildPipe.h"

#if !defined(_WIN32)

#include <cerrno>
#include <chrono>
#include <csignal>
#include <cstddef>
#include <cstring>
#include <mutex>
#include <string>
#include <string_view>
#include <thread>
#include <vector>

#include <fcntl.h>
#include <pthread.h>
#include <spawn.h>
#include <sys/wait.h>
#include <unistd.h>

extern char** environ;

namespace hum::integrations {

namespace {

constexpr int kPollMs = 5;

std::vector<std::string> childEnvironment() {
    const auto name = std::string(kNoBytecodeVariable) + "=";
    std::vector<std::string> out;
    for (char** e = environ; e != nullptr && *e != nullptr; ++e)
        if (std::string_view(*e).rfind(name, 0) != 0) out.emplace_back(*e);
    out.push_back(name + "1");
    return out;
}

void closeOnExec(int fd) { ::fcntl(fd, F_SETFD, ::fcntl(fd, F_GETFD) | FD_CLOEXEC); }

void closeFd(int& fd) {
    if (fd >= 0) ::close(fd);
    fd = -1;
}

long readFd(int fd, char* into, std::size_t size) {
    if (fd < 0) return 0;
    for (;;) {
        const auto n = ::read(fd, into, size);
        if (n >= 0 || errno != EINTR) return (long) n;
    }
}

}

struct ChildPipe::Impl {
    pid_t pid = -1;
    pid_t group = -1;
    int input = -1, output = -1, errors = -1;
    int exitCode = kStillRunning;
    std::mutex lock;

    bool reap(bool block) {
        if (pid < 0) return true;
        int status = 0;
        const auto got = ::waitpid(pid, &status, block ? 0 : WNOHANG);
        if (got == 0) return false;
        exitCode = got == pid && WIFEXITED(status) ? WEXITSTATUS(status) : 128 + (WIFSIGNALED(status) ? WTERMSIG(status) : 0);
        pid = -1;
        return true;
    }

    void signalGroup(int sig) {
        const std::lock_guard<std::mutex> l(lock);
        if (group > 0) ::kill(-group, sig);
    }
};

ChildPipe::ChildPipe() : impl_(std::make_unique<Impl>()) {}

void ChildPipe::quietBrokenPipes() {
    sigset_t pipes;
    sigemptyset(&pipes);
    sigaddset(&pipes, SIGPIPE);
    pthread_sigmask(SIG_BLOCK, &pipes, nullptr);
}

ChildPipe::~ChildPipe() {
    kill();
    {
        const std::lock_guard<std::mutex> l(impl_->lock);
        impl_->reap(true);
    }
    closeFd(impl_->input);
    closeFd(impl_->output);
    closeFd(impl_->errors);
}

bool ChildPipe::start(const std::vector<std::string>& argv, const std::string& folder, std::string& error) {
    if (argv.empty()) {
        error = "nothing to start";
        return false;
    }
    int in[2], out[2], err[2];
    if (::pipe(in) != 0 || ::pipe(out) != 0 || ::pipe(err) != 0) {
        error = std::string("no pipe: ") + std::strerror(errno);
        return false;
    }
    for (int fd : {in[1], out[0], err[0]}) closeOnExec(fd);
    posix_spawn_file_actions_t actions;
    posix_spawn_file_actions_init(&actions);
    posix_spawn_file_actions_adddup2(&actions, in[0], 0);
    posix_spawn_file_actions_adddup2(&actions, out[1], 1);
    posix_spawn_file_actions_adddup2(&actions, err[1], 2);
    if (!folder.empty()) posix_spawn_file_actions_addchdir_np(&actions, folder.c_str());
    posix_spawnattr_t attr;
    posix_spawnattr_init(&attr);
    posix_spawnattr_setflags(&attr, POSIX_SPAWN_SETPGROUP);
    posix_spawnattr_setpgroup(&attr, 0);
    std::vector<char*> args;
    for (const auto& a : argv) args.push_back(const_cast<char*>(a.c_str()));
    args.push_back(nullptr);
    const auto environment = childEnvironment();
    std::vector<char*> envp;
    for (const auto& e : environment) envp.push_back(const_cast<char*>(e.c_str()));
    envp.push_back(nullptr);
    pid_t pid = -1;
    const int failed = ::posix_spawn(&pid, args[0], &actions, &attr, args.data(), envp.data());
    posix_spawn_file_actions_destroy(&actions);
    posix_spawnattr_destroy(&attr);
    ::close(in[0]);
    ::close(out[1]);
    ::close(err[1]);
    if (failed != 0) {
        ::close(in[1]);
        ::close(out[0]);
        ::close(err[0]);
        error = std::string("could not start ") + argv[0] + ": " + std::strerror(failed);
        return false;
    }
    const std::lock_guard<std::mutex> l(impl_->lock);
    impl_->pid = pid;
    impl_->group = pid;
    impl_->input = in[1];
    impl_->output = out[0];
    impl_->errors = err[0];
    impl_->exitCode = kStillRunning;
    return true;
}

bool ChildPipe::write(std::string_view bytes) {
    while (!bytes.empty()) {
        const auto n = ::write(impl_->input, bytes.data(), bytes.size());
        if (n < 0 && errno == EINTR) continue;
        if (n <= 0) return false;
        bytes.remove_prefix((std::size_t) n);
    }
    return true;
}

long ChildPipe::readOutput(char* into, std::size_t size) { return readFd(impl_->output, into, size); }
long ChildPipe::readErrors(char* into, std::size_t size) { return readFd(impl_->errors, into, size); }

void ChildPipe::closeInput() { closeFd(impl_->input); }
void ChildPipe::terminate() { impl_->signalGroup(SIGTERM); }
void ChildPipe::kill() { impl_->signalGroup(SIGKILL); }

int ChildPipe::waitFor(int timeoutMs) {
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::milliseconds(timeoutMs);
    for (;;) {
        {
            const std::lock_guard<std::mutex> l(impl_->lock);
            if (impl_->reap(false)) return impl_->exitCode;
        }
        if (std::chrono::steady_clock::now() >= deadline) return kStillRunning;
        std::this_thread::sleep_for(std::chrono::milliseconds(kPollMs));
    }
}

}

#endif
