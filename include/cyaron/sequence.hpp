// CYaRon4Cpp - Sequence, mirrors cyaron/sequence.py
// SPDX-License-Identifier: LGPL-3.0-or-later
#pragma once

#include <functional>
#include <initializer_list>
#include <map>
#include <stdexcept>
#include <vector>

namespace cyaron {

// Python's Sequence is dynamically typed; the C++ port is templated with a
// long long default, e.g. Sequence<long long> fib([](int i, const auto& f) { ... }, {1, 1});
template <class T = long long>
class Sequence {
public:
    using Getter = std::function<T(int)>;
    using Formula = std::function<T(int, const Getter&)>;

    Sequence() = default;

    explicit Sequence(Formula formula) : formula_(std::move(formula)) {
        if (!formula_) throw std::invalid_argument("formula must be a function");
    }

    Sequence(Formula formula, std::initializer_list<T> initial_values)
        : Sequence(std::move(formula)) {
        int index = 0;
        for (const auto& value : initial_values) values[index++] = value;
    }

    Sequence(Formula formula, const std::vector<T>& initial_values)
        : Sequence(std::move(formula)) {
        for (std::size_t i = 0; i < initial_values.size(); ++i) values[static_cast<int>(i)] = initial_values[i];
    }

    Sequence(Formula formula, const std::map<int, T>& initial_values)
        : Sequence(std::move(formula)) {
        values = initial_values;
    }

    T get_one(int i) {
        const auto it = values.find(i);
        if (it != values.end()) return it->second;
        const Getter getter = [this](int index) { return get_one(index); };
        T value = formula_(i, getter);
        values[i] = value;
        return value;
    }

    T get(int i) { return get_one(i); }

    std::vector<T> get(int left_range, int right_range) {
        std::vector<T> out;
        out.reserve(static_cast<std::size_t>(right_range - left_range + 1 > 0 ? right_range - left_range + 1 : 0));
        for (int i = left_range; i <= right_range; ++i) out.push_back(get_one(i));
        return out;
    }

    std::map<int, T> values;

private:
    Formula formula_;
};

}  // namespace cyaron