#!/usr/bin/env python3
"""Python reference side of random_probe.cpp: same string seed (argv[1]) and
the same sequence of calls. Needs cyaron from git HEAD (with cyaron.query)
on PYTHONPATH; cyaron 0.7.0 on PyPI predates RangeQuery."""
import random
import sys

from cyaron import *
from cyaron.math import miller_rabin
from cyaron.vector import VectorRandomMode
from cyaron.query import RangeQueryRandomMode
from cyaron.graph import SwitchGraph


def row(name, value):
    print("[%s]" % name)
    print(value)


def vec2(v):
    return "\n".join(" ".join(str(x) for x in r) for r in v) + "\n"


def probe_vector():
    row("vector.repeatable", vec2(Vector.random(8, [(1, 10), (1, 10)], mode=VectorRandomMode.repeatable)))
    row("vector.unique_hash", vec2(Vector.random(8, [(1, 10), (1, 10)], mode=VectorRandomMode.unique)))
    row("vector.unique_shuffle", vec2(Vector.random(8, [3, 3], mode=VectorRandomMode.unique)))
    row("vector.float", vec2(Vector.random_float_vector(4, [(1, 10), (-5, 5)])))


def probe_string():
    row("string.random", String.random(12))
    row("string.random_range", String.random((5, 15), charset="0123456789abcdef"))
    row("string.random_list", String.random(10, charset=["ab", "cd", "ef"]))
    row("string.random_null", String.random(None, charset=["ab", "cd", "ef"]))
    row("string.sentence", String.random_sentence(6))
    row(
        "string.sentence_opts",
        String.random_sentence(
            (3, 6),
            word_length_range=(2, 5),
            first_letter_uppercase=False,
            charset="abc",
            word_separators=None,
            sentence_terminators=None,
        ),
    )
    row("string.paragraph", String.random_paragraph(3))
    row(
        "string.paragraph_opts",
        String.random_paragraph(
            (2, 4),
            termination_percentage=0.5,
            sentence_joiners=" | ",
            sentence_separators=None,
            sentence_terminators=".",
            word_length_range=(2, 4),
        ),
    )


def probe_regex():
    row("regex.regular", String.random_regular("[a-c]{3,5}\\d+"))
    row("regex.regular_list", String.random_regular("[ab]{2,4}", "x[0-9]+"))
    out = ""
    for _ in range(4):
        out += str(random.random()) + "\n"
    row("regex.stream_after", out)


def probe_graph():
    g1 = Graph.graph(8, 15, directed=False, self_loop=False, repeated_edges=False, weight_limit=(1, 10))
    row("graph.simple", g1.to_str())
    row("graph.simple_shuffled", g1.to_str(shuffle=True))

    g2 = Graph.graph(6, 10, directed=True, self_loop=True, repeated_edges=True, weight_limit=5)
    row("graph.directed", g2.to_str())
    row("graph.directed_shuffled", g2.to_str(shuffle=True))

    row("graph.chain", Graph.chain(8, weight_limit=(1, 5)).to_str())
    row("graph.flower", Graph.flower(8, weight_limit=(1, 5)).to_str())
    row("graph.tree", Graph.tree(10, 0.3, 0.2, weight_limit=(1, 5)).to_str())
    row("graph.tree_directed", Graph.tree(9, 0.2, 0.3, directed=True, weight_limit=(1, 5)).to_str())
    row("graph.binary_tree", Graph.binary_tree(12, 0.2, 0.3, weight_limit=(1, 5)).to_str())
    row("graph.dag", Graph.DAG(8, 15, loop=True, repeated_edges=False, self_loop=False, weight_limit=(1, 5)).to_str())
    row("graph.udag", Graph.UDAG(8, 15, repeated_edges=False, self_loop=True, weight_limit=(1, 5)).to_str())
    row("graph.hack_spfa_odd", Graph.hack_spfa(9, extra_edge=4, weight_limit=(1, 3)).to_str())
    row("graph.hack_spfa_even", Graph.hack_spfa(10, directed=True, extra_edge=5, weight_limit=(1, 3)).to_str())
    row("graph.forest", Graph.forest(10, 3, weight_limit=(1, 2)).to_str())
    row(
        "graph.degree_undirected",
        Graph.from_degree_sequence([3, 3, 2, 2, 2, 2, 2, 2], 25, weight_limit=(1, 5)).to_str(),
    )
    row(
        "graph.degree_directed",
        Graph.from_degree_sequence(
            [(1, 2), (2, 1), (2, 2), (1, 1), (2, 3), (3, 2), (1, 2), (2, 1)], 25, weight_limit=(1, 5)
        ).to_str(),
    )


