// Corresponds to cyaron/examples/test_sequence.py: the three ways of building a
// Sequence.
// SPDX-License-Identifier: LGPL-3.0-or-later
#include <cyaron/cyaron.hpp>

using namespace cyaron;

int main() {
    IO test({.input_file = "test.in"});

    Sequence<long long> odd([](int i, const auto&) { return 2LL * i + 1; });
    test.input_writeln(odd.get(1));
    test.input_writeln(odd.get(1, 5));

    Sequence<long long> counting([](int i, const auto& f) { return f(i - 1) + 1; }, {0});
    test.input_writeln(counting.get(1, 5));

    // A float sequence works the same way.
    Sequence<double> harmonic([](int i, const auto& f) { return i == 1 ? 1.0 : f(i - 1) + 1.0 / i; });
    test.input_writeln(harmonic.get(1, 5));
    return 0;
}