// CYaRon4Cpp - Edge / Graph / SwitchGraph / GraphMatrix, mirrors cyaron/graph.py
// SPDX-License-Identifier: LGPL-3.0-or-later
#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <functional>
#include <list>
#include <map>
#include <optional>
#include <set>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

#include "cyaron/random.hpp"
#include "cyaron/str.hpp"
#include "cyaron/weight.hpp"

namespace cyaron {

// (int, int) or int weight limit: an int x means (1, x), as in cyaron.
class WeightLimit {
public:
    WeightLimit() = default;
    WeightLimit(long long value) : low_(1), high_(value) {}
    WeightLimit(long long low, long long high) : low_(low), high_(high) {}

    long long low() const { return low_; }
    long long high() const { return high_; }

private:
    long long low_ = 1;
    long long high_ = 1;
};

class Edge {
public:
    int start = 0;
    int end = 0;
    Weight weight;

    Edge() = default;
    Edge(int u, int v, Weight w = 1) : start(u), end(v), weight(std::move(w)) {}

    // "u v w", the "%d %d %d" of Edge.__str__.
    std::string to_str() const {
        return detail::py_repr_signed(start) + " " + detail::py_repr_signed(end) + " " + weight.str();
    }

    static std::string unweighted_edge(const Edge& edge) {
        return detail::py_repr_signed(edge.start) + " " + detail::py_repr_signed(edge.end);
    }
};

inline std::string to_string(const Edge& edge) { return edge.to_str(); }

class Graph;

struct ToStrOptions {
    bool shuffle = false;
    std::function<std::string(const Edge&)> output;
};

struct TreeOptions {
    std::optional<bool> directed;
    WeightLimit weight_limit{1, 1};
    std::function<Weight()> weight_gen;
    std::function<int(int)> father_gen;
};

struct GraphOptions {
    std::optional<bool> directed;
    std::optional<bool> self_loop;
    std::optional<bool> repeated_edges;
    WeightLimit weight_limit{1, 1};
    std::function<Weight()> weight_gen;
    std::optional<bool> loop;
};

struct BinaryTreeOptions {
    std::optional<bool> directed;
    WeightLimit weight_limit{1, 1};
    std::function<Weight()> weight_gen;
};

struct HackSpfaOptions {
    std::optional<bool> directed;
    int extra_edge = 2;
    WeightLimit weight_limit{1, 1};
    std::function<Weight()> weight_gen;
};

struct DegreeSequenceOptions {
    bool self_loop = false;
    bool repeated_edges = false;
    WeightLimit weight_limit{1, 1};
    std::function<Weight()> weight_gen;
    long long iter_limit = 1000000;
};

class Graph {
public:
    bool directed = false;
    std::vector<std::vector<Edge>> edges;  // 1-indexed, edges[0] is unused
    int offset = 0;                        // set by Merger

    Graph() = default;
    explicit Graph(int point_count, bool is_directed = false) : directed(is_directed) {
        if (point_count < 0) point_count = 0;
        edges.resize(static_cast<std::size_t>(point_count) + 1);
    }

    long long edge_count() const { return static_cast<long long>(iterate_edges().size()); }

    std::vector<Edge> iterate_edges() const {
        std::vector<Edge> out;
        for (const auto& node : edges) {
            for (const auto& edge : node) {
                if (edge.end >= edge.start || directed) out.push_back(edge);
            }
        }
        return out;
    }

    std::string to_str(const ToStrOptions& options = {}) const {
        auto format = [&options](const Edge& edge) {
            return options.output ? options.output(edge) : edge.to_str();
        };
        std::string out;
        auto append = [&out, &format](const Edge& edge) {
            if (!out.empty()) out.push_back('\n');
            out += format(edge);
        };
        if (options.shuffle) {
            std::vector<int> new_node_id;
            new_node_id.reserve(edges.size() > 0 ? edges.size() - 1 : 0);
            for (std::size_t i = 1; i < edges.size(); ++i) new_node_id.push_back(static_cast<int>(i));
            shuffle(new_node_id);
            new_node_id.insert(new_node_id.begin(), 0);
            std::vector<Edge> buffer;
            for (const auto& edge : iterate_edges()) {
                buffer.emplace_back(new_node_id[static_cast<std::size_t>(edge.start)],
                                    new_node_id[static_cast<std::size_t>(edge.end)], edge.weight);
            }
            shuffle(buffer);
            for (auto& edge : buffer) {
                if (!directed && randint(0, 1) == 0) std::swap(edge.start, edge.end);
                append(edge);
            }
        } else {
            for (const auto& edge : iterate_edges()) append(edge);
        }
        return out;
    }

