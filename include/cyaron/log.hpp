// CYaRon4Cpp - logging, mirrors cyaron.log.
// SPDX-License-Identifier: LGPL-3.0-or-later
#pragma once

#include <cstdio>
#include <functional>
#include <string>

#include "cyaron/str.hpp"

namespace cyaron {
namespace log {

enum class Level { debug, info, print, warn, error };

namespace detail {

inline int& verbosity() {
    static int level = 1;  // 0 = quiet, 1 = normal, 2 = verbose
    return level;
}

inline std::function<void(Level, const std::string&)>& custom_handler() {
    static std::function<void(Level, const std::string&)> handler;
    return handler;
}

inline bool enabled(Level level) {
    const int v = verbosity();
    switch (level) {
        case Level::debug:
            return v >= 2;
        case Level::info:
            return v >= 1;
        case Level::print:
            return true;
        case Level::warn:
        case Level::error:
            return v >= 1;
    }
    return true;
}

template <class... Args>
std::string join(const Args&... args) {
    std::string out;
    bool first = true;
    auto append = [&](const auto& value) {
        if (!first) out.push_back(' ');
        first = false;
        out += str(value);
    };
    (append(args), ...);
    return out;
}

template <class... Args>
void emit(Level level, std::FILE* stream, const Args&... args) {
    if (!enabled(level)) return;
    std::string line = join(args...);
    if (auto& handler = custom_handler()) {
        handler(level, line);
        return;
    }
    std::fwrite(line.data(), 1, line.size(), stream);
    std::fputc('\n', stream);
    std::fflush(stream);
}

}  // namespace detail

template <class... Args>
void debug(const Args&... args) {
    detail::emit(Level::debug, stdout, args...);
}

template <class... Args>
void info(const Args&... args) {
    detail::emit(Level::info, stdout, args...);
}

template <class... Args>
void print(const Args&... args) {
    detail::emit(Level::print, stdout, args...);
}

template <class... Args>
void warn(const Args&... args) {
    detail::emit(Level::warn, stderr, args...);
}

template <class... Args>
void error(const Args&... args) {
    detail::emit(Level::error, stderr, args...);
}

// cyaron.log.register_logfunc() equivalent; pass nullptr to restore the default.
inline void register_logfunc(std::function<void(Level, const std::string&)> handler) {
    detail::custom_handler() = std::move(handler);
}

inline void set_quiet() { detail::verbosity() = 0; }
inline void set_normal() { detail::verbosity() = 1; }
inline void set_verbose() { detail::verbosity() = 2; }

}  // namespace log
}  // namespace cyaron