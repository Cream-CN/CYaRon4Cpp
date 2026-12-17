// CYaRon4Cpp - string conversion (str()/make_unicode()) with Python-compatible
// float formatting, so generated data matches the Python generator byte for byte
// whenever the same values are produced.
// SPDX-License-Identifier: LGPL-3.0-or-later
#pragma once

#include <algorithm>
#include <charconv>
#include <cmath>
#include <cstdint>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>

#include "cyaron/traits.hpp"

namespace cyaron {

namespace detail {

inline std::string py_repr_unsigned(unsigned long long value) {
    char buf[32];
    auto res = std::to_chars(buf, buf + sizeof(buf), value);
    return std::string(buf, res.ptr);
}

inline std::string py_repr_signed(long long value) {
    char buf[32];
    auto res = std::to_chars(buf, buf + sizeof(buf), value);
    return std::string(buf, res.ptr);
}

// repr(float) semantics: shortest round-trip digits, fixed notation for
// exponents in [-4, 16), scientific otherwise, always a ".0" on integral values.
inline std::string py_repr_double(double value) {
    if (std::isnan(value)) return "nan";
    if (std::isinf(value)) return value > 0 ? "inf" : "-inf";
    if (value == 0.0) return std::signbit(value) ? "-0.0" : "0.0";

    char buf[64];
    auto res = std::to_chars(buf, buf + sizeof(buf), value, std::chars_format::scientific);
    std::string text(buf, res.ptr);

    std::string sign;
    std::size_t pos = 0;
    if (text[pos] == '-') {
        sign = "-";
        ++pos;
    }
    const std::size_t epos = text.find('e');
    const std::string mantissa = text.substr(pos, epos - pos);
    const int exp10 = std::stoi(text.substr(epos + 1));

    std::string digits;
    digits.reserve(mantissa.size());
    for (char c : mantissa) {
        if (c != '.') digits.push_back(c);
    }
    while (digits.size() > 1 && digits.back() == '0') digits.pop_back();

    const int e = exp10;  // value == 0.digits * 10^(e+1)
    std::string out = sign;

    if (e < -4 || e >= 16) {
        out.push_back(digits[0]);
        if (digits.size() > 1) {
            out.push_back('.');
            out.append(digits.begin() + 1, digits.end());
        }
        out.push_back('e');
        out.push_back(e < 0 ? '-' : '+');
        const int abs_exp = e < 0 ? -e : e;
        std::string exp_digits = py_repr_signed(abs_exp);
        if (exp_digits.size() < 2) exp_digits.insert(0, 2 - exp_digits.size(), '0');
        out += exp_digits;
        return out;
    }

    if (e >= 0) {
        const std::size_t int_len = static_cast<std::size_t>(e) + 1;
        if (digits.size() <= int_len) {
            out += digits;
            out.append(int_len - digits.size(), '0');
            out += ".0";
        } else {
            out.append(digits, 0, int_len);
            out.push_back('.');
            out.append(digits, int_len, std::string::npos);
        }
    } else {
        out += "0.";
        out.append(static_cast<std::size_t>(-e - 1), '0');
        out += digits;
    }
    return out;
}

template <class T>
struct is_pair_type : std::false_type {};
template <class A, class B>
struct is_pair_type<std::pair<A, B>> : std::true_type {};

}  // namespace detail

// The C++ counterpart of Python's str(): dispatched by ADL to
// cyaron::to_string(const T&) for library types (Edge, Graph, Weight, ...).
template <class T>
std::string str(const T& value) {
    using U = std::decay_t<T>;
    if constexpr (std::is_same_v<U, std::string>) {
        return value;
    } else if constexpr (std::is_same_v<U, std::string_view>) {
        return std::string(value);
    } else if constexpr (std::is_same_v<U, const char*> || std::is_same_v<U, char*>) {
        return std::string(value);
    } else if constexpr (std::is_same_v<U, char>) {
        return std::string(1, value);
    } else if constexpr (std::is_same_v<U, bool>) {
        return value ? "True" : "False";
    } else if constexpr (std::is_same_v<U, signed char> || std::is_same_v<U, unsigned char>) {
        return detail::py_repr_signed(static_cast<long long>(value));
    } else if constexpr (std::is_integral_v<U> && std::is_signed_v<U>) {
        return detail::py_repr_signed(static_cast<long long>(value));
    } else if constexpr (std::is_integral_v<U>) {
        return detail::py_repr_unsigned(static_cast<unsigned long long>(value));
    } else if constexpr (std::is_floating_point_v<U>) {
        return detail::py_repr_double(static_cast<double>(value));
    } else if constexpr (detail::is_pair_type<U>::value) {
        return "(" + str(value.first) + ", " + str(value.second) + ")";
    } else if constexpr (is_list_like<U>::value) {
        std::string out = "[";
        bool first = true;
        for (const auto& element : value) {
            if (!first) out += ", ";
            first = false;
            out += str(element);
        }
        out += "]";
        return out;
    } else {
        return to_string(value);  // ADL, provided by the library types
    }
}

#ifdef __SIZEOF_INT128__
inline std::string str(__int128 value) {
    if (value == 0) return "0";
    const bool negative = value < 0;
    unsigned __int128 magnitude =
        negative ? static_cast<unsigned __int128>(-(value + 1)) + 1 : static_cast<unsigned __int128>(value);
    std::string out;
    while (magnitude > 0) {
        out.push_back(static_cast<char>('0' + static_cast<int>(magnitude % 10)));
        magnitude /= 10;
    }
    if (negative) out.push_back('-');
    std::reverse(out.begin(), out.end());
    return out;
}
#endif

// Python keeps one code path for str(); make_unicode() is the same thing.
template <class T>
std::string make_unicode(const T& value) {
    return str(value);
}

}  // namespace cyaron