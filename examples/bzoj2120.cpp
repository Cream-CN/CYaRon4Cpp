// Corresponds to cyaron/examples/test_bzoj2120.py: modify/query commands with a
// Vector per command.
// SPDX-License-Identifier: LGPL-3.0-or-later
#include <algorithm>
#include <string>

#include <cyaron/cyaron.hpp>

using namespace cyaron;

int main(int argc, char** argv) {
    process_args(argc, argv);

    const std::vector<int> n_table = ati({0, 10, 100, 500, 1e3, 2e3, 4e3, 5e3, 5e3, 1e4, 1e4});
    const std::vector<int> m_table = ati({0, 10, 100, 500, 1e3, 2e3, 4e3, 5e3, 1e4, 5e3, 1e4});

    for (int i = 1; i <= 10; ++i) {
        IO test_data({.file_prefix = "bzoj2120", .data_id = i});
        const int n = n_table[static_cast<std::size_t>(i)];
        const int m = m_table[static_cast<std::size_t>(i)];

        test_data.input_writeln(n, m);
        const auto values = Vector::random(n, {Range(1, n)});
        std::vector<long long> a;
        a.reserve(values.size());
        for (const auto& row : values) a.push_back(row[0]);
        test_data.input_writeln(a);

        for (int j = 0; j < m; ++j) {
            const auto command = Vector::random(1, {Range(1, n), Range(1, n), Range(1, n)});
            const std::vector<long long>& arr = command.front();
            int cz = 0;
            if (i <= 5) {
                cz = randint(1, 2);
            } else {
                cz = randint(1, m);
                cz = cz <= 1000 ? 2 : 1;
            }
            if (cz == 1) {
                const long long left = std::min(arr[0], arr[1]);
                const long long right = std::max(arr[0], arr[1]);
                test_data.input_writeln(std::string("Q"), left, right);
            } else {
                test_data.input_writeln(std::string("R"), arr[0], arr[2]);
            }
        }

        // test_data.output_gen("dr.exe");
    }
    return 0;
}