    std::string str() const { return to_str(); }

    void add_edge(int x, int y, Weight weight = 1) {
        add_one_edge(x, y, weight);
        if (!directed && x != y) add_one_edge(y, x, weight);
    }

    template <class T = long long>
    class Matrix;

    template <class T = long long>
    Matrix<T> to_matrix(T default_value = T(-1), std::function<T(T, const Edge&)> merge = nullptr) const;

    // ---- factory methods -------------------------------------------------
    static Graph chain(int point_count, const TreeOptions& options = {}) {
        return tree(point_count, 1, 0, options);
    }

    static Graph flower(int point_count, const TreeOptions& options = {}) {
        return tree(point_count, 0, 1, options);
    }

    static Graph tree(int point_count, double chain = 0, double flower = 0, const TreeOptions& options = {}) {
        const bool is_directed = options.directed.value_or(false);
        auto weight_gen = make_weight_gen(options.weight_limit, options.weight_gen);
        auto father_gen = options.father_gen
                              ? options.father_gen
                              : std::function<int(int)>([](int cur) { return static_cast<int>(randrange(1, cur)); });

        if (!(0 <= chain && chain <= 1) || !(0 <= flower && flower <= 1)) {
            throw std::runtime_error("chain and flower must be between 0 and 1");
        }
        if (chain + flower > 1) throw std::runtime_error("chain plus flower must be smaller than 1");

        Graph graph(point_count, is_directed);
        int chain_count = static_cast<int>((point_count - 1) * chain);
        int flower_count = static_cast<int>((point_count - 1) * flower);
        if (chain_count > point_count - 1) chain_count = point_count - 1;
        if (chain_count + flower_count > point_count - 1) flower_count = point_count - 1 - chain_count;
        const int random_count = point_count - 1 - chain_count - flower_count;

        for (int i = 2; i <= chain_count + 1; ++i) graph.add_edge(i - 1, i, weight_gen());
        for (int i = chain_count + 2; i <= chain_count + flower_count + 1; ++i) graph.add_edge(1, i, weight_gen());
        for (int i = point_count - random_count + 1; i <= point_count; ++i) {
            const int u = father_gen(i);
            graph.add_edge(u, i, weight_gen());
        }
        return graph;
    }

    static Graph binary_tree(int point_count, double left = 0, double right = 0,
                             const BinaryTreeOptions& options = {}) {
        const bool is_directed = options.directed.value_or(false);
        auto weight_gen = make_weight_gen(options.weight_limit, options.weight_gen);

        if (!(0 <= left && left <= 1) || !(0 <= right && right <= 1)) {
            throw std::runtime_error("left and right must be between 0 and 1");
        }
        if (left + right > 1) throw std::runtime_error("left plus right must be smaller than 1");

        std::vector<int> can_left{1};
        std::vector<int> can_right{1};
        Graph graph(point_count, is_directed);
        for (int i = 2; i <= point_count; ++i) {
            const double edge_pos = random();
            int node = 0;
            if (edge_pos < left || (left + right < edge_pos && edge_pos <= (1.0 - left - right) / 2)) {
                const int point_index = static_cast<int>(randint(0, static_cast<int>(can_left.size()) - 1));
                node = can_left[static_cast<std::size_t>(point_index)];
                const int del_last_node = can_left.back();
                can_left.pop_back();
                if (point_index < static_cast<int>(can_left.size())) {
                    can_left[static_cast<std::size_t>(point_index)] = del_last_node;
                }
            } else {
                const int point_index = static_cast<int>(randint(0, static_cast<int>(can_right.size()) - 1));
                node = can_right[static_cast<std::size_t>(point_index)];
                const int del_last_node = can_right.back();
                can_right.pop_back();
                if (point_index < static_cast<int>(can_right.size())) {
                    can_right[static_cast<std::size_t>(point_index)] = del_last_node;
                }
            }
            graph.add_edge(node, i, weight_gen());
            can_left.push_back(i);
            can_right.push_back(i);
        }
        return graph;
    }

