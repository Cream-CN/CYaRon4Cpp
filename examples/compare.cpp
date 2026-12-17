// Corresponds to cyaron/examples/test_compare.py: check a program against a
// standard program on the same input; the second one is meant to fail.
// SPDX-License-Identifier: LGPL-3.0-or-later
#include <cyaron/cyaron.hpp>

using namespace cyaron;

int main() {
    IO io;  // temporary input/output files, like IO() in Python
    io.input_write("1111\n");

#ifdef _WIN32
    // No POSIX tools on Windows; `findstr .` echoes stdin like `cat` does.
    const std::string std_program = "findstr .";
#else
    const std::string std_program = "cat";
#endif

    Compare::program({Compare::Program("echo 1111")}, {.input = &io, .std_program = std_program});
    // Compare::program({Compare::Program("echo 2")}, {.input = &io, .std_program = std_program});
    return 0;
}