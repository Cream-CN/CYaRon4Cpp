// CYaRon4Cpp - IO class, mirrors cyaron/io.py
// SPDX-License-Identifier: LGPL-3.0-or-later
#pragma once

#include <cstdio>
#include <filesystem>
#include <optional>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "cyaron/log.hpp"
#include "cyaron/process.hpp"
#include "cyaron/utils.hpp"
#include "cyaron/writer.hpp"

#ifdef _WIN32
#include <io.h>
#else
#include <unistd.h>
#endif

namespace cyaron {

// Raised by IO.output_gen() when time_limit is exceeded (Python raises
// subprocess.TimeoutExpired).
class TimeoutExpired : public std::runtime_error {
public:
    explicit TimeoutExpired(double limit_seconds)
        : std::runtime_error("command timed out after " + std::to_string(limit_seconds) + " seconds"),
          time_limit(limit_seconds) {}

    double time_limit;
};

// Keyword arguments of IO.__init__(), spelled the C++20 way:
//     IO({.file_prefix = "heat", .data_id = 3});
// Declared at namespace scope because GCC rejects a default argument that
// brace-initialises a class nested in the class being defined.
// C++20 designated initialisers must follow declaration order, so the two
// fields used by the canonical IO({.file_prefix = "heat", .data_id = i}) call
// come first.  The positional constructors keep Python's parameter order
// (input_file, output_file, data_id, make_dirs).
struct IOOptions {
    std::optional<std::string> file_prefix;
    std::optional<long long> data_id;
    std::optional<std::string> input_file;
    std::optional<std::string> output_file;
    std::string input_suffix = ".in";
    std::string output_suffix = ".out";
    bool disable_output = false;
    bool make_dirs = false;
};

struct IOOutputGenOptions {
    std::optional<double> time_limit;
    bool replace_EOL = true;
};

class IO {
public:
    using Options = IOOptions;
    using OutputGenOptions = IOOutputGenOptions;

    IO() { init(Options{}); }

    explicit IO(const Options& options) { init(options); }

    IO(const std::string& input_file, const std::string& output_file,
       std::optional<long long> data_id = std::nullopt, bool make_dirs = false) {
        Options options;
        options.input_file = input_file;
        options.output_file = output_file;
        options.data_id = data_id;
        options.make_dirs = make_dirs;
        init(options);
    }

    IO(std::FILE* input, std::FILE* output) {
        if (input != nullptr) {
            input_file = input;
            in_writer.attach(input_file);
        }
        if (output != nullptr) {
            output_file = output;
            out_writer.attach(output_file);
        } else {
            output_disabled_ = true;
        }
    }

    ~IO() { close(); }

    IO(const IO&) = delete;
    IO& operator=(const IO&) = delete;

    IO(IO&& other) noexcept { move_from(std::move(other)); }

    IO& operator=(IO&& other) noexcept {
        if (this != &other) {
            close();
            move_from(std::move(other));
        }
        return *this;
    }

    void close() {
        if (closed_) return;
        if (input_file != nullptr) {
            std::fclose(input_file);
            input_file = nullptr;
        }
        if (output_file != nullptr) {
            std::fclose(output_file);
            output_file = nullptr;
        }
        if (input_temp && !input_filename.empty()) std::remove(input_filename.c_str());
        if (output_temp && !output_filename.empty()) std::remove(output_filename.c_str());
        in_writer.attach(nullptr);
        out_writer.attach(nullptr);
        closed_ = true;
    }

    void flush_buffer() {
        if (input_file != nullptr) std::fflush(input_file);
        if (output_file != nullptr) std::fflush(output_file);
    }

    // ---- input -----------------------------------------------------------
    template <class... Args>
    void input_write(const Args&... args) {
        in_writer.write(args...);
    }

    template <class... Args>
    void input_writeln(const Args&... args) {
        in_writer.writeln(args...);
    }

    void input_clear_content(long pos = 0) {
        if (input_file == nullptr) throw std::runtime_error("Input file is not opened");
        std::fflush(input_file);
        truncate_file(input_file, pos);
        std::fseek(input_file, pos, SEEK_SET);
        in_writer.reset_state();
    }

