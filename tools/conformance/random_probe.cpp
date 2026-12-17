// Differential probe for the random-dependent generators. Prints one
// [section] block per case; random_probe.py runs the same calls on upstream
// cyaron with the same string seed (argv[1], as --randseed=... passes it).
// Every block must match byte for byte except regex.regular and
// regex.regular_list: upstream leaves those to xeger's own unseeded Random(),
// while this port expands them on a snapshot of the seeded engine.
// SPDX-License-Identifier: LGPL-3.0-or-later
#include <cyaron/cyaron.hpp>

#include <cstdio>
#include <string>
#include <vector>

using namespace cyaron;

static void row(const char* name, const std::string& value) {
    std::printf("[%s]\n%s\n", name, value.c_str());
}

static std::string vec2(const std::vector<std::vector<long long>>& v) {
    std::string out;
    for (const auto& r : v) {
        for (std::size_t i = 0; i < r.size(); ++i) {
            if (i) out += " ";
            out += std::to_string(r[i]);
        }
        out += "\n";
    }
    return out;
}

static std::string vec2f(const std::vector<std::vector<double>>& v) {
    std::string out;
    for (const auto& r : v) {
        for (std::size_t i = 0; i < r.size(); ++i) {
            if (i) out += " ";
            out += cyaron::str(r[i]);
        }
        out += "\n";
    }
    return out;
}

static void probe_vector() {
    row("vector.repeatable", vec2(Vector::random(8, {Range(1, 10), Range(1, 10)}, VectorRandomMode::repeatable)));
    row("vector.unique_hash", vec2(Vector::random(8, {Range(1, 10), Range(1, 10)}, VectorRandomMode::unique)));
    row("vector.unique_shuffle", vec2(Vector::random(8, {Range(3), Range(3)}, VectorRandomMode::unique)));
    row("vector.float", vec2f(Vector::random_float_vector(4, {Range(1, 10), Range(-5, 5)})));
}

static void probe_string() {
    row("string.random", String::random(12));
    row("string.random_range", String::random({5, 15}, "0123456789abcdef"));
    row("string.random_list", String::random(10, std::vector<std::string>{"ab", "cd", "ef"}));
    row("string.random_null", String::random(nullptr, std::vector<std::string>{"ab", "cd", "ef"}));
    row("string.sentence", String::random_sentence(6));
    {
        SentenceOptions options;
        options.word_length_range = {2, 5};
        options.first_letter_uppercase = false;
        options.charset = "abc";
        options.word_separators = std::nullopt;
        options.sentence_terminators = std::nullopt;
        row("string.sentence_opts", String::random_sentence({3, 6}, options));
    }
    row("string.paragraph", String::random_paragraph(3));
    {
        ParagraphOptions options;
        options.termination_percentage = 0.5;
        options.sentence_joiners = " | ";
        options.sentence_separators = std::nullopt;
        options.sentence_terminators = std::string(".");
        options.word_length_range = {2, 4};
        row("string.paragraph_opts", String::random_paragraph({2, 4}, options));
    }
}

static void probe_regex() {
    row("regex.regular", String::random_regular("[a-c]{3,5}\\d+"));
    row("regex.regular_list", String::random_regular(std::vector<std::string>{"[ab]{2,4}", "x[0-9]+"}));
    std::string out;
    for (int i = 0; i < 4; ++i) out += cyaron::str(cyaron::random()) + "\n";
    row("regex.stream_after", out);
}

static void probe_graph() {
    GraphOptions o1;
    o1.directed = false; o1.self_loop = false; o1.repeated_edges = false; o1.weight_limit = WeightLimit(1, 10);
    Graph g1 = Graph::graph(8, 15, o1);
    row("graph.simple", g1.to_str());
    row("graph.simple_shuffled", g1.to_str(ToStrOptions{.shuffle = true}));

    GraphOptions o2;
    o2.directed = true; o2.self_loop = true; o2.repeated_edges = true; o2.weight_limit = WeightLimit(5);
    Graph g2 = Graph::graph(6, 10, o2);
    row("graph.directed", g2.to_str());
    row("graph.directed_shuffled", g2.to_str(ToStrOptions{.shuffle = true}));

    TreeOptions t1; t1.weight_limit = WeightLimit(1, 5);
    row("graph.chain", Graph::chain(8, t1).to_str());
    row("graph.flower", Graph::flower(8, t1).to_str());
    row("graph.tree", Graph::tree(10, 0.3, 0.2, t1).to_str());
    row("graph.tree_directed", Graph::tree(9, 0.2, 0.3, TreeOptions{.directed = true, .weight_limit = WeightLimit(1, 5)}).to_str());

    BinaryTreeOptions b1; b1.weight_limit = WeightLimit(1, 5);
    row("graph.binary_tree", Graph::binary_tree(12, 0.2, 0.3, b1).to_str());

    GraphOptions o3;
    o3.loop = true; o3.repeated_edges = false; o3.self_loop = false; o3.weight_limit = WeightLimit(1, 5);
    row("graph.dag", Graph::DAG(8, 15, o3).to_str());

    GraphOptions o4;
    o4.repeated_edges = false; o4.self_loop = true; o4.weight_limit = WeightLimit(1, 5);
    row("graph.udag", Graph::UDAG(8, 15, o4).to_str());

    HackSpfaOptions h1; h1.extra_edge = 4; h1.weight_limit = WeightLimit(1, 3);
    row("graph.hack_spfa_odd", Graph::hack_spfa(9, h1).to_str());
    HackSpfaOptions h2; h2.directed = true; h2.extra_edge = 5; h2.weight_limit = WeightLimit(1, 3);
    row("graph.hack_spfa_even", Graph::hack_spfa(10, h2).to_str());

    TreeOptions t2; t2.weight_limit = WeightLimit(1, 2);
    row("graph.forest", Graph::forest(10, 3, t2).to_str());

    DegreeSequenceOptions d1; d1.weight_limit = WeightLimit(1, 5);
    row("graph.degree_undirected",
        Graph::from_degree_sequence(std::vector<int>{3, 3, 2, 2, 2, 2, 2, 2}, 25, d1).to_str());
    DegreeSequenceOptions d2; d2.weight_limit = WeightLimit(1, 5);
    row("graph.degree_directed",
        Graph::from_degree_sequence(
            std::vector<std::pair<int, int>>{{1, 2}, {2, 1}, {2, 2}, {1, 1}, {2, 3}, {3, 2}, {1, 2}, {2, 1}}, 25, d2)
            .to_str());
}

