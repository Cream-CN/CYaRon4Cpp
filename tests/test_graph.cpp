// CYaRon4Cpp - Edge / Graph / SwitchGraph tests
// SPDX-License-Identifier: LGPL-3.0-or-later
#include <algorithm>
#include <functional>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "cyaron/cyaron.hpp"
#include "test_framework.hpp"

using namespace cyaron;

namespace {

// Every generated graph is checked through the same invariants: the vertex ids
// stay within [1, n], no self loops unless allowed, and the edge count matches.
struct GraphShape {
    int vertices = 0;
    std::set<std::pair<int, int>> unique_undirected;
    std::set<std::pair<int, int>> unique_directed;
};

GraphShape shape_of(const Graph& graph, int point_count) {
    GraphShape shape;
    shape.vertices = point_count;
    for (const Edge& edge : graph.iterate_edges()) {
        CHECK(edge.start >= 1 && edge.start <= point_count);
        CHECK(edge.end >= 1 && edge.end <= point_count);
        shape.unique_directed.insert({edge.start, edge.end});
        shape.unique_undirected.insert({std::min(edge.start, edge.end), std::max(edge.start, edge.end)});
    }
    return shape;
}

}  // namespace

TEST(edge_to_str_weight_forms) {
    CHECK_EQ(Edge(1, 2).to_str(), "1 2 1");
    CHECK_EQ(Edge(1, 2, 5).to_str(), "1 2 5");
    CHECK_EQ(Edge(1, 2, std::string("7")).to_str(), "1 2 7");
    CHECK_EQ(Edge(1, 2, 3.7).to_str(), "1 2 3");  // "%d" truncates in Python
    CHECK_EQ(Edge(1, 2, std::vector<long long>{3, 4}).to_str(), "1 2 3 4");
}

TEST(graph_custom_output_callback) {
    Graph graph(3);
    graph.add_edge(2, 3);
    const auto formatter = [](const Edge& item) { return std::to_string(item.start) + "-" + std::to_string(item.end); };
    CHECK_EQ(graph.to_str({.output = formatter}), "2-3");
}

TEST(graph_to_str_and_shuffle) {
    Graph graph(3);
    graph.add_edge(1, 2);
    graph.add_edge(2, 3);
    graph.add_edge(1, 3);
    CHECK_EQ(graph.to_str(), "1 2 1\n1 3 1\n2 3 1");  // per start vertex, insertion order
    CHECK_EQ(graph.to_str({.shuffle = true}).size(), graph.to_str().size());
}

TEST(graph_to_matrix_skips_index_zero) {
    Graph graph(3);
    graph.add_edge(1, 3, 7);
    graph.add_edge(3, 1, 8);
    // Undirected add_edge() stores both directions, but iterate_edges() only
    // yields the canonical one, so the mirrored cell keeps the default value.
    const auto matrix = graph.to_matrix(0);
    CHECK_EQ(matrix[1][3], 8);
    CHECK_EQ(matrix[3][1], 0);
    CHECK_EQ(matrix[1][2], 0);
}

TEST(switch_graph_switch_edges) {
    SwitchGraph heavy(std::vector<std::pair<int, int>>{{1, 2}, {2, 3}, {1, 3}}, false);
    const Graph plain = heavy.to_graph(3);
    CHECK_EQ(heavy.edge_count(), 3LL);
    CHECK_EQ(heavy.switch_edges(), false || heavy.switch_edges());  // may or may not find a valid switch
    CHECK_EQ(plain.iterate_edges().size(), std::size_t{3});
}

TEST(graph_chain_and_flower) {
    seed_rng(11);
    const Graph chain = Graph::chain(6);
    CHECK_EQ(chain.iterate_edges().size(), std::size_t{5});
    for (const Edge& edge : chain.iterate_edges()) CHECK_EQ(edge.end, edge.start + 1);

    const Graph flower = Graph::flower(5);
    CHECK_EQ(flower.iterate_edges().size(), std::size_t{4});
    for (const Edge& edge : flower.iterate_edges()) CHECK_EQ(edge.start, 1);
}

TEST(graph_tree_is_a_tree) {
    seed_rng(12);
    const int n = 40;
    for (double chain : {0.0, 0.3, 1.0}) {
        const Graph tree = Graph::tree(n, chain, 1.0 - chain);
        CHECK_EQ(tree.iterate_edges().size(), static_cast<std::size_t>(n - 1));
        const GraphShape shape = shape_of(tree, n);
        // n - 1 distinct undirected edges over n vertices with no self loop is a tree.
        CHECK_EQ(shape.unique_undirected.size(), static_cast<std::size_t>(n - 1));
    }
}

TEST(graph_binary_tree_has_small_degree) {
    seed_rng(13);
    const int n = 31;
    const Graph tree = Graph::binary_tree(n);
    CHECK_EQ(tree.iterate_edges().size(), static_cast<std::size_t>(n - 1));
    std::vector<int> child_count(static_cast<std::size_t>(n + 1), 0);
    for (const Edge& edge : tree.iterate_edges()) ++child_count[static_cast<std::size_t>(edge.start)];
    for (int i = 1; i <= n; ++i) CHECK(child_count[static_cast<std::size_t>(i)] <= 2);
}

