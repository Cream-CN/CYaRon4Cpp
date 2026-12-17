// Corresponds to cyaron/examples/test_unique_seq.py: n distinct integers, one
// per line, from a vector whose single coordinate covers [1, n].
// SPDX-License-Identifier: LGPL-3.0-or-later
#include <cyaron/cyaron.hpp>

using namespace cyaron;

int main(int argc, char** argv) {
    process_args(argc, argv);

    const std::vector<int> n_table = ati({0, 23, 50, 60, 1000});

    for (int i = 1; i < static_cast<int>(n_table.size()); ++i) {
        IO test_data({.file_prefix = "unique", .data_id = i, .disable_output = true});
        const int n = n_table[static_cast<std::size_t>(i)];
        test_data.input_writeln(n);

        const auto square = Vector::random(n, {Range(1, n)});  // [1, n], n distinct values
        for (const auto& row : square) test_data.input_writeln(row[0]);
    }
    return 0;
}