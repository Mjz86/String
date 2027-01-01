
#ifndef MJZ_MCC_SRC_LEXER_keywords_FILE_
#define MJZ_MCC_SRC_LEXER_keywords_FILE_
#include "keyword_def.hpp"

namespace mcc::lexer_ns {

MJZ_CX_FN keyword_e keyword_finder_impl_(view_t view) noexcept {
  return opword_to_key(opword_e(opword_finder_impl_(view)));
}
MJZ_CX_FN keyword_e keyword_vs_identifier_finder(view_t view) noexcept {
  auto val = keyword_finder_impl_(view);
  if (array_keywords_v[size_t(val)] != view) {
    return keyword_e::identifier_token;
  }
  return val;
}
template <str_litteral_t L> MJZ_CX_FN size_t operator""_op() noexcept {
  constexpr uint64_t hash = keyword_finder(operator_view<L, version_v>());
  return hash;
}

MJZ_CX_FN keyword_e get_keyword(view_t view) noexcept {
  return keyword_vs_identifier_finder(view);
}

MJZ_CX_FN sview_t get_keyword_txt(keyword_e val) noexcept {
  sview_t ret = "";
  ret.unsafe_handle() = array_keywords_v[size_t(+val)].unsafe_handle();
  return ret;
}

static_assert(keyword_to_op(get_keyword(" "_view)) == opword_e::space_token);

constexpr static auto inline starts_with_keyword_table =
    make_static_range([]() noexcept {
      std::vector<char> s{};
      s.push_back('\0');
      auto r = array_keywords_v | std::views::reverse |
               std::views::transform([](view_t v) noexcept {
                 return std::array{std::span<const char>(v),
                                   std::span<const char>("")} |
                        std::views::join;
               }) |
               std::views::join;
      for (char c : r) {
        s.push_back(c);
      }
      s.push_back('\0');
      return s;
    });
// TODO: can be optimized using a finite state machine
MJZ_CX_FN static pair_t<keyword_e, uintlen_t>
starts_with_operator_old(view_t view) noexcept {
  uintlen_t needle_len{view.size()};
  if (!needle_len)
    return {};
  asserts(asserts.assume_rn, is_mathy_view_fn(view));

  uintlen_t sz{};
  const char *hay_stack{starts_with_keyword_table.data()};
  uintlen_t hay_len{starts_with_keyword_table.size()};
  const char *needle{view.data()};

  const auto search_end = hay_stack + hay_len;
  const auto needle_end = needle + needle_len;
  for (auto canidate = hay_stack;; ++canidate) {
    canidate = byte_traits_t<version_v>::pv_find(
        canidate, uintlen_t(search_end - canidate), *needle);
    if (!canidate) {
      return {};
    }
    if (canidate[-1]) {
      canidate++;
      continue;
    }
    const char *rhs = canidate;
    const char *lhs = needle;
    for (sz = 0; lhs != needle_end; ++rhs, ++lhs, ++sz) {
      if (*rhs == *lhs)
        continue;
      break;
    }
    if (!*rhs)
      break;
    canidate = rhs;
  }
  if (!sz)
    return {};
  return {keyword_finder_impl_(view(0, sz)), sz};
}

MJZ_CX_FN static pair_t<keyword_e, uintlen_t>
mathy_operator_exact(view_t view) noexcept {
  uintlen_t needle_len{view.size()};
  if (!needle_len)
    return {};
  asserts(asserts.assume_rn, is_mathy_view_fn(view));
  if (!needle_len)
    return {};
  return {keyword_finder_impl_(view), needle_len};
}

MJZ_CX_FN uint16_t max_mathy_identity_impl(view_t &view) noexcept {
  uint16_t ret{};
  uintlen_t i{};
  for (char c : view) {
    uint16_t p = mathy_char_index_fn(c);
    if (i == 15 || !p)
      break;
    ret |= uint16_t(p << i);
    i += 5;
  }
  ret |= uint16_t(uint16_t(1) << i);
  view = view(i);
  return ret;
}

MJZ_CX_FN uint16_t max_mathy_identity(view_t view) noexcept {
  return max_mathy_identity_impl(view);
}
MJZ_CX_FN bool compat_len_impl(uint16_t iden, uint16_t mix) noexcept {
  uint16_t mix_mask =
      uint16_t(uint32_t(uint16_t(-1)) >> (std::countl_zero(mix) + 1));
  uint16_t mask =
      uint16_t(uint32_t(uint16_t(-1)) >> (std::countl_zero(iden) + 1));
  uint16_t equal = ~(iden ^ mix);
  bool good = (equal & mask) == mask;
  good &= (mask & mix_mask) == mask;
  return good;
}

#define MJZ_MCC_LEX_conv_to_(NAME_, TXT, operator_family_, DES_)               \
  max_mathy_identity(TXT),

constexpr static inline auto starts_with_operator_iden_array_v =
    std::array{MJZ_LEX_CONVS_STUFF_ops};

#undef MJZ_MCC_LEX_conv_to_

#define MJZ_MCC_LEX_conv_to_(NAME_, TXT, operator_family_, DES_)               \
  mathy_operator_exact(TXT),
constexpr auto starts_with_operator_ret_array_v =
    std::array{MJZ_LEX_CONVS_STUFF_ops};
#undef MJZ_MCC_LEX_conv_to_

MJZ_CX_FN static pair_t<keyword_e, uintlen_t>
starts_with_operator(view_t view) noexcept {
  if (!view.size())
    return {};
  asserts(asserts.assume_rn, is_mathy_view_fn(view));
  uint16_t mix = max_mathy_identity(view);
  uintlen_t i = starts_with_operator_iden_array_v.size();
  for (uint16_t iden :
       starts_with_operator_iden_array_v | std::views::reverse) {
    --i;
    if (compat_len_impl(iden, mix))
      return starts_with_operator_ret_array_v[i];
  }
  return {};
}

MJZ_CX_FN static auto seperate_family(operator_family_e fs) noexcept {
  return std::views::iota(size_t(), size_t(std::bit_width(+fs))) |
         std::views::transform(
             [](size_t i) noexcept { return operator_family_e(1ull << (i)); }) |
         std::views::filter(
             [fs](operator_family_e f) noexcept { return (f & fs) == f; });
}

MJZ_CX_FN static auto seperate_family_index(operator_family_e fs) noexcept {
  return seperate_family(fs) |
         std::views::transform([](operator_family_e i) noexcept {
           return operator_family_index_e((std::bit_width(+i)) - 1);
         });
}

constexpr inline auto print_family_fn =
    [](operator_family_index_e fs) noexcept -> view_t {
  return operator_table_family_names_v[size_t(+fs)];
};

MJZ_CX_FN static auto view_families(operator_family_e fs) noexcept {
  return seperate_family_index(fs) | std::views::transform(print_family_fn);
}

MJZ_CX_FN static str_t format_families(operator_family_e fs,
                                       bool verbose) noexcept {
  fs &= ~operator_family_e::internal_flags;
  str_t str{};
  asserts(asserts.assume_rn,
          str.assign_data_with_range(
              view_families(fs) |
              std::views::transform([&](view_t view) noexcept {
                return std::array<view_t, 3>{
                           (!verbose) ? ""_view : "operator_family_e::"_view,
                           view, "|"_view} |
                       std::views::join;
              }) |
              std::views::join));
  (void)str.pop_back();
  return str;
}

MJZ_CX_FN static operator_family_e key_to_families(keyword_e k) noexcept {
  return operator_family_table_v[size_t(+k)];
}

constexpr inline auto is_valid_utf8_fn = [](view_t sv) noexcept -> bool {
  const char *bytes = sv.data();
  uintlen_t len = sv.size();

  for (;;) {
    uint32_t txt{};
    if (3 < len) {
      txt = cpy_bitcast<uint32_t>(bytes);
    } else {
      std::array<char, 4> bf{};
      switch (len) {
      case 3:
        bf[2] = bytes[2];
        MJZ_FALLTHROUGH;
      case 2:
        bf[1] = bytes[1];
        MJZ_FALLTHROUGH;
      case 1:
        bf[0] = bytes[0];
        break;
      case 0:
        return true;
      };
      txt = std::bit_cast<uint32_t>(bf);
    }

    const auto [ch0, ch1, ch2, ch3] =
        std::bit_cast<std::array<uint8_t, 4>>(txt);
    constexpr uint32_t mask_low_bits = 0x3F3F3F3F;
    const auto [ch0p, ch1p, ch2p, ch3p] =
        std::bit_cast<std::array<uint8_t, 4>>(txt & mask_low_bits);
    uint32_t raw_ch = (uint32_t(ch0) << 18) | (uint32_t(ch1p) << 12) |
                      (uint32_t(ch2p) << 6) | uint32_t(ch3p);
    const int cnt = std::countl_one(ch0);
    const bool count_to_1 = !!((cnt - 1) & 4);
    const int cnt0 = branchless_teranary(count_to_1, 1, cnt);
    uint32_t ch = (0x3FFFFFF & (raw_ch << cnt0)) >> ((24 - 5 * cnt0) & 31);
    const int bw = int(std::bit_width(ch));
    bool bad = cnt == 1 || 4 < cnt;
    bad |= operator_and(ch >= 0xd800, ch <= 0xdfff);
    bad |= ch > 0x10FFFF;
    const int bcmx = 5 * cnt0 + 1 + (cnt0 == 1);
    const int bcmn = 5 * (cnt0 - 1) + 1 + ((cnt0 - 1) == 1);
    bad |= !(bw <= bcmx && bcmn < bw);
    bad |= ((((ch1 ^ 128ull) & uint64_t(-int64_t(1 < cnt0))) |
             ((ch2 ^ 128ull) & uint64_t(-int64_t(2 < cnt0))) |
             ((ch3 ^ 128ull) & uint64_t(-int64_t(3 < cnt0)))) &
            192ull);
    bytes += cnt0;
    len -= size_t(cnt0);
    if (bad)
      return false;
  };
  return false;
};

constexpr inline auto range_of_family_keys_fn =
    [](operator_family_index_e index) noexcept -> auto{
  return operator_table_family_txts_v[+index] | std::views::split(" "_view) |
         std::views::transform([](auto view) noexcept {
           return get_keyword(
               dview_t{&*std::ranges::begin(view), std::ranges::size(view)});
         });
};
constexpr inline auto close_range_v = make_static_range([]() noexcept {
  return range_of_family_keys_fn(operator_family_index_e::closing);
});
constexpr inline auto open_range_v = make_static_range([]() noexcept {
  return range_of_family_keys_fn(operator_family_index_e::opening);
});

static_assert(close_range_v.size() == open_range_v.size());

constexpr inline auto closing_to_index_fn =
    [](keyword_e key) noexcept -> std::optional<uintlen_t> {
  uintlen_t i{};
  for (keyword_e elem : close_range_v) {
    if (key == elem) {
      return i;
    }
    i++;
  };
  return {};
};
constexpr inline auto opening_to_index_fn =
    [](keyword_e key) noexcept -> std::optional<uintlen_t> {
  uintlen_t i{};
  for (keyword_e elem : open_range_v) {
    if (key == elem) {
      return i;
    }
    i++;
  };
  return {};
};

constexpr inline auto closing_to_opening_fn =
    [](keyword_e key) noexcept -> keyword_e {
  if (auto opt = closing_to_index_fn(key))
    return open_range_v[*opt];
  return {};
};
constexpr inline auto opening_to_closing_fn =
    [](keyword_e key) noexcept -> keyword_e {
  if (auto opt = opening_to_index_fn(key))
    return close_range_v[*opt];
  return {};
};

}; // namespace mcc::lexer_ns

// #undef MJZ_LEX_CONVS_STUFF_
// #undef MJZ_MCC_LEX_operator_family_index_
#endif // MJZ_MCC_SRC_LEXER_keywords_FILE_