    static Graph graph(int point_count, int edge_count, const GraphOptions& options = {}) {
        const bool is_directed = options.directed.value_or(false);
        const bool self_loop = options.self_loop.value_or(true);
        const bool repeated_edges = options.repeated_edges.value_or(true);
        if (!repeated_edges) {
            const long long max_edge = _calc_max_edge(point_count, is_directed, self_loop);
            if (edge_count > max_edge) throw_edge_limit(point_count, max_edge);
        }
        auto weight_gen = make_weight_gen(options.weight_limit, options.weight_gen);

        Graph graph(point_count, is_directed);
        std::set<std::pair<int, int>> used_edges;
        int i = 0;
        while (i < edge_count) {
            const int u = static_cast<int>(randint(1, point_count));
            const int v = static_cast<int>(randint(1, point_count));
            if ((!self_loop && u == v) || (!repeated_edges && used_edges.count({u, v}) != 0)) continue;
            graph.add_edge(u, v, weight_gen());
            if (!repeated_edges) {
                used_edges.insert({u, v});
                if (!is_directed) used_edges.insert({v, u});
            }
            ++i;
        }
        return graph;
    }

    static Graph DAG(int point_count, int edge_count, const GraphOptions& options = {}) {
        if (edge_count < point_count - 1) {
            throw std::runtime_error("the number of edges of connected graph must more than the number of nodes - 1");
        }
        const bool self_loop = options.self_loop.value_or(false);
        const bool repeated_edges = options.repeated_edges.value_or(true);
        const bool loop = options.loop.value_or(false);
        if (!repeated_edges) {
            const long long max_edge = _calc_max_edge(point_count, !loop, self_loop);
            if (edge_count > max_edge) throw_edge_limit(point_count, max_edge);
        }
        auto weight_gen = make_weight_gen(options.weight_limit, options.weight_gen);

        std::set<std::pair<int, int>> used_edges;
        TreeOptions tree_options;
        tree_options.weight_limit = options.weight_limit;
        tree_options.weight_gen = weight_gen;
        const std::vector<Edge> edge_buf = Graph::tree(point_count, 0, 0, tree_options).iterate_edges();
        Graph graph(point_count, true);

        for (auto edge : edge_buf) {
            if (loop && randint(1, 2) == 1) std::swap(edge.start, edge.end);
            graph.add_edge(edge.start, edge.end, edge.weight);
            if (!repeated_edges) used_edges.insert({edge.start, edge.end});
        }

        int i = point_count - 1;
        while (i < edge_count) {
            int u = static_cast<int>(randint(1, point_count));
            int v = static_cast<int>(randint(1, point_count));
            if (!loop && u > v) std::swap(u, v);
            if ((!self_loop && u == v) || (!repeated_edges && used_edges.count({u, v}) != 0)) continue;
            graph.add_edge(u, v, weight_gen());
            if (!repeated_edges) used_edges.insert({u, v});
            ++i;
        }
        return graph;
    }

    static Graph UDAG(int point_count, int edge_count, const GraphOptions& options = {}) {
        if (edge_count < point_count - 1) {
            throw std::runtime_error("the number of edges of connected graph must more than the number of nodes - 1");
        }
        const bool self_loop = options.self_loop.value_or(true);
        const bool repeated_edges = options.repeated_edges.value_or(true);
        if (!repeated_edges) {
            const long long max_edge = _calc_max_edge(point_count, false, self_loop);
            if (edge_count > max_edge) throw_edge_limit(point_count, max_edge);
        }
        auto weight_gen = make_weight_gen(options.weight_limit, options.weight_gen);

        std::set<std::pair<int, int>> used_edges;
        TreeOptions tree_options;
        tree_options.weight_limit = options.weight_limit;
        tree_options.weight_gen = weight_gen;
        tree_options.directed = false;
        Graph graph = Graph::tree(point_count, 0, 0, tree_options);

        for (const auto& edge : graph.iterate_edges()) {
            if (!repeated_edges) {
                used_edges.insert({edge.start, edge.end});
                used_edges.insert({edge.end, edge.start});
            }
        }

        int i = point_count - 1;
        while (i < edge_count) {
            const int u = static_cast<int>(randint(1, point_count));
            const int v = static_cast<int>(randint(1, point_count));
            if ((!self_loop && u == v) || (!repeated_edges && used_edges.count({u, v}) != 0)) continue;
            graph.add_edge(u, v, weight_gen());
            if (!repeated_edges) {
                used_edges.insert({u, v});
                used_edges.insert({v, u});
            }
            ++i;
        }
        return graph;
    }

