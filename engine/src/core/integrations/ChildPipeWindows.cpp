// SPDX-FileCopyrightText: 2026 Gabriele Arcangelo Scalici (Phobos Instruments)
// SPDX-License-Identifier: AGPL-3.0-only
#include "core/integrations/ChildPipe.h"

#if defined(_WIN32)

#include <cstddef>
#include <mutex>

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

namespace hum::integrations {

namespace {

std::wstring wide(const std::string& utf8) {
    if (utf8.empty()) return {};
    const int n = MultiByteToWideChar(CP_UTF8, 0, utf8.data(), (int) utf8.size(), nullptr, 0);
    std::wstring out((std::size_t) n, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, utf8.data(), (int) utf8.size(), out.data(), n);
    return out;
}

std::wstring quoted(const std::wstring& arg) {
    if (!arg.empty() && arg.find_first_of(L" \t\n\v\"") == std::wstring::npos) return arg;
    std::wstring out = L"\"";
    std::size_t slashes = 0;
    for (wchar_t c : arg) {
        if (c == L'\\') {
            ++slashes;
            continue;
        }
        out.append(c == L'"' ? slashes * 2 + 1 : slashes, L'\\');
        slashes = 0;
        out += c;
    }
    out.append(slashes * 2, L'\\');
    return out + L"\"";
}

void closeHandle(HANDLE& h) {
    if (h != nullptr && h != INVALID_HANDLE_VALUE) CloseHandle(h);
    h = nullptr;
}

long readHandle(HANDLE h, char* into, std::size_t size) {
    if (h == nullptr) return 0;
    DWORD got = 0;
    if (!ReadFile(h, into, (DWORD) size, &got, nullptr)) return GetLastError() == ERROR_BROKEN_PIPE ? 0 : -1;
    return (long) got;
}

bool pipeFor(HANDLE& childEnd, HANDLE& ourEnd, bool childReads) {
    SECURITY_ATTRIBUTES sa{sizeof(sa), nullptr, TRUE};
    HANDLE read = nullptr, write = nullptr;
    if (!CreatePipe(&read, &write, &sa, 0)) return false;
    childEnd = childReads ? read : write;
    ourEnd = childReads ? write : read;
    SetHandleInformation(ourEnd, HANDLE_FLAG_INHERIT, 0);
    return true;
}

}

struct ChildPipe::Impl {
    HANDLE process = nullptr;
    HANDLE job = nullptr;
    HANDLE input = nullptr, output = nullptr, errors = nullptr;
    std::mutex lock;
};

ChildPipe::ChildPipe() : impl_(std::make_unique<Impl>()) {}

void ChildPipe::quietBrokenPipes() {}

ChildPipe::~ChildPipe() {
    kill();
    if (impl_->process != nullptr) WaitForSingleObject(impl_->process, INFINITE);
    closeHandle(impl_->process);
    closeHandle(impl_->job);
    closeHandle(impl_->input);
    closeHandle(impl_->output);
    closeHandle(impl_->errors);
}

bool ChildPipe::start(const std::vector<std::string>& argv, const std::string& folder, std::string& error) {
    if (argv.empty()) {
        error = "nothing to start";
        return false;
    }
    HANDLE childIn = nullptr, childOut = nullptr, childErr = nullptr;
    if (!pipeFor(childIn, impl_->input, true) || !pipeFor(childOut, impl_->output, false)
        || !pipeFor(childErr, impl_->errors, false)) {
        error = "no pipe";
        return false;
    }
    std::wstring line;
    for (const auto& a : argv) line += (line.empty() ? L"" : L" ") + quoted(wide(a));
    STARTUPINFOW si{};
    si.cb = sizeof(si);
    si.dwFlags = STARTF_USESTDHANDLES;
    si.hStdInput = childIn;
    si.hStdOutput = childOut;
    si.hStdError = childErr;
    PROCESS_INFORMATION pi{};
    SetEnvironmentVariableW(wide(kNoBytecodeVariable).c_str(), L"1");
    const auto where = wide(folder);
    const BOOL ok = CreateProcessW(nullptr, line.data(), nullptr, nullptr, TRUE, CREATE_NO_WINDOW | CREATE_SUSPENDED,
                                   nullptr, where.empty() ? nullptr : where.c_str(), &si, &pi);
    closeHandle(childIn);
    closeHandle(childOut);
    closeHandle(childErr);
    if (!ok) {
        error = "could not start " + argv[0] + " (error " + std::to_string(GetLastError()) + ")";
        return false;
    }
    impl_->job = CreateJobObjectW(nullptr, nullptr);
    JOBOBJECT_EXTENDED_LIMIT_INFORMATION limits{};
    limits.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
    SetInformationJobObject(impl_->job, JobObjectExtendedLimitInformation, &limits, sizeof(limits));
    AssignProcessToJobObject(impl_->job, pi.hProcess);
    ResumeThread(pi.hThread);
    CloseHandle(pi.hThread);
    impl_->process = pi.hProcess;
    return true;
}

bool ChildPipe::write(std::string_view bytes) {
    while (!bytes.empty()) {
        DWORD wrote = 0;
        if (impl_->input == nullptr || !WriteFile(impl_->input, bytes.data(), (DWORD) bytes.size(), &wrote, nullptr) || wrote == 0)
            return false;
        bytes.remove_prefix(wrote);
    }
    return true;
}

long ChildPipe::readOutput(char* into, std::size_t size) { return readHandle(impl_->output, into, size); }
long ChildPipe::readErrors(char* into, std::size_t size) { return readHandle(impl_->errors, into, size); }

void ChildPipe::closeInput() { closeHandle(impl_->input); }

void ChildPipe::terminate() { kill(); }

void ChildPipe::kill() {
    const std::lock_guard<std::mutex> l(impl_->lock);
    if (impl_->job != nullptr) TerminateJobObject(impl_->job, 1);
}

int ChildPipe::waitFor(int timeoutMs) {
    if (impl_->process == nullptr) return kStillRunning;
    if (WaitForSingleObject(impl_->process, (DWORD) timeoutMs) != WAIT_OBJECT_0) return kStillRunning;
    DWORD code = 0;
    GetExitCodeProcess(impl_->process, &code);
    return (int) code;
}

}

#endif
