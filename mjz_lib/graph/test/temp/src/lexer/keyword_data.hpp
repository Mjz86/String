
#ifndef MJZ_MCC_SRC_LEXER_keyword_datas_FILE_
#define MJZ_MCC_SRC_LEXER_keyword_datas_FILE_
#pragma once
#include "../mjz_lib.hpp"

namespace mcc::lexer_ns {

// MJZ_LEX_CONVS_STUFF_,MJZ_MCC_LEX_operator_family_index_

#include "keyword.cipp"

#define MJZ_MCC_LEX_OPF_CONV_(X, TXT) X,
enum class operator_family_index_e : uint64_t {
  MJZ_MCC_LEX_operator_family_index_
};

#undef MJZ_MCC_LEX_OPF_CONV_

MJZ_CX_FN auto operator+(operator_family_index_e lhs) noexcept {
  return std::to_underlying(lhs);
}
#define MJZ_MCC_LEX_OPF_CONV_(X, TXT) X = 1ull << (+operator_family_index_e::X),

enum class operator_family_e : uint64_t {
  none = 0,
  MJZ_MCC_LEX_operator_family_index_ binary_both_associative =
          binary_right_associative |
      binary_left_associative,
  prefix_like = prefix | exprstmt,
  hl_prefix = high_prefix | low_prefix,
  hl_postfix = low_postfix | high_postfix,
  internal_flags = densified,
};

#undef MJZ_MCC_LEX_OPF_CONV_

MJZ_ENUM_MATH_FOR(operator_family_e);

// c == '`' is reserved for code output
constexpr static inline auto is_valid_char_fn = [](char c) noexcept -> bool {
  return (' ' < c && c <= '~' && !(c == '`' || c == '\'' || c == '\"')) ||
         127 < uint8_t(c);
};
constexpr static inline auto is_numeric_char_fn = [](char c) noexcept {
  return '0' <= c && c <= '9';
};
constexpr static inline auto is_hex_char_fn = [](char c) noexcept {
  return ('0' <= c && c <= '9') || ('A' <= c && c <= 'F') ||
         ('a' <= c && c <= 'f');
};
constexpr static inline auto is_oct_char_fn = [](char c) noexcept {
  return '0' <= c && c <= '7';
};
constexpr static inline auto is_bin_char_fn = [](char c) noexcept {
  return '0' == c || c == '1';
};

constexpr static inline auto is_newline_char_fn = [](char x) noexcept -> bool {
  return x == '\n';
};

constexpr static inline auto is_little_space_fn = [](char x) noexcept -> bool {
  return x == ' ' || x == '\t' || x == '\r' || x == '\a' || x == '\b' ||
         x == '\f' || x == '\v';
};

constexpr static inline auto is_double_quote_fn = [](char x) noexcept -> bool {
  return x == '\"';
};
constexpr static inline auto is_seperator_fn = [](char x) noexcept -> bool {
  return x == '\'';
};

constexpr static inline auto is_logical_seperator_fn =
    [](char x) noexcept -> bool { return is_seperator_fn(x) || x == '.'; };
constexpr static inline auto is_single_quote_fn = [](char x) noexcept -> bool {
  return x == '\'';
};
constexpr static inline auto is_quote_fn = [](char x) noexcept -> bool {
  return is_double_quote_fn(x) || is_single_quote_fn(x);
};

constexpr static inline view_t mathy_chars_v =
    "!#$%&()*+,-./:;<=>?@[\\]^{|}~"_view;
// 0 is null , i is less than 32
constexpr static inline auto mathy_char_index_fn =
    [](char c) noexcept -> uint8_t {
  uintlen_t i = mathy_chars_v.find(c);
  i = i == view_t::nops ? 0 : i + 1;
  return uint8_t(i);
};
// TODO: can be optimized using a 256 byte bit field vector
constexpr static inline auto is_mathy_char_fn = [](char c) noexcept {
  return mathy_chars_v.find(c) != view_t::nops;
};

constexpr static inline auto is_valid_not_mathy = [](char c) noexcept -> bool {
  return !is_mathy_char_fn(c) && is_valid_char_fn(c);
};

constexpr static inline auto is_valid_not_mathy_in_numeric =
    [](char c) noexcept -> bool {
  return (!is_mathy_char_fn(c) && is_valid_char_fn(c)) || is_single_quote_fn(c);
};

constexpr static inline auto is_non_numeric_char_fn = [](char c) noexcept {
  return is_valid_not_mathy(c) && !is_numeric_char_fn(c);
};

constexpr static inline auto is_space_fn = [](char c) noexcept -> bool {
  return is_newline_char_fn(c) || is_little_space_fn(c);
};

constexpr static inline auto is_view_fnfn = [](auto filter_fn) noexcept {
  return [filter_fn](const auto &key) noexcept -> bool {
    return std::ranges::find_if_not(key, filter_fn) == key.end() && key.size();
  };
};

constexpr static inline auto is_opt_fnfn = [](auto filter_fn) noexcept {
  return [filter_fn](std::optional<char> c) noexcept -> bool {
    return c && filter_fn(*c);
  };
};

constexpr static inline auto isnt_opt_fnfn = [](auto filter_fn) noexcept {
  return [filter_fn](std::optional<char> c) noexcept -> bool {
    return c && !filter_fn(*c);
  };
};

constexpr static inline auto is_mathy_view_fn = is_view_fnfn(is_mathy_char_fn);

constexpr static inline auto compare_keyops_fn =
    [](std::span<const char> lhs_,
       std::span<const char> rhs_) noexcept -> bool {
  std::string_view lhs(lhs_.data(), lhs_.size());
  std::string_view rhs(rhs_.data(), rhs_.size());
  auto f0 = [](std::string_view v) noexcept {
    return is_view_fnfn(is_valid_char_fn)(v) &&
           std::string_view::npos != v.find("__");
  };
  auto f = is_view_fnfn(is_valid_not_mathy);
  auto comp =
      std::array{-!lhs.size() <=> -!rhs.size(), +f0(lhs) <=> +f0(rhs),
                 +f(lhs) <=> +f(rhs), lhs.size() <=> rhs.size(), lhs <=> rhs};
  for (std::strong_ordering o : comp) {
    if (o == 0)
      continue;
    return o < 0;
  }
  return false;
};

}; // namespace mcc::lexer_ns

// #undef MJZ_LEX_CONVS_STUFF_
// #undef MJZ_MCC_LEX_operator_family_index_
#endif // MJZ_MCC_SRC_LEXER_keyword_datas_FILE_