    static Graph connected(int point_count, int edge_count, bool directed = false,
                           const GraphOptions& options = {}) {
        if (directed) return Graph::DAG(point_count, edge_count, options);
        return Graph::UDAG(point_count, edge_count, options);
    }

    static Graph hack_spfa(int point_count, const HackSpfaOptions& options = {}) {
        const bool is_directed = options.directed.value_or(false);
        const int extra_edge = options.extra_edge;
        auto weight_gen = make_weight_gen(options.weight_limit, options.weight_gen);

        double point_to_skip = point_count + 3;
        Graph graph(point_count, is_directed);
        if (point_count % 2 == 1) point_to_skip = point_count / 2.0 + 1;
        const int half = point_count / 2;

        for (int i = 1; i < half; ++i) {
            int x = i;
            int y = i + 1;
            graph.add_edge(x + (x >= point_to_skip ? 1 : 0), y + (y >= point_to_skip ? 1 : 0), weight_gen());
            x = i + half;
            y = i + half + 1;
            graph.add_edge(x + (x >= point_to_skip ? 1 : 0), y + (y >= point_to_skip ? 1 : 0), weight_gen());
        }
        for (int i = 1; i <= half; ++i) {
            int x = i;
            int y = i + half;
            graph.add_edge(x + (x >= point_to_skip ? 1 : 0), y + (y >= point_to_skip ? 1 : 0), weight_gen());
        }
        for (int i = 0; i < extra_edge; ++i) {
            const int u = static_cast<int>(randint(1, point_count));
            const int v = static_cast<int>(randint(1, point_count));
            graph.add_edge(u, v, weight_gen());
        }
        return graph;
    }

    static Graph from_degree_sequence(const std::vector<int>& degree_sequence,
                                      std::optional<int> n_iter = std::nullopt,
                                      const DegreeSequenceOptions& options = {});

    static Graph from_degree_sequence(const std::vector<std::pair<int, int>>& degree_sequence,
                                      std::optional<int> n_iter = std::nullopt,
                                      const DegreeSequenceOptions& options = {});

    static Graph forest(int point_count, int tree_count, const TreeOptions& options = {}) {
        if (tree_count <= 0 || tree_count > point_count) {
            throw std::invalid_argument("tree_count must be between 1 and point_count");
        }
        Graph tree = Graph::tree(point_count, 0, 0, options);
        const std::vector<Edge> tree_edges = tree.iterate_edges();
        Graph result(point_count, tree.directed);
        const std::vector<Edge> need_add =
            sample(tree_edges, tree_edges.size() - static_cast<std::size_t>(tree_count) + 1);
        for (const auto& edge : need_add) result.add_edge(edge.start, edge.end, edge.weight);
        return result;
    }

    static long long _calc_max_edge(long long point_count, bool directed, bool self_loop) {
        long long max_edge = point_count * (point_count - 1);
        if (!directed) max_edge /= 2;
        if (self_loop) max_edge += point_count;
        return max_edge;
    }

    static double _estimate_comb(long long n, long long k) {
        double total = 0.0;
        for (long long i = 0; i < k; ++i) {
            const double a = static_cast<double>(n - i);
            const double b = static_cast<double>(i + 1);
            if (a <= 0.0 || b <= 0.0) return 0.0;  // math domain error in Python -> 0.0
            total += std::log(a) - std::log(b);
        }
        return total;
    }

