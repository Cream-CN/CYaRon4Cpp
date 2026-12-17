// CYaRon4Cpp - graders and mismatch exceptions, mirrors cyaron/graders/*.
// SHA-256 is implemented here so the FullText grader has no external dependency.
// SPDX-License-Identifier: LGPL-3.0-or-later
#pragma once

#include <array>
#include <cstdint>
#include <functional>
#include <map>
#include <stdexcept>
#include <string>
#include <vector>

#include "cyaron/consts.hpp"
#include "cyaron/utils.hpp"

namespace cyaron {

class Mismatch : public std::invalid_argument {
public:
    Mismatch(const std::string& message, std::string content_value, std::string std_value)
        : std::invalid_argument(message), content(std::move(content_value)), std(std::move(std_value)) {}

    std::string content;
    std::string std;
};

class HashMismatch : public Mismatch {
public:
    HashMismatch(std::string content_value, std::string std_value, std::string content_hash_value,
                 std::string std_hash_value)
        : Mismatch("Hash mismatch: read " + content_hash_value + ", expected " + std_hash_value, std::move(content_value),
                   std::move(std_value)),
          content_hash(std::move(content_hash_value)),
          std_hash(std::move(std_hash_value)) {}

    std::string content_hash;
    std::string std_hash;
};

class TextMismatch : public Mismatch {
public:
    TextMismatch(std::string content_value, std::string std_value, std::string err_message)
        : Mismatch(err_message, std::move(content_value), std::move(std_value)), err_msg(std::move(err_message)) {}

    std::string err_msg;
};

class CompareMismatch : public std::invalid_argument {
public:
    CompareMismatch(std::string name_value, std::string mismatch_value)
        : std::invalid_argument("In program: '" + name_value + "'. " + mismatch_value),
          name(std::move(name_value)),
          mismatch(std::move(mismatch_value)) {}

    std::string name;
    std::string mismatch;
};

namespace detail {

inline std::uint32_t rotr(std::uint32_t value, int bits) {
    return (value >> bits) | (value << (32 - bits));
}

class Sha256 {
public:
    static std::string hex_digest(const std::string& data) {
        std::array<std::uint32_t, 8> state{0x6a09e667U, 0xbb67ae85U, 0x3c6ef372U, 0xa54ff53aU,
                                           0x510e527fU, 0x9b05688cU, 0x1f83d9abU, 0x5be0cd19U};
        std::vector<std::uint8_t> message(data.begin(), data.end());
        const std::uint64_t bit_length = static_cast<std::uint64_t>(message.size()) * 8ULL;
        message.push_back(0x80);
        while (message.size() % 64 != 56) message.push_back(0);
        for (int i = 7; i >= 0; --i) message.push_back(static_cast<std::uint8_t>((bit_length >> (i * 8)) & 0xff));

        static const std::uint32_t k[64] = {
            0x428a2f98U, 0x71374491U, 0xb5c0fbcfU, 0xe9b5dba5U, 0x3956c25bU, 0x59f111f1U, 0x923f82a4U, 0xab1c5ed5U,
            0xd807aa98U, 0x12835b01U, 0x243185beU, 0x550c7dc3U, 0x72be5d74U, 0x80deb1feU, 0x9bdc06a7U, 0xc19bf174U,
            0xe49b69c1U, 0xefbe4786U, 0x0fc19dc6U, 0x240ca1ccU, 0x2de92c6fU, 0x4a7484aaU, 0x5cb0a9dcU, 0x76f988daU,
            0x983e5152U, 0xa831c66dU, 0xb00327c8U, 0xbf597fc7U, 0xc6e00bf3U, 0xd5a79147U, 0x06ca6351U, 0x14292967U,
            0x27b70a85U, 0x2e1b2138U, 0x4d2c6dfcU, 0x53380d13U, 0x650a7354U, 0x766a0abbU, 0x81c2c92eU, 0x92722c85U,
            0xa2bfe8a1U, 0xa81a664bU, 0xc24b8b70U, 0xc76c51a3U, 0xd192e819U, 0xd6990624U, 0xf40e3585U, 0x106aa070U,
            0x19a4c116U, 0x1e376c08U, 0x2748774cU, 0x34b0bcb5U, 0x391c0cb3U, 0x4ed8aa4aU, 0x5b9cca4fU, 0x682e6ff3U,
            0x748f82eeU, 0x78a5636fU, 0x84c87814U, 0x8cc70208U, 0x90befffaU, 0xa4506cebU, 0xbef9a3f7U, 0xc67178f2U};

        for (std::size_t offset = 0; offset < message.size(); offset += 64) {
            std::uint32_t w[64];
            for (int i = 0; i < 16; ++i) {
                const std::size_t base = offset + static_cast<std::size_t>(i) * 4;
                w[i] = (static_cast<std::uint32_t>(message[base]) << 24) |
                       (static_cast<std::uint32_t>(message[base + 1]) << 16) |
                       (static_cast<std::uint32_t>(message[base + 2]) << 8) |
                       static_cast<std::uint32_t>(message[base + 3]);
            }
            for (int i = 16; i < 64; ++i) {
                const std::uint32_t s0 = rotr(w[i - 15], 7) ^ rotr(w[i - 15], 18) ^ (w[i - 15] >> 3);
                const std::uint32_t s1 = rotr(w[i - 2], 17) ^ rotr(w[i - 2], 19) ^ (w[i - 2] >> 10);
                w[i] = w[i - 16] + s0 + w[i - 7] + s1;
            }
            std::uint32_t a = state[0];
            std::uint32_t b = state[1];
            std::uint32_t c = state[2];
            std::uint32_t d = state[3];
            std::uint32_t e = state[4];
            std::uint32_t f = state[5];
            std::uint32_t g = state[6];
            std::uint32_t h = state[7];
            for (int i = 0; i < 64; ++i) {
                const std::uint32_t s1 = rotr(e, 6) ^ rotr(e, 11) ^ rotr(e, 25);
                const std::uint32_t ch = (e & f) ^ (~e & g);
                const std::uint32_t temp1 = h + s1 + ch + k[i] + w[i];
                const std::uint32_t s0 = rotr(a, 2) ^ rotr(a, 13) ^ rotr(a, 22);
                const std::uint32_t maj = (a & b) ^ (a & c) ^ (b & c);
                const std::uint32_t temp2 = s0 + maj;
                h = g;
                g = f;
                f = e;
                e = d + temp1;
                d = c;
                c = b;
                b = a;
                a = temp1 + temp2;
            }
            state[0] += a;
            state[1] += b;
            state[2] += c;
            state[3] += d;
            state[4] += e;
            state[5] += f;
            state[6] += g;
            state[7] += h;
        }

        static const char* hex = "0123456789abcdef";
        std::string out;
        out.reserve(64);
        for (std::uint32_t word : state) {
            for (int shift = 28; shift >= 0; shift -= 4) out.push_back(hex[(word >> shift) & 0xf]);
        }
        return out;
    }
};

}  // namespace detail

struct GraderResult {
    bool ok = true;
    std::string message;
};

class GraderRegistry {
public:
    using Grader = std::function<GraderResult(const std::string&, const std::string&)>;

