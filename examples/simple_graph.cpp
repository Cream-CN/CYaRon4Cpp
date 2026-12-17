// Corresponds to cyaron/examples/test_simple_graph.py: write a weighted
// undirected graph for a shortest-path problem.
// SPDX-License-Identifier: LGPL-3.0-or-later
#include <cyaron/cyaron.hpp>

using namespace cyaron;

int main(int argc, char** argv) {
    process_args(argc, argv);

    const std::vector<int> n_table = ati({0, 7, 50});    // vertices
    const std::vector<int> m_table = ati({0, 11, 100});  // edges

    for (int i = 1; i <= 2; ++i) {
        IO test_data({.file_prefix = "heat", .data_id = i});

        const int n = n_table[static_cast<std::size_t>(i)];
        const int m = m_table[static_cast<std::size_t>(i)];
        const int s = randint(1, n);
        const int t = randint(1, n);
        test_data.input_writeln(n, m, s, t);

        const Graph graph =
            Graph::graph(n, m, {.self_loop = false, .repeated_edges = false, .weight_limit = 5});
        test_data.input_writeln(graph.to_str({.shuffle = true}));

        // test_data.output_gen("~/Downloads/std_binary");
    }
    return 0;
}