def pairs_str(edges):
    return "".join("%d %d\n" % (u, v) for u, v in edges)


def probe_switch_graph():
    sg = SwitchGraph([(1, 2), (2, 3), (1, 3), (2, 4), (3, 4), (1, 4)], False)
    out = pairs_str(sg.get_edges())
    for _ in range(15):
        ok = sg.switch(self_loop=False, repeated_edges=False)
        out += ("T " if ok else "F ") + str(sg.edge_count()) + "\n"
        out += pairs_str(sg.get_edges())
    row("switch.undirected_seq", out)

    sg2 = SwitchGraph([(1, 2), (2, 3), (3, 4), (1, 4), (1, 3)], False)
    out = pairs_str(sg2.get_edges())
    for _ in range(12):
        has = (1, 2) in sg2.get_edges()
        if has:
            sg2.remove(1, 2)
            sg2.insert(2, 1)
        else:
            sg2.insert(1, 2)
        ok = sg2.switch(self_loop=True, repeated_edges=True)
        out += ("T " if ok else "F ") + str(sg2.edge_count()) + "\n"
        out += pairs_str(sg2.get_edges())
    row("switch.remove_insert", out)

    dg = SwitchGraph.from_directed_degree_sequence(
        [(1, 2), (2, 1), (1, 2), (2, 1), (2, 3), (3, 2), (1, 2), (2, 1)],
        self_loop=False,
        repeated_edges=False,
    )
    out = pairs_str(dg.get_edges())
    for _ in range(20):
        ok = dg.switch(self_loop=False, repeated_edges=False)
        out += ("T " if ok else "F ") + str(dg.edge_count()) + "\n"
        out += pairs_str(dg.get_edges())
    row("switch.directed_from_degree", out)


def probe_polygon():
    row("polygon.convex_hull", str(Polygon.convex_hull(12)))
    row("polygon.convex_hull_strict", str(Polygon.convex_hull(10, strict=True)))
    row("polygon.simple", str(Polygon.simple_polygon([[0, 0], [3, 1], [1, 4], [5, 2], [2, -1]])))


def probe_query():
    row(
        "query.allow_equal",
        RangeQuery.random(5, [10, (3, 8)], mode=RangeQueryRandomMode.ALLOW_EQUAL, big_query=0.3).to_str(),
    )
    row(
        "query.less_weight",
        RangeQuery.random(
            6,
            [12, (4, 9)],
            mode=RangeQueryRandomMode.LESS,
            big_query=0.5,
            weight_generator=lambda idx, l, r: [idx, l[0] + r[0]],
        ).to_str(),
    )


def probe_math():
    out = ""
    for n in [97, 1000000007, 2305843009213693951, 3215031751, 341550071728321]:
        out += ("T " if miller_rabin(n) else "F ") + str(random.random()) + "\n"
    row("math.miller_rabin_stream", out)


def main():
    base = sys.argv[1]
    random.seed(base + ":vector"); probe_vector()
    random.seed(base + ":string"); probe_string()
    random.seed(base + ":regex"); probe_regex()
    random.seed(base + ":graph"); probe_graph()
    random.seed(base + ":switch"); probe_switch_graph()
    random.seed(base + ":polygon"); probe_polygon()
    random.seed(base + ":query"); probe_query()
    random.seed(base + ":math"); probe_math()


if __name__ == "__main__":
    main()