static std::string pairs_str(const std::vector<std::pair<int, int>>& edges) {
    std::string out;
    for (const auto& e : edges) out += std::to_string(e.first) + " " + std::to_string(e.second) + "\n";
    return out;
}

static void probe_switch_graph() {
    SwitchGraph sg(std::vector<std::pair<int, int>>{{1, 2}, {2, 3}, {1, 3}, {2, 4}, {3, 4}, {1, 4}}, false);
    std::string out = pairs_str(sg.get_edges());
    for (int i = 0; i < 15; ++i) {
        const bool ok = sg.switch_edges(false, false);
        out += (ok ? "T " : "F ") + std::to_string(sg.edge_count()) + "\n";
        out += pairs_str(sg.get_edges());
    }
    row("switch.undirected_seq", out);

    SwitchGraph sg2(std::vector<std::pair<int, int>>{{1, 2}, {2, 3}, {3, 4}, {1, 4}, {1, 3}}, false);
    out = pairs_str(sg2.get_edges());
    for (int i = 0; i < 12; ++i) {
        bool has = false;
        for (const auto& e : sg2.get_edges()) has = has || (e.first == 1 && e.second == 2);
        if (has) {
            sg2.remove(1, 2);
            sg2.insert(2, 1);
        } else {
            sg2.insert(1, 2);
        }
        const bool ok = sg2.switch_edges(true, true);
        out += (ok ? "T " : "F ") + std::to_string(sg2.edge_count()) + "\n";
        out += pairs_str(sg2.get_edges());
    }
    row("switch.remove_insert", out);

    SwitchGraph dg = SwitchGraph::from_directed_degree_sequence(
        {{1, 2}, {2, 1}, {1, 2}, {2, 1}, {2, 3}, {3, 2}, {1, 2}, {2, 1}}, false, false);
    out = pairs_str(dg.get_edges());
    for (int i = 0; i < 20; ++i) {
        const bool ok = dg.switch_edges(false, false);
        out += (ok ? "T " : "F ") + std::to_string(dg.edge_count()) + "\n";
        out += pairs_str(dg.get_edges());
    }
    row("switch.directed_from_degree", out);
}

static void probe_polygon() {
    ConvexHullOptions c1;
    row("polygon.convex_hull", Polygon::convex_hull(12, c1).to_str());
    ConvexHullOptions c2; c2.strict = true;
    row("polygon.convex_hull_strict", Polygon::convex_hull(10, c2).to_str());
    row("polygon.simple", Polygon::simple_polygon({{0, 0}, {3, 1}, {1, 4}, {5, 2}, {2, -1}}).to_str());
}

static void probe_query() {
    RangeQueryOptions q1; q1.mode = RangeQueryRandomMode::ALLOW_EQUAL; q1.big_query = 0.3;
    row("query.allow_equal", RangeQuery::random(5, {Range(10), Range(3, 8)}, q1).to_str());
    RangeQueryOptions q2; q2.mode = RangeQueryRandomMode::LESS; q2.big_query = 0.5;
    q2.weight_generator = [](int idx, const std::vector<long long>& l, const std::vector<long long>& r) {
        return std::vector<long long>{idx, l[0] + r[0]};
    };
    row("query.less_weight", RangeQuery::random(6, {Range(12), Range(4, 9)}, q2).to_str());
}

static void probe_math() {
    std::string out;
    for (unsigned long long n : {97ULL, 1000000007ULL, 2305843009213693951ULL, 3215031751ULL, 341550071728321ULL}) {
        out += (miller_rabin(n) ? "T " : "F ");
        out += cyaron::str(cyaron::random()) + "\n";
    }
    row("math.miller_rabin_stream", out);
}

int main(int argc, char** argv) {
    if (argc < 2) return 2;
    const std::string base = argv[1];
    seed_rng(base + ":vector"); probe_vector();
    seed_rng(base + ":string"); probe_string();
    seed_rng(base + ":regex"); probe_regex();
    seed_rng(base + ":graph"); probe_graph();
    seed_rng(base + ":switch"); probe_switch_graph();
    seed_rng(base + ":polygon"); probe_polygon();
    seed_rng(base + ":query"); probe_query();
    seed_rng(base + ":math"); probe_math();
    return 0;
}
