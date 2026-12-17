// CYaRon4Cpp - CPython-compatible Mersenne Twister and the random module API
// exported by `from cyaron import *` (choice, randint, random, randrange,
// uniform) plus getrandbits/choices used internally.
//
// The engine is not std::mt19937: it is a line-by-line port of CPython's
// Modules/_randommodule.c (init_by_array seeding, genrand_uint32, the 53-bit
// random()) and of Lib/random.py (seed, _randbelow, randrange, shuffle,
// sample, choices). Seeding with the same integer or string as Python's
// `random.seed()` yields the same stream, so a CYaRon script and its C++
// counterpart produce byte-identical data.
// SPDX-License-Identifier: LGPL-3.0-or-later
#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <random>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <unordered_set>
#include <utility>
#include <vector>

#include "cyaron/sha512.hpp"

namespace cyaron {

#if defined(__SIZEOF_INT128__)
using RandomUInt = unsigned __int128;
using RandomWideSigned = __int128;
#else
using RandomUInt = unsigned long long;
using RandomWideSigned = long long;
#endif

// pyrandom.Random, i.e. CPython's RandomObject with the MT19937 state.
class MT19937 {
public:
    static constexpr int kStateSize = 624;
    static constexpr int kShiftSize = 397;
    static constexpr std::uint32_t kMatrixA = 0x9908b0dfU;

    MT19937() { reseed_from_entropy(); }
    explicit MT19937(std::uint64_t seed) { seed_u64(seed); }

    // random.seed() without arguments: 624 words from the OS entropy source
    // instead of _PyOS_URandomNonblock.
    void reseed_from_entropy() {
        std::random_device device;
        std::uint32_t key[kStateSize];
        for (auto& word : key) word = static_cast<std::uint32_t>(device());
        init_by_array(key, kStateSize);
    }

    // random.seed(int): abs(), split into 32-bit chunks from the right.
    void seed_u64(std::uint64_t value) {
        std::uint32_t key[2] = {0, 0};
        int used = 1;
        if (value != 0) {
            int bits = 0;
            for (std::uint64_t probe = value; probe != 0; probe >>= 1) ++bits;
            used = (bits - 1) / 32 + 1;
            key[0] = static_cast<std::uint32_t>(value & 0xffffffffULL);
            key[1] = static_cast<std::uint32_t>(value >> 32);
        }
        init_by_array(key, static_cast<std::size_t>(used));
    }

    // random.seed(str), version 2: int.from_bytes(s.encode() + sha512(s)) then
    // the same 32-bit little-endian chunking.
    void seed_string(const std::string& text) {
        const std::array<std::uint8_t, 64> digest =
            detail::sha512(reinterpret_cast<const std::uint8_t*>(text.data()), text.size());
        std::vector<std::uint8_t> bytes;
        bytes.reserve(text.size() + digest.size());
        bytes.insert(bytes.end(), text.begin(), text.end());
        bytes.insert(bytes.end(), digest.begin(), digest.end());

        std::vector<std::uint32_t> key;
        key.reserve((bytes.size() + 3) / 4);
        std::size_t end = bytes.size();
        while (end > 0) {
            const std::size_t begin = end >= 4 ? end - 4 : 0;
            std::uint32_t word = 0;
            for (std::size_t i = begin; i < end; ++i) word = (word << 8) | bytes[i];
            key.push_back(word);
            end = begin;
        }
        while (key.size() > 1 && key.back() == 0) key.pop_back();
        init_by_array(key.data(), key.size());
    }

