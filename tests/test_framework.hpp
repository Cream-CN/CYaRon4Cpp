// CYaRon4Cpp - minimal assertion framework
// SPDX-License-Identifier: LGPL-3.0-or-later
//
// No external dependency on purpose: the project ships as headers, so the test
// harness is a dozen macros and one registry.  Tests register themselves with
// TEST(name); tests/main.cpp calls cyaron_test::run_all().
#pragma once

#include <cstdio>
#include <sstream>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

namespace cyaron_test {

struct Case {
    const char* name;
    void (*fn)();
};

inline std::vector<Case>& cases() {
    static std::vector<Case> value;
    return value;
}

inline int& checks() {
    static int value = 0;
    return value;
}

inline int& failures() {
    static int value = 0;
    return value;
}

inline const char*& current_case() {
    static const char* value = "<none>";
    return value;
}

struct Registrar {
    Registrar(const char* name, void (*fn)()) { cases().push_back({name, fn}); }
};

template <class T, class = void>
struct printable : std::false_type {};

template <class T>
struct printable<T, std::void_t<decltype(std::declval<std::ostream&>() << std::declval<const T&>())>>
    : std::true_type {};

template <class T>
std::string repr(const T& value) {
    if constexpr (printable<T>::value) {
        std::ostringstream out;
        out << value;
        return out.str();
    } else {
        return "<unprintable>";
    }
}

inline void record(bool ok, const char* expr, const char* file, int line, const std::string& detail) {
    ++checks();
    if (ok) return;
    ++failures();
    std::printf("  FAILED %s\n    at %s:%d\n    %s\n", current_case(), file, line, expr);
    if (!detail.empty()) std::printf("    %s\n", detail.c_str());
}

inline int run_all() {
    for (const Case& item : cases()) {
        current_case() = item.name;
        const int before = failures();
        try {
            item.fn();
        } catch (const std::exception& error) {
            record(false, "no exception escapes the test", __FILE__, __LINE__,
                   std::string("uncaught: ") + error.what());
        } catch (...) {
            record(false, "no exception escapes the test", __FILE__, __LINE__, "uncaught non-std exception");
        }
        std::printf("[%s] %s\n", failures() == before ? " ok " : "FAIL", item.name);
    }
    std::printf("\n%d checks, %d failures\n", checks(), failures());
    return failures() == 0 ? 0 : 1;
}

}  // namespace cyaron_test

#define TEST(name)                                                       \
    static void name();                                                  \
    static ::cyaron_test::Registrar name##_registrar(#name, &name);       \
    static void name()

#define CHECK(cond) \
    ::cyaron_test::record(static_cast<bool>(cond), #cond, __FILE__, __LINE__, "")

#define CHECK_EQ(actual, expected)                                                            \
    do {                                                                                      \
        const auto& cyaron_test_a = (actual);                                                 \
        const auto& cyaron_test_b = (expected);                                               \
        ::cyaron_test::record(cyaron_test_a == cyaron_test_b, #actual " == " #expected,        \
                              __FILE__, __LINE__,                                             \
                              ::cyaron_test::repr(cyaron_test_a) + " vs " +                    \
                                  ::cyaron_test::repr(cyaron_test_b));                         \
    } while (false)

#define CHECK_NE(actual, expected) \
    ::cyaron_test::record(!((actual) == (expected)), #actual " != " #expected, __FILE__, __LINE__, "")

#define CHECK_NEAR(actual, expected, eps)                                                  \
    ::cyaron_test::record(std::abs((actual) - (expected)) <= (eps),                        \
                          #actual " ~= " #expected, __FILE__, __LINE__,                     \
                          ::cyaron_test::repr(actual) + " vs " + ::cyaron_test::repr(expected))

#define CHECK_THROWS(expr, exception_type)                                                       \
    do {                                                                                         \
        bool cyaron_test_thrown = false;                                                          \
        try {                                                                                    \
            (void)(expr);                                                                        \
        } catch (const exception_type&) {                                                        \
            cyaron_test_thrown = true;                                                           \
        } catch (...) {                                                                          \
        }                                                                                        \
        ::cyaron_test::record(cyaron_test_thrown, #expr " throws " #exception_type, __FILE__,      \
                              __LINE__, "");                                                     \
    } while (false)

#define CHECK_NOTHROW(expr)                                                                 \
    do {                                                                                    \
        bool cyaron_test_thrown = false;                                                    \
        try {                                                                               \
            (void)(expr);                                                                   \
        } catch (...) {                                                                     \
            cyaron_test_thrown = true;                                                      \
        }                                                                                   \
        ::cyaron_test::record(!cyaron_test_thrown, #expr " does not throw", __FILE__, __LINE__, ""); \
    } while (false)