    static double _estimate_upperbound(long long point_count, long long edge_count, bool directed, bool self_loop,
                                       bool repeated_edges) {
        long long tot_edge = point_count * (point_count - 1);
        if (!directed) tot_edge /= 2;
        if (self_loop) tot_edge += point_count;
        if (repeated_edges) return _estimate_comb(edge_count + tot_edge - 1, edge_count);
        return _estimate_comb(tot_edge, edge_count);
    }

private:
    static std::function<Weight()> make_weight_gen(const WeightLimit& limit, const std::function<Weight()>& gen) {
        if (gen) return gen;
        const long long low = limit.low();
        const long long high = limit.high();
        return [low, high]() { return Weight(randint(low, high)); };
    }

    [[noreturn]] static void throw_edge_limit(long long point_count, long long max_edge) {
        throw std::runtime_error("the number of edges of this kind of graph which has " +
                                 std::to_string(point_count) + " vertexes must be less than or equal to " +
                                 std::to_string(max_edge) + ".");
    }

    void add_one_edge(int x, int y, const Weight& weight) {
        edges[static_cast<std::size_t>(x)].emplace_back(x, y, weight);
    }
};

inline std::string to_string(const Graph& graph) { return graph.to_str(); }

// ---- SwitchGraph ---------------------------------------------------------

class SwitchGraph {
public:
    bool directed = true;

    SwitchGraph() = default;

    SwitchGraph(const std::vector<Edge>& edges, bool is_directed = true) : directed(is_directed) {
        for (const auto& edge : edges) insert(edge.start, edge.end);
    }

    SwitchGraph(const std::vector<std::pair<int, int>>& edges, bool is_directed = true) : directed(is_directed) {
        for (const auto& edge : edges) insert(edge.first, edge.second);
    }

    // The key table behaves like Python's Counter: insertion-ordered, a key
    // removed and later re-inserted moves to the end. random.choices() in
    // switch() consumes weight table entries in that order, so the order is
    // part of the reproducible random stream.
    SwitchGraph(const SwitchGraph& other)
        : directed(other.directed), edges_(other.edges_), order_(other.order_) {
        rebuild_position();
    }

    SwitchGraph& operator=(const SwitchGraph& other) {
        if (this != &other) {
            directed = other.directed;
            edges_ = other.edges_;
            order_ = other.order_;
            rebuild_position();
        }
        return *this;
    }

    SwitchGraph(SwitchGraph&&) noexcept = default;
    SwitchGraph& operator=(SwitchGraph&&) noexcept = default;

    std::vector<std::pair<int, int>> get_edges() const {
        std::vector<std::pair<int, int>> out;
        for (const Key& key : order_) {
            if (directed || key.first <= key.second) {
                const long long count = edges_.find(key)->second;
                for (long long i = 0; i < count; ++i) out.push_back(key);
            }
        }
        std::sort(out.begin(), out.end());
        return out;
    }

    // cyaron converts a SwitchGraph to a Graph by hand (see
    // from_degree_sequence); this is the same loop, kept for convenience.
    Graph to_graph(int point_count = 0) const {
        int n = point_count;
        if (n <= 0) {
            for (const Key& key : order_) n = std::max({n, key.first, key.second});
        }
        Graph result(n, directed);
        for (const Key& key : order_) {
            if (!directed && key.first > key.second) continue;
            const long long count = edges_.find(key)->second;
            for (long long i = 0; i < count; ++i) result.add_edge(key.first, key.second);
        }
        return result;
    }

    long long edge_count() const {
        long long total = 0;
        for (const Key& key : order_) {
            if (key.first <= key.second) total += edges_.find(key)->second;
        }
        return total;
    }

    void insert(int u, int v) {
        insert_one(u, v);
        if (!directed && u != v) insert_one(v, u);
    }

    void remove(int u, int v) {
        remove_one(u, v);
        if (!directed && u != v) remove_one(v, u);
    }

