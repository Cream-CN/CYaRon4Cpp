// Corresponds to cyaron/examples/test2.py: a random tree written with a custom
// edge formatter, once in place and once shuffled.
// SPDX-License-Identifier: LGPL-3.0-or-later
#include <string>

#include <cyaron/cyaron.hpp>

using namespace cyaron;

int main(int argc, char** argv) {
    process_args(argc, argv);

    const std::vector<int> n_table = ati({0, 7, 50});

    for (int i = 1; i <= 2; ++i) {
        IO test_data({.file_prefix = "tree", .data_id = i});
        const int n = n_table[static_cast<std::size_t>(i)];
        test_data.input_writeln(n);

        const Graph graph = Graph::tree(n, 0.3, 0.3);
        const auto oper = [](const Edge& edge) {
            return std::to_string(edge.start) + " " + std::to_string(edge.end);
        };
        test_data.input_writeln(graph.to_str({.output = oper}));
        test_data.input_writeln("============Shuffle============");
        test_data.input_writeln(graph.to_str({.shuffle = true, .output = oper}));

        // test_data.output_gen("~/Downloads/std_binary");
    }
    return 0;
}