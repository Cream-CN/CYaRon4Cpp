// CYaRon4Cpp - math helpers, mirrors cyaron/math.py
// SPDX-License-Identifier: LGPL-3.0-or-later
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <functional>
#include <map>
#include <numeric>
#include <stdexcept>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

#include "cyaron/random.hpp"
#include "cyaron/str.hpp"

namespace cyaron {

inline constexpr long long fact[10] = {1, 1, 2, 6, 24, 120, 720, 5040, 40320, 362880};

// ---- digit games ---------------------------------------------------------

inline bool is_perm(long long a, long long b) {
    std::string left = std::to_string(a);
    std::string right = std::to_string(b);
    std::sort(left.begin(), left.end());
    std::sort(right.begin(), right.end());
    return left == right;
}

inline bool is_palindromic(const std::string& n) {
    return std::equal(n.begin(), n.begin() + static_cast<long long>(n.size()) / 2, n.rbegin());
}

inline bool is_palindromic(long long n) { return is_palindromic(std::to_string(n)); }

inline bool is_pandigital(long long n, int s = 9) {
    const std::string text = std::to_string(n);
    if (static_cast<int>(text.size()) != s) return false;
    std::string digits = "1234567890";
    digits = digits.substr(0, static_cast<std::size_t>(s));
    std::size_t begin = 0;
    std::size_t end = digits.size();
    while (begin < end && text.find(digits[begin]) != std::string::npos) ++begin;
    while (end > begin && text.find(digits[end - 1]) != std::string::npos) --end;
    return begin == end;
}

inline long long d(long long n) {
    long long sum = 1;
    const double root = std::sqrt(static_cast<double>(n));
    const long long limit = static_cast<long long>(root);
    for (long long i = 2; i <= limit; ++i) {
        if (n % i == 0) sum += i + n / i;
    }
    if (root == static_cast<double>(limit)) sum -= limit;
    return sum;
}

inline std::vector<long long> pal_list(int k) {
    if (k == 1) return {1, 2, 3, 4, 5, 6, 7, 8, 9};
    std::vector<long long> result;
    const int half = k / 2;
    std::vector<int> ys(static_cast<std::size_t>(half > 1 ? half - 1 : 0), 0);
    const bool odd = k % 2 != 0;

    auto emit = [&result](const std::vector<int>& digits) {
        long long value = 0;
        long long weight = 1;
        for (int digit : digits) {
            value += digit * weight;
            weight *= 10;
        }
        result.push_back(value);
    };

    const int z_limit = odd ? 10 : 1;
    for (int x = 1; x <= 9; ++x) {
        while (true) {
            for (int z = 0; z < z_limit; ++z) {
                std::vector<int> digits;
                digits.push_back(x);
                for (int y : ys) digits.push_back(y);
                if (odd) digits.push_back(z);
                for (auto it = ys.rbegin(); it != ys.rend(); ++it) digits.push_back(*it);
                digits.push_back(x);
                emit(digits);
            }
            int position = static_cast<int>(ys.size()) - 1;
            while (position >= 0) {
                if (++ys[static_cast<std::size_t>(position)] <= 9) break;
                ys[static_cast<std::size_t>(position)] = 0;
                --position;
            }
            if (position < 0) break;
        }
        std::fill(ys.begin(), ys.end(), 0);
    }
    return result;
}

inline long long sof_digits(long long n) {
    if (n == 0) return 1;
    long long sum = 0;
    while (n > 0) {
        sum += fact[n % 10];
        n /= 10;
    }
    return sum;
}

#ifdef __SIZEOF_INT128__
using Int128 = __int128;
#else
// MSVC has no __int128.  Int128 degrades to long long, which means fibonacci()
// is exact only up to F(92) there; use fibonacci_decimal() for anything larger.
using Int128 = long long;
#endif

namespace detail {

#ifdef __SIZEOF_INT128__
inline std::pair<Int128, Int128> fib_pair(long long n) {
    if (n == 0) return {0, 1};
    const auto half = fib_pair(n / 2);
    const Int128 a = half.first;
    const Int128 b = half.second;
    const Int128 c = a * (2 * b - a);
    const Int128 e = b * b + a * a;
    if (n % 2 == 0) return {c, e};
    return {e, c + e};
}
#else
// Without __int128 the doubling identity for F(92) also forms F(93)
// (12200160415121876738), which overflows signed long long.  Unsigned 64-bit
// intermediates hold it exactly (< 2^64), so F(92) -- the largest Fibonacci
// number that fits in long long -- is computed without signed overflow.
// F(93) and beyond wrap; use fibonacci_decimal() for those.
inline std::pair<Int128, Int128> fib_pair(long long n) {
    if (n == 0) return {0, 1};
    const auto half = fib_pair(n / 2);
    const unsigned long long a = static_cast<unsigned long long>(half.first);
    const unsigned long long b = static_cast<unsigned long long>(half.second);
    const unsigned long long c = a * (2ULL * b - a);
    const unsigned long long e = b * b + a * a;
    if (n % 2 == 0) return {static_cast<Int128>(c), static_cast<Int128>(e)};
    return {static_cast<Int128>(e), static_cast<Int128>(c + e)};
}
#endif

}  // namespace detail

inline Int128 fibonacci(long long n) {
    if (n < 0) throw std::invalid_argument("Negative arguments not implemented");
    return detail::fib_pair(n).first;
}

// Extension, not present upstream: Python's int is arbitrary precision, so
// fibonacci() itself would accept n > 184 there.  With __int128 the value
// overflows past F(184); this returns the exact decimal string for any n.
// Cost is O(n^2) word operations (base 1e9 limbs), fine for n <= ~20000.
inline std::string fibonacci_decimal(long long n) {
    if (n < 0) throw std::invalid_argument("Negative arguments not implemented");
    constexpr std::uint32_t kBase = 1000000000u;
    std::vector<std::uint32_t> a(1, 0), b(1, 1), c;
    for (long long i = 0; i < n; ++i) {
        c.assign(std::max(a.size(), b.size()) + 1, 0);
        for (std::size_t k = 0; k < c.size(); ++k) {
            std::uint32_t sum = c[k];
            if (k < a.size()) sum += a[k];
            if (k < b.size()) sum += b[k];
            c[k] = sum % kBase;
            if (k + 1 < c.size()) c[k + 1] += sum / kBase;
            else if (sum >= kBase) c.push_back(sum / kBase);
        }
        while (c.size() > 1 && c.back() == 0) c.pop_back();
        a.swap(b);
        b.swap(c);
    }
    std::string out = std::to_string(a.back());
    for (std::size_t k = a.size() - 1; k-- > 0;) {
        std::string limb = std::to_string(a[k]);
        out += std::string(9 - limb.size(), '0') + limb;
    }
    return out;
}

inline long long pow_digits(long long n, int exponent) {
    long long sum = 0;
    while (n > 0) {
        long long power = 1;
        for (int i = 0; i < exponent; ++i) power *= n % 10;
        sum += power;
        n /= 10;
    }
    return sum;
}

inline long long sos_digits(long long n) { return pow_digits(n, 2); }

// ---- primality -----------------------------------------------------------

inline bool is_prime(long long n) {
    if (n <= 1) return false;
    if (n <= 3) return true;
    if (n % 2 == 0 || n % 3 == 0) return false;
    const long long root = static_cast<long long>(std::sqrt(static_cast<double>(n)));
    long long f = 5;
    while (f <= root) {
        if (n % f == 0 || n % (f + 2) == 0) return false;
        f += 6;
    }
    return true;
}

namespace detail {

inline unsigned long long mul_mod(unsigned long long a, unsigned long long b, unsigned long long mod) {
#ifdef __SIZEOF_INT128__
    return static_cast<unsigned long long>((static_cast<__uint128_t>(a) * b) % mod);
#else
    unsigned long long result = 0;
    a %= mod;
    while (b > 0) {
        if (b & 1) result = (result + a) % mod;
        a = (a << 1) % mod;
        b >>= 1;
    }
    return result;
#endif
}

inline unsigned long long pow_mod(unsigned long long base, unsigned long long exponent, unsigned long long mod) {
    unsigned long long result = 1 % mod;
    base %= mod;
    while (exponent > 0) {
        if (exponent & 1) result = mul_mod(result, base, mod);
        base = mul_mod(base, base, mod);
        exponent >>= 1;
    }
    return result;
}

inline bool miller_rabin_pass(unsigned long long a, int s, unsigned long long f, unsigned long long n) {
    unsigned long long power = pow_mod(a, f, n);
    if (power == 1) return true;
    for (int i = 0; i < s - 1; ++i) {
        if (power == n - 1) return true;
        power = mul_mod(power, power, n);
    }
    return power == n - 1;
}

inline unsigned long long random_below(unsigned long long bound) {
    return randint<unsigned long long>(2, bound - 1);
}

}  // namespace detail

inline bool miller_rabin(unsigned long long n, int repeat_time = 20) {
    if ((n & 1ULL) == 0 || n < 3) return n == 2;
    if (n % 3 == 0) return n == 3;
    unsigned long long f = n - 1;
    int s = 0;
    while ((f & 1ULL) == 0) {
        f >>= 1;
        ++s;
    }
    for (int i = 0; i < repeat_time; ++i) {
        const unsigned long long a = detail::random_below(n);
        if (!detail::miller_rabin_pass(a, s, f, n)) return false;
    }
    return true;
}

inline std::vector<std::pair<long long, int>> factor(long long n) {
    std::vector<std::pair<long long, int>> factors;
    if (n < 1) return factors;
    long long f = 1;
    static const long long kPrimeGaps[8] = {2, 4, 2, 4, 6, 2, 6, 4};
    static const long long kSmallGaps[5] = {1, 1, 2, 2, 4};
    while (true) {
        const long long* gaps = f < 11 ? kSmallGaps : kPrimeGaps;
        const int gap_count = f < 11 ? 5 : 8;
        for (int gi = 0; gi < gap_count; ++gi) {
            f += gaps[gi];
            // f * f > n, written so that no 128-bit type is needed (MSVC has
            // none): for positive f the two forms are equivalent, because
            // f * f > n <=> n / f < f <=> f > n / f.
            if (f > n / f) {
                if (n != 1) factors.emplace_back(n, 1);
                return factors;
            }
            if (n % f == 0) {
                int exponent = 1;
                n /= f;
                while (n % f == 0) {
                    n /= f;
                    ++exponent;
                }
                factors.emplace_back(f, exponent);
            }
        }
    }
}

// ---- combinatorics -------------------------------------------------------

inline std::string perm(long long n, const std::string& s) {
    if (s.size() == 1) return s;
    long long total = 1;
    for (std::size_t i = 2; i <= s.size() - 1; ++i) total *= static_cast<long long>(i);
    const long long q = n / total;
    const long long r = n % total;
    if (q < 0 || q >= static_cast<long long>(s.size())) throw std::out_of_range("permutation index out of range");
    return s[static_cast<std::size_t>(q)] + perm(r, s.substr(0, static_cast<std::size_t>(q)) + s.substr(static_cast<std::size_t>(q) + 1));
}

inline long long binomial(long long n, long long k) {
    long long result = 1;
    const long long count = std::min(k, n - k);
    for (long long t = 0; t < count; ++t) result = result * (n - t) / (t + 1);
    return result;
}

inline long long catalan_number(long long n) {
    long long numerator = 1;
    long long denominator = 1;
    for (long long k = 2; k <= n; ++k) {
        numerator *= (n + k);
        denominator *= k;
    }
    return numerator / denominator;
}

inline std::vector<long long> prime_sieve(long long n) {
    std::vector<bool> sieve(static_cast<std::size_t>(n / 2 > 0 ? n / 2 : 0), true);
    for (long long i = 3; i * i <= n; i += 2) {
        if (sieve[static_cast<std::size_t>(i / 2)]) {
            for (long long j = i * i; j < n; j += 2 * i) sieve[static_cast<std::size_t>(j / 2)] = false;
        }
    }
    std::vector<long long> primes;
    if (n > 0) primes.push_back(2);
    for (long long i = 1; i < n / 2; ++i) {
        if (sieve[static_cast<std::size_t>(i)]) primes.push_back(2 * i + 1);
    }
    return primes;
}

// ---- number theory -------------------------------------------------------

inline std::tuple<long long, long long, long long> exgcd(long long a, long long b) {
    long long u = 1;
    long long v = 0;
    long long s = 0;
    long long t = 1;
    while (b != 0) {
        long long q = a / b;
        long long r = a % b;
        if (r != 0 && ((r < 0) != (b < 0))) {  // Python divmod floors
            --q;
            r += b;
        }
        a = b;
        b = r;
        const long long next_u = s;
        const long long next_v = t;
        s = u - q * s;
        t = v - q * t;
        u = next_u;
        v = next_v;
    }
    return {u, v, a};
}

inline long long mod_inverse(long long a, long long b) {
    const auto [u, v, g] = exgcd(a, b);
    (void)v;
    if (g != 1) throw std::invalid_argument("base is not invertible for the given modulus");
    const long long result = u % b;
    return result < 0 ? result + b : result;
}

inline long long phi(long long x) {
    if (x == 1) return 1;
    const auto factors = factor(x);
    long long answer = x;
    for (const auto& entry : factors) answer = answer / entry.first * (entry.first - 1);
    return answer;
}

inline int miu(long long x) {
    if (x == 1) return 1;
    const auto factors = factor(x);
    for (const auto& entry : factors) {
        if (entry.second > 1) return 0;
    }
    return factors.size() % 2 == 0 ? 1 : -1;
}

inline std::string dec2base(long long n, int base) {
    const std::string convert = "0123456789ABCDEF";
    if (n < 0 || base < 2 || base > 16) throw std::invalid_argument("dec2base: unsupported value");
    if (n < base) return std::string(1, convert[static_cast<std::size_t>(n)]);
    return dec2base(n / base, base) + convert[static_cast<std::size_t>(n % base)];
}

namespace detail {

inline std::vector<std::string> n2words_parts(long long num) {
    static const char* units[] = {"", "One", "Two", "Three", "Four", "Five", "Six", "Seven", "Eight", "Nine"};
    static const char* teens[] = {"",     "Eleven",  "Twelve",    "Thirteen",  "Fourteen", "Fifteen",
                                  "Sixteen", "Seventeen", "Eighteen", "Nineteen"};
    static const char* tens[] = {"",     "Ten",   "Twenty", "Thirty", "Forty",
                                 "Fifty", "Sixty", "Seventy", "Eighty", "Ninety"};
    static const char* thousands[] = {"",          "Thousand",     "Million",      "Billion",      "Trillion",
                                      "Quadrillion", "Quintillion", "Sextillion",  "Septillion",   "Octillion",
                                      "Nonillion", "Decillion",    "Undecillion",  "Duodecillion", "Tredecillion",
                                      "Quattuordecillion", "Sexdecillion", "Septendecillion", "Octodecillion",
                                      "Novemdecillion", "Vigintillion"};
    std::vector<std::string> words;
    if (num == 0) {
        words.emplace_back("zero");
        return words;
    }
    std::string digits = std::to_string(num);
    const std::size_t groups = (digits.size() + 2) / 3;
    while (digits.size() < groups * 3) digits.insert(digits.begin(), '0');
    for (std::size_t i = 0; i < groups * 3; i += 3) {
        const int h = digits[i] - '0';
        const int t = digits[i + 1] - '0';
        const int u = digits[i + 2] - '0';
        const std::size_t g = groups - (i / 3 + 1);
        if (h >= 1) {
            words.emplace_back(units[h]);
            words.emplace_back("Hundred");
        }
        if (t > 1) {
            words.emplace_back(tens[t]);
            if (u >= 1) words.emplace_back(units[u]);
        } else if (t == 1) {
            if (u >= 1) {
                words.emplace_back(teens[u]);
            } else {
                words.emplace_back(tens[t]);
            }
        } else if (u >= 1) {
            words.emplace_back(units[u]);
        }
        if (g >= 1 && (h + t + u) > 0 && g < sizeof(thousands) / sizeof(thousands[0])) {
            words.emplace_back(thousands[g]);
        }
    }
    return words;
}

}  // namespace detail

inline std::string n2words(long long num, bool join = true) {
    (void)join;  // Python's join=False returns a list; use n2words_list() for that.
    const auto words = detail::n2words_parts(num);
    std::string out;
    for (std::size_t i = 0; i < words.size(); ++i) {
        if (i) out.push_back(' ');
        out += words[i];
    }
    return out;
}

inline std::vector<std::string> n2words_list(long long num) { return detail::n2words_parts(num); }

inline std::vector<long long> anti_primes_up_to(long long n, int use_primes = 47) {
    if (!(1 <= n)) throw std::invalid_argument("anti_primes_up_to: n must be positive");
    std::vector<long long> primes = prime_sieve(use_primes);

    std::vector<std::pair<long long, long long>> candidates;  // (value, tau)
    std::function<void(std::size_t, long long, long long, long long)> dfs =
        [&](std::size_t index, long long prev_exp, long long cur_val, long long cur_tau) {
            if (cur_val > 1) candidates.emplace_back(cur_val, cur_tau);
            if (index >= primes.size()) return;
            const long long prime = primes[index];
            long long value = cur_val;
            for (long long e = 1; e <= prev_exp; ++e) {
                if (value > n / prime) break;
                value *= prime;
                dfs(index + 1, e, value, cur_tau * (e + 1));
            }
        };
    dfs(0, 63, 1, 1);

    std::map<long long, long long> best;
    for (const auto& candidate : candidates) {
        if (candidate.first > n) continue;
        auto it = best.find(candidate.first);
        if (it == best.end()) {
            best.emplace(candidate.first, candidate.second);
        } else if (candidate.second > it->second) {
            it->second = candidate.second;
        }
    }

    std::vector<long long> records{1};
    long long max_tau = 0;
    for (const auto& entry : best) {
        if (entry.second > max_tau) {
            records.push_back(entry.first);
            max_tau = entry.second;
        }
    }
    return records;
}

}  // namespace cyaron