    // SwitchGraph.switch() in Python; `switch` is a C++ keyword.
    bool switch_edges(bool self_loop = false, bool repeated_edges = false) {
        std::vector<std::pair<int, int>> keys;
        std::vector<long long> weights;
        keys.reserve(order_.size());
        weights.reserve(order_.size());
        for (const Key& key : order_) {
            keys.push_back(key);
            weights.push_back(edges_.find(key)->second);
        }
        if (keys.empty()) return false;
        // random.choices(keys, counts, k=2): two independent weighted picks.
        const std::vector<std::pair<int, int>> picked = choices(keys, weights, 2);
        const std::pair<int, int> first = picked[0];
        const std::pair<int, int> second = picked[1];

        const int x1 = directed ? first.first : std::min(first.first, first.second);
        const int y1 = directed ? first.second : std::max(first.first, first.second);
        const int x2 = directed ? second.first : std::min(second.first, second.second);
        const int y2 = directed ? second.second : std::max(second.first, second.second);

        if (self_loop) {
            if (x1 == x2 || y1 == y2) return false;
        } else if (x1 == x2 || x1 == y2 || y1 == x2 || y1 == y2) {
            return false;
        }
        if (!repeated_edges) {
            if (edges_.count({x1, y2}) != 0 || edges_.count({x2, y1}) != 0) return false;
        }
        remove(x1, y1);
        insert(x1, y2);
        remove(x2, y2);
        insert(x2, y1);
        return true;
    }

    static SwitchGraph from_directed_degree_sequence(const std::vector<std::pair<int, int>>& degree_sequence,
                                                     bool self_loop = false, bool repeated_edges = false) {
        for (const auto& item : degree_sequence) {
            if (item.first < 0 || item.second < 0) {
                throw std::invalid_argument("Degree sequence is not graphical.");
            }
        }
        long long sum_in = 0;
        long long sum_out = 0;
        for (const auto& item : degree_sequence) {
            sum_in += item.first;
            sum_out += item.second;
        }
        if (sum_in != sum_out) throw std::invalid_argument("Degree sequence is not graphical.");

        SwitchGraph ret(std::vector<Edge>{}, true);
        if (degree_sequence.empty()) return ret;

        // [out-degree, in-degree, vertex id]
        std::vector<std::array<long long, 3>> degseq;
        degseq.reserve(degree_sequence.size());
        for (std::size_t i = 0; i < degree_sequence.size(); ++i) {
            degseq.push_back({degree_sequence[i].second, degree_sequence[i].first, static_cast<long long>(i) + 1});
        }
        auto sort_desc = [&degseq]() {
            std::sort(degseq.begin(), degseq.end(), [](const auto& a, const auto& b) {
                if (a[0] != b[0]) return a[0] > b[0];
                if (a[1] != b[1]) return a[1] > b[1];
                return a[2] > b[2];
            });
        };
        sort_desc();

        try {
            while (true) {
                long long max_in = 0;
                for (const auto& item : degseq) max_in = std::max(max_in, item[1]);
                if (max_in <= 0) break;

                std::size_t first = 0;
                while (degseq[first][1] <= 0) ++first;
                const long long vto = degseq[first][2];
                long long in_deg = degseq[first][1];
                degseq[first][1] = 0;

                std::size_t j = 0;
                while (in_deg > 0) {
                    if (j >= degseq.size()) throw std::out_of_range("degree sequence");
                    long long vfrom = degseq[j][2];
                    if (vto == vfrom && !self_loop) {
                        ++j;
                        if (j >= degseq.size()) throw std::out_of_range("degree sequence");
                        vfrom = degseq[j][2];
                    }
                    while (in_deg > 0 && degseq[j][0] > 0) {
                        --in_deg;
                        --degseq[j][0];
                        ret.insert(static_cast<int>(vfrom), static_cast<int>(vto));
                        if (!repeated_edges) break;
                    }
                    ++j;
                }
                sort_desc();
            }
        } catch (const std::out_of_range&) {
            throw std::invalid_argument("Degree sequence is not graphical.");
        }
        return ret;
    }

