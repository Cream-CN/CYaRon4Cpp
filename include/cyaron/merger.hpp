// CYaRon4Cpp - Merger, mirrors cyaron/merger.py
// SPDX-License-Identifier: LGPL-3.0-or-later
#pragma once

#include <functional>
#include <optional>
#include <type_traits>
#include <utility>
#include <vector>

#include "cyaron/graph.hpp"
#include "cyaron/range.hpp"

namespace cyaron {

struct MergerComponentOptions {
    Range component_count{2, 2};
    std::optional<bool> directed;
    std::optional<bool> self_loop;
    std::optional<bool> repeated_edges;
    WeightLimit weight_limit{1, 1};
    std::function<Weight()> weight_gen;
};

class Merger {
public:
    using ComponentOptions = MergerComponentOptions;

    std::vector<Graph> graphs;
    Graph G;

    Merger() = default;

    explicit Merger(std::vector<Graph> value) { init(std::move(value)); }

    template <class... Gs, std::enable_if_t<(sizeof...(Gs) > 0) && (std::is_convertible_v<const Gs&, Graph> && ...),
                                          int> = 0>
    explicit Merger(const Gs&... value) {
        init({value...});
    }

    void add_edge(std::pair<int, int> u, std::pair<int, int> v, Weight weight = 1) {
        G.add_edge(graphs[static_cast<std::size_t>(u.first)].offset + u.second,
                   graphs[static_cast<std::size_t>(v.first)].offset + v.second, weight);
    }

    std::string to_str(const ToStrOptions& options = {}) const { return G.to_str(options); }
    std::string str() const { return to_str(); }

    // Merger.component(point_count, edge_count, component_count=(2, 2)).
    // (cyaron 0.6.x calls xrange() here, so the Python version raises NameError;
    // this port implements the documented behaviour instead.)
    static Graph component(int point_count, int edge_count, const ComponentOptions& options = {}) {
        // Python always calls random.randint(*component_count); a single value
        // x becomes (x, x), and randint(x, x) still draws from the engine.
        const long long real_count = randint(options.component_count.low(), options.component_count.high());
        GraphOptions graph_options;
        graph_options.directed = options.directed;
        graph_options.self_loop = options.self_loop;
        graph_options.repeated_edges = options.repeated_edges;
        graph_options.weight_limit = options.weight_limit;
        graph_options.weight_gen = options.weight_gen;

        std::vector<Graph> parts;
        parts.reserve(static_cast<std::size_t>(real_count > 0 ? real_count : 0));
        for (long long i = 0; i < real_count; ++i) parts.push_back(Graph::graph(point_count, edge_count, graph_options));
        Merger merger(std::move(parts));
        return merger.G;
    }

private:
    void init(std::vector<Graph> value) {
        graphs = std::move(value);
        if (graphs.empty()) {
            G = Graph(0);
            return;
        }
        int total = 0;
        for (const auto& graph : graphs) total += static_cast<int>(graph.edges.size()) - 1;
        G = Graph(total, graphs.front().directed);
        int counter = 0;
        for (auto& graph : graphs) {
            graph.offset = counter;
            for (const auto& edge : graph.iterate_edges()) {
                G.add_edge(edge.start + counter, edge.end + counter, edge.weight);
            }
            counter += static_cast<int>(graph.edges.size()) - 1;
        }
    }
};

inline std::string to_string(const Merger& merger) { return merger.to_str(); }

}  // namespace cyaron