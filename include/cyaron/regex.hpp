// CYaRon4Cpp - a small regular-expression generator used by
// String.random_regular(), covering the syntax xeger handles in practice:
// literals, '.', character classes (with ranges and negation), \d \w \s \D \W
// \S, groups, alternation, and the * + ? {n} {n,} {n,m} quantifiers.
// SPDX-License-Identifier: LGPL-3.0-or-later
#pragma once

#include <cstddef>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "cyaron/random.hpp"

namespace cyaron {
namespace detail {

class RegexGenerator {
public:
    // The expansion runs on a snapshot of the global engine. Python's xeger
    // uses a private unseeded Random() instead, so it consumes no draws from
    // the global random module; snapshotting keeps the global stream aligned
    // with CPython while still making our output reproducible from seed_rng().
    RegexGenerator(std::string pattern, int limit)
        : pattern_(std::move(pattern)), limit_(limit < 1 ? 1 : limit), rng_(detail::rng()) {}

    std::string generate() {
        pos_ = 0;
        NodePtr root = parse_alternation();
        if (pos_ != pattern_.size()) {
            throw std::invalid_argument("cyaron: unsupported regular expression near offset " + std::to_string(pos_));
        }
        return build(root);
    }

private:
    struct Node;
    using NodePtr = std::shared_ptr<Node>;

    struct Node {
        enum class Kind { literal, char_class, any, concat, alternation, repeat } kind = Kind::concat;
        std::string literal;
        bool negated = false;
        std::string chars;
        std::vector<std::pair<char, char>> ranges;
        std::vector<NodePtr> children;
        NodePtr child;
        long long min_repeat = 1;
        long long max_repeat = 1;  // negative means unbounded
    };

    static NodePtr make_node(Node::Kind kind) {
        auto node = std::make_shared<Node>();
        node->kind = kind;
        return node;
    }

    bool eof() const { return pos_ >= pattern_.size(); }
    char peek(std::size_t offset = 0) const {
        return pos_ + offset < pattern_.size() ? pattern_[pos_ + offset] : '\0';
    }

    NodePtr parse_alternation() {
        std::vector<NodePtr> branches;
        branches.push_back(parse_concat());
        while (!eof() && peek() == '|') {
            ++pos_;
            branches.push_back(parse_concat());
        }
        if (branches.size() == 1) return branches.front();
        auto node = make_node(Node::Kind::alternation);
        node->children = std::move(branches);
        return node;
    }

    NodePtr parse_concat() {
        auto node = make_node(Node::Kind::concat);
        while (!eof() && peek() != '|' && peek() != ')') {
            node->children.push_back(parse_repeat());
        }
        return node;
    }

    NodePtr parse_repeat() {
        NodePtr atom = parse_atom();
        if (eof()) return atom;
        long long min_repeat = 0;
        long long max_repeat = 0;
        bool quantified = true;
        switch (peek()) {
            case '*':
                min_repeat = 0;
                max_repeat = -1;
                ++pos_;
                break;
            case '+':
                min_repeat = 1;
                max_repeat = -1;
                ++pos_;
                break;
            case '?':
                min_repeat = 0;
                max_repeat = 1;
                ++pos_;
                break;
            case '{': {
                std::size_t scan = pos_ + 1;
                std::string first;
                while (scan < pattern_.size() && pattern_[scan] >= '0' && pattern_[scan] <= '9') first.push_back(pattern_[scan++]);
                if (first.empty() || scan >= pattern_.size()) return atom;  // literal '{'
                if (pattern_[scan] == '}') {
                    min_repeat = max_repeat = std::stoll(first);
                    pos_ = scan + 1;
                    break;
                }
                if (pattern_[scan] != ',') return atom;
                ++scan;
                std::string second;
                while (scan < pattern_.size() && pattern_[scan] >= '0' && pattern_[scan] <= '9') second.push_back(pattern_[scan++]);
                if (scan >= pattern_.size() || pattern_[scan] != '}') return atom;
                min_repeat = std::stoll(first);
                max_repeat = second.empty() ? -1 : std::stoll(second);
                pos_ = scan + 1;
                break;
            }
            default:
                quantified = false;
                break;
        }
        if (!quantified) return atom;
        if (peek() == '?') ++pos_;  // lazy marker, same distribution here
        auto node = make_node(Node::Kind::repeat);
        node->child = atom;
        node->min_repeat = min_repeat;
        node->max_repeat = max_repeat;
        return node;
    }

    NodePtr parse_atom() {
        if (eof()) return make_node(Node::Kind::concat);
        const char c = pattern_[pos_];
        if (c == '(') {
            ++pos_;
            if (peek() == '?') {
                if (peek(1) == ':') {
                    pos_ += 2;
                } else {
                    throw std::invalid_argument("cyaron: unsupported group syntax in regular expression");
                }
            }
            NodePtr inner = parse_alternation();
            if (eof() || peek() != ')') throw std::invalid_argument("cyaron: unbalanced parenthesis in regular expression");
            ++pos_;
            return inner;
        }
        if (c == '[') return parse_char_class();
        if (c == '.') {
            ++pos_;
            return make_node(Node::Kind::any);
        }
        if (c == '^' || c == '$') {
            ++pos_;
            return make_node(Node::Kind::literal);  // zero-width anchor
        }
        if (c == '\\') {
            ++pos_;
            unsigned char escaped = static_cast<unsigned char>(eof() ? '\\' : pattern_[pos_++]);
            return escape_node(escaped);
        }
        ++pos_;
        auto node = make_node(Node::Kind::literal);
        node->literal = std::string(1, c);
        return node;
    }

