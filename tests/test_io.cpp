// CYaRon4Cpp - IO tests
// SPDX-License-Identifier: LGPL-3.0-or-later
#include <cstdio>
#include <filesystem>
#include <string>

#include "cyaron/cyaron.hpp"
#include "test_framework.hpp"

using namespace cyaron;

namespace {

const std::string kDir = "/tmp/cyaron4cpp_test/io";

std::string read_file(const std::string& path) {
    std::FILE* file = std::fopen(path.c_str(), "rb");
    if (file == nullptr) return "<missing>";
    std::string out;
    char buffer[512];
    std::size_t got = 0;
    while ((got = std::fread(buffer, 1, sizeof buffer, file)) > 0) out.append(buffer, got);
    std::fclose(file);
    return out;
}

}  // namespace

TEST(io_prefix_and_data_id_naming) {
    std::filesystem::create_directories(kDir);
    {
        IO io({.file_prefix = kDir + "/toy", .data_id = 3});
        io.input_writeln(1, 2, 3);
        io.output_writeln(4, 5);
    }
    CHECK_EQ(read_file(kDir + "/toy3.in"), "1 2 3\n");
    CHECK_EQ(read_file(kDir + "/toy3.out"), "4 5\n");
}

TEST(io_data_id_zero_has_no_suffix) {
    {
        IO io({.file_prefix = kDir + "/zero", .data_id = 0});
        io.input_writeln(9);
        io.output_writeln(9);
    }
    CHECK_EQ(read_file(kDir + "/zero.in"), "9\n");
    CHECK_EQ(read_file(kDir + "/zero.out"), "9\n");
}

TEST(io_explicit_filenames) {
    IO io(kDir + "/explicit.in", kDir + "/explicit.out");
    io.input_writeln(1);
    io.input_write(2);
    io.input_write(std::string("\n"));
    io.input_writeln(3);
    io.output_writeln(4);
    io.close();
    CHECK_EQ(read_file(kDir + "/explicit.in"), "1\n2\n3\n");
    CHECK_EQ(read_file(kDir + "/explicit.out"), "4\n");
}

TEST(io_disable_output) {
    IO io({.file_prefix = kDir + "/noout", .data_id = 1, .disable_output = true});
    io.input_writeln(1);
    CHECK_THROWS(io.output_writeln(1), std::runtime_error);
    io.close();
    CHECK_EQ(read_file(kDir + "/noout1.out"), "<missing>");
}

TEST(io_separator_and_nested_sequences) {
    IO io({.input_file = kDir + "/sep.in"});
    io.input_writeln(1, 2, 3, separator(","));
    io.input_writeln(std::vector<std::vector<int>>{{1, 2}, {3}});
    io.input_writeln(std::string("text"), 4);
    io.close();
    CHECK_EQ(read_file(kDir + "/sep.in"), "1,2,3\n1 2 3\ntext 4\n");
}

TEST(io_clear_content) {
    IO io({.input_file = kDir + "/clear.in"});
    io.input_writeln(1, 2, 3);
    io.input_clear_content();
    io.input_writeln(4);
    io.close();
    CHECK_EQ(read_file(kDir + "/clear.in"), "4\n");
}

TEST(io_input_content_and_output_content) {
    IO io({.input_file = kDir + "/content.in", .output_file = kDir + "/content.out"});
    io.input_writeln(7);
    io.input_writeln(8);
    CHECK_EQ(io.input_content(), "7\n8\n");
    io.output_writeln(9);
    io.output_writeln(10);
    CHECK_EQ(io.output_content(), "9\n10\n");
    io.close();
}

TEST(io_output_gen_with_stdin_filter) {
    IO io({.file_prefix = kDir + "/gen", .data_id = 2});
    io.input_writeln(3, 4);
#ifdef _WIN32
    // String commands are handed to cmd.exe on Windows, and there is no POSIX
    // toolset to rely on; `findstr .` is a stdin filter that ships with the OS.
    io.output_gen("findstr .");
#else
    io.output_gen("awk '{print $1*$2}'");
#endif
    io.close();
    CHECK_EQ(read_file(kDir + "/gen2.in"), "3 4\n");
#ifdef _WIN32
    CHECK_EQ(read_file(kDir + "/gen2.out"), "3 4\n");
#else
    CHECK_EQ(read_file(kDir + "/gen2.out"), "12\n");
#endif
}

TEST(io_output_gen_argv_form) {
    IO io({.file_prefix = kDir + "/genargv", .data_id = 1});
    io.input_writeln(5);
#ifdef _WIN32
    // The argv form is still joined and executed through cmd.exe on Windows.
    io.output_gen(std::vector<std::string>{"cmd", "/c", "echo", "x"});
#else
    io.output_gen(std::vector<std::string>{"tr", "5", "x"});
#endif
    io.close();
    CHECK_EQ(read_file(kDir + "/genargv1.out"), "x\n");
}

TEST(io_output_gen_timeout) {
    IO io({.file_prefix = kDir + "/slow", .data_id = 1});
    io.input_writeln(1);
#ifdef _WIN32
    CHECK_THROWS(io.output_gen("ping -n 6 127.0.0.1", {.time_limit = 0.2}), TimeoutExpired);
#else
    CHECK_THROWS(io.output_gen("sleep 5", {.time_limit = 0.2}), TimeoutExpired);
#endif
    io.close();
}