// Corresponds to cyaron/examples/test_str.py: random paragraphs of words built
// from a restricted alphabet.
// SPDX-License-Identifier: LGPL-3.0-or-later
#include <cyaron/cyaron.hpp>

using namespace cyaron;

int main() {
    IO test({.input_file = "test.in", .output_file = "test.out"});
    for (int i = 0; i < 5; ++i) {
        test.input_writeln(String::random_paragraph(
            12, {.word_count_range = {8, 8}, .sentence_separators = std::string(""), .charset = "abc"}));
    }
    return 0;
}