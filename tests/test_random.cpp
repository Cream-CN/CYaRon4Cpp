// CYaRon4Cpp - CPython MT19937 compatibility tests
// Expected values were produced by CPython 3.12.11 (Modules/_randommodule.c
// plus Lib/random.py) and upstream cyaron at git HEAD.
// SPDX-License-Identifier: LGPL-3.0-or-later
#include <cmath>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <vector>

#include "cyaron/cyaron.hpp"
#include "test_framework.hpp"

using namespace cyaron;

TEST(random_matches_cpython_integer_seeds) {
    struct Case {
        std::uint64_t seed;
        double values[4];
    };
    const Case cases[] = {
        {42ULL, {0.6394267984578837, 0.025010755222666936, 0.27502931836911926, 0.22321073814882275}},
        {0ULL, {0.8444218515250481, 0.7579544029403025, 0.420571580830845, 0.25891675029296335}},
        {1ULL, {0.13436424411240122, 0.8474337369372327, 0.763774618976614, 0.2550690257394217}},
        {4294967303ULL, {0.22550888929893187, 0.35860096918797, 0.7992331241239754, 0.9603563128657961}},
        {9223372036854788153ULL, {0.30477471939133105, 0.21243216957860434, 0.6640283412362986, 0.23978354768568233}},
    };
    for (const Case& item : cases) {
        seed_rng(item.seed);
        for (double expected : item.values) CHECK_EQ(cyaron::random(), expected);
    }
}

TEST(random_matches_cpython_string_seeds) {
    struct Case {
        const char* seed;
        double values[4];
    };
    const Case cases[] = {
        {"pinkrabbit",
         {0.17927774191981538, 0.07444290383703311, 0.6910810771098689, 0.29449026503742326}},
        {"", {0.9602256525641875, 0.595411957851699, 0.3880117152955401, 0.7335810344878906}},
        {"中文", {0.7222654426989589, 0.5003184928274138, 0.9499360348448554, 0.8123847004400273}},
        {"CYaRon 4 C++",
         {0.15552048190891665, 0.6311835157398382, 0.022035286318684677, 0.011585421902721826}},
    };
    for (const Case& item : cases) {
        seed_rng(item.seed);
        for (double expected : item.values) CHECK_EQ(cyaron::random(), expected);
    }
}

TEST(getrandbits_matches_cpython) {
    seed_rng(42ULL);
    const std::uint64_t expected[] = {
        0ULL,
        1ULL,
        0ULL,
        0ULL,
        48598ULL,
        590620971ULL,
        1051802512ULL,
        958682846ULL,
        14425663299753ULL,
        6831454145019129197ULL,
        10060236952204337488ULL,
    };
    const int bits[] = {0, 1, 2, 5, 16, 31, 32, 33, 47, 63, 64};
    for (std::size_t i = 0; i < sizeof(bits) / sizeof(bits[0]); ++i) {
        CHECK_EQ(getrandbits(bits[i]), expected[i]);
    }
    CHECK_THROWS(getrandbits(-1), std::invalid_argument);
    CHECK_THROWS(getrandbits(65), std::invalid_argument);

    // The engine exposes the raw genrand_uint32() words, which are what a
    // fresh CPython Random(42).getrandbits(32) returns twice in a row.
    MT19937 raw(42ULL);
    CHECK_EQ(raw.next_u32(), 2746317213U);
    CHECK_EQ(raw.next_u32(), 478163327U);
    MT19937 engine(42ULL);
    CHECK_EQ(engine.random(), 0.6394267984578837);
}

