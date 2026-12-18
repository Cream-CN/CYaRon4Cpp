// CYaRon4Cpp - math tests
// SPDX-License-Identifier: LGPL-3.0-or-later
#include <algorithm>
#include <string>
#include <vector>

#include "cyaron/cyaron.hpp"
#include "test_framework.hpp"

using namespace cyaron;

TEST(is_perm_and_palindrome_and_pandigital) {
    CHECK(is_perm(1234, 4321));
    CHECK(!is_perm(1234, 4322));
    CHECK(is_palindromic(12321));
    CHECK(is_palindromic(std::string("abba")));
    CHECK(!is_palindromic(1232));
    CHECK(is_pandigital(123456789));
    CHECK(!is_pandigital(1234567899));
    CHECK(is_pandigital(1234, 4));
}

TEST(d_sums_all_divisors) {
    // Upstream sums the proper divisors: 1 plus every i and n / i for i >= 2,
    // so d(1) collapses to 0 and n itself is never added.
    CHECK_EQ(d(1), 0LL);
    CHECK_EQ(d(6), 6LL);    // 1+2+3
    CHECK_EQ(d(12), 16LL);  // 1+2+3+4+6
    CHECK_EQ(d(97), 1LL);   // prime: only 1
    CHECK_EQ(d(100), 117LL);
}

TEST(pal_list_matches_python_order) {
    const std::vector<long long> two = pal_list(2);
    CHECK_EQ(two.size(), std::size_t{9});
    CHECK_EQ(two.front(), 11LL);
    CHECK_EQ(two.back(), 99LL);

    const std::vector<long long> three = pal_list(3);
    CHECK_EQ(three.size(), std::size_t{90});
    CHECK_EQ(three.front(), 101LL);
    CHECK_EQ(three[1], 111LL);
    CHECK_EQ(three.back(), 999LL);
}

TEST(digit_sums) {
    CHECK_EQ(sof_digits(12345), 1LL + 2 + 6 + 24 + 120);  // sum of factorials of the digits
    CHECK_EQ(pow_digits(123, 3), 1LL + 8LL + 27LL);
    CHECK_EQ(sos_digits(123), 1LL + 4LL + 9LL);
}

TEST(fibonacci_known_values) {
    CHECK_EQ(fibonacci(0), Int128{0});
    CHECK_EQ(fibonacci(1), Int128{1});
    CHECK_EQ(fibonacci(10), Int128{55});
    // F(92) is the largest Fibonacci number that fits in long long; it must be
    // exact with or without __int128.
    CHECK_EQ(fibonacci(92), Int128{7540113804746346429LL});
    CHECK_EQ(str(fibonacci(92)), "7540113804746346429");
#ifdef __SIZEOF_INT128__
    CHECK_EQ(str(fibonacci(100)), "354224848179261915075");  // the literal does not fit in long long
#else
    // MSVC has no __int128, so Int128 is long long and fibonacci() is exact only
    // up to F(92).  fibonacci_decimal() is the arbitrary-precision path and is
    // the one that keeps the Python-compatible answer.
    CHECK_EQ(fibonacci_decimal(100), "354224848179261915075");
#endif
    CHECK_THROWS(fibonacci(-1), std::invalid_argument);
    CHECK_EQ(fibonacci_decimal(0), "0");
    CHECK_EQ(fibonacci_decimal(10), "55");
    CHECK_EQ(fibonacci_decimal(184), "127127879743834334146972278486287885163");
}

TEST(primality) {
    for (long long prime : {2LL, 3LL, 5LL, 97LL, 7919LL, 104729LL}) CHECK(is_prime(prime));
    for (long long composite : {0LL, 1LL, 4LL, 100LL, 7917LL, 104730LL}) CHECK(!is_prime(composite));
    CHECK(miller_rabin(1000000007ULL));
    CHECK(!miller_rabin(1000000009ULL * 1000000007ULL));
}

TEST(factor_matches_python) {
    const auto factors = factor(786456);
    CHECK_EQ(factors.size(), std::size_t{4});
    CHECK_EQ(factors[0].first, 2LL);
    CHECK_EQ(factors[0].second, 3);
    CHECK_EQ(factors[1].first, 3LL);
    CHECK_EQ(factors[1].second, 3);
    CHECK_EQ(factors[2].first, 11LL);
    CHECK_EQ(factors[2].second, 1);
    CHECK_EQ(factors[3].first, 331LL);
    CHECK_EQ(factors[3].second, 1);
}

TEST(combinatorics) {
    CHECK_EQ(binomial(5, 2), 10LL);
    CHECK_EQ(binomial(10, 0), 1LL);
    CHECK_EQ(binomial(10, 10), 1LL);
    CHECK_EQ(catalan_number(0), 1LL);
    CHECK_EQ(catalan_number(5), 42LL);
    CHECK_EQ(perm(30, "abcde"), "bcade");
    CHECK_EQ(perm(0, "abc"), "abc");
}

TEST(prime_sieve_matches_python_list) {
    const std::vector<long long> primes = prime_sieve(30);
    CHECK_EQ(primes, (std::vector<long long>{2, 3, 5, 7, 11, 13, 17, 19, 23, 29}));
}

TEST(exgcd_and_mod_inverse) {
    // exgcd() returns (u, v, gcd), the Bezout coefficients first.
    const auto [u, v, g] = exgcd(30LL, 18LL);
    CHECK_EQ(g, 6LL);
    CHECK_EQ(30 * u + 18 * v, g);
    CHECK_EQ(mod_inverse(3, 11), 4LL);  // 3 * 4 = 12 = 1 (mod 11)
}

TEST(phi_and_miu) {
    CHECK_EQ(phi(1), 1LL);
    CHECK_EQ(phi(9), 6LL);
    CHECK_EQ(phi(100), 40LL);
    CHECK_EQ(miu(1), 1);
    CHECK_EQ(miu(2), -1);
    CHECK_EQ(miu(4), 0);
    CHECK_EQ(miu(30), -1);
}

TEST(dec2base_and_words) {
    CHECK_EQ(dec2base(255, 16), "FF");
    CHECK_EQ(dec2base(5, 2), "101");
    CHECK_EQ(n2words(123), "One Hundred Twenty Three");
    CHECK_EQ(n2words(1000000), "One Million");
    const std::vector<std::string> parts = n2words_list(123);
    CHECK(!parts.empty());
}

TEST(anti_primes) {
    const std::vector<long long> values = anti_primes_up_to(1000);
    CHECK_EQ(values.size(), std::size_t{15});
    CHECK_EQ(values.front(), 1LL);
    CHECK_EQ(values.back(), 840LL);
    CHECK_EQ(anti_primes_up_to(1), (std::vector<long long>{1}));
}