    static NodePtr escape_node(unsigned char c) {
        auto node = make_node(Node::Kind::char_class);
        switch (c) {
            case 'd':
                node->ranges.emplace_back('0', '9');
                return node;
            case 'D':
                node->negated = true;
                node->ranges.emplace_back('0', '9');
                return node;
            case 'w':
                node->ranges.emplace_back('a', 'z');
                node->ranges.emplace_back('A', 'Z');
                node->ranges.emplace_back('0', '9');
                node->chars.push_back('_');
                return node;
            case 'W':
                node->negated = true;
                node->ranges.emplace_back('a', 'z');
                node->ranges.emplace_back('A', 'Z');
                node->ranges.emplace_back('0', '9');
                node->chars.push_back('_');
                return node;
            case 's':
                node->chars = " \t\n\r\f\v";
                return node;
            case 'S':
                node->negated = true;
                node->chars = " \t\n\r\f\v";
                return node;
            case 'n':
                node->kind = Node::Kind::literal;
                node->literal = "\n";
                return node;
            case 't':
                node->kind = Node::Kind::literal;
                node->literal = "\t";
                return node;
            case 'r':
                node->kind = Node::Kind::literal;
                node->literal = "\r";
                return node;
            default:
                node->kind = Node::Kind::literal;
                node->literal = std::string(1, static_cast<char>(c));
                return node;
        }
    }

    NodePtr parse_char_class() {
        auto node = make_node(Node::Kind::char_class);
        ++pos_;  // '['
        if (peek() == '^') {
            node->negated = true;
            ++pos_;
        }
        bool first = true;
        while (!eof() && (peek() != ']' || first)) {
            first = false;
            unsigned char c = static_cast<unsigned char>(pattern_[pos_++]);
            if (c == '\\' && !eof()) {
                const char escaped = pattern_[pos_++];
                if (escaped == 'd') {
                    node->ranges.emplace_back('0', '9');
                    continue;
                }
                if (escaped == 'w') {
                    node->ranges.emplace_back('a', 'z');
                    node->ranges.emplace_back('A', 'Z');
                    node->ranges.emplace_back('0', '9');
                    node->chars.push_back('_');
                    continue;
                }
                if (escaped == 's') {
                    node->chars += " \t\n\r\f\v";
                    continue;
                }
                c = static_cast<unsigned char>(escaped);
            }
            if (peek() == '-' && peek(1) != ']' && pos_ + 1 < pattern_.size()) {
                ++pos_;
                const unsigned char high = static_cast<unsigned char>(pattern_[pos_++]);
                node->ranges.emplace_back(static_cast<char>(c), static_cast<char>(high));
            } else {
                node->chars.push_back(static_cast<char>(c));
            }
        }
        if (eof() || peek() != ']') throw std::invalid_argument("cyaron: unbalanced '[' in regular expression");
        ++pos_;
        return node;
    }

    static std::string class_candidates(const Node& node) {
        std::string candidates;
        for (const auto& range : node.ranges) {
            for (int c = static_cast<unsigned char>(range.first); c <= static_cast<unsigned char>(range.second); ++c) {
                candidates.push_back(static_cast<char>(c));
            }
        }
        candidates += node.chars;
        if (node.negated) {
            std::string inverted;
            for (char c = 0x20; c <= 0x7e; ++c) {
                if (candidates.find(c) == std::string::npos) inverted.push_back(c);
            }
            return inverted;
        }
        return candidates;
    }

    std::string build(const NodePtr& node) {
        switch (node->kind) {
            case Node::Kind::literal:
                return node->literal;
            case Node::Kind::any: {
                const int code = 0x20 + static_cast<int>(rng_.randbelow(0x7e - 0x20 + 1));
                return std::string(1, static_cast<char>(code));
            }
            case Node::Kind::char_class: {
                const std::string candidates = class_candidates(*node);
                if (candidates.empty()) throw std::invalid_argument("cyaron: empty character class");
                const std::size_t index =
                    static_cast<std::size_t>(rng_.randbelow(static_cast<RandomUInt>(candidates.size())));
                return std::string(1, candidates[index]);
            }
            case Node::Kind::concat: {
                std::string out;
                for (const auto& child : node->children) out += build(child);
                return out;
            }
            case Node::Kind::alternation: {
                const std::size_t index =
                    static_cast<std::size_t>(rng_.randbelow(static_cast<RandomUInt>(node->children.size())));
                return build(node->children[index]);
            }
            case Node::Kind::repeat: {
                // xeger: end_range = min(end_range, limit); n = randint(min, max(min, end_range)).
                long long end = node->max_repeat < 0 ? static_cast<long long>(limit_) : node->max_repeat;
                if (end > limit_) end = limit_;
                const long long high = end > node->min_repeat ? end : node->min_repeat;
                const long long count = node->min_repeat +
                                        static_cast<long long>(rng_.randbelow(
                                            static_cast<RandomUInt>(high - node->min_repeat + 1)));
                std::string out;
                for (long long i = 0; i < count; ++i) out += build(node->child);
                return out;
            }
        }
        return std::string();
    }

    std::string pattern_;
    std::size_t pos_ = 0;
    int limit_ = 10;
    MT19937 rng_;
};

}  // namespace detail
}  // namespace cyaron