    // genrand_uint32(): one tempered 32-bit output word.
    std::uint32_t next_u32() {
        static constexpr std::uint32_t kMag01[2] = {0x0U, kMatrixA};
        if (index_ >= kStateSize) {
            int kk = 0;
            for (; kk < kStateSize - kShiftSize; ++kk) {
                const std::uint32_t y = (state_[kk] & 0x80000000U) | (state_[kk + 1] & 0x7fffffffU);
                state_[kk] = state_[kk + kShiftSize] ^ (y >> 1) ^ kMag01[y & 0x1U];
            }
            for (; kk < kStateSize - 1; ++kk) {
                const std::uint32_t y = (state_[kk] & 0x80000000U) | (state_[kk + 1] & 0x7fffffffU);
                state_[kk] = state_[kk + (kShiftSize - kStateSize)] ^ (y >> 1) ^ kMag01[y & 0x1U];
            }
            const std::uint32_t y = (state_[kStateSize - 1] & 0x80000000U) | (state_[0] & 0x7fffffffU);
            state_[kStateSize - 1] = state_[kShiftSize - 1] ^ (y >> 1) ^ kMag01[y & 0x1U];
            index_ = 0;
        }
        std::uint32_t y = state_[index_++];
        y ^= (y >> 11);
        y ^= (y << 7) & 0x9d2c5680U;
        y ^= (y << 15) & 0xefc60000U;
        y ^= (y >> 18);
        return y;
    }

    // random(): 53-bit value built from two 32-bit draws.
    double random() {
        const std::uint32_t a = next_u32() >> 5;
        const std::uint32_t b = next_u32() >> 6;
        return (a * 67108864.0 + b) * (1.0 / 9007199254740992.0);
    }

    // getrandbits(k) for 0 <= k <= 128 on GCC/Clang (<= 64 on MSVC).
    RandomUInt getrandbits(int k) {
        if (k < 0) throw std::invalid_argument("number of bits must be non-negative");
#ifndef __SIZEOF_INT128__
        if (k > 64) throw std::invalid_argument("getrandbits() supports at most 64 bits on this platform");
#endif
        if (k == 0) return 0;
        if (k <= 32) return next_u32() >> (32 - k);
        const int words = (k - 1) / 32 + 1;
        RandomUInt result = 0;
        int remaining = k;
        for (int i = 0; i < words; ++i, remaining -= 32) {
            std::uint32_t word = next_u32();
            if (remaining < 32) word >>= (32 - remaining);
            result |= static_cast<RandomUInt>(word) << (32 * i);
        }
        return result;
    }

    // _randbelow(n): rejection sampling with k = n.bit_length() bits, exactly
    // like Lib/random.py's _randbelow_with_getrandbits.
    RandomUInt randbelow(RandomUInt n) {
        if (n == 0) throw std::invalid_argument("_randbelow() requires n > 0");
        int bits = 0;
        for (RandomUInt probe = n; probe != 0; probe >>= 1) ++bits;
        RandomUInt value = getrandbits(bits);
        while (value >= n) value = getrandbits(bits);
        return value;
    }

private:
    // init_genrand(): only used as the first step of init_by_array().
    void init_genrand(std::uint32_t seed) {
        state_[0] = seed;
        for (int i = 1; i < kStateSize; ++i) {
            state_[i] = 1812433253U * (state_[i - 1] ^ (state_[i - 1] >> 30)) + static_cast<std::uint32_t>(i);
        }
        index_ = kStateSize;
    }

    // init_by_array(), verbatim from CPython (unsigned wrap-around).
    void init_by_array(const std::uint32_t* init_key, std::size_t key_length) {
        init_genrand(19650218U);
        std::size_t i = 1;
        std::size_t j = 0;
        std::size_t k = kStateSize > key_length ? static_cast<std::size_t>(kStateSize) : key_length;
        for (; k != 0; --k) {
            state_[i] = (state_[i] ^ ((state_[i - 1] ^ (state_[i - 1] >> 30)) * 1664525U)) + init_key[j] +
                        static_cast<std::uint32_t>(j);
            ++i;
            ++j;
            if (i >= static_cast<std::size_t>(kStateSize)) {
                state_[0] = state_[kStateSize - 1];
                i = 1;
            }
            if (j >= key_length) j = 0;
        }
        for (k = kStateSize - 1; k != 0; --k) {
            state_[i] = (state_[i] ^ ((state_[i - 1] ^ (state_[i - 1] >> 30)) * 1566083941U)) -
                        static_cast<std::uint32_t>(i);
            ++i;
            if (i >= static_cast<std::size_t>(kStateSize)) {
                state_[0] = state_[kStateSize - 1];
                i = 1;
            }
        }
        state_[0] = 0x80000000U;
    }

