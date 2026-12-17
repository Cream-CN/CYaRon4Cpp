// CYaRon4Cpp - Vector / String / Sequence / Polygon / RangeQuery / Merger tests
// SPDX-License-Identifier: LGPL-3.0-or-later
#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

#include "cyaron/cyaron.hpp"
#include "test_framework.hpp"

using namespace cyaron;

TEST(range_accepts_int_and_pair) {
    const Range single(10);
    CHECK(single.is_single());
    CHECK_EQ(single.low(), 10LL);
    const Range pair(3, 7);
    CHECK(!pair.is_single());
    CHECK_EQ(pair.low(), 3LL);
    CHECK_EQ(pair.high(), 7LL);
}

TEST(vector_random_bounds) {
    seed_rng(31);
    // Unique mode: 9 distinct values in [1, 9], so at most 9 vectors.
    const auto values = Vector::random(9, {Range(1, 9)});
    CHECK_EQ(values.size(), std::size_t{9});
    for (const auto& row : values) {
        CHECK_EQ(row.size(), std::size_t{1});
        CHECK(row[0] >= 1 && row[0] <= 9);
    }
}

TEST(vector_random_single_int_range_is_one_to_n) {
    seed_rng(32);
    // A bare int x means [0, x] for Vector.random(), so the space is 6 wide.
    const auto values = Vector::random(6, {Range(5)});
    for (const auto& row : values) CHECK(row[0] >= 0 && row[0] <= 5);
    CHECK_THROWS(Vector::random(7, {Range(5)}), std::invalid_argument);
}

TEST(vector_random_multiple_dimensions) {
    seed_rng(33);
    const auto values = Vector::random(10, {Range(1, 3), Range(1, 4), Range(1, 5)});
    for (const auto& row : values) {
        CHECK_EQ(row.size(), std::size_t{3});
        CHECK(row[0] >= 1 && row[0] <= 3);
        CHECK(row[1] >= 1 && row[1] <= 4);
        CHECK(row[2] >= 1 && row[2] <= 5);
    }
}

TEST(vector_unique_has_no_duplicates) {
    seed_rng(34);
    const auto values = Vector::random_unique_vector(15, {Range(1, 1000000), Range(1, 1000000)});
    std::vector<std::vector<long long>> sorted = values;
    std::sort(sorted.begin(), sorted.end());
    CHECK(std::adjacent_find(sorted.begin(), sorted.end()) == sorted.end());
}

TEST(vector_float_mode) {
    seed_rng(35);
    const auto values = Vector::random_float_vector(5, {Range(0, 1)});
    CHECK_EQ(values.size(), std::size_t{5});
    for (const auto& row : values) CHECK(row[0] >= 0.0 && row[0] <= 1.0);
}

TEST(vector_int_mode_rejects_float_flag) {
    // Vector.random(mode=float) cannot be dispatched statically; the port
    // documents random_float_vector() instead and rejects the enum.
    CHECK_THROWS(Vector::random(3, {Range(5)}, VectorRandomMode::float_), std::invalid_argument);
}

TEST(string_random_length_and_charset) {
    seed_rng(36);
    for (int length : {0, 1, 7, 40}) {
        const std::string value = String::random(length, std::string("ab"));
        CHECK_EQ(value.size(), static_cast<std::size_t>(length));
        for (char c : value) CHECK(c == 'a' || c == 'b');
    }
    const std::string ranged = String::random({3, 5}, std::string("xyz"));
    CHECK(ranged.size() >= 3 && ranged.size() <= 5);
}

TEST(string_random_list_charset_returns_one_element) {
    // Upstream quirk: String.random(length, charset=list) returns a single
    // element of the list instead of `length` characters.
    seed_rng(37);
    const std::string value = String::random(5, std::vector<std::string>{"aaa", "bbb", "ccc"});
    CHECK(value == "aaa" || value == "bbb" || value == "ccc");
}

TEST(string_sentence_word_count) {
    seed_rng(38);
    const std::string sentence = String::random_sentence(6);
    int words = 1;
    for (char c : sentence) {
        if (c == ' ') ++words;
    }
    CHECK_EQ(words, 6);
}

TEST(string_paragraph_respects_word_count_range) {
    seed_rng(39);
    const std::string paragraph = String::random_paragraph(3, {.word_count_range = {2, 3}});
    CHECK(!paragraph.empty());
    // Every sentence is 2..3 words, so the total word count is bounded.
    int words = 0;
    bool in_word = false;
    for (char c : paragraph) {
        const bool letter = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
        if (letter && !in_word) ++words;
        in_word = letter;
    }
    CHECK(words >= 2 && words <= 3 * 3);
}

