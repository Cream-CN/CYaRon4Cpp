// CYaRon4Cpp - Vector, mirrors cyaron/vector.py
// SPDX-License-Identifier: LGPL-3.0-or-later
#pragma once

#include <algorithm>
#include <numeric>
#include <stdexcept>
#include <unordered_set>
#include <vector>

#include "cyaron/random.hpp"
#include "cyaron/range.hpp"

namespace cyaron {

// VectorRandomMode.float is a C++ keyword, hence float_.
enum class VectorRandomMode : int { unique = 0, repeatable = 1, float_ = 2 };

namespace detail {

struct VectorSpace {
    std::vector<long long> offset;
    std::vector<long long> length;
    long long space = 1;
};

inline VectorSpace build_vector_space(const std::vector<Range>& position_range, long long single_offset) {
    VectorSpace vs;
    for (const auto& range : position_range) {
        if (range.is_single()) {
            vs.offset.push_back(single_offset);
            vs.length.push_back(range.single_value());
        } else {
            if (range.high() < range.low()) throw std::invalid_argument("upper-bound should be larger than lower-bound");
            vs.offset.push_back(range.low());
            vs.length.push_back(range.high() - range.low());
        }
        vs.space *= (vs.length.back() + 1);
    }
    return vs;
}

inline std::vector<long long> decode_vector(int dimension, const std::vector<long long>& length, long long hashcode) {
    std::vector<long long> out;
    out.reserve(static_cast<std::size_t>(dimension));
    for (int i = 0; i < dimension; ++i) {
        out.push_back(hashcode % (length[static_cast<std::size_t>(i)] + 1));
        hashcode /= (length[static_cast<std::size_t>(i)] + 1);
    }
    return out;
}

}  // namespace detail

class Vector {
public:
    using IntVector = std::vector<std::vector<long long>>;
    using FloatVector = std::vector<std::vector<double>>;

    static IntVector random(int num = 5, const std::vector<Range>& position_range = {Range(10)},
                            VectorRandomMode mode = VectorRandomMode::unique) {
        const detail::VectorSpace vs = detail::build_vector_space(position_range, 0);
        const int dimension = static_cast<int>(position_range.size());
        if (mode == VectorRandomMode::float_) {
            throw std::invalid_argument(
                "Vector.random() builds integer vectors; use Vector::random_float_vector() for floats");
        }
        if (mode == VectorRandomMode::unique && num > vs.space) {
            throw std::invalid_argument("1st param is so large that CYaRon can not generate unique vectors");
        }
        IntVector result;
        result.reserve(static_cast<std::size_t>(num));
        if (mode == VectorRandomMode::repeatable) {
            for (int i = 0; i < num; ++i) {
                std::vector<long long> point;
                point.reserve(static_cast<std::size_t>(dimension));
                for (int j = 0; j < dimension; ++j) {
                    point.push_back(randint(vs.offset[static_cast<std::size_t>(j)],
                                            vs.offset[static_cast<std::size_t>(j)] +
                                                vs.length[static_cast<std::size_t>(j)]));
                }
                result.push_back(std::move(point));
            }
            return result;
        }

        std::vector<long long> codes;
        codes.reserve(static_cast<std::size_t>(num));
        if (vs.space > 5LL * num) {
            std::unordered_set<long long> seen;
            while (static_cast<int>(codes.size()) < num) {
                const long long code = randint<long long>(0, vs.space - 1);
                if (seen.insert(code).second) codes.push_back(code);
            }
        } else {
            // cyaron shuffles range(vector_space); refuse to allocate absurd sizes.
            constexpr long long kMaxShuffleSpace = 100000000LL;
            if (vs.space > kMaxShuffleSpace) {
                throw std::runtime_error("vector space is too large to enumerate; lower num or shrink the ranges");
            }
            std::vector<long long> all(static_cast<std::size_t>(vs.space));
            std::iota(all.begin(), all.end(), 0LL);
            shuffle(all);
            all.resize(static_cast<std::size_t>(num));
            codes = std::move(all);
        }
        for (long long code : codes) {
            std::vector<long long> point = detail::decode_vector(dimension, vs.length, code);
            for (int j = 0; j < dimension; ++j) point[static_cast<std::size_t>(j)] += vs.offset[static_cast<std::size_t>(j)];
            result.push_back(std::move(point));
        }
        return result;
    }

    static IntVector random_unique_vector(int num = 5, const std::vector<Range>& position_range = {Range(10)}) {
        return random(num, position_range, VectorRandomMode::unique);
    }

    static IntVector random_repeatable_vector(int num = 5, const std::vector<Range>& position_range = {Range(10)}) {
        return random(num, position_range, VectorRandomMode::repeatable);
    }

    static FloatVector random_float_vector(int num = 5, const std::vector<Range>& position_range = {Range(10)}) {
        const detail::VectorSpace vs = detail::build_vector_space(position_range, 0);
        const int dimension = static_cast<int>(position_range.size());
        FloatVector result;
        result.reserve(static_cast<std::size_t>(num));
        for (int i = 0; i < num; ++i) {
            std::vector<double> point;
            point.reserve(static_cast<std::size_t>(dimension));
            for (int j = 0; j < dimension; ++j) {
                const auto index = static_cast<std::size_t>(j);
                point.push_back(uniform(static_cast<double>(vs.offset[index]),
                                        static_cast<double>(vs.offset[index] + vs.length[index])));
            }
            result.push_back(std::move(point));
        }
        return result;
    }

    // Vector.get_vector(dimension, position_range, hashcode)
    static std::vector<long long> get_vector(int dimension, const std::vector<long long>& position_range,
                                             long long hashcode) {
        return detail::decode_vector(dimension, position_range, hashcode);
    }
};

}  // namespace cyaron