    std::array<std::uint32_t, kStateSize> state_{};
    int index_ = kStateSize;
};

namespace detail {

inline MT19937& rng() {
    static MT19937 engine;
    return engine;
}

template <class Int>
inline Int randint_impl(Int a, Int b) {
    if (a > b) throw std::invalid_argument("empty range for randint()");
    const RandomUInt ua = static_cast<RandomUInt>(static_cast<RandomWideSigned>(a));
    const RandomUInt ub = static_cast<RandomUInt>(static_cast<RandomWideSigned>(b));
    const RandomUInt width = ub - ua + 1;
    const RandomUInt offset = rng().randbelow(width);
    return static_cast<Int>(ua + offset);
}

}  // namespace detail

inline void seed_rng(std::uint64_t seed) { detail::rng().seed_u64(seed); }
inline void seed_rng(const std::string& seed) { detail::rng().seed_string(seed); }
inline void seed_rng(const char* seed) { seed_rng(std::string(seed)); }

// random.getrandbits(k), k in [0, 64].
inline std::uint64_t getrandbits(int k) {
    if (k < 0) throw std::invalid_argument("number of bits must be non-negative");
    if (k > 64) throw std::invalid_argument("getrandbits() returns at most 64 bits");
    return static_cast<std::uint64_t>(detail::rng().getrandbits(k));
}

// random.randint(a, b), both endpoints included: a + _randbelow(b - a + 1).
template <class Int, std::enable_if_t<std::is_integral_v<Int> && !std::is_same_v<Int, bool>, int> = 0>
inline Int randint(Int a, Int b) {
    return detail::randint_impl<Int>(a, b);
}

inline long long randint(long long a, long long b) { return detail::randint_impl<long long>(a, b); }

inline int randint(int a, int b) { return detail::randint_impl<int>(a, b); }

// random.random(): uniform in [0, 1).
inline double random() { return detail::rng().random(); }

// random.uniform(a, b)
inline double uniform(double a, double b) { return a + (b - a) * random(); }

// random.randrange(stop) / (start, stop) / (start, stop, step)
inline long long randrange(long long stop) {
    if (stop <= 0) throw std::invalid_argument("empty range for randrange()");
    return static_cast<long long>(detail::rng().randbelow(static_cast<RandomUInt>(stop)));
}

inline long long randrange(long long start, long long stop) {
    if (start >= stop) throw std::invalid_argument("empty range in randrange(start, stop)");
    const RandomUInt ustart = static_cast<RandomUInt>(static_cast<RandomWideSigned>(start));
    const RandomUInt width = static_cast<RandomUInt>(static_cast<RandomWideSigned>(stop)) - ustart;
    return static_cast<long long>(ustart + detail::rng().randbelow(width));
}

inline long long randrange(long long start, long long stop, long long step) {
    if (step == 0) throw std::invalid_argument("zero step for randrange()");
    const RandomWideSigned width = static_cast<RandomWideSigned>(stop) - static_cast<RandomWideSigned>(start);
    RandomWideSigned count;
    if (step > 0) {
        count = (width + step - 1) / step;
    } else {
        count = (width + step + 1) / step;
    }
    if (count <= 0) throw std::invalid_argument("empty range in randrange(start, stop, step)");
    const RandomUInt offset = detail::rng().randbelow(static_cast<RandomUInt>(count));
    return static_cast<long long>(static_cast<RandomWideSigned>(start) +
                                  static_cast<RandomWideSigned>(step) * static_cast<RandomWideSigned>(offset));
}

// random.choice(seq)
template <class T>
T choice(const std::vector<T>& values) {
    if (values.empty()) throw std::invalid_argument("Cannot choose from an empty sequence");
    return values[static_cast<std::size_t>(detail::rng().randbelow(static_cast<RandomUInt>(values.size())))];
}

inline char choice(const std::string& values) {
    if (values.empty()) throw std::invalid_argument("Cannot choose from an empty sequence");
    return values[static_cast<std::size_t>(detail::rng().randbelow(static_cast<RandomUInt>(values.size())))];
}

// random.shuffle(list): Fisher-Yates from the end, j = _randbelow(i + 1).
template <class T>
void shuffle(std::vector<T>& values) {
    if (values.size() < 2) return;
    for (std::size_t i = values.size() - 1; i > 0; --i) {
        const std::size_t j = static_cast<std::size_t>(detail::rng().randbelow(static_cast<RandomUInt>(i + 1)));
        std::swap(values[i], values[j]);
    }
}

// random.sample(population, k): the CPython 3.12 algorithm, including the
// pool/set threshold (21 + 4 ** ceil(log(k * 3, 4))).
template <class T>
std::vector<T> sample(const std::vector<T>& population, std::size_t k) {
    const std::size_t n = population.size();
    if (k > n) throw std::invalid_argument("Sample larger than population or is negative");
    std::vector<T> result(k);
    if (k == 0) return result;

    std::size_t setsize = 21;
    if (k > 5) {
        const double levels = std::ceil(std::log(static_cast<double>(k) * 3.0) / std::log(4.0));
        std::size_t table = 1;
        for (std::size_t i = 0; i < static_cast<std::size_t>(levels); ++i) table *= 4;
        setsize += table;
    }

    if (n <= setsize) {
        std::vector<T> pool = population;
        for (std::size_t i = 0; i < k; ++i) {
            const std::size_t j = static_cast<std::size_t>(detail::rng().randbelow(static_cast<RandomUInt>(n - i)));
            result[i] = pool[j];
            pool[j] = pool[n - i - 1];
        }
    } else {
        std::unordered_set<std::size_t> selected;
        selected.reserve(k * 2);
        for (std::size_t i = 0; i < k; ++i) {
            std::size_t j = static_cast<std::size_t>(detail::rng().randbelow(static_cast<RandomUInt>(n)));
            while (!selected.insert(j).second) {
                j = static_cast<std::size_t>(detail::rng().randbelow(static_cast<RandomUInt>(n)));
            }
            result[i] = population[j];
        }
    }
    return result;
}

// random.choices(population, weights=..., k=k): cumulative weights and
// bisect_right(cum, random() * total, 0, n - 1).
template <class T, class W>
std::vector<T> choices(const std::vector<T>& population, const std::vector<W>& weights, std::size_t k = 1) {
    const std::size_t n = population.size();
    if (n == 0) throw std::invalid_argument("Cannot choose from an empty population");
    if (weights.size() != n) throw std::invalid_argument("The number of weights does not match the population");
    std::vector<double> cumulative(n);
    double running = 0.0;
    for (std::size_t i = 0; i < n; ++i) {
        running += static_cast<double>(weights[i]);
        cumulative[i] = running;
    }
    const double total = cumulative.back() + 0.0;
    if (!(total > 0.0)) throw std::invalid_argument("Total of weights must be greater than zero");
    if (!std::isfinite(total)) throw std::invalid_argument("Total of weights must be finite");

    std::vector<T> result;
    result.reserve(k);
    const std::size_t hi = n - 1;
    for (std::size_t pick = 0; pick < k; ++pick) {
        const double x = random() * total;
        std::size_t lo = 0;
        std::size_t high = hi;
        while (lo < high) {
            const std::size_t mid = (lo + high) / 2;
            if (x < cumulative[mid]) {
                high = mid;
            } else {
                lo = mid + 1;
            }
        }
        result.push_back(population[lo]);
    }
    return result;
}

}  // namespace cyaron