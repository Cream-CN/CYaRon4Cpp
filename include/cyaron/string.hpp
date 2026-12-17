// CYaRon4Cpp - String, mirrors cyaron/string.py
// SPDX-License-Identifier: LGPL-3.0-or-later
#pragma once

#include <cctype>
#include <optional>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "cyaron/consts.hpp"
#include "cyaron/random.hpp"
#include "cyaron/regex.hpp"

namespace cyaron {

struct SentenceOptions {
    std::pair<int, int> word_length_range{3, 8};
    bool first_letter_uppercase = true;
    std::string charset = ALPHABET_SMALL;
    // None or "" both mean "no separator", like cyaron.
    std::optional<std::string> word_separators = std::string(" ");
    std::optional<std::string> sentence_terminators = SENTENCE_TERMINATORS;
};

struct ParagraphOptions {
    std::pair<int, int> word_count_range{6, 10};
    bool first_letter_uppercase = true;
    double termination_percentage = 0.3;
    std::string sentence_joiners = " ";
    std::optional<std::string> sentence_separators = SENTENCE_SEPARATORS;
    std::optional<std::string> sentence_terminators = SENTENCE_TERMINATORS;
    std::pair<int, int> word_length_range{3, 8};
    std::string charset = ALPHABET_SMALL;
    std::optional<std::string> word_separators = std::string(" ");
};

class String {
public:
    using SentenceOptions = cyaron::SentenceOptions;
    using ParagraphOptions = cyaron::ParagraphOptions;


    static std::string random(int length, const std::string& charset = ALPHABET_SMALL) {
        std::string out;
        out.reserve(static_cast<std::size_t>(length > 0 ? length : 0));
        for (int i = 0; i < length; ++i) out.push_back(choice(charset));
        return out;
    }

    static std::string random(std::pair<int, int> length_range, const std::string& charset = ALPHABET_SMALL) {
        return random(randint(length_range.first, length_range.second), charset);
    }

    // cyaron quirk: a list charset returns one element instead of `length` chars.
    static std::string random(int length, const std::vector<std::string>& charset) {
        (void)length;
        return choice(charset);
    }

    static std::string random(std::nullptr_t, const std::vector<std::string>& charset) { return choice(charset); }

    static std::string random_sentence(int word_count, const SentenceOptions& options = {}) {
        const std::string separators = options.word_separators.value_or("");
        const std::string terminators = options.sentence_terminators.value_or("");

        std::vector<std::string> words;
        words.reserve(static_cast<std::size_t>(word_count > 0 ? word_count : 0));
        for (int i = 0; i < word_count; ++i) words.push_back(random(options.word_length_range, options.charset));
        if (options.first_letter_uppercase && !words.empty()) words.front() = capitalize(words.front());

        std::string sentence;
        for (std::size_t i = 0; i < words.size(); ++i) {
            if (i != 0) sentence += pick_char(separators);
            sentence += words[i];
        }
        sentence += pick_char(terminators);
        return sentence;
    }

    static std::string random_sentence(std::pair<int, int> word_count_range, const SentenceOptions& options = {}) {
        return random_sentence(randint(word_count_range.first, word_count_range.second), options);
    }

    static std::string random_paragraph(int sentence_count, const ParagraphOptions& options = {}) {
        if (!(0 <= options.termination_percentage && options.termination_percentage <= 1)) {
            throw std::runtime_error("Invalid termination_percentage");
        }
        const std::string joiners = options.sentence_joiners;
        const std::string separators = options.sentence_separators.value_or("");
        const std::string terminators = options.sentence_terminators.value_or("");

        std::vector<std::string> sentences;
        sentences.reserve(static_cast<std::size_t>(sentence_count > 0 ? sentence_count : 0));
        bool capitalize_next_sentence = true;
        for (int i = 0; i < sentence_count; ++i) {
            SentenceOptions sentence_options;
            sentence_options.word_length_range = options.word_length_range;
            sentence_options.charset = options.charset;
            sentence_options.word_separators = options.word_separators;
            sentence_options.first_letter_uppercase = false;
            sentence_options.sentence_terminators = std::nullopt;

            std::string text = random_sentence(options.word_count_range, sentence_options);
            const double sep_or_term = cyaron::random();

            if (capitalize_next_sentence && options.first_letter_uppercase) text = capitalize(text);

            if (sep_or_term < options.termination_percentage || i == sentence_count - 1) {
                text += pick_char(terminators);
                capitalize_next_sentence = true;
            } else {
                text += pick_char(separators);
                capitalize_next_sentence = false;
            }
            sentences.push_back(std::move(text));
        }

        std::string paragraph;
        for (std::size_t i = 0; i < sentences.size(); ++i) {
            if (i != 0) paragraph += pick_char(joiners);
            paragraph += sentences[i];
        }
        return paragraph;
    }

    static std::string random_paragraph(std::pair<int, int> sentence_count_range, const ParagraphOptions& options = {}) {
        return random_paragraph(randint(sentence_count_range.first, sentence_count_range.second), options);
    }

    static std::string random_regular(const std::string& pattern, int limit = 10) {
        // Python collects the patterns into a tuple and calls random.choice()
        // on it even for a single pattern, so one _randbelow(1) draw is spent.
        detail::rng().randbelow(1);
        return expand_regular(pattern, limit);
    }

    static std::string random_regular(const std::vector<std::string>& patterns, int limit = 10) {
        return expand_regular(choice(patterns), limit);
    }

private:
    static std::string expand_regular(const std::string& pattern, int limit) {
        const int effective = limit <= 1 ? 10 : limit;
        detail::RegexGenerator generator(pattern, effective);
        return generator.generate();
    }

    static std::string pick_char(const std::string& pool) {
        if (pool.empty()) {
            // Python replaces None/"" with [""] and still calls
            // random.choice([""]), which draws from the RNG via _randbelow(1).
            detail::rng().randbelow(1);
            return std::string();
        }
        return std::string(1, choice(pool));
    }

    // Python str.capitalize(): first character upper, the rest lower.
    static std::string capitalize(const std::string& text) {
        std::string out = text;
        for (std::size_t i = 0; i < out.size(); ++i) {
            const unsigned char c = static_cast<unsigned char>(out[i]);
            out[i] = static_cast<char>(i == 0 ? std::toupper(c) : std::tolower(c));
        }
        return out;
    }
};

}  // namespace cyaron