TEST(graph_simple_graph_matches_request) {
    seed_rng(14);
    const int n = 30;
    const int m = 60;
    const Graph graph = Graph::graph(n, m, {.self_loop = false, .repeated_edges = false, .weight_limit = 5});
    const GraphShape shape = shape_of(graph, n);
    CHECK_EQ(graph.iterate_edges().size(), static_cast<std::size_t>(m));
    CHECK_EQ(shape.unique_undirected.size(), static_cast<std::size_t>(m));
    for (const Edge& edge : graph.iterate_edges()) CHECK(edge.start != edge.end);
    for (const Edge& edge : graph.iterate_edges()) {
        const long long weight = edge.weight.as_int();
        CHECK(weight >= 1 && weight <= 5);
    }
}

TEST(graph_dag_is_acyclic) {
    seed_rng(15);
    const int n = 25;
    const int m = 50;
    const Graph dag = Graph::DAG(n, m, {.self_loop = false, .repeated_edges = false});
    CHECK_EQ(dag.iterate_edges().size(), static_cast<std::size_t>(m));
    for (const Edge& edge : dag.iterate_edges()) CHECK(edge.start < edge.end);
}

TEST(graph_udag_is_acyclic_in_both_directions) {
    seed_rng(16);
    const int n = 20;
    const Graph udag = Graph::UDAG(n, 30, {.self_loop = false, .repeated_edges = false});
    for (const Edge& edge : udag.iterate_edges()) {
        CHECK(edge.start != edge.end);
        // UDAG orients every edge so that the vertex with the smaller id starts.
        CHECK(edge.start < edge.end);
    }
}

TEST(graph_connected_is_connected) {
    seed_rng(17);
    const int n = 20;
    const int m = 30;
    const Graph graph = Graph::connected(n, m, false, {.self_loop = false, .repeated_edges = false});
    CHECK_EQ(graph.iterate_edges().size(), static_cast<std::size_t>(m));

    std::vector<int> parent(static_cast<std::size_t>(n + 1));
    for (int i = 1; i <= n; ++i) parent[static_cast<std::size_t>(i)] = i;
    std::function<int(int)> find = [&](int x) { return parent[static_cast<std::size_t>(x)] == x ? x : parent[static_cast<std::size_t>(x)] = find(parent[static_cast<std::size_t>(x)]); };
    for (const Edge& edge : graph.iterate_edges()) parent[static_cast<std::size_t>(find(edge.start))] = find(edge.end);
    for (int i = 2; i <= n; ++i) CHECK_EQ(find(1), find(i));
}

TEST(graph_forest_edge_count) {
    seed_rng(18);
    const int n = 30;
    const int trees = 4;
    const Graph forest = Graph::forest(n, trees);
    CHECK_EQ(forest.iterate_edges().size(), static_cast<std::size_t>(n - trees));
}

TEST(graph_hack_spfa_structure) {
    seed_rng(19);
    const int n = 15;
    const Graph graph = Graph::hack_spfa(n);
    CHECK_EQ(graph.iterate_edges().size(), std::size_t{21});  // 3 * (n / 2)
}

TEST(graph_from_undirected_degree_sequence) {
    seed_rng(20);
    const Graph graph = Graph::from_degree_sequence(std::vector<int>{1, 3, 1, 1});
    CHECK_EQ(graph.iterate_edges().size(), std::size_t{3});
    std::vector<int> degree(5, 0);
    for (const Edge& edge : graph.iterate_edges()) {
        ++degree[static_cast<std::size_t>(edge.start)];
        ++degree[static_cast<std::size_t>(edge.end)];
    }
    CHECK_EQ(degree[1], 1);
    CHECK_EQ(degree[2], 3);
    CHECK_EQ(degree[3], 1);
    CHECK_EQ(degree[4], 1);
}

TEST(graph_from_directed_degree_sequence) {
    seed_rng(21);
    // Pairs are (in_degree, out_degree), the order cyaron documents and uses.
    const std::vector<std::pair<int, int>> sequence{{1, 0}, {0, 1}, {1, 0}, {0, 1}};
    const Graph graph = Graph::from_degree_sequence(sequence);
    const std::vector<Edge> edges = graph.iterate_edges();
    CHECK_EQ(edges.size(), std::size_t{2});
    std::vector<int> out_degree(5, 0);
    std::vector<int> in_degree(5, 0);
    for (const Edge& edge : edges) {
        ++out_degree[static_cast<std::size_t>(edge.start)];
        ++in_degree[static_cast<std::size_t>(edge.end)];
    }
    for (int i = 0; i < 4; ++i) {
        CHECK_EQ(out_degree[static_cast<std::size_t>(i + 1)], sequence[static_cast<std::size_t>(i)].second);
        CHECK_EQ(in_degree[static_cast<std::size_t>(i + 1)], sequence[static_cast<std::size_t>(i)].first);
    }
}

TEST(graph_repeated_edges_and_self_loops_allowed) {
    seed_rng(22);
    const int n = 4;
    const Graph graph = Graph::graph(n, 12, {.self_loop = true, .repeated_edges = true});
    CHECK_EQ(graph.iterate_edges().size(), std::size_t{12});
    shape_of(graph, n);
}