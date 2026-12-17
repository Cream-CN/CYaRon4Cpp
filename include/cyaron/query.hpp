// CYaRon4Cpp - RangeQuery, mirrors cyaron/query.py
// SPDX-License-Identifier: LGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <functional>
#include <stdexcept>
#include <string>
#include <vector>

#include "cyaron/random.hpp"
#include "cyaron/range.hpp"

namespace cyaron {

enum class RangeQueryRandomMode : int { LESS = 0, ALLOW_EQUAL = 1 };

struct RangeQueryItem {
    std::vector<long long> l;
    std::vector<long long> r;
    std::vector<long long> w;
};

struct RangeQueryOptions {
    RangeQueryRandomMode mode = RangeQueryRandomMode::ALLOW_EQUAL;
    std::function<std::vector<long long>(int, const std::vector<long long>&, const std::vector<long long>&)>
        weight_generator;
    double big_query = 0.2;
    int index = 1;  // used by get_one_query()
};

class RangeQuery {
public:
    using Options = RangeQueryOptions;

    std::vector<RangeQueryItem> result;

    std::size_t size() const { return result.size(); }
    bool empty() const { return result.empty(); }

    const RangeQueryItem& operator[](std::size_t index) const { return result[index]; }

    std::string to_str() const {
        std::string out;
        for (const auto& item : result) {
            out += join(item.l) + " " + join(item.r);
            if (!item.w.empty()) out += " " + join(item.w);
            out += "\n";
        }
        return out.empty() ? out : out.substr(0, out.size() - 1);
    }

    std::string str() const { return to_str(); }

    static RangeQuery random(int num = 1, const std::vector<Range>& position_range = {Range(10)},
                             const Options& options = {}) {
        RangeQuery query;
        query.result.reserve(static_cast<std::size_t>(num > 0 ? num : 0));
        for (int i = 0; i < num; ++i) {
            Options per_query = options;
            per_query.index = i + 1;
            query.result.push_back(get_one_query(position_range, per_query));
        }
        return query;
    }

    static RangeQueryItem get_one_query(const std::vector<Range>& position_range = {Range(10)},
                                        const Options& options = {}) {
        RangeQueryItem item;
        const std::size_t dimension = position_range.size();

        for (std::size_t i = 0; i < dimension; ++i) {
            long long low = 1;
            long long high = 1;
            const Range& range = position_range[i];
            if (range.is_single()) {
                low = 1;
                high = range.single_value();
            } else {
                low = range.low();
                high = range.high();
            }

            if (low > high) throw std::invalid_argument("upper-bound should be larger than lower-bound");
            if (options.mode == RangeQueryRandomMode::LESS && low == high) {
                throw std::invalid_argument("mode is set to less but upper-bound is equal to lower-bound");
            }

            long long l = 0;
            long long r = 0;
            if (cyaron::random() < options.big_query) {
                const long long cur_l = high - low + 1;
                const long long lb = std::max(options.mode == RangeQueryRandomMode::LESS ? 2LL : 1LL, cur_l / 2);
                const long long ql = randint<long long>(lb, cur_l);
                l = randint<long long>(low, high - ql + 1);
                r = l + ql - 1;
            } else {
                l = randint<long long>(low, high);
                r = randint<long long>(low, high);
                while (options.mode == RangeQueryRandomMode::LESS && l == r) {
                    l = randint<long long>(low, high);
                    r = randint<long long>(low, high);
                }
                if (l > r) std::swap(l, r);
            }
            item.l.push_back(l);
            item.r.push_back(r);
        }

        if (options.weight_generator) item.w = options.weight_generator(options.index, item.l, item.r);
        return item;
    }

private:
    static std::string join(const std::vector<long long>& values) {
        std::string out;
        for (std::size_t i = 0; i < values.size(); ++i) {
            if (i != 0) out.push_back(' ');
            out += std::to_string(values[i]);
        }
        return out;
    }
};

inline std::string to_string(const RangeQuery& query) { return query.to_str(); }

}  // namespace cyaron