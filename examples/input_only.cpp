// Corresponds to cyaron/examples/test_inputonly.py: one line per iteration with
// a comma separator.
// SPDX-License-Identifier: LGPL-3.0-or-later
#include <cyaron/cyaron.hpp>

using namespace cyaron;

int main() {
    IO test({.input_file = "test.in"});
    for (int i = 0; i < 5; ++i) {
        Sequence<long long> sequence([](int index, const auto&) { return index - 1; });
        test.input_writeln(sequence.get(1, 10), separator(","));
    }
    return 0;
}