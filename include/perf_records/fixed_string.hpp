// SPDX-FileCopyrightText: 2026 Oleksii Toldaiev
// SPDX-License-Identifier: MIT

#pragma once
/// \file fixed_string.hpp
/// \brief Simple compile-time string

#include <algorithm>
#include <iostream>
#include <ostream>

#include "namespace_name.hpp"

namespace PERF_RECORDS_NAMESPACE_NAME {

namespace impl {
template <size_t t_str_size>
struct FixedString {
  size_t m_size;

  template <size_t n_chars>
  constexpr FixedString(const char (&str)[n_chars]) : m_size{n_chars} {
    static_assert(n_chars > 0, "it is always true that a char[] size is > 0");
    static_assert(
        n_chars < t_str_size,
        "the literal string must fit in the FixedString::value - because the "
        "literal string is used in the shaders, to match with the shaders the "
        "value must contain all of the attribute name");
    std::copy_n(str, n_chars, value);
    value[n_chars] = '\0';
  }

  char value[t_str_size] = "";
  constexpr const char* c_str(void) const noexcept { return &value[0]; }

  template <size_t n_chars>
  constexpr bool operator==(const char (&other_str)[n_chars]) const {
    return operator==(FixedString<t_str_size>(other_str));
  }

  template <size_t other_str_size>
  constexpr bool operator==(const FixedString<other_str_size>& other) const {
    const auto min_str_size = m_size < other.m_size ? m_size : other.m_size;
    // compare up to the first \0 character or the end of strings
    for (size_t chi = 0; chi < min_str_size; chi++) {
      if (value[chi] != other.value[chi]) {
        return false;
      }

      if (value[chi] == '\0' || other.value[chi] == '\0') {
        return value[chi] == other.value[chi];
      }
    }

    return true;
  }

  // strict ordering is needed to use FixedString as a key in std::map
  bool operator<(const FixedString<t_str_size>& other) const {
    // compare up to the first \0 character or the end of strings
    for (size_t chi = 0; chi < t_str_size; chi++) {
      if (value[chi] != other.value[chi]) {
        return value[chi] < other.value[chi];
      }

      if (value[chi] == '\0' && other.value[chi] == '\0') {
        // the two strings are identical
        return false;
      }

      if (value[chi] == '\0' || other.value[chi] == '\0') {
        return value[chi] == '\0';
      }
    }

    // the two strings are identical
    return false;
  }

  //
  friend std::ostream& operator<<(std::ostream& outs,
                                  const FixedString<t_str_size>& fstr) {
    outs << fstr.c_str();
    return outs;
  }

  // also convert to std::string
  operator std::string(void) const {
    return std::string{value, value + m_size - 1};
  }
};
};  // namespace impl

};  // namespace PERF_RECORDS_NAMESPACE_NAME
