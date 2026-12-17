// CYaRon4Cpp - constants, 1:1 with cyaron/consts.py
// SPDX-License-Identifier: LGPL-3.0-or-later
#pragma once

#include <string>

namespace cyaron {

// math.pi / math.e, identical to the double values Python exposes.
inline constexpr double PI = 3.141592653589793;
inline constexpr double E = 2.718281828459045;

inline const std::string ALPHABET_SMALL = "abcdefghijklmnopqrstuvwxyz";
inline const std::string ALPHABET_CAPITAL = "ABCDEFGHIJKLMNOPQRSTUVWXYZ";
inline const std::string ALPHABET = ALPHABET_SMALL + ALPHABET_CAPITAL;
inline const std::string NUMBERS = "0123456789";
// 70% ',', 20% ';', 10% ':'
inline const std::string SENTENCE_SEPARATORS = ",,,,,,,;;:";
// 80% '.', 20% '!'
inline const std::string SENTENCE_TERMINATORS = "....!";

inline const std::string DEFAULT_GRADER = "NOIPStyle";

}  // namespace cyaron