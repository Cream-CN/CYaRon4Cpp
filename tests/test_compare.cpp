// CYaRon4Cpp - Compare / grader tests
// SPDX-License-Identifier: LGPL-3.0-or-later
#include <cstdio>
#include <filesystem>
#include <string>
#include <vector>

#include "cyaron/cyaron.hpp"
#include "test_framework.hpp"

using namespace cyaron;

namespace {

const std::string kDir = "/tmp/cyaron4cpp_test/compare";

std::string write_temp(const std::string& name, const std::string& content) {
    std::filesystem::create_directories(kDir);
    const std::string path = kDir + "/" + name;
    std::FILE* file = std::fopen(path.c_str(), "wb");
    std::fwrite(content.data(), 1, content.size(), file);
    std::fclose(file);
    return path;
}

}  // namespace

TEST(noipstyle_compares_line_by_line) {
    CHECK(noipstyle("1 2\n3\n", "1 2\n3\n").ok);
    // strtolines() drops trailing empty lines, so a trailing newline is fine.
    CHECK(noipstyle("1 2\n3\n\n", "1 2\n3\n").ok);
    // strtolines() rstrips every line, so trailing blanks do not matter...
    CHECK(noipstyle("1 2 \n3\n", "1 2\n3\n").ok);
    // ...but whitespace inside a line is significant.
    CHECK(!noipstyle("1  2\n3\n", "1 2\n3\n").ok);
    const GraderResult failure = noipstyle("1 2\n3 4\n", "1 2\n3\n");
    CHECK(!failure.ok);
    CHECK(!failure.message.empty());
}

TEST(fulltext_is_byte_exact) {
    CHECK(fulltext("abc", "abc").ok);
    CHECK(!fulltext("abc\n", "abc").ok);
    CHECK(!fulltext("abc ", "abc").ok);
}

TEST(compare_output_with_two_files) {
    const std::string answer = write_temp("answer.txt", "1 2\n3\n");
    const std::string good = write_temp("good.out", "1 2\n3\n");
    const std::string bad = write_temp("bad.out", "1 2\n4\n");
    CHECK_NOTHROW(Compare::output({good, write_temp("good2.out", "1 2 \n3\n")}, {.std = answer}));
    CHECK_THROWS(Compare::output({bad}, {.std = answer}), CompareMismatch);
}

TEST(compare_program_against_std_program) {
    // `echo 1111` prints a constant and the standard program echoes the input,
    // so the pair must agree; `echo 2222` must not.
    IO io({.input_file = kDir + "/program.in"});
    std::filesystem::create_directories(kDir);
    io.input_writeln(1111);
#ifdef _WIN32
    const std::string std_program = "findstr .";  // reads stdin, no POSIX tools on Windows
#else
    const std::string std_program = "cat";
#endif
    CHECK_NOTHROW(Compare::program({Compare::Program("echo 1111")},
                                   {.input = &io, .std_program = std_program}));
    CHECK_THROWS(Compare::program({Compare::Program("echo 2222")},
                                  {.input = &io, .std_program = std_program}),
                 CompareMismatch);
    io.close();
}

TEST(compare_program_requires_std) {
    IO io({.input_file = kDir + "/nostdin.in"});
    io.input_writeln(1);
    CHECK_THROWS(Compare::program({Compare::Program("echo 1")}, {.input = &io}), std::invalid_argument);
    io.close();
}

TEST(compare_registry_exposes_default_grader) {
    GraderRegistry& graders = CYaRonGraders();
    CHECK(graders.check("NOIPStyle"));
    CHECK(graders.check("FullText"));
    CHECK_EQ(DEFAULT_GRADER, std::string("NOIPStyle"));
    CHECK(!graders.check("missing"));
    graders.add("always-ok", [](const std::string&, const std::string&) { return GraderResult{true, ""}; });
    CHECK(graders.check("always-ok"));
    CHECK(graders.invoke("always-ok", "a", "b").ok);
    graders.remove("always-ok");
    CHECK(!graders.check("always-ok"));
}

TEST(compare_program_timeout) {
    IO io({.input_file = kDir + "/timeout.in"});
    io.input_writeln(1);
#ifdef _WIN32
    CHECK_THROWS(Compare::program({Compare::Program("ping -n 6 127.0.0.1", 0.2)},
                                  {.input = &io, .std_program = "findstr ."}),
                 TimeoutExpired);
#else
    CHECK_THROWS(Compare::program({Compare::Program("sleep 5", 0.2)},
                                  {.input = &io, .std_program = "cat"}),
                 TimeoutExpired);
#endif
    io.close();
}