    static SwitchGraph from_undirected_degree_sequence(const std::vector<int>& degree_sequence, bool self_loop = false,
                                                       bool repeated_edges = false) {
        long long sum = 0;
        for (int degree : degree_sequence) {
            if (degree < 0) throw std::invalid_argument("Degree sequence is not graphical.");
            sum += degree;
        }
        if (sum % 2 != 0) throw std::invalid_argument("Degree sequence is not graphical.");
        if (degree_sequence.empty()) return SwitchGraph(std::vector<std::pair<int, int>>{}, false);

        std::vector<std::array<long long, 2>> degseq;
        degseq.reserve(degree_sequence.size());
        for (std::size_t i = 0; i < degree_sequence.size(); ++i) {
            degseq.push_back({degree_sequence[i], static_cast<long long>(i) + 1});
        }
        auto sort_desc = [&degseq]() {
            std::sort(degseq.begin(), degseq.end(), [](const auto& a, const auto& b) {
                if (a[0] != b[0]) return a[0] > b[0];
                return a[1] > b[1];
            });
        };
        sort_desc();

        std::vector<std::pair<int, int>> edges;
        try {
            while (static_cast<long long>(edges.size()) * 2 < sum) {
                long long deg = degseq[0][0];
                const long long x = degseq[0][1];
                degseq[0][0] = 0;
                if (self_loop) {
                    while (deg > 1) {
                        deg -= 2;
                        edges.emplace_back(static_cast<int>(x), static_cast<int>(x));
                        if (!repeated_edges) break;
                    }
                }
                std::size_t y = 1;
                while (deg > 0) {
                    if (y >= degseq.size()) throw std::out_of_range("degree sequence");
                    while (deg > 0 && degseq[y][0] > 0) {
                        --deg;
                        --degseq[y][0];
                        edges.emplace_back(static_cast<int>(x), static_cast<int>(degseq[y][1]));
                        if (!repeated_edges) break;
                    }
                    ++y;
                }
                sort_desc();
            }
        } catch (const std::out_of_range&) {
            throw std::invalid_argument("Degree sequence is not graphical.");
        }
        return SwitchGraph(edges, false);
    }

    const std::map<std::pair<int, int>, long long>& raw_edges() const { return edges_; }

private:
    using Key = std::pair<int, int>;
    struct KeyHash {
        std::size_t operator()(const Key& key) const noexcept {
            return (static_cast<std::size_t>(static_cast<unsigned int>(key.first)) << 32) ^
                   static_cast<unsigned int>(key.second);
        }
    };

    void rebuild_position() {
        position_.clear();
        for (auto it = order_.begin(); it != order_.end(); ++it) position_.emplace(*it, it);
    }

    void insert_one(int u, int v) {
        const Key key{u, v};
        auto it = edges_.find(key);
        if (it != edges_.end()) {
            ++it->second;
            return;
        }
        edges_.emplace(key, 1);
        order_.push_back(key);
        position_.emplace(key, std::prev(order_.end()));
    }

    void remove_one(int u, int v) {
        const Key key{u, v};
        auto it = edges_.find(key);
        if (it == edges_.end()) return;
        if (--it->second == 0) {
            edges_.erase(it);
            auto pos = position_.find(key);
            order_.erase(pos->second);
            position_.erase(pos);
        }
    }

    std::map<Key, long long> edges_;
    std::list<Key> order_;
    std::unordered_map<Key, std::list<Key>::iterator, KeyHash> position_;
};

// ---- GraphMatrix ---------------------------------------------------------

template <class T>
class Graph::Matrix {
public:
    std::vector<std::vector<T>> matrix;

    Matrix() = default;

    Matrix(const Graph& graph, T default_value = T(-1), std::function<T(T, const Edge&)> merge = nullptr) {
        const std::size_t n = graph.edges.size();
        matrix.assign(n, std::vector<T>(n, default_value));
        auto merger = std::move(merge);
        if (!merger) {
            merger = [](T value, const Edge& edge) {
                (void)value;
                return weight_as<T>(edge.weight);
            };
        }
        for (const auto& edge : graph.iterate_edges()) {
            auto& cell = matrix[static_cast<std::size_t>(edge.start)][static_cast<std::size_t>(edge.end)];
            cell = merger(cell, edge);
        }
    }

    T operator()(int u, int v) const {
        return matrix[static_cast<std::size_t>(u)][static_cast<std::size_t>(v)];
    }

    const std::vector<T>& operator[](std::size_t row) const { return matrix[row]; }
    std::vector<T>& operator[](std::size_t row) { return matrix[row]; }

