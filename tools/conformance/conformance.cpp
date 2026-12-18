// Differential conformance probe: prints one line per case so that the output
// can be diffed against the Python reference implementation.
// SPDX-License-Identifier: LGPL-3.0-or-later
#include <cyaron/cyaron.hpp>

#include <cstdio>
#include <string>
#include <vector>

using namespace cyaron;

namespace {

std::string py_list(const std::vector<long long>& values) {
    std::string out = "[";
    for (std::size_t i = 0; i < values.size(); ++i) {
        if (i) out += ", ";
        out += std::to_string(values[i]);
    }
    out += "]";
    return out;
}

std::string py_list(const std::vector<std::pair<long long, int>>& values) {
    std::string out = "[";
    for (std::size_t i = 0; i < values.size(); ++i) {
        if (i) out += ", ";
        out += "(" + std::to_string(values[i].first) + ", " + std::to_string(values[i].second) + ")";
    }
    out += "]";
    return out;
}

std::string py_list(const std::vector<int>& values) {
    std::vector<long long> converted(values.begin(), values.end());
    return py_list(converted);
}

std::string py_str_list(const std::vector<std::string>& values) {
    std::string out = "[";
    for (std::size_t i = 0; i < values.size(); ++i) {
        if (i) out += ", ";
        out += "'" + values[i] + "'";
    }
    out += "]";
    return out;
}

void section(const char* name) { std::printf("== %s ==\n", name); }

// Python's fibonacci() is arbitrary precision.  The C++ one is exact only while
// Int128 can hold the result; without __int128 (MSVC) Int128 is long long and
// F(100) wraps.  Fall back to the exact decimal path there so this line stays
// identical to the Python reference.
std::string fib100() {
#ifdef __SIZEOF_INT128__
    return str(fibonacci(100));
#else
    return fibonacci_decimal(100);
#endif
}

void probe_str() {
    section("str");
    const double values[] = {0.5, 1.0, 1e16, 1e15, 0.0001, 0.00001, 1e-7, 123.456, 1e20, -2.5, 0.1 + 0.2, 3.14};
    for (double value : values) std::printf("%s\n", str(value).c_str());
    std::printf("%s\n", str(42).c_str());
    std::printf("%s\n", str(static_cast<long long>(-9223372036854775807LL)).c_str());
    std::printf("%s\n", str(true).c_str());
    std::printf("%s\n", str(false).c_str());
    std::printf("%s\n", str("hello").c_str());
    std::printf("%s\n", str('x').c_str());
    std::printf("%s\n", fib100().c_str());
    std::printf("%s\n", fibonacci_decimal(184).c_str());
    std::printf("%s\n", fibonacci_decimal(500).c_str());
}

void probe_io() {
    section("io");
    const std::string path = "/tmp/cyaron_conformance_io.in";
    {
        IO io({.input_file = path, .disable_output = true});
        io.input_write(1, 2, 3);
        io.input_writeln(std::vector<int>{4, 5, 6});
        io.input_writeln(7, std::vector<int>{8, 9});
        io.input_writeln("text", 10);
        io.input_writeln();
        io.input_writeln(std::vector<int>{11}, std::vector<int>{12, 13});
        io.input_write(14, 15, separator(","));
        io.input_writeln();
        io.input_writeln(16, 17, separator(" | "));
        io.input_writeln("\n");
        io.input_writeln(18);
    }
    std::FILE* file = std::fopen(path.c_str(), "rb");
    std::string content;
    char buffer[4096];
    std::size_t read = 0;
    while ((read = std::fread(buffer, 1, sizeof(buffer), file)) > 0) content.append(buffer, read);
    std::fclose(file);
    std::string escaped;
    for (char c : content) {
        if (c == '\n') {
            escaped += "\\n";
        } else if (c == ' ') {
            escaped += "_";
        } else {
            escaped += c;
        }
    }
    std::printf("%s\n", escaped.c_str());
    std::remove(path.c_str());
}

void probe_graph() {
    section("graph");
    Graph graph(5, false);
    graph.add_edge(1, 2, 3);
    graph.add_edge(1, 3, 4);
    graph.add_edge(2, 4, 5);
    graph.add_edge(3, 5, 6);
    std::printf("%s\n", graph.to_str().c_str());
    std::printf("--\n");
    Graph directed(4, true);
    directed.add_edge(4, 1, 1);
    directed.add_edge(1, 2, 2);
    directed.add_edge(2, 3, 2);
    std::printf("%s\n", directed.to_str().c_str());
    std::printf("--\n");
    std::printf("%s\n", Edge::unweighted_edge(Edge(2, 5, 9)).c_str());
    std::printf("%s\n", Edge(2, 5, 9).to_str().c_str());
    std::printf("--\n");
    Graph loop(3, false);
    loop.add_edge(2, 2, 1);
    loop.add_edge(1, 1, 1);
    std::printf("%s\n", loop.to_str().c_str());
    std::printf("--\n");
    std::printf("%s\n", loop.to_matrix<int>().to_str().c_str());
    std::printf("--\n");
    Graph weighted(3, false);
    weighted.add_edge(1, 2, 7);
    weighted.add_edge(2, 3, 8);
    auto matrix = weighted.to_matrix<int>(0, [](int value, const Edge& edge) { return value + static_cast<int>(edge.weight.as_int()); });
    std::printf("%s\n", matrix.to_str().c_str());
    std::printf("%s\n", std::to_string(matrix(1, 2)).c_str());
    std::printf("%s\n", std::to_string(matrix(1, 3)).c_str());
}

void probe_polygon() {
    section("polygon");
    Polygon polygon({{0, 0}, {0, 1}, {1, 1}, {1, 0}});
    std::printf("%s\n", polygon.to_str().c_str());
    std::printf("%s\n", str(polygon.perimeter()).c_str());
    std::printf("%s\n", str(polygon.area()).c_str());
    std::printf("--\n");
    Polygon floats({{1.5, 2.5}, {3.25, 4.125}});
    std::printf("%s\n", floats.to_str().c_str());
}

void probe_query() {
    section("query");
    RangeQuery query;
    query.result.push_back({{1, 2}, {3, 4}, {}});
    query.result.push_back({{5}, {5}, {7}});
    std::printf("%s\n", query.to_str().c_str());
    std::printf("%s\n", std::to_string(query.size()).c_str());
    std::printf("%s\n", str(static_cast<long long>(query[0].l[1])).c_str());
}

void probe_math() {
    section("math");
    std::printf("%s\n", str(is_perm(125874, 251748)).c_str());
    std::printf("%s\n", str(is_palindromic(12321)).c_str());
    std::printf("%s\n", str(is_palindromic("1231")).c_str());
    std::printf("%s\n", str(is_pandigital(123456789)).c_str());
    std::printf("%s\n", str(is_pandigital(123456788)).c_str());
    std::printf("%s\n", std::to_string(d(220)).c_str());
    std::printf("%s\n", py_list(pal_list(2)).c_str());
    std::printf("%s\n", py_list(pal_list(3)).c_str());
    std::printf("%s\n", std::to_string(sof_digits(145)).c_str());
    std::printf("%s\n", fib100().c_str());
    std::printf("%s\n", std::to_string(sos_digits(123)).c_str());
    std::printf("%s\n", std::to_string(pow_digits(123, 3)).c_str());
    std::printf("%s\n", str(is_prime(97)).c_str());
    std::printf("%s\n", str(is_prime(1)).c_str());
    std::printf("%s\n", str(miller_rabin(2305843009213693951ULL)).c_str());
    std::printf("%s\n", py_list(factor(786456)).c_str());
    std::printf("%s\n", perm(30, "abcde").c_str());
    std::printf("%s\n", std::to_string(binomial(30, 12)).c_str());
    std::printf("%s\n", std::to_string(catalan_number(10)).c_str());
    std::printf("%s\n", py_list(prime_sieve(25)).c_str());
    const auto [u, v, g] = exgcd(21, 45);
    std::printf("(%lld, %lld, %lld)\n", u, v, g);
    std::printf("%s\n", std::to_string(mod_inverse(3, 11)).c_str());
    std::printf("%s\n", std::to_string(phi(36)).c_str());
    std::printf("%s\n", std::to_string(miu(30)).c_str());
    std::printf("%s\n", std::to_string(miu(12)).c_str());
    std::printf("%s\n", dec2base(255, 16).c_str());
    std::printf("%s\n", n2words(123456789).c_str());
    std::printf("%s\n", n2words(1000).c_str());
    std::printf("%s\n", n2words(0).c_str());
    std::printf("%s\n", py_list(anti_primes_up_to(1000)).c_str());
}

void probe_graders() {
    section("graders");
    {
        const GraderResult result = CYaRonGraders().invoke("NOIPStyle", "1 2\n3 4\n", "1 2\n3 5\n");
        std::printf("%s|%s\n", str(result.ok).c_str(), result.message.c_str());
    }
    {
        const GraderResult result = CYaRonGraders().invoke("NOIPStyle", "1 2\n", "1 2\n3 5\n");
        std::printf("%s|%s\n", str(result.ok).c_str(), result.message.c_str());
    }
    {
        const GraderResult result = CYaRonGraders().invoke("NOIPStyle", "1 2\n3 4 5\n", "1 2\n3 4\n");
        std::printf("%s|%s\n", str(result.ok).c_str(), result.message.c_str());
    }
    {
        const GraderResult result = CYaRonGraders().invoke("NOIPStyle", "1 2\n3\n", "1 2\n3 4\n");
        std::printf("%s|%s\n", str(result.ok).c_str(), result.message.c_str());
    }
    {
        const GraderResult result = CYaRonGraders().invoke("NOIPStyle", "1 2  \n3 4\n\n", "1 2\n3 4");
        std::printf("%s|%s\n", str(result.ok).c_str(), result.message.c_str());
    }
    {
        const GraderResult result = CYaRonGraders().invoke("FullText", "abc", "abc");
        std::printf("%s|%s\n", str(result.ok).c_str(), result.message.c_str());
    }
    {
        const GraderResult result = CYaRonGraders().invoke("FullText", "abc", "abd");
        std::printf("%s|%s\n", str(result.ok).c_str(), result.message.c_str());
    }
    {
        const CompareMismatch mismatch("prog", "On line 1 column 1, read 9, expected 1.");
        std::printf("%s\n", mismatch.what());
    }
}

void probe_string() {
    section("string");
    const std::string text = "  alpha beta  \n\n";
    std::printf("%s\n", py_str_list(strtolines(text)).c_str());
    std::printf("%s\n", escape_path("plain/path.in").c_str());
    std::printf("%s\n", escape_path("with space/x.in").c_str());
    std::printf("%s\n", escape_path("it's/x.in").c_str());
    std::printf("%s\n", py_list(ati({0, 7, 50, 1e4})).c_str());
}

}  // namespace

int main() {
    probe_str();
    probe_io();
    probe_graph();
    probe_polygon();
    probe_query();
    probe_math();
    probe_graders();
    probe_string();
    return 0;
}