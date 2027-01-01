
#ifndef MJZ_MCC_SRC_LEXER_keyword_defs_FILE_
#define MJZ_MCC_SRC_LEXER_keyword_defs_FILE_
#pragma once
#include "keyword_data.hpp"

namespace mcc::lexer_ns {

#define MJZ_MCC_LEX_conv_to_(X, Y, P, D) X,
enum class keyword_e : uint32_t { MJZ_LEX_CONVS_STUFF_ keyword_max_impl_ };

#undef MJZ_MCC_LEX_conv_to_

MJZ_CX_FN auto operator+(keyword_e lhs) noexcept {
  return std::to_underlying(lhs);
}

#define MJZ_MCC_LEX_conv_to_(X, Y, P, D) Y "\0"
constexpr inline auto txt_keywords_v = sview_t{MJZ_LEX_CONVS_STUFF_};

#undef MJZ_MCC_LEX_conv_to_

#undef MJZ_MCC_LEX_conv_to_

// TODO: can be optimized using a finite state machine, or a perfect  hash
// function
MJZ_CX_FN size_t opword_finder_impl_(view_t view) noexcept {
  auto val = txt_keywords_v.find(view);
  val = val == view_t::npos ? 0 : val;
  return val;
}

#define MJZ_MCC_LEX_conv_to_(X, Y, P, D) X = opword_finder_impl_(Y "\0"),
enum class opword_e : size_t { MJZ_LEX_CONVS_STUFF_ };
#undef MJZ_MCC_LEX_conv_to_

MJZ_CX_FN auto operator+(opword_e lhs) noexcept {
  return std::to_underlying(lhs);
}
#define MJZ_MCC_LEX_conv_to_(X, Y, P, D)                                       \
  txt_keywords_v.make_subview(+opword_e::X, (sizeof(Y) - 1)),
constexpr inline auto array_keywords_v = std::array{MJZ_LEX_CONVS_STUFF_};

#undef MJZ_MCC_LEX_conv_to_

#define MJZ_MCC_LEX_conv_to_(X, Y, P, D)                                       \
  case keyword_e::X:                                                           \
    return opword_e::X;

MJZ_CX_FN opword_e keyword_to_op(keyword_e val) noexcept {
  switch (val) {
  default:
    MJZ_FALLTHROUGH;
    MJZ_LEX_CONVS_STUFF_
  };
  MJZ_UNREACHABLE();
}

#undef MJZ_MCC_LEX_conv_to_

#define MJZ_MCC_LEX_conv_to_(X, Y, P, D)                                       \
  case opword_e::X:                                                            \
    return keyword_e::X;

MJZ_CX_FN keyword_e opword_to_key(opword_e val) noexcept {
  switch (val) {
  default:
    MJZ_FALLTHROUGH;
    MJZ_LEX_CONVS_STUFF_
  };
  MJZ_UNREACHABLE();
}

#undef MJZ_MCC_LEX_conv_to_

#define MJZ_MCC_LEX_OPF_CONV_(X, TXT) pair_t(operator_family_e::X, TXT##_view),

constexpr inline auto operator_table_family_v =
    std::array{MJZ_MCC_LEX_operator_family_index_};

#undef MJZ_MCC_LEX_OPF_CONV_

constexpr inline auto operator_family_table_fn_ =
    [](operator_family_e prev, view_t op) noexcept -> operator_family_e {
  if (operator_family_e::none == prev)
    return prev;
  for (auto &[family, view] : operator_table_family_v) {
    if (view.contains(op)) {
      prev |= family;
    }
  }
  return prev;
};

#define MJZ_MCC_LEX_conv_to_(NAME_, TXT, operator_family_, DES_)               \
  operator_family_table_fn_(operator_family_e(operator_family_),               \
                            view_t(" " TXT " ")),

constexpr inline auto operator_family_table_v =
    std::array{MJZ_LEX_CONVS_STUFF_};

#undef MJZ_MCC_LEX_conv_to_

#define MJZ_MCC_LEX_OPF_CONV_(X, TXT) view_t(#X),

constexpr inline auto operator_table_family_names_v =
    std::array{MJZ_MCC_LEX_operator_family_index_};

#undef MJZ_MCC_LEX_OPF_CONV_

#define MJZ_MCC_LEX_OPF_CONV_(X, TXT) view_t(#TXT),

constexpr inline auto operator_table_family_txts_v =
    std::array{MJZ_MCC_LEX_operator_family_index_};

#undef MJZ_MCC_LEX_OPF_CONV_

}; // namespace mcc::lexer_ns

// #undef MJZ_LEX_CONVS_STUFF_
// #undef MJZ_MCC_LEX_operator_family_index_
#endif // MJZ_MCC_SRC_LEXER_keyword_defs_FILE_