TEST(randint_and_randrange_match_cpython) {
    seed_rng(2024ULL);
    CHECK_EQ(static_cast<long long>(randint(-100, 100)), 20LL);
    CHECK_EQ(static_cast<long long>(randint(-100, 100)), -54LL);
    CHECK_EQ(static_cast<long long>(randint(-100, 100)), 86LL);
    CHECK_EQ(static_cast<long long>(randint(-100, 100)), 48LL);
    CHECK_EQ(randrange(10), 4LL);
    CHECK_EQ(randrange(10), 3LL);
    CHECK_EQ(randrange(10), 6LL);
    CHECK_EQ(randrange(-50, 50), 46LL);
    CHECK_EQ(randrange(-50, 50), 41LL);
    CHECK_EQ(randrange(-50, 50), 47LL);
    CHECK_EQ(randrange(-50, 50), -17LL);
    CHECK_EQ(randrange(1, 20, 3), 13LL);
    CHECK_EQ(randrange(1, 20, 3), 4LL);
    CHECK_EQ(randrange(1, 20, 3), 16LL);
    CHECK_EQ(randrange(10, 0, -2), 4LL);
    CHECK_EQ(randrange(10, 0, -2), 6LL);
    CHECK_EQ(randrange(10, 0, -2), 4LL);
    CHECK_EQ(randrange(-10, -1, 4), -2LL);
    CHECK_EQ(randrange(-10, -1, 4), -2LL);
    CHECK_EQ(randint(0, 0), 0);
    CHECK_EQ(randint(0, 0), 0);
    CHECK_EQ(randint<long long>(-(1LL << 40), 1LL << 40), -189549346908LL);
    CHECK_EQ(randint<long long>(-(1LL << 40), 1LL << 40), 960903102879LL);
    CHECK_EQ(randint<long long>(-(1LL << 40), 1LL << 40), -448169011590LL);

    CHECK_THROWS(randint(5, 4), std::invalid_argument);
    CHECK_THROWS(randrange(0), std::invalid_argument);
    CHECK_THROWS(randrange(-3), std::invalid_argument);
    CHECK_THROWS(randrange(5, 5), std::invalid_argument);
    CHECK_THROWS(randrange(1, 10, 0), std::invalid_argument);
    CHECK_THROWS(randrange(9, 2, 2), std::invalid_argument);
}

TEST(shuffle_sample_choices_match_cpython) {
    seed_rng(7ULL);
    std::vector<int> values{0, 1, 2, 3, 4, 5, 6, 7, 8, 9};
    shuffle(values);
    CHECK_EQ(values, (std::vector<int>{8, 3, 1, 4, 7, 0, 9, 6, 2, 5}));

    CHECK_EQ(sample(values, 4), (std::vector<int>{2, 4, 8, 6}));

    std::vector<int> hundred(100);
    for (int i = 0; i < 100; ++i) hundred[static_cast<std::size_t>(i)] = i;
    CHECK_EQ(sample(hundred, 7), (std::vector<int>{55, 53, 8, 30, 11, 70, 54}));

    std::vector<int> thirty(30);
    for (int i = 0; i < 30; ++i) thirty[static_cast<std::size_t>(i)] = i;
    CHECK_EQ(sample(thirty, 25),
             (std::vector<int>{1, 26, 18, 3, 7, 20, 24, 27, 29, 22, 23, 12, 21, 25, 17, 8, 13, 2, 4, 6, 19, 14,
                               15, 11, 9}));

    const std::vector<int> population{10, 20, 30, 40, 50};
    const std::vector<long long> weights{1, 2, 3, 4, 5};
    CHECK_EQ(choices(population, weights, 6), (std::vector<int>{40, 50, 20, 40, 20, 20}));

    const std::vector<int> small{10, 20, 30};
    CHECK_EQ(choice(small), 30);
    CHECK_EQ(choice(small), 10);
    CHECK_EQ(choice(small), 30);

    CHECK_THROWS(sample(values, 11), std::invalid_argument);
    CHECK_THROWS(choice(std::vector<int>{}), std::invalid_argument);
    CHECK_THROWS(choice(std::string("")), std::invalid_argument);
    CHECK_THROWS(choices(population, std::vector<long long>{1, 2}, 1), std::invalid_argument);
    CHECK_THROWS(choices(population, std::vector<long long>{0, 0, 0, 0, 0}, 1), std::invalid_argument);
}