    void add(const std::string& name, Grader grader) { registry_[name] = std::move(grader); }

    void remove(const std::string& name) { registry_.erase(name); }

    bool check(const std::string& name) const { return registry_.count(name) != 0; }

    GraderResult invoke(const std::string& name, const std::string& content, const std::string& standard) const {
        const auto it = registry_.find(name);
        if (it == registry_.end()) throw std::invalid_argument("unknown grader: " + name);
        return it->second(content, standard);
    }

    const std::map<std::string, Grader>& graders() const { return registry_; }

private:
    std::map<std::string, Grader> registry_;
};

// cyaron.graders.noipstyle
inline GraderResult noipstyle(const std::string& content, const std::string& standard) {
    auto normalize = [](const std::string& text) {
        std::string out;
        out.reserve(text.size());
        for (std::size_t i = 0; i < text.size(); ++i) {
            if (text[i] == '\r' && i + 1 < text.size() && text[i + 1] == '\n') continue;
            out.push_back(text[i]);
        }
        return out;
    };
    const std::vector<std::string> content_lines = strtolines(normalize(content));
    const std::vector<std::string> std_lines = strtolines(normalize(standard));

    if (content_lines.size() != std_lines.size()) return {false, "Too many or too few lines."};
    for (std::size_t i = 0; i < content_lines.size(); ++i) {
        if (std_lines[i] != content_lines[i]) {
            const std::size_t limit = std::min(std_lines[i].size(), content_lines[i].size());
            for (std::size_t j = 0; j < limit; ++j) {
                if (std_lines[i][j] != content_lines[i][j]) {
                    return {false, "On line " + std::to_string(i + 1) + " column " + std::to_string(j + 1) + ", read " +
                                       content_lines[i].substr(j, 5) + ", expected " + std_lines[i].substr(j, 5) + "."};
                }
            }
            if (std_lines[i].size() > content_lines[i].size()) {
                return {false, "Too short on line " + std::to_string(i + 1) + "."};
            }
            return {false, "Too long on line " + std::to_string(i + 1) + "."};
        }
    }
    return {true, ""};
}

// cyaron.graders.fulltext
inline GraderResult fulltext(const std::string& content, const std::string& standard) {
    const std::string content_hash = detail::Sha256::hex_digest(content);
    const std::string std_hash = detail::Sha256::hex_digest(standard);
    if (content_hash == std_hash) return {true, ""};
    const HashMismatch mismatch(content, standard, content_hash, std_hash);
    return {false, mismatch.what()};
}

inline GraderRegistry& CYaRonGraders() {
    static GraderRegistry registry = [] {
        GraderRegistry instance;
        instance.add("NOIPStyle", noipstyle);
        instance.add("FullText", fulltext);
        return instance;
    }();
    return registry;
}

}  // namespace cyaron