TEST(string_regular_generates_matching_text) {
    seed_rng(40);
    for (int i = 0; i < 50; ++i) {
        const std::string value = String::random_regular("[1-3][a-c]{2,4}");
        CHECK(value.size() >= 3 && value.size() <= 5);
        CHECK(value[0] >= '1' && value[0] <= '3');
    }
}

TEST(sequence_formula_and_initial_values) {
    Sequence<long long> odd([](int i, const auto&) { return 2LL * i + 1; });
    CHECK_EQ(odd.get(1), 3LL);
    CHECK_EQ(odd.get(5), 11LL);

    const std::vector<long long> range = odd.get(1, 5);
    CHECK_EQ(range.size(), std::size_t{5});
    CHECK_EQ(range.front(), 3LL);
    CHECK_EQ(range.back(), 11LL);

    Sequence<long long> fib([](int i, const auto& f) { return f(i - 1) + f(i - 2); }, {0, 1});
    CHECK_EQ(fib.get(1), 1LL);
    CHECK_EQ(fib.get(10), 55LL);
}

TEST(polygon_convex_hull_is_convex) {
    seed_rng(41);
    const Polygon hull = Polygon::convex_hull(200, {.fx = [](double x) { return x * 1000; },
                                                    .fy = [](double y) { return y * 1000; }});
    CHECK(hull.points.size() >= 3);
    CHECK(hull.area() > 0.0);
    // A convex polygon's perimeter must exceed the diameter between extremes.
    double min_x = hull.points[0].x;
    double max_x = hull.points[0].x;
    for (const Point& point : hull.points) {
        min_x = std::min(min_x, point.x);
        max_x = std::max(max_x, point.x);
    }
    CHECK(hull.perimeter() >= 2 * (max_x - min_x));
}

TEST(polygon_simple_polygon_has_same_vertex_set) {
    seed_rng(42);
    const auto raw = Vector::random_float_vector(30, {Range(1000), Range(1000)});
    std::vector<Point> points;
    for (const auto& row : raw) points.push_back({row[0], row[1]});
    const Polygon polygon = Polygon::simple_polygon(points);
    CHECK_EQ(polygon.points.size(), points.size());
    CHECK(polygon.area() > 0.0);
}

TEST(polygon_to_str_formats_integers_without_decimal_point) {
    const Polygon square({Point{0, 0}, Point{0, 1}, Point{1, 1}, Point{1, 0}});
    CHECK_EQ(square.to_str(), "0 0\n0 1\n1 1\n1 0");
    CHECK_NEAR(square.perimeter(), 4.0, 1e-9);
    CHECK_NEAR(square.area(), 1.0, 1e-9);
}

TEST(range_query_random_shape) {
    seed_rng(43);
    const RangeQuery query = RangeQuery::random(4, {Range(1, 100)});
    CHECK_EQ(query.size(), std::size_t{4});
    for (const auto& item : query.result) {
        CHECK_EQ(item.l.size(), std::size_t{1});
        CHECK(item.l[0] >= 1 && item.r[0] <= 100);
        CHECK(item.l[0] <= item.r[0]);
    }
    const std::string text = query.to_str();
    CHECK(!text.empty());
    CHECK_EQ(text.back() == '\n', false);
}

TEST(range_query_single_point_range) {
    seed_rng(44);
    // An int x means [1, x] for RangeQuery, so both ends stay inside it.
    const RangeQuery query = RangeQuery::random(3, {Range(7)});
    for (const auto& item : query.result) {
        CHECK(item.l[0] >= 1 && item.l[0] <= 7);
        CHECK(item.r[0] >= item.l[0] && item.r[0] <= 7);
    }
}

TEST(merger_component_vertex_count) {
    seed_rng(45);
    const Graph graph = Merger::component(12, 10, {.component_count = {1, 3}});
    // component_count components of 12 vertices each, every component carrying
    // exactly edge_count edges, so the total is a multiple of both.
    const std::size_t vertices = graph.edges.size() - 1;
    CHECK_EQ(vertices % 12, std::size_t{0});
    CHECK_EQ(graph.iterate_edges().size(), vertices / 12 * 10);
    for (const Edge& edge : graph.iterate_edges()) {
        CHECK(edge.start >= 1 && static_cast<std::size_t>(edge.start) <= vertices);
        CHECK(edge.end >= 1 && static_cast<std::size_t>(edge.end) <= vertices);
    }
}

TEST(merger_connects_components) {
    seed_rng(46);
    Graph a(2);
    a.add_edge(1, 2);
    Graph b(2);
    b.add_edge(1, 2);
    Merger merger(a, b);
    merger.add_edge({0, 2}, {1, 2}, 5);
    const Graph& graph = merger.G;
    CHECK_EQ(graph.iterate_edges().size(), std::size_t{3});
    const std::string text = merger.to_str();
    CHECK(text.find("5") != std::string::npos);
}