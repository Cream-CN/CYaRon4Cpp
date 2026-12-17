// CYaRon4Cpp - Range: the C++ spelling of the int / (int, int) elements that
// Vector.random() and RangeQuery.random() accept. An int x means [0, x] for
// vectors and [1, x] for queries, matching the Python side.
// SPDX-License-Identifier: LGPL-3.0-or-later
#pragma once

#include <initializer_list>
#include <stdexcept>

namespace cyaron {

class Range {
public:
    Range() = default;
    Range(long long single) : single_(true), low_(single), high_(single) {}
    Range(long long low, long long high) : single_(false), low_(low), high_(high) {}

    Range(std::initializer_list<long long> values) {
        if (values.size() == 1) {
            single_ = true;
            low_ = high_ = *values.begin();
        } else if (values.size() == 2) {
            single_ = false;
            low_ = *values.begin();
            high_ = *(values.begin() + 1);
        } else {
            throw std::invalid_argument("Range expects 1 or 2 values");
        }
    }

    bool is_single() const { return single_; }
    long long single_value() const { return low_; }
    long long low() const { return low_; }
    long long high() const { return high_; }

private:
    bool single_ = true;
    long long low_ = 0;
    long long high_ = 0;
};

}  // namespace cyaron