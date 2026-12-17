// CYaRon4Cpp - edge weight, mirrors the dynamic `weight` attribute of
// cyaron.graph.Edge, which accepts ints, floats, strings and sequences.
// SPDX-License-Identifier: LGPL-3.0-or-later
#pragma once

#include <string>
#include <variant>
#include <vector>

#include "cyaron/str.hpp"

namespace cyaron {

class Weight {
public:
    using Storage = std::variant<long long, double, std::string, std::vector<long long>>;

    Weight() : value_(0LL) {}
    Weight(int v) : value_(static_cast<long long>(v)) {}
    Weight(long v) : value_(static_cast<long long>(v)) {}
    Weight(long long v) : value_(v) {}
    Weight(unsigned v) : value_(static_cast<long long>(v)) {}
    Weight(unsigned long long v) : value_(static_cast<long long>(v)) {}
    Weight(double v) : value_(v) {}
    Weight(const char* v) : value_(std::string(v)) {}
    Weight(std::string v) : value_(std::move(v)) {}
    Weight(std::vector<long long> v) : value_(std::move(v)) {}

    bool is_string() const { return std::holds_alternative<std::string>(value_); }
    bool is_sequence() const { return std::holds_alternative<std::vector<long long>>(value_); }

    // `"%d" % weight` in Edge.__str__: floats are truncated, exactly like Python.
    std::string str() const {
        if (auto p = std::get_if<long long>(&value_)) return detail::py_repr_signed(*p);
        if (auto p = std::get_if<double>(&value_)) return detail::py_repr_signed(static_cast<long long>(*p));
        if (auto p = std::get_if<std::string>(&value_)) return *p;
        std::string out;
        const auto& seq = std::get<std::vector<long long>>(value_);
        for (std::size_t i = 0; i < seq.size(); ++i) {
            if (i) out.push_back(' ');
            out += detail::py_repr_signed(seq[i]);
        }
        return out;
    }

    long long as_int() const {
        if (auto p = std::get_if<long long>(&value_)) return *p;
        if (auto p = std::get_if<double>(&value_)) return static_cast<long long>(*p);
        if (auto p = std::get_if<std::string>(&value_)) return std::stoll(*p);
        return std::get<std::vector<long long>>(value_).empty() ? 0 : std::get<std::vector<long long>>(value_)[0];
    }

    double as_double() const {
        if (auto p = std::get_if<long long>(&value_)) return static_cast<double>(*p);
        if (auto p = std::get_if<double>(&value_)) return *p;
        if (auto p = std::get_if<std::string>(&value_)) return std::stod(*p);
        return std::get<std::vector<long long>>(value_).empty() ? 0.0 : static_cast<double>(std::get<std::vector<long long>>(value_)[0]);
    }

    const Storage& storage() const { return value_; }

private:
    Storage value_;
};

inline std::string to_string(const Weight& w) { return w.str(); }

}  // namespace cyaron