    // ---- output ----------------------------------------------------------
    template <class... Args>
    void output_write(const Args&... args) {
        ensure_output();
        out_writer.write(args...);
    }

    template <class... Args>
    void output_writeln(const Args&... args) {
        ensure_output();
        out_writer.writeln(args...);
    }

    void output_clear_content(long pos = 0) {
        ensure_output();
        std::fflush(output_file);
        truncate_file(output_file, pos);
        std::fseek(output_file, pos, SEEK_SET);
        out_writer.reset_state();
    }

    // Run `shell_cmd` (or `argv` when a vector is given) with the input file as
    // stdin and store its stdout in the output file.
    void output_gen(const std::string& shell_cmd, const OutputGenOptions& options = {}) {
        std::vector<std::string> argv;
        output_gen_impl(true, shell_cmd, argv, options);
    }

    void output_gen(const std::vector<std::string>& argv, const OutputGenOptions& options = {}) {
        output_gen_impl(false, std::string(), argv, options);
    }

    // ---- introspection helpers used by Compare ---------------------------
    std::string output_content() {
        if (output_file == nullptr) throw std::runtime_error("Output file is disabled");
        std::fflush(output_file);
        const long pos = std::ftell(output_file);
        std::fseek(output_file, 0, SEEK_SET);
        std::string content = read_all(output_file);
        std::fseek(output_file, pos, SEEK_SET);
        return content;
    }

    std::string input_content() {
        if (input_file == nullptr) throw std::runtime_error("Input file is not opened");
        std::fflush(input_file);
        const long pos = std::ftell(input_file);
        std::fseek(input_file, 0, SEEK_SET);
        std::string content = read_all(input_file);
        std::fseek(input_file, pos, SEEK_SET);
        return content;
    }

    // Public attributes with the same names as the Python object.
    std::string input_filename;
    std::string output_filename;
    std::FILE* input_file = nullptr;
    std::FILE* output_file = nullptr;
    bool input_temp = false;
    bool output_temp = false;

private:
    static std::string format_path(const std::string& pattern, const std::optional<long long>& data_id) {
        std::string id;
        if (data_id.has_value() && *data_id != 0) id = std::to_string(*data_id);
        std::string out;
        out.reserve(pattern.size() + id.size());
        for (std::size_t i = 0; i < pattern.size(); ++i) {
            if (pattern[i] == '{' && i + 1 < pattern.size() && pattern[i + 1] == '{') {
                out.push_back('{');
                ++i;
            } else if (pattern[i] == '}' && i + 1 < pattern.size() && pattern[i + 1] == '}') {
                out.push_back('}');
                ++i;
            } else if (pattern[i] == '{' && i + 1 < pattern.size() && pattern[i + 1] == '}') {
                out += id;
                ++i;
            } else {
                out.push_back(pattern[i]);
            }
        }
        return out;
    }

    static void truncate_file(std::FILE* file, long pos) {
#ifdef _WIN32
        _chsize_s(_fileno(file), pos);
#else
        if (::ftruncate(::fileno(file), pos) != 0) {
            // Mirror Python: truncate() on a read-only handle raises.
            throw std::runtime_error("cannot truncate file");
        }
#endif
    }

    static std::string read_all(std::FILE* file) {
        std::string content;
        char buffer[65536];
        std::size_t n = 0;
        while ((n = std::fread(buffer, 1, sizeof(buffer), file)) > 0) content.append(buffer, n);
        return content;
    }

    std::string make_temp_file() {
#ifdef _WIN32
        char name[L_tmpnam_s];
        if (tmpnam_s(name, L_tmpnam_s) != 0) throw std::runtime_error("cannot create a temporary file name");
        return std::string(name);
#else
        std::string pattern = (std::filesystem::temp_directory_path() / "cyaronXXXXXX").string();
        std::vector<char> buffer(pattern.begin(), pattern.end());
        buffer.push_back('\0');
        const int fd = ::mkstemp(buffer.data());
        if (fd < 0) throw std::runtime_error("cannot create a temporary file");
        ::close(fd);
        return std::string(buffer.data());
#endif
    }