TEST(stream_consumption_matches_cpython) {
    const auto checkpoint = [](const std::string& seed) {
        seed_rng(seed);
    };

    checkpoint("stream");
    (void)Vector::random(5, {Range(1, 10), Range(1, 10)}, VectorRandomMode::repeatable);
    CHECK_EQ(cyaron::random(), 0.5214490489762981);

    checkpoint("stream");
    (void)Vector::random(5, {Range(1, 10), Range(1, 10)}, VectorRandomMode::unique);
    CHECK_EQ(cyaron::random(), 0.5436721952194442);

    checkpoint("stream");
    (void)Vector::random_float_vector(3, {Range(1, 10), Range(-5, 5)});
    CHECK_EQ(cyaron::random(), 0.9578745186938094);

    checkpoint("stream");
    {
        GraphOptions options;
        options.weight_limit = WeightLimit(1, 3);
        (void)Graph::graph(5, 6, options);
    }
    CHECK_EQ(cyaron::random(), 0.19896863596463332);

    checkpoint("stream");
    {
        TreeOptions options;
        options.weight_limit = WeightLimit(1, 3);
        (void)Graph::tree(6, 0.3, 0.2, options);
    }
    CHECK_EQ(cyaron::random(), 0.48403041490792764);

    checkpoint("stream");
    {
        BinaryTreeOptions options;
        options.weight_limit = WeightLimit(1, 3);
        (void)Graph::binary_tree(6, 0.2, 0.3, options);
    }
    CHECK_EQ(cyaron::random(), 0.3677640515418128);

    checkpoint("stream");
    {
        TreeOptions options;
        options.weight_limit = WeightLimit(1, 3);
        (void)Graph::forest(8, 2, options);
    }
    CHECK_EQ(cyaron::random(), 0.3677640515418128);

    checkpoint("stream");
    {
        GraphOptions options;
        options.loop = true;
        options.weight_limit = WeightLimit(1, 3);
        (void)Graph::DAG(5, 7, options);
    }
    CHECK_EQ(cyaron::random(), 0.5396486942551656);

    checkpoint("stream");
    {
        GraphOptions options;
        options.weight_limit = WeightLimit(1, 3);
        (void)Graph::UDAG(5, 7, options);
    }
    CHECK_EQ(cyaron::random(), 0.6390868738216805);

    checkpoint("stream");
    (void)Polygon::convex_hull(6);
    CHECK_EQ(cyaron::random(), 0.025426922650832462);

    checkpoint("stream");
    (void)Polygon::simple_polygon({{0, 0}, {3, 1}, {1, 4}, {5, 2}, {2, -1}, {4, 4}, {0, 5}});
    CHECK_EQ(cyaron::random(), 0.1998534703720931);

    checkpoint("stream");
    (void)RangeQuery::random(3, {Range(10), Range(3, 8)});
    CHECK_EQ(cyaron::random(), 0.5998317027806286);

    checkpoint("stream");
    (void)String::random_paragraph(2);
    CHECK_EQ(cyaron::random(), 0.6275927851270025);

    checkpoint("stream");
    (void)String::random_sentence(4);
    CHECK_EQ(cyaron::random(), 0.2644249208862227);

    checkpoint("stream");
    (void)String::random(8);
    CHECK_EQ(cyaron::random(), 0.41677937272213705);
}

TEST(random_regular_stream_alignment_and_determinism) {
    // Upstream's xeger owns an unseeded private Random(): the pattern text is
    // not reproducible across runs, but the global stream advances by exactly
    // one random.choice() call per random_regular() call. These draws match
    // CPython 3.12.11 after the same two calls.
    seed_rng("regex-stream");
    const std::string single = String::random_regular("[a-c]{3,5}\\d+");
    const std::string listed = String::random_regular(std::vector<std::string>{"[ab]{2,4}", "x[0-9]+"});
    CHECK_EQ(cyaron::random(), 0.12081196760811808);
    CHECK_EQ(cyaron::random(), 0.8084973373244315);

    seed_rng("regex-stream");
    CHECK_EQ(String::random_regular("[a-c]{3,5}\\d+"), single);
    CHECK_EQ(String::random_regular(std::vector<std::string>{"[ab]{2,4}", "x[0-9]+"}), listed);

    CHECK(single.size() >= 4 && single.size() <= 15);
    std::size_t index = 0;
    while (index < single.size() && single[index] >= 'a' && single[index] <= 'c') ++index;
    CHECK(index >= 3 && index <= 5);
    CHECK(index < single.size());
    for (std::size_t i = index; i < single.size(); ++i) CHECK(single[i] >= '0' && single[i] <= '9');
}

