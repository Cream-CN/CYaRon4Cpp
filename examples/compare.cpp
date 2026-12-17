// Corresponds to cyaron/examples/test_compare.py: check a program against a
// standard program on the same input; the second one is meant to fail.
// SPDX-License-Identifier: LGPL-3.0-or-later
#include <cyaron/cyaron.hpp>

using namespace cyaron;

int main() {
    IO io;  // temporary input/output files, like IO() in Python
    io.input_write("1111\n");

    Compare::program({Compare::Program("echo 1111")}, {.input = &io, .std_program = "cat"});
    // Compare::program({Compare::Program("echo 2")}, {.input = &io, .std_program = "cat"});
    return 0;
}