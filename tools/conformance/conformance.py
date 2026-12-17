#!/usr/bin/env python3
"""Print the same conformance lines using the Python reference implementation."""

import os
import sys

from cyaron import *  # noqa: F401,F403
from cyaron.compare import CompareMismatch
from cyaron.graders import CYaRonGraders


def py_list(values):
    return "[" + ", ".join(str(v) for v in values) + "]"


def py_pair_list(values):
    return "[" + ", ".join("(%d, %d)" % (a, b) for a, b in values) + "]"


def py_str_list(values):
    return "[" + ", ".join("'%s'" % v for v in values) + "]"


def section(name):
    print("== %s ==" % name)


def probe_str():
    section("str")
    for value in [0.5, 1.0, 1e16, 1e15, 0.0001, 0.00001, 1e-7, 123.456, 1e20, -2.5, 0.1 + 0.2, 3.14]:
        print(str(value))
    print(str(42))
    print(str(-9223372036854775807))
    print(str(True))
    print(str(False))
    print(str("hello"))
    print(str("x"))
    print(str(fibonacci(100)))
    print(str(fibonacci(184)))
    print(str(fibonacci(500)))


def probe_io():
    section("io")
    path = "/tmp/cyaron_conformance_io.in"
    if os.path.exists(path):
        os.remove(path)
    io = IO(path, disable_output=True)
    io.input_write(1, 2, 3)
    io.input_writeln([4, 5, 6])
    io.input_writeln(7, [8, 9])
    io.input_writeln("text", 10)
    io.input_writeln()
    io.input_writeln([11], [12, 13])
    io.input_write(14, 15, separator=",")
    io.input_writeln()
    io.input_writeln(16, 17, separator=" | ")
    io.input_writeln("\n")
    io.input_writeln(18)
    io.close()
    with open(path, "rb") as handle:
        content = handle.read().decode("utf-8")
    escaped = content.replace("\n", "\\n").replace(" ", "_")
    print(escaped)
    os.remove(path)


def probe_graph():
    section("graph")
    graph = Graph(5, False)
    graph.add_edge(1, 2, weight=3)
    graph.add_edge(1, 3, weight=4)
    graph.add_edge(2, 4, weight=5)
    graph.add_edge(3, 5, weight=6)
    print(graph.to_str())
    print("--")
    directed = Graph(4, True)
    directed.add_edge(4, 1, weight=1)
    directed.add_edge(1, 2, weight=2)
    directed.add_edge(2, 3, weight=2)
    print(directed.to_str())
    print("--")
    print(Edge.unweighted_edge(Edge(2, 5, 9)))
    print(str(Edge(2, 5, 9)))
    print("--")
    loop = Graph(3, False)
    loop.add_edge(2, 2, weight=1)
    loop.add_edge(1, 1, weight=1)
    print(loop.to_str())
    print("--")
    print(str(loop.to_matrix()))
    print("--")
    weighted = Graph(3, False)
    weighted.add_edge(1, 2, weight=7)
    weighted.add_edge(2, 3, weight=8)
    matrix = weighted.to_matrix(default=0, merge=lambda value, edge: value + edge.weight)
    print(str(matrix))
    print(str(matrix(1, 2)))
    print(str(matrix(1, 3)))


def probe_polygon():
    section("polygon")
    polygon = Polygon([[0, 0], [0, 1], [1, 1], [1, 0]])
    print(str(polygon))
    print(str(polygon.perimeter()))
    print(str(polygon.area()))
    print("--")
    floats = Polygon([[1.5, 2.5], [3.25, 4.125]])
    print(str(floats))


def probe_query():
    section("query")
    query = RangeQuery()
    query.result.append(([1, 2], [3, 4], ()))
    query.result.append(([5], [5], [7]))
    print(query.to_str())
    print(str(len(query)))
    print(str(query[0][0][1]))


def probe_math():
    section("math")
    print(str(is_perm(125874, 251748)))
    print(str(is_palindromic(12321)))
    print(str(is_palindromic("1231")))
    print(str(is_pandigital(123456789)))
    print(str(is_pandigital(123456788)))
    print(str(d(220)))
    print(py_list(pal_list(2)))
    print(py_list(pal_list(3)))
    print(str(sof_digits(145)))
    print(str(fibonacci(100)))
    print(str(sos_digits(123)))
    print(str(pow_digits(123, 3)))
    print(str(is_prime(97)))
    print(str(is_prime(1)))
    print(str(miller_rabin(2305843009213693951)))
    print(py_pair_list(factor(786456)))
    print(perm(30, "abcde"))
    print(str(binomial(30, 12)))
    print(str(catalan_number(10)))
    print(py_list(prime_sieve(25)))
    u, v, g = exgcd(21, 45)
    print("(%d, %d, %d)" % (u, v, g))
    print(str(mod_inverse(3, 11)))
    print(str(phi(36)))
    print(str(miu(30)))
    print(str(miu(12)))
    print(dec2base(255, 16))
    print(n2words(123456789))
    print(n2words(1000))
    print(n2words(0))
    print(py_list(anti_primes_up_to(1000)))


def probe_graders():
    section("graders")

    def show(result):
        ok, info = result
        print("%s|%s" % ("True" if ok else "False", "" if info is None else str(info)))

    show(CYaRonGraders.invoke("NOIPStyle", "1 2\n3 4\n", "1 2\n3 5\n"))
    show(CYaRonGraders.invoke("NOIPStyle", "1 2\n", "1 2\n3 5\n"))
    show(CYaRonGraders.invoke("NOIPStyle", "1 2\n3 4 5\n", "1 2\n3 4\n"))
    show(CYaRonGraders.invoke("NOIPStyle", "1 2\n3\n", "1 2\n3 4\n"))
    show(CYaRonGraders.invoke("NOIPStyle", "1 2  \n3 4\n\n", "1 2\n3 4"))
    show(CYaRonGraders.invoke("FullText", "abc", "abc"))
    show(CYaRonGraders.invoke("FullText", "abc", "abd"))
    print(str(CompareMismatch("prog", "On line 1 column 1, read 9, expected 1.")))


def probe_string():
    section("string")
    text = "  alpha beta  \n\n"
    print(py_str_list(strtolines(text)))
    print(escape_path("plain/path.in"))
    print(escape_path("with space/x.in"))
    print(escape_path("it's/x.in"))
    print(py_list(ati([0, 7, 50, 1e4])))


def main():
    probe_str()
    probe_io()
    probe_graph()
    probe_polygon()
    probe_query()
    probe_math()
    probe_graders()
    probe_string()


if __name__ == "__main__":
    sys.exit(main())