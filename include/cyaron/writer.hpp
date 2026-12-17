// CYaRon4Cpp - the writer behind IO.input_write / output_write.
// Mirrors cyaron.io.IO.__write: nested sequences are flattened, elements are
// separated by a separator, and a literal "\n" resets the separator state.
// SPDX-License-Identifier: LGPL-3.0-or-later
#pragma once

#include <cstdio>
#include <string>
#include <string_view>
#include <tuple>
#include <type_traits>
#include <utility>

#include "cyaron/str.hpp"
#include "cyaron/traits.hpp"

namespace cyaron {

struct Newline {};
inline constexpr Newline nl{};

// Marker accepted anywhere in a write()/writeln() argument list, the C++
// spelling of `separator=...`:
//     io.input_writeln(1, 2, 3, separator(","));
struct Separator {
    std::string value;
};

inline Separator separator(std::string value) { return Separator{std::move(value)}; }

namespace detail {

template <class Tuple, class F, std::size_t... I>
void tuple_for_each(const Tuple& t, F&& f, std::index_sequence<I...>) {
    (f(std::get<I>(t)), ...);
}

template <class T>
struct is_pair : std::false_type {};
template <class A, class B>
struct is_pair<std::pair<A, B>> : std::true_type {};

template <class T, class F>
void for_each_element(const T& value, F&& f) {
    using U = std::decay_t<T>;
    if constexpr (is_pair<U>::value) {
        f(value.first);
        f(value.second);
    } else if constexpr (requires { std::tuple_size<U>::value; }) {
        tuple_for_each(value, f, std::make_index_sequence<std::tuple_size<U>::value>{});
    } else {
        for (const auto& element : value) f(element);
    }
}

}  // namespace detail

class Writer {
public:
    Writer() = default;
    explicit Writer(std::FILE* file) : file_(file) {}

    void attach(std::FILE* file) {
        file_ = file;
        first_char_ = true;
        buffer_.clear();
    }

    std::FILE* file() const { return file_; }
    bool first_char() const { return first_char_; }
    void set_first_char(bool value) { first_char_ = value; }

    template <class... Args>
    void write(const Args&... args) {
        std::string sep = " ";
        (pick_separator(sep, args), ...);
        (emit_value(sep, args), ...);
        spill();
    }

    template <class... Args>
    void writeln(const Args&... args) {
        std::string sep = " ";
        (pick_separator(sep, args), ...);
        (emit_value(sep, args), ...);
        emit_value(sep, nl);
        spill();
    }

    // IO.input_clear_content()/output_clear_content(): no truncate here, the
    // IO object owns the FILE* and performs ftruncate().
    void reset_state() {
        buffer_.clear();
        first_char_ = true;
    }

private:
    template <class T>
    void pick_separator(std::string& sep, const T& value) {
        if constexpr (std::is_same_v<std::decay_t<T>, Separator>) sep = value.value;
    }

    template <class T>
    void emit_value(const std::string& sep, const T& value) {
        using U = std::decay_t<T>;
        if constexpr (std::is_same_v<U, Newline>) {
            put_newline();
        } else if constexpr (std::is_same_v<U, Separator>) {
            (void)sep;
            (void)value;
        } else if constexpr (is_list_like_v<U>) {
            detail::for_each_element(value, [&](const auto& element) { emit_value(sep, element); });
        } else if constexpr (std::is_same_v<U, char>) {
            if (value == '\n') {
                put_newline();
            } else {
                put_scalar(sep, std::string(1, value));
            }
        } else if constexpr (std::is_same_v<U, std::string> || std::is_same_v<U, std::string_view> ||
                             std::is_same_v<U, const char*> || std::is_same_v<U, char*>) {
            const std::string text(value);
            if (text == "\n") {
                put_newline();
            } else {
                put_scalar(sep, text);
            }
        } else {
            put_scalar(sep, str(value));
        }
    }

    void put_newline() {
        buffer_.push_back('\n');
        first_char_ = true;
    }

    void put_scalar(const std::string& sep, const std::string& text) {
        if (!first_char_) buffer_ += sep;
        buffer_ += text;
        first_char_ = false;
    }

    void spill() {
        if (buffer_.empty()) return;
        if (file_ != nullptr) std::fwrite(buffer_.data(), 1, buffer_.size(), file_);
        buffer_.clear();
    }

    std::FILE* file_ = nullptr;
    bool first_char_ = true;
    std::string buffer_;
};

}  // namespace cyaron