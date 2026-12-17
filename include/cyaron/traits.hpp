// CYaRon4Cpp - type traits used by the writer and the umbrellas.
// SPDX-License-Identifier: LGPL-3.0-or-later
#pragma once

#include <array>
#include <deque>
#include <initializer_list>
#include <list>
#include <map>
#include <set>
#include <tuple>
#include <type_traits>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

namespace cyaron {

// Mirrors cyaron.utils.list_like(): tuple/list (and, as a C++ convenience,
// every sequential container) is flattened when written.
template <class T>
struct is_list_like : std::false_type {};

template <class T, class A>
struct is_list_like<std::vector<T, A>> : std::true_type {};
template <class T, std::size_t N>
struct is_list_like<std::array<T, N>> : std::true_type {};
template <class T>
struct is_list_like<std::initializer_list<T>> : std::true_type {};
template <class T, class A>
struct is_list_like<std::deque<T, A>> : std::true_type {};
template <class T, class A>
struct is_list_like<std::list<T, A>> : std::true_type {};
template <class T, class C, class A>
struct is_list_like<std::set<T, C, A>> : std::true_type {};
template <class T, class C, class A>
struct is_list_like<std::multiset<T, C, A>> : std::true_type {};
template <class T, class H, class E, class A>
struct is_list_like<std::unordered_set<T, H, E, A>> : std::true_type {};
template <class A, class B>
struct is_list_like<std::pair<A, B>> : std::true_type {};
template <class... Ts>
struct is_list_like<std::tuple<Ts...>> : std::true_type {};

template <class T>
inline constexpr bool is_list_like_v = is_list_like<std::decay_t<T>>::value;

template <class T>
inline constexpr bool int_like_v = std::is_integral_v<std::decay_t<T>> &&
                                   !std::is_same_v<std::decay_t<T>, bool> &&
                                   !std::is_same_v<std::decay_t<T>, char>;

}  // namespace cyaron