    static std::FILE* open_file(const std::string& filename) {
        std::FILE* file = std::fopen(filename.c_str(), "w+b");
        if (file == nullptr) throw std::runtime_error("cannot open file: " + filename);
        return file;
    }

    void init_file(const std::optional<std::string>& path, const std::optional<long long>& data_id, bool is_input,
                   bool create_dirs) {
        if (!path.has_value()) {
            const std::string filename = make_temp_file();
            std::FILE* file = open_file(filename);
            if (is_input) {
                input_filename = filename;
                input_temp = true;
                input_file = file;
                in_writer.attach(file);
            } else {
                output_filename = filename;
                output_temp = true;
                output_file = file;
                out_writer.attach(file);
            }
            return;
        }
        const std::string filename = format_path(*path, data_id);
        if (create_dirs) make_dirs(filename);
        std::FILE* file = open_file(filename);
        if (is_input) {
            input_filename = filename;
            input_file = file;
            in_writer.attach(file);
        } else {
            output_filename = filename;
            output_file = file;
            out_writer.attach(file);
        }
    }

    void init(const Options& options) {
        std::optional<std::string> in = options.input_file;
        std::optional<std::string> out = options.output_file;
        if (options.file_prefix.has_value()) {
            // cyaron joins prefix + "{}" + suffix, escaping braces in prefix/suffix
            // so that only the data id is substituted; plain concatenation is
            // equivalent and keeps braces literal.
            std::string id;
            if (options.data_id.has_value() && *options.data_id != 0) id = std::to_string(*options.data_id);
            in = *options.file_prefix + id + options.input_suffix;
            out = *options.file_prefix + id + options.output_suffix;
        }
        init_file(in, options.data_id, true, options.make_dirs);
        if (options.disable_output) {
            output_disabled_ = true;
        } else {
            init_file(out, options.data_id, false, options.make_dirs);
        }
    }

    void ensure_output() const {
        if (output_file == nullptr) throw std::runtime_error("Output file is disabled");
    }

    void output_gen_impl(bool use_shell, const std::string& shell_cmd, const std::vector<std::string>& argv,
                         const OutputGenOptions& options) {
        ensure_output();
        flush_buffer();
        const long origin = std::ftell(input_file);
        std::fseek(input_file, 0, SEEK_SET);

        detail::ProcessResult result;
        try {
            result = detail::run_capture(argv, shell_cmd, use_shell, ::fileno(input_file), options.time_limit);
        } catch (...) {
            std::fseek(input_file, origin, SEEK_SET);
            throw;
        }
        std::fseek(input_file, origin, SEEK_SET);

        if (result.timed_out) throw TimeoutExpired(options.time_limit.value_or(0.0));

        std::string content = std::move(result.output);
        if (options.replace_EOL) {
            std::string normalized;
            normalized.reserve(content.size());
            for (std::size_t i = 0; i < content.size(); ++i) {
                if (content[i] == '\r') {
                    if (i + 1 < content.size() && content[i + 1] == '\n') continue;
                    normalized.push_back('\n');
                } else {
                    normalized.push_back(content[i]);
                }
            }
            content = std::move(normalized);
        }
        if (!content.empty()) std::fwrite(content.data(), 1, content.size(), output_file);
        std::fflush(output_file);
        log::debug(output_filename, " done");
    }

    void move_from(IO&& other) noexcept {
        input_filename = std::move(other.input_filename);
        output_filename = std::move(other.output_filename);
        input_file = other.input_file;
        output_file = other.output_file;
        input_temp = other.input_temp;
        output_temp = other.output_temp;
        output_disabled_ = other.output_disabled_;
        closed_ = other.closed_;

        other.input_file = nullptr;
        other.output_file = nullptr;
        other.input_temp = false;
        other.output_temp = false;
        other.closed_ = true;

        in_writer.attach(input_file);
        out_writer.attach(output_file);
    }

    Writer in_writer;
    Writer out_writer;
    bool output_disabled_ = false;
    bool closed_ = false;
};

}  // namespace cyaron