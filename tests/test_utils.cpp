// CYaRon4Cpp - utils / random / log tests
// SPDX-License-Identifier: LGPL-3.0-or-later
#include <algorithm>
#include <filesystem>
#include <stdexcept>
#include <set>
#include <string>
#include <vector>

#include "cyaron/cyaron.hpp"
#include "test_framework.hpp"

using namespace cyaron;

TEST(ati_matches_python) {
    const std::vector<int> values = ati({0, 7, 50, 1e4});
    CHECK_EQ(values.size(), std::size_t{4});
    CHECK_EQ(values[0], 0);
    CHECK_EQ(values[1], 7);
    CHECK_EQ(values[2], 50);
    CHECK_EQ(values[3], 10000);
}

TEST(strtolines) {
    // Each line is rstripped and trailing empty lines are dropped, so the empty
    // line in the middle stays.
    const std::vector<std::string> lines = strtolines("a\nb\r\n\nc\n");
    CHECK_EQ(lines.size(), std::size_t{4});
    CHECK_EQ(lines[0], "a");
    CHECK_EQ(lines[1], "b");
    CHECK_EQ(lines[2], "");
    CHECK_EQ(lines[3], "c");
}

TEST(escape_path_matches_shlex_quote) {
    // Upstream: shlex.quote() on POSIX, `"` + backslashes turned into slashes +
    // `"` on Windows (cyaron.utils.escape_path).
#ifdef _WIN32
    CHECK_EQ(escape_path("plain"), "\"plain\"");
    CHECK_EQ(escape_path("a b"), "\"a b\"");
    CHECK_EQ(escape_path("it's/x.in"), "\"it's/x.in\"");
    CHECK_EQ(escape_path(""), "\"\"");
    CHECK_EQ(escape_path("a\\b c"), "\"a/b c\"");
#else
    CHECK_EQ(escape_path("plain"), "plain");
    CHECK_EQ(escape_path("a b"), "'a b'");
    CHECK_EQ(escape_path("it's/x.in"), R"('it'"'"'s/x.in')");
    CHECK_EQ(escape_path(""), "''");
#endif
}

TEST(randint_bounds) {
    seed_rng(1);
    for (int i = 0; i < 2000; ++i) {
        const long long value = randint(-3LL, 5LL);
        CHECK(value >= -3 && value <= 5);
    }
    for (int i = 0; i < 100; ++i) CHECK_EQ(randint(7, 7), 7LL);
    CHECK_THROWS(randint(5, 4), std::invalid_argument);
}

TEST(random_uniform_range) {
    seed_rng(2);
    for (int i = 0; i < 1000; ++i) {
        const double value = cyaron::random();
        CHECK(value >= 0.0 && value < 1.0);
        const double ranged = uniform(2.0, 3.0);
        CHECK(ranged >= 2.0 && ranged <= 3.0);
    }
}

TEST(randrange_semantics) {
    seed_rng(3);
    for (int i = 0; i < 200; ++i) {
        const long long value = randrange(2, 10);
        CHECK(value >= 2 && value < 10);
    }
    for (int i = 0; i < 200; ++i) {
        const long long value = randrange(0, 10, 3);
        CHECK(value == 0 || value == 3 || value == 6 || value == 9);
    }
    CHECK_THROWS(randrange(5, 5), std::invalid_argument);
}

TEST(choice_and_shuffle) {
    seed_rng(4);
    const std::string pool = "abc";
    for (int i = 0; i < 100; ++i) CHECK(pool.find(choice(pool)) != std::string::npos);
    std::vector<int> values{1, 2, 3, 4, 5, 6, 7, 8};
    shuffle(values);
    std::vector<int> sorted = values;
    std::sort(sorted.begin(), sorted.end());
    CHECK_EQ(sorted, (std::vector<int>{1, 2, 3, 4, 5, 6, 7, 8}));
}

TEST(sample_is_a_subset_without_duplicates) {
    seed_rng(5);
    const std::vector<int> values{1, 2, 3, 4, 5, 6, 7, 8, 9, 10};
    const std::vector<int> picked = sample(values, 4);
    CHECK_EQ(picked.size(), std::size_t{4});
    std::set<int> unique(picked.begin(), picked.end());
    CHECK_EQ(unique.size(), std::size_t{4});
    for (int value : picked) CHECK(std::find(values.begin(), values.end(), value) != values.end());
    CHECK_THROWS(sample(values, 11), std::invalid_argument);
}

TEST(seed_string_is_stable) {
    seed_rng("deterministic");
    const long long first = randint(0LL, 1LL << 40);
    seed_rng("deterministic");
    const long long second = randint(0LL, 1LL << 40);
    CHECK_EQ(first, second);
    seed_rng("different");
    const long long third = randint(0LL, 1LL << 40);
    CHECK(first != third);
}

TEST(process_args_reads_randseed) {
    seed_rng("process-args");
    const long long expected = randint(0LL, 1LL << 40);
    seed_rng("x");
    process_args(std::vector<std::string>{"program", "--randseed=process-args"});
    CHECK_EQ(randint(0LL, 1LL << 40), expected);
}

TEST(make_dirs_creates_nested_path) {
    // make_dirs() creates the parent directory of the given file path, the
    // os.makedirs(os.path.dirname(path)) of cyaron.io.
    const std::string path = "/tmp/cyaron4cpp_test/dirs/a/b/c.in";
    std::filesystem::remove_all("/tmp/cyaron4cpp_test/dirs");
    make_dirs(path);
    CHECK(std::filesystem::is_directory("/tmp/cyaron4cpp_test/dirs/a/b"));
    make_dirs(path);  // idempotent
    CHECK(std::filesystem::is_directory("/tmp/cyaron4cpp_test/dirs/a/b"));
}

TEST(log_levels) {
    std::vector<std::string> lines;
    log::register_logfunc([&lines](log::Level, const std::string& line) { lines.push_back(line); });
    log::set_quiet();
    log::debug("hidden");
    log::set_normal();
    log::info("visible");
    log::debug("still hidden");
    log::set_verbose();
    log::debug("now visible");
    CHECK_EQ(lines.size(), std::size_t{2});
    CHECK_EQ(lines[0], "visible");
    CHECK_EQ(lines[1], "now visible");
    log::register_logfunc(nullptr);
    log::set_normal();
}