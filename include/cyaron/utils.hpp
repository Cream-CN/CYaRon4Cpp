// CYaRon4Cpp - utilities, mirrors cyaron/utils.py
// SPDX-License-Identifier: LGPL-3.0-or-later
#pragma once

#include <cctype>
#include <cstdlib>
#include <filesystem>
#include <string>
#include <string_view>
#include <vector>

#include "cyaron/random.hpp"
#include "cyaron/str.hpp"
#include "cyaron/traits.hpp"

namespace cyaron {

// ati([0, 7, 50, 1E4]) -> {0, 7, 50, 10000}
// double keeps ati({0, 7, 50, 1E4}) working: braced lists of mixed int/double
// literals have no common type otherwise.
inline std::vector<int> ati(std::initializer_list<double> values) {
    std::vector<int> out;
    out.reserve(values.size());
    for (double value : values) out.push_back(static_cast<int>(value));
    return out;
}

template <class T>
std::vector<int> ati(const std::vector<T>& values) {
    std::vector<int> out;
    out.reserve(values.size());
    for (const auto& value : values) out.push_back(static_cast<int>(value));
    return out;
}

// Split on '\n', strip trailing whitespace of every line, drop trailing empty lines.
inline std::vector<std::string> strtolines(const std::string& text) {
    std::vector<std::string> lines;
    std::size_t start = 0;
    while (true) {
        const std::size_t pos = text.find('\n', start);
        std::string line = text.substr(start, pos == std::string::npos ? std::string::npos : pos - start);
        while (!line.empty() && std::isspace(static_cast<unsigned char>(line.back()))) line.pop_back();
        lines.push_back(std::move(line));
        if (pos == std::string::npos) break;
        start = pos + 1;
    }
    while (!lines.empty() && lines.back().empty()) lines.pop_back();
    return lines;
}

// shlex.quote() on POSIX, quote-and-slash on Windows (cyaron.utils.escape_path).
inline std::string escape_path(const std::string& path) {
#ifdef _WIN32
    std::string replaced = path;
    for (char& c : replaced) {
        if (c == '\\') c = '/';
    }
    return "\"" + replaced + "\"";
#else
    bool safe = !path.empty();
    for (char c : path) {
        if (!(std::isalnum(static_cast<unsigned char>(c)) || c == '_' || c == '-' || c == '.' || c == '/' || c == ':')) {
            safe = false;
            break;
        }
    }
    if (safe) return path;
    std::string out = "'";
    for (char c : path) {
        if (c == '\'') {
            out += "'\"'\"'";
        } else {
            out.push_back(c);
        }
    }
    out += "'";
    return out;
#endif
}

// cyaron.utils.process_args(): only --randseed=<value> is understood.
inline void process_args(const std::vector<std::string>& args) {
    for (const auto& arg : args) {
        if (arg.rfind("--randseed=", 0) == 0) {
            seed_rng(arg.substr(std::string("--randseed=").size()));
        }
    }
}

inline void process_args(int argc, char** argv) {
    std::vector<std::string> args;
    args.reserve(static_cast<std::size_t>(argc));
    for (int i = 0; i < argc; ++i) args.emplace_back(argv[i]);
    process_args(args);
}

// os.makedirs(os.path.dirname(path), exist_ok=True, parents=True)
inline void make_dirs(const std::string& path) {
    const std::filesystem::path parent = std::filesystem::path(path).parent_path();
    if (!parent.empty()) {
        std::error_code ec;
        std::filesystem::create_directories(parent, ec);
    }
}

}  // namespace cyaron