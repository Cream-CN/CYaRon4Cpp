// Corresponds to cyaron/examples/test3.py: a graph that breaks SPFA, with a
// two-integer weight vector produced by a weight generator.
// SPDX-License-Identifier: LGPL-3.0-or-later
#include <string>
#include <vector>

#include <cyaron/cyaron.hpp>

using namespace cyaron;

int main(int argc, char** argv) {
    process_args(argc, argv);

    const std::vector<int> n_table = ati({0, 7, 8});

    for (int i = 1; i <= 2; ++i) {
        IO test_data({.file_prefix = "spfa", .data_id = i});
        const int n = n_table[static_cast<std::size_t>(i)];
        test_data.input_writeln(n);

        const Graph graph = Graph::hack_spfa(
            n, {.weight_gen = [] { return Weight(std::vector<long long>{randint(3, 5), randint(1, 10)}); }});

        const auto oper = [](const Edge& edge) {
            return std::to_string(edge.start) + " " + std::to_string(edge.end) + "  weight=" + edge.weight.str();
        };
        test_data.input_writeln(graph.to_str({.output = oper}));
        test_data.input_writeln("============Shuffle============");
        test_data.input_writeln(graph.to_str({.shuffle = true, .output = oper}));

        // test_data.output_gen("~/Downloads/std_binary");
    }
    return 0;
}