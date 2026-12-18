// CYaRon4Cpp - str() / float repr / Writer tests
// SPDX-License-Identifier: LGPL-3.0-or-later
#include <cmath>
#include <string>

#include "cyaron/cyaron.hpp"
#include "test_framework.hpp"

using namespace cyaron;

// The expected strings below were produced by CPython 3.12's repr(float) and
// repr(int); they are the contract the writers rely on.
TEST(str_float_matches_python_repr) {
    CHECK_EQ(str(0.5), "0.5");
    CHECK_EQ(str(1.0), "1.0");
    CHECK_EQ(str(3.14), "3.14");
    CHECK_EQ(str(-2.5), "-2.5");
    CHECK_EQ(str(0.1 + 0.2), "0.30000000000000004");
    CHECK_EQ(str(1e-4), "0.0001");
    CHECK_EQ(str(1e-5), "1e-05");
    CHECK_EQ(str(1e-7), "1e-07");
    CHECK_EQ(str(1e15), "1000000000000000.0");
    CHECK_EQ(str(1e16), "1e+16");
    CHECK_EQ(str(1e20), "1e+20");
}

TEST(str_int_and_bool) {
    CHECK_EQ(str(42), "42");
    CHECK_EQ(str(-42), "-42");
    CHECK_EQ(str(true), "True");
    CHECK_EQ(str(false), "False");
    CHECK_EQ(str(0LL), "0");
    CHECK_EQ(str(-9223372036854775807LL), "-9223372036854775807");
}

TEST(str_int128) {
#ifdef __SIZEOF_INT128__
    const Int128 value = static_cast<Int128>(1) << 100;
    CHECK_EQ(str(value), "1267650600228229401496703205376");
    CHECK_EQ(str(-(static_cast<Int128>(1) << 100)), "-1267650600228229401496703205376");
#else
    // No 128-bit integer type (MSVC): Int128 degrades to long long, so there is
    // no value here that a long long cannot represent.  The overload itself is
    // compiled out in str.hpp, and str(long long) is covered above.
    CHECK_EQ(str(-9223372036854775807LL - 1), "-9223372036854775808");
#endif
}

TEST(str_containers) {
    CHECK_EQ(str(std::string("hello")), "hello");
    CHECK_EQ(str(std::vector<int>{1, 2, 3}), "[1, 2, 3]");
    CHECK_EQ(str(std::vector<double>{1.0, 2.5}), "[1.0, 2.5]");
}

namespace {

std::string drain(Writer& writer) {
    std::fflush(writer.file());
    const long pos = std::ftell(writer.file());
    std::fseek(writer.file(), 0, SEEK_SET);
    std::string out;
    char buffer[512];
    std::size_t got = 0;
    while ((got = std::fread(buffer, 1, sizeof buffer, writer.file())) > 0) out.append(buffer, got);
    std::fseek(writer.file(), pos, SEEK_SET);
    return out;
}

}  // namespace

TEST(writer_newline_and_separator) {
    std::FILE* file = std::tmpfile();
    CHECK(file != nullptr);
    Writer writer(file);
    writer.write(1);
    writer.write(2);
    writer.write(nl);
    writer.write(std::string("x"), separator(","), 3.5);
    CHECK_EQ(drain(writer), "1 2\nx,3.5");
    std::fclose(file);
}

TEST(writer_writeln) {
    std::FILE* file = std::tmpfile();
    CHECK(file != nullptr);
    Writer writer(file);
    writer.writeln(1, 2, 3);
    writer.writeln(std::string("tail"));
    writer.writeln(std::vector<int>{4, 5}, separator("|"));
    CHECK_EQ(drain(writer), "1 2 3\ntail\n4|5\n");
    std::fclose(file);
}

TEST(writer_literal_newline_resets_separator) {
    std::FILE* file = std::tmpfile();
    CHECK(file != nullptr);
    Writer writer(file);
    writer.write(1, std::string("\n"), 2);
    CHECK_EQ(drain(writer), "1\n2");
    std::fclose(file);
}