TEST(switch_graph_switch_matches_cpython) {
    const std::vector<std::pair<int, int>> edges{{1, 2}, {2, 3}, {3, 4}, {4, 5}, {5, 6}, {6, 1}, {1, 4}};
    const auto format = [](bool ok, const std::vector<std::pair<int, int>>& list) {
        std::string out = ok ? "T " : "F ";
        for (std::size_t i = 0; i < list.size(); ++i) {
            if (i) out += " ";
            out += std::to_string(list[i].first) + "-" + std::to_string(list[i].second);
        }
        return out;
    };

    seed_rng("switchtest");
    SwitchGraph undirected(edges, false);
    const SwitchGraph before_copy = undirected;
    const char* expected_undirected[] = {
        "T 1-2 1-3 1-6 2-4 3-4 4-5 5-6",
        "F 1-2 1-3 1-6 2-4 3-4 4-5 5-6",
        "F 1-2 1-3 1-6 2-4 3-4 4-5 5-6",
        "F 1-2 1-3 1-6 2-4 3-4 4-5 5-6",
        "T 1-3 1-4 1-6 2-3 2-4 4-5 5-6",
        "F 1-3 1-4 1-6 2-3 2-4 4-5 5-6",
        "F 1-3 1-4 1-6 2-3 2-4 4-5 5-6",
        "T 1-3 1-4 1-5 2-3 2-4 4-6 5-6",
        "F 1-3 1-4 1-5 2-3 2-4 4-6 5-6",
        "F 1-3 1-4 1-5 2-3 2-4 4-6 5-6",
    };
    for (const char* expected : expected_undirected) {
        const bool ok = undirected.switch_edges(false, false);
        CHECK_EQ(format(ok, undirected.get_edges()), std::string(expected));
    }

    SwitchGraph copied = before_copy;
    CHECK_EQ(copied.get_edges(), before_copy.get_edges());
    CHECK_EQ(before_copy.edge_count(), 7LL);
    CHECK_EQ(before_copy.get_edges().size(), std::size_t{7});

    seed_rng("switchtest");
    SwitchGraph directed(edges, true);
    const char* expected_directed[] = {
        "T 1-2 1-3 2-4 3-4 4-5 5-6 6-1",
        "T 1-3 1-6 2-4 3-4 4-5 5-2 6-1",
        "F 1-3 1-6 2-4 3-4 4-5 5-2 6-1",
        "T 1-3 1-6 2-4 3-1 4-5 5-2 6-4",
        "F 1-3 1-6 2-4 3-1 4-5 5-2 6-4",
        "T 1-3 1-6 2-4 3-4 4-5 5-2 6-1",
        "F 1-3 1-6 2-4 3-4 4-5 5-2 6-1",
        "T 1-5 1-6 2-4 3-4 4-3 5-2 6-1",
        "F 1-5 1-6 2-4 3-4 4-3 5-2 6-1",
        "T 1-4 1-6 2-4 3-5 4-3 5-2 6-1",
    };
    for (const char* expected : expected_directed) {
        const bool ok = directed.switch_edges(false, false);
        CHECK_EQ(format(ok, directed.get_edges()), std::string(expected));
    }
}

TEST(seed_reset_repeats_stream) {
    seed_rng("repeat");
    const double first = cyaron::random();
    const long long a = randint<long long>(-1000000, 1000000);
    seed_rng("repeat");
    CHECK_EQ(cyaron::random(), first);
    CHECK_EQ(randint<long long>(-1000000, 1000000), a);

    seed_rng(std::uint64_t{99});
    const double int_seed = cyaron::random();
    seed_rng("99");
    CHECK_NE(cyaron::random(), int_seed);
}
