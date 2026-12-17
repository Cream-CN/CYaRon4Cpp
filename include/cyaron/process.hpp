// CYaRon4Cpp - subprocess helper for IO.output_gen().
// POSIX: fork/exec with the child in its own process group, so a timeout can
// kill the whole tree (same behaviour as cyaron's preexec_fn=os.setsid).
// Windows: CreateProcess with a pipe; a timeout terminates the process.
// SPDX-License-Identifier: LGPL-3.0-or-later
#pragma once

#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

#ifdef _WIN32
// The subprocess helper only needs kernel/process APIs, but <windows.h> drags
// in <wingdi.h>, which declares a GDI function named Polygon. With
// `using namespace cyaron;` that collides with cyaron::Polygon. Excluding GDI
// (NOGDI) removes the clash; WIN32_LEAN_AND_MEAN and NOMINMAX keep the rest of
// the Win32 surface from leaking into user code. If <windows.h> was already
// included by the translation unit these defines have no effect, so include
// the cyaron headers first.
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef NOGDI
#define NOGDI
#endif
#include <windows.h>

#include <io.h>
#else
#include <poll.h>
#include <signal.h>
#include <sys/wait.h>
#include <unistd.h>

#include <cerrno>
#include <chrono>
#include <thread>
#endif

namespace cyaron {
namespace detail {

struct ProcessResult {
    int exit_code = 0;
    bool timed_out = false;
    std::string output;
};

#ifdef _WIN32

inline std::string quote_arg(const std::string& arg) {
    if (arg.find_first_of(" \t\"") == std::string::npos) return arg;
    std::string out = "\"";
    for (char c : arg) {
        if (c == '"') {
            out += "\\\"";
        } else {
            out.push_back(c);
        }
    }
    out += "\"";
    return out;
}

inline ProcessResult run_capture(const std::vector<std::string>& argv, const std::string& shell_cmd,
                                 bool use_shell, int stdin_fd, std::optional<double> timeout) {
    ProcessResult result;
    std::string command;
    if (use_shell) {
        command = shell_cmd;
    } else {
        for (std::size_t i = 0; i < argv.size(); ++i) {
            if (i) command.push_back(' ');
            command += quote_arg(argv[i]);
        }
    }
    std::string cmdline = "cmd.exe /C " + command;

    SECURITY_ATTRIBUTES sa{};
    sa.nLength = sizeof(sa);
    sa.lpSecurityDescriptor = nullptr;
    sa.bInheritHandle = TRUE;
    HANDLE read_end = nullptr;
    HANDLE write_end = nullptr;
    if (!CreatePipe(&read_end, &write_end, &sa, 0)) {
        throw std::runtime_error("cyaron: CreatePipe() failed");
    }
    SetHandleInformation(read_end, HANDLE_FLAG_INHERIT, 0);

    STARTUPINFOA si{};
    si.cb = sizeof(si);
    si.dwFlags = STARTF_USESTDHANDLES | STARTF_USESHOWWINDOW;
    si.wShowWindow = SW_HIDE;
    si.hStdInput = stdin_fd >= 0 ? reinterpret_cast<HANDLE>(_get_osfhandle(stdin_fd))
                                 : GetStdHandle(STD_INPUT_HANDLE);
    si.hStdOutput = write_end;
    si.hStdError = GetStdHandle(STD_ERROR_HANDLE);

    std::vector<char> mutable_cmd(cmdline.begin(), cmdline.end());
    mutable_cmd.push_back('\0');
    PROCESS_INFORMATION pi{};
    const BOOL created = CreateProcessA(nullptr, mutable_cmd.data(), nullptr, nullptr, TRUE, CREATE_NO_WINDOW,
                                        nullptr, nullptr, &si, &pi);
    CloseHandle(write_end);
    if (!created) {
        CloseHandle(read_end);
        throw std::runtime_error("cyaron: CreateProcess() failed");
    }

    const ULONGLONG start = GetTickCount64();
    bool exited = false;
    char chunk[65536];
    while (true) {
        DWORD available = 0;
        if (PeekNamedPipe(read_end, nullptr, 0, nullptr, &available, nullptr) && available > 0) {
            DWORD got = 0;
            if (ReadFile(read_end, chunk, sizeof(chunk), &got, nullptr) && got > 0) {
                result.output.append(chunk, static_cast<std::size_t>(got));
            }
        }
        if (!exited) {
            if (WaitForSingleObject(pi.hProcess, 10) == WAIT_OBJECT_0) exited = true;
        } else {
            DWORD left = 0;
            if (!PeekNamedPipe(read_end, nullptr, 0, nullptr, &left, nullptr) || left == 0) break;
        }
        if (timeout.has_value() && (GetTickCount64() - start) / 1000.0 > *timeout) {
            TerminateProcess(pi.hProcess, 1);
            WaitForSingleObject(pi.hProcess, 1000);
            result.timed_out = true;
            break;
        }
    }
    DWORD code = 0;
    GetExitCodeProcess(pi.hProcess, &code);
    result.exit_code = static_cast<int>(code);
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
    CloseHandle(read_end);
    return result;
}

#else

inline ProcessResult run_capture(const std::vector<std::string>& argv, const std::string& shell_cmd,
                                 bool use_shell, int stdin_fd, std::optional<double> timeout) {
    ProcessResult result;
    int fds[2];
    if (::pipe(fds) != 0) throw std::runtime_error("cyaron: pipe() failed");

    const pid_t pid = ::fork();
    if (pid < 0) {
        ::close(fds[0]);
        ::close(fds[1]);
        throw std::runtime_error("cyaron: fork() failed");
    }
    if (pid == 0) {
        ::setpgid(0, 0);
        if (stdin_fd >= 0 && ::dup2(stdin_fd, STDIN_FILENO) < 0) ::_exit(126);
        if (::dup2(fds[1], STDOUT_FILENO) < 0) ::_exit(126);
        ::close(fds[0]);
        ::close(fds[1]);
        if (use_shell) {
            ::execl("/bin/sh", "sh", "-c", shell_cmd.c_str(), static_cast<char*>(nullptr));
        } else if (!argv.empty()) {
            std::vector<char*> args;
            args.reserve(argv.size() + 1);
            for (const auto& item : argv) args.push_back(const_cast<char*>(item.c_str()));
            args.push_back(nullptr);
            ::execvp(args[0], args.data());
        }
        ::_exit(127);
    }
    // Both parent and child call setpgid() so the group exists whichever runs first.
    ::setpgid(pid, pid);
    ::close(fds[1]);

    const auto start = std::chrono::steady_clock::now();
    char buffer[65536];
    bool eof = false;
    bool exited = false;
    int status = 0;

    while (!(eof && exited)) {
        if (timeout.has_value()) {
            const double elapsed =
                std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
            if (elapsed > *timeout) {
                ::kill(-pid, SIGKILL);
                ::kill(pid, SIGKILL);
                ::waitpid(pid, &status, 0);
                ::close(fds[0]);
                result.timed_out = true;
                return result;
            }
        }
        struct pollfd pfd {
            fds[0], POLLIN, 0
        };
        const int rc = ::poll(&pfd, 1, 20);
        if (rc > 0 && (pfd.revents & (POLLIN | POLLHUP | POLLERR))) {
            const ssize_t n = ::read(fds[0], buffer, sizeof(buffer));
            if (n > 0) {
                result.output.append(buffer, static_cast<std::size_t>(n));
            } else if (n == 0) {
                eof = true;
            } else if (errno != EINTR) {
                eof = true;
            }
        }
        if (!exited) {
            const pid_t reaped = ::waitpid(pid, &status, WNOHANG);
            if (reaped == pid) exited = true;
        }
        if (eof && !exited) std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
    ::close(fds[0]);

    if (WIFEXITED(status)) {
        result.exit_code = WEXITSTATUS(status);
    } else if (WIFSIGNALED(status)) {
        result.exit_code = 128 + WTERMSIG(status);
    }
    return result;
}

#endif

}  // namespace detail
}  // namespace cyaron