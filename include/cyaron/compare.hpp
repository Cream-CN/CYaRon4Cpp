// CYaRon4Cpp - Compare, mirrors cyaron/compare.py
// SPDX-License-Identifier: LGPL-3.0-or-later
#pragma once

#include <cstdio>
#include <optional>
#include <stdexcept>
#include <string>
#include <variant>
#include <vector>

#include "cyaron/graders.hpp"
#include "cyaron/io.hpp"
#include "cyaron/log.hpp"
#include "cyaron/process.hpp"

namespace cyaron {

class Compare {
public:
    using FileLike = std::variant<std::string, IO*>;

    struct Program {
        std::string command;
        std::optional<double> timeout;

        explicit Program(std::string value) : command(std::move(value)) {}
        Program(std::string value, double limit) : command(std::move(value)), timeout(limit) {}
        Program(const char* value) : command(value) {}
    };

    struct OutputOptions {
        std::optional<std::string> std;
        std::string grader = DEFAULT_GRADER;
        int max_workers = -1;  // accepted for signature compatibility; the check is sequential
        std::optional<bool> stop_on_incorrect;
    };

    struct ProgramOptions {
        IO* input = nullptr;
        std::optional<std::string> std;
        std::optional<std::string> std_program;
        std::string grader = DEFAULT_GRADER;
        int max_workers = -1;
        std::optional<bool> stop_on_incorrect;
    };

    static void output(const std::vector<FileLike>& files, const OutputOptions& options) {
        if (!options.std.has_value()) {
            throw std::invalid_argument("output() missing 1 required keyword-only argument: 'std'");
        }
        warn_deprecated(options.stop_on_incorrect);
        const std::string std_content = read_content(*options.std);
        for (const auto& file : files) {
            const auto [name, content] = read_named_content(file);
            compare_two(name, content, std_content, options.grader);
        }
    }

    static void program(const std::vector<Program>& programs, const ProgramOptions& options) {
        warn_deprecated(options.stop_on_incorrect);
        if (options.input == nullptr) throw std::invalid_argument("expect IO, got None");
        options.input->flush_buffer();

        std::string std_content;
        if (options.std_program.has_value()) {
            std_content = run_with_input(*options.std_program, *options.input, std::nullopt);
        } else if (options.std.has_value()) {
            std_content = read_content(*options.std);
        } else {
            throw std::invalid_argument(
                "program() missing 1 required non-None keyword-only argument: 'std' or 'std_program'");
        }

        for (const auto& item : programs) {
            const std::string content = run_with_input(item.command, *options.input, item.timeout);
            compare_two(item.command, content, std_content, options.grader);
        }
    }

private:
    static void warn_deprecated(const std::optional<bool>& stop_on_incorrect) {
        if (stop_on_incorrect.has_value()) {
            log::warn("parameter stop_on_incorrect is deprecated and has no effect.");
        }
    }

    static std::string read_file(const std::string& filename) {
        std::FILE* file = std::fopen(filename.c_str(), "rb");
        if (file == nullptr) throw std::runtime_error("cannot open file: " + filename);
        std::string content;
        char buffer[65536];
        std::size_t read = 0;
        while ((read = std::fread(buffer, 1, sizeof(buffer), file)) > 0) content.append(buffer, read);
        std::fclose(file);
        return content;
    }

    static std::string read_content(const FileLike& file) { return read_named_content(file).second; }

    static std::pair<std::string, std::string> read_named_content(const FileLike& file) {
        if (std::holds_alternative<std::string>(file)) {
            const std::string& name = std::get<std::string>(file);
            return {name, read_file(name)};
        }
        IO* io = std::get<IO*>(file);
        if (io == nullptr) throw std::invalid_argument("expect IO, got None");
        return {io->output_filename, io->output_content()};
    }

    static std::string run_with_input(const std::string& command, IO& input, std::optional<double> timeout) {
        if (input.input_file == nullptr) throw std::runtime_error("input file is not opened");
        input.flush_buffer();
        const long origin = std::ftell(input.input_file);
        std::fseek(input.input_file, 0, SEEK_SET);
        detail::ProcessResult result;
        try {
            result = detail::run_capture({}, command, true, ::fileno(input.input_file), timeout);
        } catch (...) {
            std::fseek(input.input_file, origin, SEEK_SET);
            throw;
        }
        std::fseek(input.input_file, origin, SEEK_SET);
        if (result.timed_out) throw TimeoutExpired(timeout.value_or(0.0));
        if (result.exit_code != 0) {
            throw std::runtime_error("program '" + command + "' exited with code " + std::to_string(result.exit_code));
        }
        std::string content = std::move(result.output);
        std::string normalized;
        normalized.reserve(content.size());
        for (std::size_t i = 0; i < content.size(); ++i) {
            if (content[i] == '\r' && i + 1 < content.size() && content[i + 1] == '\n') continue;
            normalized.push_back(content[i]);
        }
        return normalized;
    }

    static void compare_two(const std::string& name, const std::string& content, const std::string& standard,
                            const std::string& grader) {
        const GraderResult result = CYaRonGraders().invoke(grader, content, standard);
        const std::string status = result.ok ? "Correct" : "!!!INCORRECT!!!";
        log::debug(name + ": " + status + " " + result.message);
        if (!result.ok) throw CompareMismatch(name, result.message);
    }
};

}  // namespace cyaron