    std::string to_str() const {
        std::string out;
        for (std::size_t i = 1; i < matrix.size(); ++i) {
            if (i > 1) out.push_back('\n');
            for (std::size_t j = 1; j < matrix[i].size(); ++j) {
                if (j > 1) out.push_back(' ');
                out += cyaron::str(matrix[i][j]);
            }
        }
        return out;
    }

    std::string str() const { return to_str(); }

    typename std::vector<std::vector<T>>::const_iterator begin() const { return matrix.begin(); }
    typename std::vector<std::vector<T>>::const_iterator end() const { return matrix.end(); }

private:
    template <class U>
    static U weight_as(const Weight& weight) {
        if constexpr (std::is_same_v<U, long long>) {
            return weight.as_int();
        } else if constexpr (std::is_integral_v<U>) {
            return static_cast<U>(weight.as_int());
        } else if constexpr (std::is_floating_point_v<U>) {
            return static_cast<U>(weight.as_double());
        } else {
            static_assert(std::is_arithmetic_v<U>, "GraphMatrix: unsupported element type");
            return U{};
        }
    }
};

template <class T>
Graph::Matrix<T> Graph::to_matrix(T default_value, std::function<T(T, const Edge&)> merge) const {
    return Matrix<T>(*this, default_value, std::move(merge));
}

using GraphMatrix = Graph::Matrix<long long>;

// ---- from_degree_sequence ------------------------------------------------

inline Graph Graph::from_degree_sequence(const std::vector<int>& degree_sequence, std::optional<int> n_iter,
                                         const DegreeSequenceOptions& options) {
    if (degree_sequence.empty()) return Graph(0);
    SwitchGraph sg = SwitchGraph::from_undirected_degree_sequence(degree_sequence, options.self_loop,
                                                                  options.repeated_edges);
    auto weight_gen = make_weight_gen(options.weight_limit, options.weight_gen);
    const long long point_cnt = static_cast<long long>(degree_sequence.size());
    const long long edge_cnt = sg.edge_count();

    long long iterations = 0;
    if (n_iter.has_value()) {
        iterations = *n_iter;
    } else if (edge_cnt > 1) {
        const double estimate =
            _estimate_upperbound(point_cnt, edge_cnt, false, options.self_loop, options.repeated_edges);
        iterations = static_cast<long long>(estimate / std::log(static_cast<double>(edge_cnt)));
    }
    iterations = std::min<long long>(iterations, options.iter_limit);
    for (long long i = 0; i < iterations; ++i) sg.switch_edges(options.self_loop, options.repeated_edges);

    Graph graph(static_cast<int>(degree_sequence.size()), false);
    for (const auto& edge : sg.get_edges()) graph.add_edge(edge.first, edge.second, weight_gen());
    return graph;
}

inline Graph Graph::from_degree_sequence(const std::vector<std::pair<int, int>>& degree_sequence,
                                         std::optional<int> n_iter, const DegreeSequenceOptions& options) {
    if (degree_sequence.empty()) return Graph(0);
    SwitchGraph sg = SwitchGraph::from_directed_degree_sequence(degree_sequence, options.self_loop,
                                                                options.repeated_edges);
    auto weight_gen = make_weight_gen(options.weight_limit, options.weight_gen);
    const long long point_cnt = static_cast<long long>(degree_sequence.size());
    const long long edge_cnt = sg.edge_count();

    long long iterations = 0;
    if (n_iter.has_value()) {
        iterations = *n_iter;
    } else if (edge_cnt > 1) {
        const double estimate =
            _estimate_upperbound(point_cnt, edge_cnt, true, options.self_loop, options.repeated_edges);
        iterations = static_cast<long long>(estimate / std::log(static_cast<double>(edge_cnt)));
    }
    iterations = std::min<long long>(iterations, options.iter_limit);
    for (long long i = 0; i < iterations; ++i) sg.switch_edges(options.self_loop, options.repeated_edges);

    Graph graph(static_cast<int>(degree_sequence.size()), true);
    for (const auto& edge : sg.get_edges()) graph.add_edge(edge.first, edge.second, weight_gen());
    return graph;
}

}  // namespace cyaron