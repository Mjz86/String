/*MIT License

Copyright (c) 2025 Mjz86

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
*/
#include "../maths.hpp"
#include "../mjz_uintconv.hpp"
#include "base.hpp"
#ifndef MJZ_BYTE_STRING_traits_LIB_HPP_FILE_
#define MJZ_BYTE_STRING_traits_LIB_HPP_FILE_
MJZ_EXPORT namespace mjz::bstr_ns {
  enum class floating_format_e : uint8_t {
    scientific = 0b001,
    fixed = 0b010,
    hex = 0b100,
    general = fixed | scientific,
  };
  template <version_t version_v>
  struct byte_traits_t : parse_math_helper_t_<version_v> {
    using parse_math_helper_t_<version_v>::divide_modulo;
    using parse_math_helper_t_<version_v>::signed_divide_modulo;
    using enum floating_format_e;

    MJZ_MCONSTANT(auto)
    npos{std::min((uintlen_t(-1) >> 8) + 1, std_view_max_size)};

    MJZ_CX_ND_FN static intlen_t pv_compare(const char *rhs, const char *lhs,
                                            uintlen_t len) noexcept {

      MJZ_IFN_CONSTEVAL { return std::memcmp(rhs, lhs, len); }
      for (; 0 < len; --len, ++rhs, ++lhs) {
        if (*rhs != *lhs) {
          return *rhs < *lhs ? -1 : +1;
        }
      }
      return 0;
    }
    MJZ_CX_ND_FN static uintlen_t pv_strlen(const char *begin) noexcept {
      if (!begin)
        return 0;
      MJZ_IFN_CONSTEVAL { return std::strlen(begin); }
      uintlen_t len = 0;
      while (*begin != '\0') {
        ++len;
        ++begin;
      }

      return len;
    }

    MJZ_CX_ND_FN static const char *pv_find(const char *begin, uintlen_t len,
                                            char c) noexcept {
      MJZ_IFN_CONSTEVAL {
        return reinterpret_cast<const char *>(std::memchr(begin, c, len));
      }
      for (; 0 < len; --len, ++begin) {
        if (*begin == c) {
          return begin;
        }
      }

      return nullptr;
    }
    MJZ_CX_ND_FN static uintlen_t u_diff(const char *rhs,
                                         const char *lhs) noexcept {
      return static_cast<uintlen_t>(rhs - lhs);
    }

    MJZ_CX_ND_FN static bool equal(const char *lhs, uintlen_t lhs_len,
                                   const char *rhs,
                                   uintlen_t rhs_len) noexcept {
      return lhs_len == rhs_len && pv_compare(lhs, rhs, lhs_len) == 0;
    }

    MJZ_CX_ND_FN static intlen_t compare(const char *lhs, uintlen_t lhs_len,
                                         const char *rhs,
                                         uintlen_t rhs_len) noexcept {
      intlen_t ret = pv_compare(lhs, rhs, std::min(lhs_len, rhs_len));

      if (ret != 0) {
        return ret;
      }
      if (lhs_len < rhs_len) {
        return -1;
      }
      if (lhs_len > rhs_len) {
        return 1;
      }
      return 0;
    }

    MJZ_CX_ND_FN static uintlen_t find(const char *hay_stack, uintlen_t hay_len,
                                       uintlen_t offset, const char *needle,
                                       uintlen_t needle_len) noexcept {
      if (needle_len > hay_len || offset > hay_len - needle_len) {
        return npos;
      }

      if (needle_len == 0) {
        return offset;
      }

      const auto search_end = hay_stack + (hay_len - needle_len) + 1;
      for (auto canidate = hay_stack + offset;; ++canidate) {
        canidate = pv_find(canidate, u_diff(search_end, canidate), *needle);
        if (!canidate) {
          return npos;
        }
        if (pv_compare(canidate, needle, needle_len) == 0) {
          return u_diff(canidate, hay_stack);
        }
      }
    }

    MJZ_CX_ND_FN static uintlen_t find_ch(const char *hay_stack,
                                          uintlen_t hay_len, uintlen_t offset,
                                          char c) noexcept {
      if (offset < hay_len) {
        const auto where = pv_find(hay_stack + offset, hay_len - offset, c);
        if (where) {
          return u_diff(where, hay_stack);
        }
      }

      return npos;
    }

    MJZ_CX_ND_FN static uintlen_t rfind(const char *hay_stack,
                                        uintlen_t hay_len, uintlen_t offset,
                                        const char *needle,
                                        uintlen_t needle_len) noexcept {
      if (needle_len == 0) {
        return std::min(offset, hay_len);
      }

      if (hay_len < needle_len) {
        return npos;
      }
      const char *canidate = hay_stack + std::min(offset, hay_len - needle_len);
      auto mached = [&]() noexcept {
        return *canidate == *needle &&
               pv_compare(canidate, needle, needle_len) == 0;
      };
      for (; canidate != hay_stack; --canidate) {
        if (!mached()) {
          continue;
        }
        return u_diff(canidate, hay_stack);
      }
      return mached() ? 0 : npos;
    }

    MJZ_CX_ND_FN static uintlen_t rfind_ch(const char *hay_stack,
                                           uintlen_t hay_len, uintlen_t offset,
                                           const char Ch) noexcept {
      if (hay_len == 0) {
        return npos;
      }
      auto canidate = hay_stack + std::min(offset, hay_len - 1);
      for (; canidate != hay_stack; --canidate) {
        if (*canidate != Ch) {
          continue;
        }
        return u_diff(canidate, hay_stack);
      }

      return *canidate == Ch ? 0 : npos; // no match
    }

    MJZ_CX_ND_FN static uintlen_t
    find_first_of(const char *hay_stack, uintlen_t hay_len, uintlen_t offset,
                  const char *needle, uintlen_t needle_len) noexcept {
      if (needle_len == 0 || offset >= hay_len) {
        return npos;
      }
      const auto hey_end = hay_stack + hay_len;
      for (auto canidate = hay_stack + offset; canidate < hey_end; ++canidate) {
        if (!pv_find(needle, needle_len, *canidate)) {
          continue;
        }
        return u_diff(canidate, hay_stack);
      }

      return npos;
    }

    MJZ_CX_ND_FN static uintlen_t
    find_last_of(const char *hay_stack, uintlen_t hay_len, uintlen_t offset,
                 const char *needle, uintlen_t needle_len) noexcept {
      if (needle_len == 0 || hay_len == 0) {
        return npos;
      }
      auto canidate = hay_stack + std::min(offset, hay_len - 1);
      for (; canidate != hay_stack; --canidate) {
        if (!pv_find(needle, needle_len, *canidate)) {
          continue;
        }
        return u_diff(canidate, hay_stack);
      }
      return pv_find(needle, needle_len, *canidate) ? 0 : npos;
    }

    MJZ_CX_ND_FN static uintlen_t
    find_first_not_of(const char *hay_stack, uintlen_t hay_len,
                      uintlen_t offset, const char *needle,
                      uintlen_t needle_len) noexcept {
      if (offset >= hay_len) {
        return npos;
      }
      const auto hey_end = hay_stack + hay_len;
      for (auto canidate = hay_stack + offset; canidate < hey_end; ++canidate) {
        if (pv_find(needle, needle_len, *canidate)) {
          continue;
        }
        return u_diff(canidate, hay_stack);
      }
      return npos;
    }

    MJZ_CX_ND_FN static uintlen_t find_not_ch(const char *hay_stack,
                                              uintlen_t hay_len,
                                              uintlen_t offset,
                                              const char Ch) noexcept {
      if (offset >= hay_len) {
        return npos;
      }
      const auto hey_end = hay_stack + hay_len;
      for (auto canidate = hay_stack + offset; canidate < hey_end; ++canidate) {
        if (*canidate == Ch) {
          continue;
        }
        return u_diff(canidate, hay_stack);
      }

      return npos;
    }

    MJZ_CX_ND_FN static uintlen_t
    find_last_not_of(const char *hay_stack, uintlen_t hay_len, uintlen_t offset,
                     const char *needle, uintlen_t needle_len) noexcept {
      if (hay_len == 0) {
        return npos;
      }
      auto canidate = hay_stack + std::min(offset, hay_len - 1);
      for (; canidate != hay_stack; --canidate) {
        if (pv_find(needle, needle_len, *canidate)) {
          continue;
        }
        return u_diff(canidate, hay_stack);
      }

      return pv_find(needle, needle_len, *canidate) ? npos : 0; // no match
    }

    MJZ_CX_ND_FN static uintlen_t rfind_not_ch(const char *hay_stack,
                                               uintlen_t hay_len,
                                               uintlen_t offset,
                                               char c) noexcept {
      if (hay_len == 0) {
        return npos;
      }
      auto canidate = hay_stack + std::min(offset, hay_len - 1);
      for (; canidate != hay_stack; --canidate) {
        if (*canidate == c) {
          continue;
        }
        return u_diff(canidate, hay_stack);
      }

      return *canidate == c ? npos : 0;
    }
    MJZ_CX_ND_FN static bool starts_with(const char *lhs, uintlen_t lhs_len,
                                         const char *rhs,
                                         uintlen_t rhs_len) noexcept {
      if (lhs_len < rhs_len) {
        return false;
      }
      return pv_compare(lhs, rhs, rhs_len) == 0;
    }
    MJZ_CX_ND_FN static bool starts_with(const char *lhs, uintlen_t lhs_len,
                                         char rhs) noexcept {
      if (lhs_len < 1) {
        return false;
      }
      return *lhs == rhs;
    }

    MJZ_CX_ND_FN static bool ends_with(const char *lhs, uintlen_t lhs_len,
                                       const char *rhs,
                                       uintlen_t rhs_len) noexcept {
      if (lhs_len < rhs_len) {
        return false;
      }
      return pv_compare(lhs + (lhs_len - rhs_len), rhs, rhs_len) == 0;
    }
    MJZ_CX_ND_FN static bool ends_with(const char *lhs, uintlen_t lhs_len,
                                       char rhs) noexcept {
      if (lhs_len < 1) {
        return false;
      }
      return lhs[lhs_len - 1] == rhs;
    }
    MJZ_CX_ND_FN static bool contains(const char *lhs, uintlen_t lhs_len,
                                      const char *rhs,
                                      uintlen_t rhs_len) noexcept {
      return find(lhs, lhs_len, 0, rhs, rhs_len) != npos;
    }
    MJZ_CX_ND_FN static bool contains(const char *lhs, uintlen_t lhs_len,
                                      char rhs) noexcept {
      return find_ch(lhs, lhs_len, 0, rhs) != npos;
    }

    MJZ_CX_ND_FN static uint8_t ascii_to_num_impl_(char c) noexcept {
      if (c >= '0' && c <= '9') {
        return (uint8_t)(c - '0');
      }
      if (c >= 'A' && c <= 'Z') {
        return (uint8_t)(c - 'A' + 10);
      }
      if (c >= 'a' && c <= 'z') {
        return (uint8_t)(c - 'a' + 10);
      }
      return uint8_t(-1);
    }

    static constexpr inline const std::array<uint8_t, 256>
        ascii_to_num_impl_table_ = []() {
          std::array<uint8_t, 256> ret{};
          for (uintlen_t i{}; i < 256; i++) {
            ret[i] = ascii_to_num_impl_(char(uint8_t(i)));
          }
          return ret;
        }();

    MJZ_CX_ND_FN static std::optional<uint8_t> ascii_to_num(char c) noexcept {
      const uint8_t u = ascii_to_num_impl_table_[uint8_t(c)];
      return uint8_t(~u) ? std::optional<uint8_t>(u)
                         : std::optional<uint8_t>(std::nullopt);
    }

  private:
    MJZ_MCONSTANT(auto)
    alphabett_table_lower = "0123456789abcdefghijklmnopqrstuvwxyz";
    MJZ_MCONSTANT(auto)
    alphabett_table_upper = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ";
    template <std::integral T>
    MJZ_CX_FN static uint8_t max_len_of_integral(uint8_t raidex) noexcept {
      std::numeric_limits<T> limits{};
      auto v = limits.max();
      uint8_t len{};
      while (v) {
        v /= T(raidex);
        len++;
      }
      return len;
    }

  public:
    MJZ_CX_ND_FN static std::optional<char>
    num_to_ascii(uint8_t i, bool is_upper) noexcept {
      if (i < 37) {
        return (is_upper ? alphabett_table_upper : alphabett_table_lower)[i];
      }
      return std::nullopt;
    }

    template <typename UT>
    static constexpr const auto max_len_of_integral_table_ = []() {
      std::array<uint8_t, 37> ret{};
      for (uintlen_t i{2}; i < 37; i++) {
        ret[i] = uint8_t(max_len_of_integral<UT>(uint8_t(i)));
      }
      return ret;
    }();

    template <typename UT>
    static constexpr const std::array<UT, 37> max_pre_max_v_table_ = []() {
      std::array<UT, 37> ret{};
      constexpr UT max_v = UT(-1);
      for (uintlen_t i{2}; i < 37; i++) {
        ret[i] = UT(divide_modulo(max_v, UT(i)).first);
      }
      return ret;
    }();

    template <typename UT>
    static constexpr const auto floor5_table_ = []() {
      std::array<UT, max_len_of_integral_table_<UT>[10]> ret {};
      for (uintlen_t i{}; i < ret.size(); i++) {
        ret[i] = details_ns::floor10_table[i] >> i;
      }
      return ret;
    }();

    template <std::integral T>
    requires(!std::same_as<T, bool>) MJZ_CX_ND_FN
        static std::optional<T> to_integral_pv(const char *ptr, uintlen_t len,
                                               uint8_t raidex) noexcept {
      if (36 < raidex || !ptr || !len || !raidex)
        return std::nullopt;
      using UT = std::make_unsigned_t<T>;
      constexpr UT sign_bit = std::same_as<T, UT> ? UT(0) : UT(~(UT(-1) >> 1));

      bool is_neg{};

      if (*ptr == '-' || *ptr == '+') {
        is_neg = *ptr == '-';
        ptr++;
        len--;
        if (!len)
          return std::nullopt;
      }
      while (len && *ptr == '0') {
        ptr++;
        len--;
      }
      if (!len)
        return T();
      if (is_neg && !std::is_signed_v<T>)
        return std::nullopt;
      UT var{};
      if (raidex == 10) {
        std::array<UT, max_len_of_integral_table_<UT>[10]> temp {};
        const auto temp0 = temp;
        if (temp.size() < len)
          return std::nullopt;
        for (uintlen_t i{}; i < len; i++) {
          temp[len - i - 1] = UT(uint8_t(uint8_t(ptr[i]) - uint8_t('0')));
        }
        const auto temp1 = temp;
        for (uintlen_t i{}; i < len; i++) {
          temp[i] *= floor5_table_<UT>[i];
        }
        const auto temp2 = temp;
        for (uintlen_t i{}; i < len; i++) {
          temp[i] <<= i;
        }
        for (uintlen_t i{}; i < len; i++) {
          UT prev = var;
          var += temp[i];
          if (var < prev) {
            return std::nullopt;
          }
        }
        for (uintlen_t i{}; i < len; i++) {
          temp[i] >>= i;
        }

        if (temp != temp2)
          return std::nullopt;
        // unsigned-overflow is totally valid
        for (uintlen_t i{}; i < len; i++) {
          const auto c = int8_t(temp1[i]);
          temp[i] = !(0 <= c && c < 10);
        }
        if (temp != temp0)
          return std::nullopt;

      } else if ((raidex & (raidex - 1)) == 0) {
        const auto shift_ = std::countr_zero(raidex);
        const auto mask = uint8_t(~(raidex - 1));
        if (sizeof(UT) * 8 < (len * uintlen_t(shift_))) {
          return std::nullopt;
        }
        for (uintlen_t i{}; i < len; i++) {
          auto digit = ascii_to_num(ptr[i]);
          if (!digit || (mask & *digit))
            return std::nullopt;
          var <<= shift_;
          var |= UT(*digit);
        }

      } else {
        const UT pre_max_v = max_pre_max_v_table_<UT>[raidex];
        // too expensive the loop handles it anyway
        if (max_len_of_integral_table_<UT>[raidex] < len)
          return std::nullopt;
        for (uintlen_t i{}; i < len; i++) {
          auto digit = ascii_to_num(ptr[i]);
          if (!digit || raidex <= *digit)
            return std::nullopt;
          if (pre_max_v < var) {
            return std::nullopt;
          }
          var *= UT(raidex);
          var += UT(*digit);
        }
      }
      if (!is_neg || !var) {
        if (sign_bit & var) {
          return std::nullopt;
        }
        return T(var);
      }
      if (sign_bit & (var - UT(1))) {
        return std::nullopt;
      }
      return T((~var) + UT(1));
    }

    MJZ_MCONSTANT(auto)
    defualt_is_point_fn = [](char ch,
                             MJZ_UNUSED uint8_t raidex) noexcept -> bool {
      return ch == '.' || ch == ',';
    };

    MJZ_MCONSTANT(auto)
    defualt_power_fn = [](char ch, uint8_t raidex) noexcept
        -> std::optional<
            pair_t<uintlen_t /*pow-exp*/, uint8_t /*pow-raidex*/>> {
      if (raidex < *ascii_to_num('E') && (ch == 'e' || ch == 'E')) {
        return pair_t<uintlen_t /*pow-exp*/, uint8_t /*pow-raidex*/>{
            uintlen_t(10), uint8_t(10)};
      }
      if (raidex < *ascii_to_num('P') && (ch == 'p' || ch == 'P')) {
        return pair_t<uintlen_t /*pow-exp*/, uint8_t /*pow-raidex*/>{
            uintlen_t(2), uint8_t(10)};
      }
      if (ch == '^') {
        return pair_t<uintlen_t /*pow-exp*/, uint8_t /*pow-raidex*/>{
            uintlen_t(raidex), raidex};
      }
      return std::nullopt;
    };
    template <std::floating_point T,
              callable_c<bool(char, uint8_t) noexcept> is_point_fn_t =
                  decltype(defualt_is_point_fn)>
    MJZ_CX_ND_FN static std::optional<T> to_real_floating_pv(
        const char *ptr, uintlen_t len, const uint8_t raidex_,
        is_point_fn_t &&is_point_fn = is_point_fn_t{}) noexcept {
      if (!(10 == raidex_ || raidex_ == 16) || !ptr || !len || !raidex_ ||
          is_point_fn('+', raidex_) || is_point_fn('-', raidex_))
        return std::nullopt;
      bool is_neg{};
      if (*ptr == '-' || *ptr == '+') {
        is_neg = *ptr == '-';
        ptr++;
        len--;
        if (!len)
          return std::nullopt;
      }
      bool had_some_numbers_first{};
      while (len && *ptr == '0') {
        ptr++;
        len--;
        had_some_numbers_first = true;
      }
      if (!len)
        return T(0);
      struct range_t {
        uintlen_t i{npos};
        uintlen_t len{};
      };
      range_t dummy{};
      range_t sientific_coeffient_section1{0, 0};
      range_t sientific_coeffient_section2{};
      range_t sientific_exponent{};
      bool neg_sientific_exponent{};
      uintlen_t exponent_base{raidex_};
      uint8_t exponent_raidex{raidex_};
      range_t *previous_section{&sientific_coeffient_section1};
      for (uintlen_t i{}; i < len; i++) {
        uint8_t raidex =
            &sientific_exponent == previous_section ? exponent_raidex : raidex_;
        if (auto ch = ascii_to_num(ptr[i]); ch && *ch < raidex) {
          if (defualt_power_fn(ptr[i], raidex) || is_point_fn(ptr[i], raidex))
            return std::nullopt; // ambiguous!
          previous_section->len++;
          continue;
        }
        MJZ_RAII_RELEASE { previous_section->i = 1 + i; };
        if (is_point_fn(ptr[i], raidex)) {
          if (&sientific_coeffient_section1 != previous_section ||
              defualt_power_fn(ptr[i], raidex))
            return std::nullopt;
          if (i + 1 == len) {
            previous_section = &dummy;
            continue;
          }
          previous_section = &sientific_coeffient_section2;
          continue;
        }
        if (auto pow = defualt_power_fn(ptr[i], raidex)) {
          if (&sientific_exponent == previous_section || i + 2 > len) {
            return std::nullopt;
          }
          previous_section = &sientific_exponent;
          exponent_base = std::get<0>(*pow);
          exponent_raidex = std::get<1>(*pow);
          continue;
        }
        if (ptr[i] == '+' || ptr[i] == '-') {
          if (i + 2 > len || previous_section != &sientific_exponent ||
              !defualt_power_fn(ptr[i - 1], raidex))
            return std::nullopt;
          neg_sientific_exponent = ptr[i] == '-';
          continue;
        }
        return std::nullopt;
      }
      using mjz_float_t = big_float_t<version_v>;

      auto get_sec1_val = [=](uint8_t raidex, const char *begin,
                              uintlen_t length) noexcept -> uint16_t {
        {
          uintlen_t i{};
          for (; i < length && begin[i] == '0'; i++)
            ;
          if (i == length && i) {
            return 0;
          }
          begin += i;
          length -= i;
          i = 0;
        }
        if (3 < length || !length) {
          return !length ? uint16_t(1000) : uint16_t(1001);
        }

        if (raidex == 16) {
          uint16_t buf_{};
          for (uintlen_t i{}; i < length; i++) {
            auto digit = ascii_to_num(begin[i]);
            buf_ <<= 4;
            buf_ |= *digit;
          }
          return buf_;
        }

        uint8_t buf_[4]{};
        for (uintlen_t i{}; i < length; i++) {
          buf_[length - i] = uint8_t(begin[i] & ~'0');
        }

        // mjz_assume_impl_(raidex == 10);
        uint64_t var{10 | (uint64_t(100) << 32)};
        var *= buf_[2] | (uint64_t(buf_[3]) << 16);
        var = (var >> 48) + uint16_t(var) + buf_[1];
        // mjz_assume_impl_(uint16_t(var) == var);
        return uint16_t(var);
      };
      auto get_sec2_val = [=](uint8_t raidex, const char *begin,
                              uintlen_t length) noexcept -> mjz_float_t {
        mjz_float_t var{};
        uintlen_t real_accuracy{18};
        uintlen_t i{};
        length = std::min(lookup_dbl_pow5_table_len_, length);
        for (; i < length && begin[i] == '0'; i++)
          ;
        ;
        if (raidex == 16) {
          for (; i < length; i++) {
            if (begin[i] == '0') {
              real_accuracy--;
              continue;
            }
            auto digit = ascii_to_num(begin[i]);
            mjz_float_t val_ = mjz_float_t::float_from_i(*digit);
            val_.m_exponent -= int64_t(i + 1) * 4;
            var = var + val_;
            if (!(real_accuracy--))
              break;
          }
          return var;
        }

        for (; i < length; i++) {
          if (begin[i] == '0') {
            real_accuracy--;
            continue;
          }
          auto digit = uint8_t(begin[i] & ~'0');
          mjz_float_t val_ =
              mjz_float_t::float_from_i(digit) *
              data_table_to_bf_impl_(*(lookup_dbl_pow5_table_ptr_ - (i + 1)));
          val_.m_exponent -= int64_t(i + 1);
          var = var + val_;
          if (!(real_accuracy--))
            break;
        }

        return var;
      };
      auto get_sec3_val = [=](uint8_t raidex, const char *begin,
                              uintlen_t length) noexcept -> mjz_float_t {
        mjz_float_t var{};
        uintlen_t real_accuracy{18};
        uintlen_t i{};
        for (; i < length && begin[i] == '0'; i++)
          ;
        ;
        begin += i;
        length -= i;
        i = 0;
        if (lookup_dbl_pow5_table_len_ <= length) {
          mjz_float_t val_{};
          val_.m_exponent = int64_t(uint32_t(-1));
          return val_;
        }
        if (raidex == 16) {
          for (; i < length; i++) {
            if (begin[i] == '0') {
              real_accuracy--;
              continue;
            }
            auto digit = ascii_to_num(begin[i]);
            mjz_float_t val_ = mjz_float_t::float_from_i(*digit);
            val_.m_exponent += int64_t(length - i - 1) * 4;
            var = var + val_;
            if (!(real_accuracy--))
              break;
          }
          return var;
        }
        for (; i < length; i++) {
          if (begin[i] == '0') {
            real_accuracy--;
            continue;
          }
          auto digit = uint8_t(begin[i] & ~'0');
          mjz_float_t val_ = mjz_float_t::float_from_i(digit) *
                             data_table_to_bf_impl_(*(
                                 lookup_dbl_pow5_table_ptr_ + length - i - 1));

          val_.m_exponent += int64_t(length - i - 1);
          var = var + val_;
          if (!(real_accuracy--))
            break;
        }

        return var;
      };
      int32_t exponent{};
      if (&sientific_exponent == previous_section) {
        int32_t v =
            int32_t(get_sec1_val(exponent_raidex, ptr + sientific_exponent.i,
                                 sientific_exponent.len));
        if (1000 == v) {
          return std::nullopt;
        }
        if (1001 == v) {
          if (neg_sientific_exponent) {
            T z{};
            return is_neg ? -z : z;
          }
          return std::nullopt;
        }
        exponent = neg_sientific_exponent ? -v : v;
      }

      mjz_float_t coeffient{};
      if (sientific_coeffient_section1.len) {
        coeffient = get_sec3_val(raidex_, ptr + sientific_coeffient_section1.i,
                                 sientific_coeffient_section1.len);
      }

      if (sientific_coeffient_section2.len) {
        coeffient = coeffient +
                    get_sec2_val(raidex_, ptr + sientific_coeffient_section2.i,
                                 sientific_coeffient_section2.len);
      }
      if (!sientific_coeffient_section1.len &&
          !sientific_coeffient_section2.len && !had_some_numbers_first) {
        return std::nullopt;
      }

      int32_t power{exponent};

      if (exponent_base == 16) {
        coeffient.m_exponent += int64_t(power) << 2;
      } else if (exponent_base == 2) {
        coeffient.m_exponent += int64_t(power);
      } else {
        constexpr auto pow5o9_v = mjz_float_t::float_from_i(int32_t(1953125));
        constexpr auto invpow5o9_v = mjz_float_t::float_from_i(1) / pow5o9_v;
        constexpr int32_t table_len_{int32_t(lookup_dbl_pow5_table_len_)};
        while (table_len_ <= (power < 0 ? -power : power)) {
          if (power < 0) {
            coeffient = coeffient * invpow5o9_v;
            coeffient.m_exponent -= 9;
            power += 9;
          } else {
            coeffient = coeffient * pow5o9_v;
            coeffient.m_exponent += 9;
            power -= 9;
          }
        }
        coeffient = coeffient * data_table_to_bf_impl_(
                                    *(lookup_dbl_pow5_table_ptr_ + power));
        coeffient.m_exponent += int64_t(power);
      }

      if (is_neg) {
        coeffient = -coeffient;
      }
      return coeffient.template to_float<T>(false);
    }

    template <std::floating_point T,
              callable_c<bool(char, uint8_t) noexcept> is_point_fn_t =
                  decltype(defualt_is_point_fn)>
    MJZ_CX_ND_FN static std::optional<T>
    to_floating_pv(const char *ptr, uintlen_t len,
                   is_point_fn_t &&is_point_fn = is_point_fn_t{}) noexcept {
      uint8_t raidex = 10;
      if (ascii_to_num(std::min(std::min('N', 'A'), std::min('I', 'F'))) <
          raidex) {
        return std::nullopt; // ambigous , NAN or INF could be a valid number!
      }
      if (std::optional<T> v = to_real_floating<T>(ptr, len, is_point_fn)) {
        return v;
      }
      if (36 < raidex || !ptr || !len || !raidex || is_point_fn('+', raidex) ||
          is_point_fn('-', raidex))
        return std::nullopt;
      bool is_neg{};
      bool had_sign{};
      if (*ptr == '-' || *ptr == '+') {
        is_neg = *ptr == '-';
        ptr++;
        len--;
        had_sign = true;
        if (!len)
          return std::nullopt;
      }
      auto is_eq = [len, ptr]<uintlen_t N>(const char(&str)[N]) noexcept {
        uintlen_t i{};
        while (i < len && i < N - 1 &&
               ascii_to_num(str[i]) == ascii_to_num(ptr[i])) {
          i++;
        }
        return i == N - 1 && len == i;
      };
      if (is_eq("inf")) {
        MJZ_FCONSTANT(auto) v = std::numeric_limits<T>().infinity();
        return is_neg ? -v : v;
      }
      if (is_eq("nan")) {
        if (!had_sign)
          return std::numeric_limits<T>().signaling_NaN();
        MJZ_FCONSTANT(auto) v = std::numeric_limits<T>().quiet_NaN();
        return is_neg ? -v : v;
      }
      return std::nullopt;
    }
    template <std::integral T>
    requires(!std::same_as<T, bool>) MJZ_CX_ND_FN static uintlen_t
        from_integral_len(T val, const uint8_t raidex) noexcept {
      using UT = std::make_unsigned_t<T>;
      UT v = UT(val);
      if (!val)
        val++;
      uintlen_t len{uintlen_t(val < 0 ? 1 : 0)};
      while (v) {
        v /= UT(raidex);
        len++;
      };
      return std::max(uintlen_t(1), len);
    }
    template <std::integral T>
    requires(!std::same_as<T, bool>) MJZ_CX_ND_FN static uintlen_t
        from_integral_max_len(const uint8_t raidex) noexcept {
      using UT = std::make_unsigned_t<T>;
      return from_integral_len<T>(
          T(std::same_as<T, UT> ? UT(-1) : (UT(-1) >> 1) + 1), raidex);
    }
    template <std::integral T>
    requires(!std::same_as<T, bool>) MJZ_CX_ND_FN
        static std::optional<uintlen_t> from_integral_fill_backwards(
            char *buf, uintlen_t len, T val_rg_, bool upper_case,
            const uint8_t raidex) noexcept {
      if (!buf || !len || 36 < raidex || !raidex)
        return std::nullopt;
      using UT = std::make_unsigned_t<T>;
      constexpr UT sign_bit = std::same_as<T, UT> ? 0 : ~(UT(-1) >> 1);
      bool is_neg{};
      UT val{UT(val_rg_)};
      if (sign_bit & val) {
        is_neg = true;
        val = UT((~val) + UT(1));
        len--;
        buf++;
        if (!len)
          return std::nullopt;
      }
      if (!val) {
        *buf = '0';
        return 1;
      }
      uintlen_t n{};
      uintlen_t i{len - 1};
      for (; n < len && val; i--) {
        auto [mul, r] = divide_modulo(val, UT(raidex));
        val = UT(mul);
        auto v = num_to_ascii(uint8_t(r), upper_case);
        if (!v) {
          return std::nullopt;
        }
        buf[i] = *v;
        n++;
      }
      if (val)
        return std::nullopt;
      if (is_neg) {
        buf[len - n - 1] = '-';
        n++;
      }
      return n;
    }
    // currunty the code sometimes is non optimal and maybe incorrect.
    static constexpr bool use_parralel_integer_conv_v = false;
    template <std::unsigned_integral T>
    MJZ_CX_AL_FN static uintlen_t
    dec_from_uint_impl_lookup_sequential(char *out_buf, uintlen_t out_len,
                                         T number_0_, char *modolo10) noexcept {
      uint64_t number_{number_0_};
      int8_t i_1000modolo{};
      int8_t max_i_1000modolo{};
      int num_ch{};
      auto div_fn = [&]<std::unsigned_integral T_01_>(T_01_ number) noexcept {
        asserts(asserts.assume_rn, 0 <= i_1000modolo);
        for (;;) {
          uint16_t modolos{uint16_t(number)};
          bool small_ = number < 1000;
          if (!small_) {
            const T_01_ number_div = T_01_(number / 1000);
            modolos = uint16_t(number % 1000);
            number = number_div;
          }
          const int offset = (i_1000modolo--) * 3;
          asserts(asserts.assume_rn, 0 <= offset);
          std ::array<char, 4> div_res =
              details_ns::iota_forward_3digits(uint32_t(modolos));
          modolo10[offset] = div_res[0];
          modolo10[offset + 1] = div_res[1];
          modolo10[offset + 2] = div_res[2];
          num_ch += small_ ? div_res[3] : 3;
          if ((int(i_1000modolo < 0) | int(small_)) == 1)
            break;
        }
      };
      if constexpr (partial_same_as<uint64_t, T>) {
        constexpr uint32_t max_i32_div = 1000 * 1000 * 1000;
        // no bigger is needed
        constexpr uint64_t max_2_i32_div = uint64_t(max_i32_div) * max_i32_div;
        i_1000modolo = max_i_1000modolo = 6;
        if (max_2_i32_div < number_) {
          const uint64_t big_div = number_ / max_2_i32_div;
          asserts(asserts.assume_rn, big_div < 1000);
          div_fn(uint32_t(big_div)); // we know that
          number_ = number_ % max_2_i32_div;
        }
        if (max_i32_div < number_) {
          const uint64_t big_div = number_ / max_i32_div;
          const uint64_t big_mod = number_ % max_i32_div;
          div_fn(uint32_t(big_div));
          div_fn(uint32_t(big_mod));
        } else {
          div_fn(uint32_t(number_));
        }
      } else if constexpr (partial_same_as<uint32_t, T>) {
        i_1000modolo = max_i_1000modolo = 3;
        div_fn(uint32_t(number_));
      } else if constexpr (partial_same_as<uint16_t, T>) {
        i_1000modolo = max_i_1000modolo = 1;
        div_fn(uint16_t(number_));
      } else if constexpr (partial_same_as<uint8_t, T>) {
        i_1000modolo = max_i_1000modolo = 0;
        div_fn(uint8_t(number_));
      } else {
        asserts.unreachable();
      }
      const int max_ch = (max_i_1000modolo + 1) * 3;
      num_ch = std::max(1, num_ch);
      if (out_len < uintlen_t(num_ch)) {
        return 0;
      }
      mjz::memcpy(out_buf, modolo10 + max_ch - num_ch, uintlen_t(num_ch));
      return uintlen_t(num_ch);
    }

    template <std::unsigned_integral T>
    MJZ_CX_AL_FN static uintlen_t
    dec_from_uint_impl_(char *out_buf, uintlen_t out_len, T number_0_,
                        MJZ_MAYBE_UNUSED char *modolo10) noexcept {
      if constexpr (use_parralel_integer_conv_v) {
        return dec_from_uint_impl_semi_parallel(out_buf, out_len, number_0_);
      } else {
        return dec_from_uint_impl_lookup_sequential(out_buf, out_len, number_0_,
                                                    modolo10);
      }
    }
    MJZ_NCX_FN static uintlen_t
    ncx_dec_from_uint_(char *out_buf, uintlen_t out_len,
                       std::unsigned_integral auto number_) noexcept {
      return mjz::uint_to_ascci_ns0::uint_to_dec(out_buf, out_len, number_);
    }
    template <size_t min_cap = 0, size_t min_align = 1, std::integral T>
    MJZ_CX_AL_FN static uintlen_t dec_from_int(char *out_buf, uintlen_t out_len,
                                               T number_) noexcept {
      /* if constexpr (4 <= sizeof(T) && use_parralel_integer_conv_v) {
         return details_ns::uint_to_dec_par<version_v>(out_buf, out_len,
       number_); }else*/
      if constexpr (int_to_dec_unchekced_size_v<T> <= min_cap) {
        return int_to_dec_unchecked<min_cap, T>(out_buf, number_);
      } /*else if constexpr (2 == sizeof(T) && use_parralel_integer_conv_v) {
        return details_ns::uint_to_dec_par<version_v>(out_buf, out_len,
      number_); } else*/
      { return int_to_dec(out_buf, out_len, number_); }
    }

    template <size_t min_cap = 0, size_t min_align = 1,
              std::unsigned_integral T>
    MJZ_CX_AL_FN static uintlen_t hex_from_uint(char *out_buf,
                                                uintlen_t out_len, T number_,
                                                bool upper_case) noexcept {
      std::array<char, sizeof(T) * 2> buf{};
      out_buf = mjz::assume_aligned<min_align>(out_buf);
      const auto hexes = cpy_bitcast<std::array<char, 16>>(
          upper_case ? alphabett_table_upper : alphabett_table_lower);

      uintlen_t i{};

      const uintlen_t count = uintlen_t(0 == number_) |
                              (uintlen_t(std::bit_width(number_) + 3) >> 2);
      for (char &c : buf) {
        c = hexes[(uint64_t(number_) >> ((count - 1 - i) * 4)) & 15];
        i++;
        if (count <= i)
          break;
      }

      if constexpr (sizeof(T) * 2 <= min_cap) {
        cpy_bitcast(out_buf, buf);
        return count;
      }
      if (out_len < count) {
        return 0;
      }
      memcpy(out_buf, buf.data(), count);
      return count;
    }
    template <extended_ingeral_c T, size_t = 0, size_t = 1>
    MJZ_CX_ND_FN static std::optional<uintlen_t>
    from_integral_fill(char *buf, uintlen_t len, const T &val_rg_,
                       bool upper_case, const uint8_t raidex) noexcept {
      if (raidex == 10) {

        uintlen_t ret{};
        if constexpr (dyn_extended_ingeral_c<T>) {
          if (len < 8)
            return {};
          MJZ_IF_CONSTEVAL {
            uint64_t *p = new uint64_t[len / 8];
            MJZ_RAII_RELEASE { delete[] p; };
            ret = val_rg_.to_ascii({p, len / 8});

            memcpy_u64_to_char_buffer(std::span{buf, ret}, p);
          }
          else {
            uintlen_t delta = uintlen_t(
                std::bit_cast<char *>((std::bit_cast<uintptr_t>(buf) + 7) &
                                      ~uintptr_t(7)) -
                buf);
            len -= delta;
            buf += delta;
            len >>= 3;
            ret = val_rg_.to_ascii({new (buf) uint64_t[len], len});
            memmove(buf - delta, buf, ret);
          }

        } else {
          ret = val_rg_.to_ascii(buf, len);
        }
        return ret ? std::optional<uintlen_t>(ret) : std::nullopt;
      } // others are harder to implement and mostly unneeded
      if (raidex != 16 && raidex != 2)
        return {};
      char *const old{buf};
      uintlen_t cntl0 = val_rg_.countr_zero();
      if (raidex == 2) {
        for (uintlen_t i{cntl0}; i < std::ranges::size(val_rg_.words) * 64;
             i++) {
          *buf++ =
              char('0' | char(val_rg_.nth_bit(
                             std::ranges::size(val_rg_.words) * 64 - i - 1)));
        }
      } else {
        const auto tbl = branchless_teranary(
            upper_case, cpy_bitcast<std::array<char, 16>>("0123456789ABCDEF"),
            cpy_bitcast<std::array<char, 16>>("0123456789abcdef"));

        for (uintlen_t i{cntl0 >> 2};
             i < (std::ranges::size(val_rg_.words) * 64 >> 2); i++) {
          *buf++ = tbl[(val_rg_.nth_word(std::ranges::size(val_rg_.words) -
                                         (i >> 4) - 1) >>
                        (i * 4)) &
                       15];
        }
      }
      return uintlen_t(buf - old);
    }
    template <std::integral T, size_t min_cap = 0, size_t min_align = 1>
    requires(!std::same_as<T, bool>) MJZ_CX_ND_FN
        static std::optional<uintlen_t> from_integral_fill(
            char *buf, uintlen_t len, T val_rg_, bool upper_case,
            const uint8_t raidex) noexcept {
      using UT = std::make_unsigned_t<T>;
#if MJZ_USE_cpp_lib_to_chars_int
#if MJZ_CAN_USE_LIB_STD_charconv_
#ifdef __cpp_lib_constexpr_charconv
      if constexpr (true)
#else
      MJZ_IFN_CONSTEVAL
#endif
      {
        std::to_chars_result res =
            std::to_chars(buf, buf + len, val_rg_, raidex);
        if (res.ec == std::errc{}) {
          return uintlen_t(res.ptr - buf);
        }
        return {};
      }
#endif
#endif
      if (!len || !buf)
        return {};
      if (raidex == 10) {
        uintlen_t ret = dec_from_int<min_cap, min_align>(buf, len, val_rg_);
        return ret ? std::optional<uintlen_t>(ret) : std::nullopt;
      }
      if (raidex == 16) {
        if constexpr (std::signed_integral<T>) {
          if (val_rg_ < 0) {
            if (!len)
              return {};
            *buf = '-';
            uintlen_t ret = hex_from_uint(
                buf + 1, len - 1, UT(UT(1) + UT(~UT(val_rg_))), upper_case);
            return ret ? std::optional<uintlen_t>(ret + 1) : std::nullopt;
          }
        }
        uintlen_t ret = hex_from_uint<min_cap, min_align>(
            buf, len, std::make_unsigned_t<T>(val_rg_), upper_case);
        return ret ? std::optional<uintlen_t>(ret) : std::nullopt;
      }
      return [=]() mutable noexcept -> std::optional<uintlen_t> {
        if (!buf || !len || 36 < raidex || !raidex)
          return std::nullopt;
        constexpr UT sign_bit =
            std::same_as<T, UT> ? UT(0) : UT(~(UT(-1) >> 1));
        bool is_neg{};
        UT val{UT(val_rg_)};
        if (sign_bit & val) {
          is_neg = true;
          val = UT((~val) + UT(1));
          len--;
          buf++;
          if (!len)
            return std::nullopt;
        }
        if (!val) {
          *buf = '0';
          return 1;
        }
        uintlen_t n{};
        uintlen_t i{len - 1};
        for (; n < len && val; i--) {
          auto [mul, r] = divide_modulo(UT(val), UT(raidex));
          val = UT(mul);
          auto v = num_to_ascii(uint8_t(r), upper_case);
          if (!v) {
            return std::nullopt;
          }
          buf[i] = *v;
          n++;
        }
        if (val)
          return std::nullopt;
        memomve_overlap(buf, &buf[len - n], n);
        if (is_neg) {
          *(--buf) = '-';
          n++;
        }
        return n;
      }();
    }

    template <std::integral T>
    using big_buff_t = pair_t<std::array<char, from_integral_max_len<T>(2)>,
                              std::optional<uintlen_t>>;
    template <std::floating_point T>
    using big_buff2_t =
        pair_t<std::array<char, sizeof(T) * 8>, std::optional<uintlen_t>>;
    template <std::integral T>
    requires(!std::same_as<T, bool>) MJZ_CX_ND_FN
        static big_buff_t<T> from_integral(T val_rg_, bool upper_case,
                                           const uint8_t raidex) noexcept {
      big_buff_t<T> ret{};
      ret.second = from_integral_fill(&ret.first[0], ret.first.size(), val_rg_,
                                      upper_case, raidex);
      return ret;
    }

    template <std::floating_point T>
    MJZ_CX_ND_FN static big_buff2_t<T>
    from_float(T val, MJZ_MAYBE_UNUSED const uint8_t f_accuracacy,
               MJZ_MAYBE_UNUSED bool upper_case,
               floating_format_e floating_format = floating_format_e::general,
               bool add_prefix = true) noexcept {
      big_buff2_t<T> ret{};
      ret.second = from_float_format_fill(&ret.first[0], ret.first.size(), val,
                                          f_accuracacy, upper_case,
                                          floating_format, add_prefix);
      return ret;
    }

    template <std::floating_point T>
    MJZ_CX_FN static std::optional<uintlen_t> from_float_fill_sientific(
        char *const f_buf, const uintlen_t f_len, T f_val,
        MJZ_MAYBE_UNUSED const uint8_t f_accuracacy,
        MJZ_MAYBE_UNUSED bool upper_case, const uint8_t raidex,
        MJZ_MAYBE_UNUSED uint8_t exp_base, MJZ_MAYBE_UNUSED char point_ch = '.',
        MJZ_MAYBE_UNUSED char power_ch = '^') noexcept {
      if (36 < raidex || !f_buf || !f_len || exp_base < 2 || raidex < 2 ||
          point_ch == '+' || point_ch == '-')
        return std::nullopt;
      char *buf{f_buf};
      MJZ_MAYBE_UNUSED uintlen_t accuracacy{f_accuracacy};
      uintlen_t len{f_len};

      using mjz_float_t = big_float_t<version_v>;
      auto opt_ = mjz_float_t::template float_from<T>(f_val, false);
      if (!opt_) {
        opt_ = mjz_float_t::template float_from<T>(f_val, true);

        if (!opt_ || len < 4)
          return std::nullopt;
        auto inf = mjz_float_t::template float_from<T>(
            std::numeric_limits<T>().infinity(), true);
        if ((*opt_).m_coeffient < 0) {
          *buf++ = '-';

          len -= 1;
        }
        if (inf && (*opt_ == *inf || *opt_ == -*inf)) {
          *buf++ = 'I';
          *buf++ = 'N';
          *buf++ = 'F';
          len -= 3;
        } else {
          *buf++ = 'N';
          *buf++ = 'A';
          *buf++ = 'N';
          len -= 3;
        }
        return f_len - len;
      }
      if (f_val < 0) {
        if (len < 1)
          return std::nullopt;
        f_val = -f_val;
        *opt_ = -*opt_;
        *buf = '-';
        len--;
        buf++;
      }
      if (f_val == T()) {
        if (len < 1)
          return std::nullopt;
        *buf = '0';
        len--;
        return f_len - len;
      }
      mjz_float_t value{*opt_};
      {
        mjz_float_t half_{};
        half_.m_exponent--;
        half_.m_coeffient++;
        mjz_float_t one = mjz_float_t::float_from_i(1);

        mjz_float_t expo = mjz_float_t::float_from_i(exp_base);
        mjz_float_t coeffient = one;
        mjz_float_t r = expo;
        uintlen_t pow{accuracacy};
        for (; pow;) {
          if (pow & 1) {
            coeffient = coeffient * r;
          }
          r = r * r;
          pow >>= 1;
        }

        mjz_float_t rounder = value * coeffient;
        auto [big, fraction] = rounder.to_big_and_fraction();
        mjz_float_t one_over_cof{one / coeffient};
        if (half_ <= fraction) {
          value = value + one_over_cof;
        }
      }
      auto sb1_ = value.to_log_and_coeffient(exp_base);
      // https://stackoverflow.com/questions/46114214/lambda-implicit-capture-fails-with-variable-declared-from-structured-binding
      auto &&[ceil_log_0_, fractionic_val_0_] = sb1_;
      std::optional<pair_t<int64_t, mjz_float_t>> int_and_float =
          fractionic_val_0_.to_integral_and_fraction();
      auto &&[Int_, Float_] = *int_and_float;
      auto len_diff = from_integral_fill(buf, len, Int_, upper_case, raidex);
      if (!len_diff)
        return std::nullopt;
      len -= *len_diff;
      buf += *len_diff;
      if (!len)
        return std::nullopt;
      auto limit_num = [&]() noexcept {
        auto &&[ceil_log, fractionic_val] = sb1_;
        int64_t max_log2 =
            log2_ceil_of_val_create(uint64_t(fractionic_val.m_coeffient)) +
            fractionic_val.m_exponent;
        int64_t max_log{
            signed_divide_modulo(max_log2, log2_ceil_of_val_create(raidex))
                .first};
        if (accuracacy < uint64_t(-max_log)) {
          fractionic_val.m_coeffient = 0;
        }
      };
      auto &&[ceil_log, fractionic_val] = sb1_;
      fractionic_val = Float_;
      limit_num();
      if (accuracacy && fractionic_val.m_coeffient) {
        *buf = point_ch;
        len -= 1;
        buf += 1;
      }
      mjz_float_t r = mjz_float_t::float_from_i(raidex);
      for (fractionic_val = fractionic_val * r;
           fractionic_val.m_coeffient && accuracacy;
           accuracacy--, limit_num(), fractionic_val = fractionic_val * r) {
        int_and_float = fractionic_val.to_integral_and_fraction();
        if (!int_and_float)
          return nullopt;
        auto &&[front_decimal, left_decimal] = *int_and_float;
        fractionic_val = left_decimal;
        auto v = num_to_ascii(uint8_t(front_decimal), upper_case);
        if (!v) {
          return std::nullopt;
        }
        if (!len)
          return std::nullopt;
        *buf = *v;
        len -= 1;
        buf += 1;
      }
      if (!ceil_log)
        return f_len - len;
      if (!len)
        return std::nullopt;
      *buf++ = power_ch;
      len -= 1;
      len_diff = from_integral_fill(buf, len, ceil_log, upper_case, exp_base);
      if (!len_diff)
        return std::nullopt;
      len -= *len_diff;
      buf += *len_diff;
      return f_len - len;
    }

    MJZ_CX_FN static bool is_space(char c) noexcept {
      return ' ' == c || '\0' == c || c == '\r' || c == '\n';
    }

    template <std::floating_point T>
    MJZ_CX_FN static std::optional<uintlen_t>
    from_float_fill_fixed(char *const f_buf, const uintlen_t f_len, T f_val,
                          MJZ_MAYBE_UNUSED const uintlen_t f_accuracacy,
                          MJZ_MAYBE_UNUSED bool upper_case,
                          const uint8_t raidex, uint8_t exp_base,
                          char point_ch = '.') noexcept {
      if (36 < raidex || !f_buf || !f_len || exp_base < 2 || raidex < 2 ||
          point_ch == '+' || point_ch == '-')
        return std::nullopt;
      char *buf{f_buf};
      MJZ_MAYBE_UNUSED uintlen_t accuracacy{f_accuracacy};
      uintlen_t len{f_len};

      using mjz_float_t = big_float_t<version_v>;
      auto opt_ = mjz_float_t::template float_from<T>(f_val, false);
      if (!opt_) {
        opt_ = mjz_float_t::template float_from<T>(f_val, true);

        if (!opt_ || len < 4)
          return std::nullopt;
        auto inf = mjz_float_t::template float_from<T>(
            std::numeric_limits<T>().infinity(), true);
        if ((*opt_).m_coeffient < 0) {
          *buf++ = '-';

          len -= 1;
        }
        if (inf && (*opt_ == *inf || *opt_ == -*inf)) {
          *buf++ = 'I';
          *buf++ = 'N';
          *buf++ = 'F';
          len -= 3;
        } else {
          *buf++ = 'N';
          *buf++ = 'A';
          *buf++ = 'N';
          len -= 3;
        }
        return f_len - len;
      }
      if (f_val < 0) {
        if (len < 1)
          return std::nullopt;
        f_val = -f_val;
        *opt_ = -*opt_;
        *buf = '-';
        len--;
        buf++;
      }
      if (f_val == T()) {
        if (len < 1)
          return std::nullopt;
        *buf = '0';
        len--;
        return f_len - len;
      }
      mjz_float_t value{*opt_};
      {
        mjz_float_t half_{};
        half_.m_exponent--;
        half_.m_coeffient++;
        mjz_float_t one = mjz_float_t::float_from_i(1);

        mjz_float_t expo = mjz_float_t::float_from_i(exp_base);
        mjz_float_t coeffient = one;
        mjz_float_t r = expo;
        uintlen_t pow{accuracacy};
        for (; pow;) {
          if (pow & 1) {
            coeffient = coeffient * r;
          }
          r = r * r;
          pow >>= 1;
        }

        mjz_float_t rounder = value * coeffient;
        auto [big, fraction] = rounder.to_big_and_fraction();
        mjz_float_t one_over_cof{one / coeffient};
        if (half_ <= fraction) {
          value = value + one_over_cof;
        }
      }

      std::optional<pair_t<int64_t, mjz_float_t>> int_and_float =
          value.to_integral_and_fraction();

      int64_t Int_{};
      mjz_float_t Float_{};
      if (!int_and_float) {
        auto [ceil_log, fractionic_val] = value.to_log_and_coeffient(exp_base);

        std::optional<pair_t<int64_t, mjz_float_t>> int_and_float_{
            pair_t<int64_t, mjz_float_t>{}};
        mjz_float_t expo = mjz_float_t::float_from_i(exp_base);
        for (int_and_float_ = fractionic_val.to_integral_and_fraction();
             ceil_log; ceil_log--, fractionic_val = fractionic_val * expo,
            int_and_float_ = fractionic_val.to_integral_and_fraction()) {
          if (!int_and_float_)
            return nullopt;
          auto [front_decimal, left_decimal] =
              pair_t<int64_t, mjz_float_t>(*int_and_float_);
          fractionic_val = left_decimal;
          auto v = num_to_ascii(uint8_t(front_decimal), upper_case);
          if (!v) {
            return std::nullopt;
          }
          if (!len)
            return std::nullopt;
          *buf = *v;
          len -= 1;
          buf += 1;
        }
        auto &&[Int_val, Float_val] = *int_and_float_;
        Float_ = Float_val;
        Int_ = Int_val;
      } else {
        auto &&[Int_val, Float_val] = *int_and_float;
        Float_ = Float_val;
        Int_ = Int_val;
      }
      auto len_diff = from_integral_fill(buf, len, Int_, upper_case, raidex);
      if (!len_diff)
        return std::nullopt;
      len -= *len_diff;
      buf += *len_diff;
      if (!len)
        return std::nullopt;
      auto limit_num = [&]() noexcept {
        int64_t max_log2 =
            log2_ceil_of_val_create(uint64_t(value.m_coeffient)) +
            value.m_exponent;
        bool neg_ = max_log2 < 0;
        max_log2 = neg_ ? -max_log2 : max_log2;
        int64_t max_log{int64_t(
            divide_modulo(uint64_t(max_log2), log2_ceil_of_val_create(raidex))
                .first)};
        max_log = neg_ ? -max_log : max_log;
        if (accuracacy < uint64_t(-max_log)) {
          value.m_coeffient = 0;
        }
      };
      value = Float_;
      limit_num();
      if (!accuracacy && value.m_coeffient)
        return f_len - len;
      *buf = point_ch;
      len -= 1;
      buf += 1;
      mjz_float_t r = mjz_float_t::float_from_i(raidex);
      for (value = value * r; value.m_coeffient && accuracacy;
           accuracacy--, limit_num(), value = value * r) {
        int_and_float = value.to_integral_and_fraction();
        if (!int_and_float)
          return nullopt;
        auto &&[front_decimal, left_decimal] = *int_and_float;
        value = left_decimal;
        auto v = num_to_ascii(uint8_t(front_decimal), upper_case);
        if (!v) {
          return std::nullopt;
        }
        if (!len) {
          return std::nullopt;
        }
        *buf = *v;
        len -= 1;
        buf += 1;
      }

      return f_len - len;
    }

    template <std::floating_point T>
    MJZ_CX_FN static uintlen_t
    from_float_fill_hex(char *const f_buf, const uintlen_t f_len, T f_val,
                        bool upper_case, char point_ch = '.',
                        bool add_0x = true) noexcept {
      if (!f_buf || !f_len || point_ch == '+' || point_ch == '-')
        return 0;
      char *buf{f_buf};
      uintlen_t len{f_len};
      using mjz_float_t = big_float_t<version_v>;
      auto opt_ = mjz_float_t::template float_from<T>(f_val, false);
      if (len < 4)
        return 0;
      mjz_float_t value{*opt_};
      if (add_0x) {
        *buf++ = '0';
        *buf++ = upper_case ? 'X' : 'x';
        len -= 2;
      }
      len -= 1;
      buf += 1;
      auto len_diff =
          from_integral_fill(buf, len, value.m_coeffient, upper_case, 16);
      if (!len_diff)
        return 0;
      buf[-1] = std::exchange(buf[0], point_ch);
      len -= *len_diff;
      buf += *len_diff;
      value.m_exponent += int64_t(*len_diff - 1) << 2;
      if (len < 2)
        return 0;
      *buf = upper_case ? 'P' : 'p';
      len -= 1;
      buf += 1;
      len_diff = from_integral_fill(buf, len, value.m_exponent, upper_case, 10);
      if (!len_diff)
        return 0;
      len -= *len_diff;
      buf += *len_diff;
      return f_len - len;
    }

    template <std::floating_point T>
    MJZ_CX_FN static uintlen_t from_float_format_fill(
        char *f_buf, uintlen_t f_len, T f_val, const uint8_t f_accuracacy = 6,
        bool upper_case = true,
        floating_format_e floating_format = floating_format_e::general,
        bool add_prefix = true) noexcept {
#if MJZ_USE_cpp_lib_to_chars_float
#if MJZ_CAN_USE_LIB_STD_charconv_
      MJZ_IFN_CONSTEVAL {
        char *buf_c_ = f_buf;
        bool add_prefix_ = add_prefix;
        add_prefix = false;
        std::to_chars_result res{

        };
        switch (floating_format) {
        case floating_format_e::fixed:
          res = std::to_chars(f_buf, f_buf + f_len, f_val,
                              std::chars_format::fixed, int(f_accuracacy));
          break;
        case floating_format_e::hex:
          add_prefix = add_prefix_;
          if (add_prefix) {
            if (f_len < 2)
              return {};
            f_buf += 2;
            f_len -= 2;
          }
          res = std::to_chars(f_buf, f_buf + f_len, f_val,
                              std::chars_format::hex, int(f_accuracacy));
          break;
        case floating_format_e::general:
          res = std::to_chars(f_buf, f_buf + f_len, f_val,
                              std::chars_format::general, int(f_accuracacy));
          break;
        case floating_format_e::scientific:
          res = std::to_chars(f_buf, f_buf + f_len, f_val,
                              std::chars_format::scientific, int(f_accuracacy));
          break;
        default:
          return 0;
          break;
        }
        if (res.ec != std::errc{}) {
          return {};
        }
        if (add_prefix) {
          if (*f_buf == '+' || *f_buf == ' ' || *f_buf == '-') {
            *(f_buf - 2) = *f_buf;
            f_buf++;
          }
          f_buf -= 2;
          f_buf[0] = '0';
          f_buf[1] = upper_case ? 'X' : 'x';
          f_len += 2;
          if (upper_case) {
            uintlen_t v = find_ch(f_buf, f_len, 0, 'p');
            if (v < f_len)
              f_buf[v] = 'P';
          };
        }
        return uintlen_t(res.ptr - buf_c_);
      }
#endif
#endif
      return from_dec_float_fill(f_buf, f_len, double(f_val), f_accuracacy,
                                 upper_case, floating_format, add_prefix);
    }

    template <std::floating_point T,
              callable_c<bool(char, uint8_t) noexcept> is_point_fn_t =
                  decltype(defualt_is_point_fn)>
    MJZ_CX_ND_FN static std::optional<T>
    to_real_floating(const char *ptr, uintlen_t len,
                     is_point_fn_t &&is_point_fn = is_point_fn_t{}) noexcept {

      bool is_neg{};
      while (len && *ptr == ' ') {
        ptr++;
        len--;
      }
      if (len && (*ptr == '-' || *ptr == '+')) {
        is_neg = *ptr == '-';
        ptr++;
        len--;
      }
      if (len && *ptr == '0' && len > 1 && (ptr[1] == 'x' || ptr[1] == 'X')) {
        ptr += 2;
        len -= 2;
        std::optional<T> ret =
            to_real_floating_pv<T>(ptr, len, uint8_t(16), is_point_fn);
        if (ret)
          *ret = is_neg ? -*ret : *ret;
        return ret;
      }
      std::optional<T> ret =
          to_real_floating_pv<T>(ptr, len, uint8_t(10), is_point_fn);
      if (ret)
        *ret = is_neg ? -*ret : *ret;
      return ret;
    }

    template <std::floating_point T,
              callable_c<bool(char, uint8_t) noexcept> is_point_fn_t =
                  std::remove_cvref_t<decltype(defualt_is_point_fn)>>
    MJZ_CX_ND_FN static std::optional<T>
    to_floating(const char *ptr, uintlen_t len,
                is_point_fn_t &&is_point_fn = is_point_fn_t{}) noexcept {
      uint8_t raidex_{10};
      bool is_neg{};
      while (len && *ptr == ' ') {
        ptr++;
        len--;
      }
      if (len && (*ptr == '-' || *ptr == '+')) {
        is_neg = *ptr == '-';
        ptr++;
        len--;
      }
      if (len > 1 && *ptr == '0' && (ptr[1] == 'x' || ptr[1] == 'X')) {
        ptr += 2;
        len -= 2;
        raidex_ = 16;
        std::optional<T> ret =
            to_real_floating_pv<T>(ptr, len, raidex_, is_point_fn);
        if (ret)
          *ret = is_neg ? -*ret : *ret;
        return ret;
      }
      std::optional<T> ret = to_floating_pv<T>(ptr, len, is_point_fn);
      if (ret)
        *ret = is_neg ? -*ret : *ret;
      return ret;
    }

    template <std::integral T>
    requires(!std::same_as<T, bool>) MJZ_CX_ND_FN
        static std::optional<T> to_integral(const char *ptr, uintlen_t len,
                                            uint8_t raidex_ = 0) noexcept {
      bool is_neg{};
      using UT = std::make_unsigned_t<T>;
      auto do_ret = [&](std::optional<UT> ret) noexcept -> std::optional<T> {
        if constexpr (std::signed_integral<T>) {
          if (!ret)
            return nullopt;
          T p = T(*ret);
          T n = T(UT(1) + ~*ret);
          if (is_neg) {
            if (0 < n)
              return nullopt;
            return n;
          } else {
            if (0 > p)
              return nullopt;
            return p;
          }
        } else {
          if (is_neg) {
            return nullopt;
          }
          return ret;
        }
      };
      while (len && *ptr == ' ') {
        ptr++;
        len--;
      }
      // multi sign ok
      while (len && (*ptr == '-' || *ptr == '+')) {
        is_neg = *ptr == '-';
        ptr++;
        len--;
      }
      if (raidex_) {
        return do_ret(to_integral_pv<UT>(ptr, len, raidex_));
      }
      if (len && *ptr != '0') {
        return do_ret(to_integral_pv<UT>(ptr, len, 10));
      }
      if (len) {
        ptr++;
        len--;
        if (!len)
          return do_ret(T(0));
      }
      raidex_ = 8;
      if (len && (*ptr == 'X' || *ptr == 'x')) {
        raidex_ = 16;
        ptr++;
        len--;
      }
      return do_ret(to_integral_pv<UT>(ptr, len, raidex_));
    }
    static constexpr uintlen_t max_pow_pow10_double = 9;

    static constexpr const std::array<std::array<big_float_t<version_v>, 2>,
                                      max_pow_pow10_double>
        powers_of_ten_table = []() noexcept {
          std::array<std::array<big_float_t<version_v>, 2>,
                     max_pow_pow10_double>
              powers_of_ten{};
          powers_of_ten[0][0] = big_float_t<version_v>::float_from_i(10);
          powers_of_ten[0][1] = *big_float_t<version_v>::float_from(0.1);
          for (uintlen_t i{1}; i < max_pow_pow10_double; i++) {
            for (uintlen_t j{}; j < 2; j++) {
              powers_of_ten[i][j] =
                  powers_of_ten[i - 1][j] * powers_of_ten[i - 1][j];
            }
          }
          return powers_of_ten;
        }();
    static constexpr const std::array<std::array<double, max_pow_pow10_double>,
                                      2>
        powers_of_5_table = []() noexcept {
          std::array<std::array<double, max_pow_pow10_double>, 2> powers_of_5{};
          powers_of_5[0][0] = 5.0;
          powers_of_5[1][0] = 0.2;
          for (uintlen_t i{1}; i < max_pow_pow10_double; i++) {
            for (uintlen_t j{}; j < 2; j++) {
              powers_of_5[j][i] = powers_of_5[j][i - 1] * powers_of_5[j][i - 1];
            }
          }
          return powers_of_5;
        }();

    MJZ_CX_FN bool static double_is_IEEE754_binary64_assert() noexcept {
      constexpr std::numeric_limits<double> dbnl{};
      constexpr const double IEE754_array_[6]{(1.7976931348623157E308),
                                              (2.2250738585072014E-308),
                                              (4.9E-324),
                                              (2.220446049250313E-16),
                                              (0.5),
                                              (-1.7976931348623157E308)};
      constexpr const uint64_t IEE754_array_bits[6]{9218868437227405311ull,
                                                    4503599627370496ull,
                                                    1ull,
                                                    4372995238176751616ull,
                                                    4602678819172646912ull,
                                                    18442240474082181119ull};

      constexpr const double std_array_bads_[]{
          dbnl.infinity(), dbnl.quiet_NaN(), dbnl.signaling_NaN()};
      constexpr const double std_array_[6]{dbnl.max(),         dbnl.min(),
                                           dbnl.denorm_min(),  dbnl.epsilon(),
                                           dbnl.round_error(), dbnl.lowest()};
      constexpr const uint64_t std_array_bits[6]{
          std::bit_cast<uint64_t>(std_array_[0]),
          std::bit_cast<uint64_t>(std_array_[1]),
          std::bit_cast<uint64_t>(std_array_[2]),
          std::bit_cast<uint64_t>(std_array_[3]),
          std::bit_cast<uint64_t>(std_array_[4]),
          std::bit_cast<uint64_t>(std_array_[5]),
      };
      constexpr const uint64_t std_array_bits_bad[2]{
          std::bit_cast<uint64_t>(std_array_bads_[1]),
          std::bit_cast<uint64_t>(std_array_bads_[2]),
      };
      bool good{true};
      for (uintlen_t i{}; i < 6; i++) {
        good &= std::bit_cast<uint64_t>(IEE754_array_[i]) ==
                std::bit_cast<uint64_t>(std_array_[i]);
        good &= std_array_bits[i] == IEE754_array_bits[i];
      }
      good &=
          9218868437227405312ull == std::bit_cast<uint64_t>(std_array_bads_[0]);

      const uint64_t exp_mask = ((uint64_t(1) << 11) - 1) << 52;
      const uint64_t sleepy_nan_mask = (uint64_t(1) << 51);

      good &= ((sleepy_nan_mask | exp_mask) & std_array_bits_bad[0]) ==
              (sleepy_nan_mask | exp_mask);
      good &=
          ((sleepy_nan_mask | exp_mask) & std_array_bits_bad[1]) == (exp_mask);
      return good;
    }
    static_assert(double_is_IEEE754_binary64_assert());

    using uint1024_t = uintN_t<version_v, 1024>;
    MJZ_CX_FN big_float_t<version_v> static data_table_to_bf_impl_(
        uint64_t u64_val) noexcept {
      constexpr uint64_t b53 = uint64_t(1) << 53;
      big_float_t<version_v> ret{};
      ret.m_exponent = (int64_t(u64_val) >> 53) - 53;
      ret.m_coeffient = (u64_val & (b53 - 1)) | b53;
      return ret;
    }
    MJZ_CX_FN static uint64_t
    pos_df_to_data_table_impl_(big_float_t<version_v> bf) noexcept {
      bf.template normalize<54>();
      asserts(asserts.assume_rn,
              std::bit_width(uint64_t(bf.m_coeffient)) == 54);
      asserts(asserts.assume_rn, int32_t(bf.m_exponent) == bf.m_exponent);
      bf.m_exponent += 53;
      asserts(asserts.assume_rn,
              std::bit_width(bf.m_exponent < 0
                                 ? ~uint64_t(bf.m_exponent)
                                 : uint64_t(bf.m_exponent)) <= 64 - 53);
      bf.m_exponent <<= 53;
      return (uint64_t(bf.m_coeffient) & ~(uint64_t(1) << 53)) |
             uint64_t(bf.m_exponent);
    }

    static constexpr const inline size_t lookup_dbl_pow5_table_len_ = 440;

    static constexpr auto const inline lookup_dbl_pow5_table_ = []() noexcept {
      if constexpr (true) {
        return std::array<uint64_t, lookup_dbl_pow5_table_len_ * 2>{
            9243872501389863826ull,
            9264760216219432566ull,
            9286366260129022996ull,
            9306653522768042636ull,
            9327473894246359343ull,
            9348995758966884731ull,
            9369440857585401325ull,
            9390195464072260968ull,
            9411635122553465026ull,
            9432234357870709114ull,
            9452924740733098968ull,
            9474284119683715790ull,
            9495033879120810945ull,
            9515661543599929521ull,
            9536942524571457245ull,
            9557839280219344458ull,
            9578405696277299677ull,
            9599610116722373204ull,
            9620650423357362036ull,
            9641157026504024914ull,
            9662286680809983014ull,
            9683467173955813272ull,
            9703915366056292222ull,
            9724972006554520413ull,
            9746289400589844250ull,
            9766680550653034209ull,
            9787665888604651161ull,
            9809116974914871072ull,
            9829452419863520999ull,
            9850368126421962913ull,
            9871949771594386021ull,
            9892230817017117950ull,
            9913078524168162366ull,
            9934634558479597389ull,
            9955015589115158416ull,
            9975796890594916212ull,
            9997269917817242961ull,
            10017806586744882003ull,
            10038523038936273959ull,
            10059915004548143409ull,
            10080603663995389887ull,
            10101256786803612078ull,
            10122569590686519322ull,
            10143406678375569936ull,
            10163997956083040404ull,
            10185233453590007993ull,
            10206215490733945460ull,
            10226746372835213073ull,
            10247906375834427093ull,
            10269029965180402501ull,
            10289501867197487638ull,
            10310588145091473564ull,
            10331849969009751650ull,
            10352264273288377338ull,
            10373278554009288952ull,
            10394675372627081371ull,
            10415033429114242754ull,
            10435977400095823987ull,
            10457506049474860872ull,
            10477809176478170394ull,
            10498684485604936800ull,
            10520275022386024312ull,
            10540591360890986923ull,
            10561399617425160726ull,
            10582906338465507483ull,
            10603379831484359009ull,
            10624122606971079097ull,
            10645547476702108711ull,
            10666174440925929881ull,
            10686853270077245951ull,
            10708198206889020543ull,
            10728975045336444879ull,
            10749591426894592963ull,
            10770858304214907572ull,
            10791781504208819376ull,
            10812336901789264348ull,
            10833527549137450067ull,
            10854593680329103540ull,
            10875089523243822817ull,
            10896205727259851417ull,
            10917411439699299488ull,
            10937849123760771016ull,
            10958892629210239930ull,
            10980234651461987412ull,
            11000615539768334185ull,
            11021588050523897155ull,
            11043063187826718282ull,
            11063388611528451037ull,
            11084291791528246484ull,
            11105896923998131716ull,
            11126168183046921094ull,
            11147003657230537319ull,
            11168544400332687105ull,
            11188954101985657952ull,
            11209723457208161656ull,
            11231181551608920791ull,
            11251746219576999110ull,
            11272451005501541368ull,
            11293828388279848694ull,
            11314544390540024153ull,
            11335186120509525936ull,
            11356484683344032668ull,
            11377348472998834241ull,
            11397928624887241810ull,
            11419150215120380774ull,
            11440158328402746912ull,
            11460678345446335912ull,
            11481824767123451666ull,
            11502973821448361323ull,
            11523435113057557190ull,
            11544508127941681527ull,
            11565794820003450091ull,
            11586198762555621413ull,
            11607200091118465071ull,
            11628621195032634909ull,
            11648969132646305700ull,
            11669900455036023693ull,
            11691452820524804152ull,
            11711746065815720519ull,
            11732609022801995480ull,
            11754184119407468686ull,
            11774529408241708121ull,
            11795325602138683247ull,
            11816817244882531659ull,
            11837319009707317583ull,
            11858050005274898338ull,
            11879460150107003787ull,
            11900114723516307767ull,
            11920782048840339333ull,
            11942112605868008294ull,
            11962916406410630688ull,
            11983521553762446248ull,
            12004774388324845201ull,
            12025723918489848859ull,
            12046268345165672226ull,
            12067445278883080938ull,
            12088537123132441298ull,
            12109022252273116039ull,
            12130125064071588969ull,
            12151355886918953921ull,
            12171783108310460082ull,
            12192813535422472286ull,
            12214180079556951099ull,
            12234550750412159818ull,
            12255510489353800220ull,
            12277009573807726161ull,
            12297325019529831910ull,
            12318215727055093599ull,
            12339825511834300215ull,
            12360105760342789506ull,
            12380929054375493859ull,
            12402454572289003804ull,
            12422892821170674353ull,
            12443650281714553182ull,
            12465093507767031221ull,
            12485686053888136593ull,
            12506379223915584246ull,
            12527742086822523315ull,
            12548485313841514256ull,
            12569115700161509588ull,
            12590400083434133257ull,
            12611290459767465573ull,
            12631859533873151999ull,
            12653067276877889534ull,
            12674101353713508351ull,
            12694610552609908735ull,
            12715743451603038719ull,
            12736917860960421695ull,
            12757368587972753679ull,
            12778428397110798163ull,
            12799739849946466452ull,
            12820133475509512889ull,
            12841121907835950439ull,
            12862567192193381728ull,
            12882905054622360248ull,
            12903823783031212902ull,
            12925399762234115872ull,
            12945683168477481192ull,
            12966533826654317346ull,
            12988093549747992042ull,
            13008467663916853682ull,
            13029251847257736223ull,
            13050728476806468903ull,
            13071258391372096824ull,
            13091977657880993414ull,
            13113373141389743656ull,
            13134055204780338649ull,
            13154711075945498959ull,
            13176027315274578851ull,
            13196857961502055750ull,
            13217451923151848599ull,
            13238690775586719165ull,
            13259666522240838550ull,
            13280200025379530364ull,
            13301363304675524635ull,
            13322480750965037073ull,
            13342955212588981781ull,
            13364044689991542170ull,
            13385300514831243136ull,
            13405717318725942624ull,
            13426734723966946488ull,
            13448125684109565939ull,
            13468486181628049392ull,
            13489433203898783212ull,
            13510956132110658996ull,
            13531261642933618976ull,
            13552139931834948457ull,
            13573734193334239811ull,
            13594043547992570218ull,
            13614854714462840772ull,
            13636365072923308469ull,
            13656831745779433233ull,
            13677577363000622806ull,
            13699005784899739275ull,
            13719626088808397591ull,
            13740307693091031517ull,
            13761656098816953428ull,
            13782426433050351540ull,
            13803045524697677217ull,
            13824315789629463818ull,
            13845232637851865638ull,
            13865790682003773104ull,
            13886984637566286939ull,
            13908044565856075193ull,
            13928542993313238311ull,
            13949662428007321713ull,
            13970862082925417031ull,
            13991302290954118873ull,
            14012348951362625679ull,
            14033685058066177113ull,
            14054068411184272239ull,
            14075044002954520651ull,
            14096513363354806575ull,
            14116841194099262331ull,
            14137747382902461530ull,
            14159346873865964728ull,
            14179620483542413286ull,
            14200458896010603487ull,
            14222003311968470743ull,
            14242406127016971335ull,
            14263178351658004312ull,
            14284640032831925038ull,
            14305197975600325373ull,
            14325905563691400124ull,
            14347286449177873067ull,
            14367995883860237995ull,
            14388640350320494166ull,
            14409942333768443883ull,
            14430799709773039859ull,
            14451382534015699760ull,
            14472607464691654140ull,
            14493609314643741373ull,
            14514131941408279917ull,
            14535281625236582600ull,
            14556424563028016765ull,
            14576888403192827420ull,
            14597964603771470243ull,
            14619245322656016646ull,
            14639651754032030535ull,
            14660656193624677401ull,
            14682071464357966224ull,
            14702421832463670772ull,
            14723356192968430961ull,
            14744902861991507302ull,
            14765198480809800384ull,
            14786064404705296240ull,
            14807643209947295564ull,
            14827981545088048528ull,
            14848780636357309683ull,
            14870275900816515632ull,
            14890770874925006174ull,
            14911504699957710006ull,
            14932918381621219299ull,
            14953566323471641070ull,
            14974236411945206889ull,
            14995570422909793668ull,
            15016367747320695154ull,
            15036975593060727759ull,
            15058231800608398019ull,
            15079175006426017978ull,
            15099722068246584552ull,
            15120902295894922274ull,
            15141987964023790741ull,
            15162475666548003771ull,
            15183581695075899561ull,
            15204806486555596650ull,
            15225236221016964420ull,
            15246269789466303637ull,
            15267630443593294301ull,
            15288003568618289749ull,
            15308966375272163562ull,
            15330459707765651858ull,
            15350777550137939959ull,
            15371671253475929588ull,
            15393284783021046130ull,
            15413558010093454311ull,
            15434384229724525793ull,
            15455913404635994649ull,
            15476344796646492240ull,
            15497105114220026467ull,
            15518551911559573756ull,
            15539137761517424286ull,
            15559833721612894789ull,
            15581200072104862422ull,
            15601936759901924806ull,
            15622569870897723703ull,
            15643857660015101829ull,
            15664741650389519539ull,
            15685313385311420384ull,
            15706524454336425944ull,
            15727552294884042215ull,
            15748064092233776993ull,
            15769200239293574969ull,
            15790368558525955460ull,
            15810821823090371813ull,
            15831884804168521758ull,
            15853190309616492307ull,
            15873586413257746135ull,
            15894577943181942925ull,
            15916017419543575640ull,
            15936357701970803566ull,
            15957279455377467978ull,
            15978849762709473902ull,
            15999135532232379658ull,
            16019989144508641356ull,
            16041552560226597983ull,
            16061919750724931003ull,
            16082706818928533802ull,
            16104187054555666805ull,
            16124710207724294121ull,
            16145432291481940963ull,
            16166831296551629020ull,
            16187506757015465610ull,
            16208165379400108588ull,
            16229485057753541815ull,
            16250309255810356210ull,
            16270905904197925103ull,
            16292148115055015723ull,
            16313117564667472507ull,
            16333653691573523737ull,
            16354820250578717280ull,
            16375931547413481084ull,
            16396408571310237723ull,
            16417501251553813025ull,
            16438751071066611029ull,
            16459170377180853418ull,
            16480190910196285909ull,
            16501576005761851685ull,
            16521938946854107502ull,
            16542889023592056778ull,
            16564406224677903582ull,
            16584714121803375638ull,
            16605595393582845211ull,
            16627193383679811682ull,
            16647495747217501245ull,
            16668309826654705484ull,
            16689823826323840287ull,
            16710283671913714228ull,
            16731032133829174977ull,
            16752464111596130417ull,
            16773077748252590662ull,
            16793762130556973784ull,
            16815114008810082190ull,
            16835877832055005625ull,
            16856499636614195751ull,
            16877773292685812913ull,
            16898683782521032430ull,
            16919244476000932522ull,
            16940441743223437141ull,
            16961495462150742677ull,
            16981996476842273594ull,
            17003119145579316745ull,
            17024312736666862533ull,
            17044755471291626679ull,
            17065805289945211364ull,
            17087135474939241775ull,
            17107521295436303994ull,
            17128499971430261273ull,
            17149963548911093072ull,
            17170293789205321380ull,
            17191202989945736268ull,
            17212796833526960048ull,
            17233072796279358364ull,
            17253914150092485763ull,
            17275462242731524515ull,
            17295858164002828550ull,
            17316633261051026760ull,
            17338098532733904025ull,
            17358649743298010848ull,
            17379360136474207896ull,
            17400744528317083710ull,
            17421447388581193255ull,
            17442094594382389168ull,
            17463400002006513564ull,
            17484250957680782018ull,
            17504836457061078386ull,
            17526064731659078351ull,
            17547060311757330113ull,
            17567585550960966770ull,
            17588738500338142094ull,
            17609875315225440057ull,
            17630341706600307463ull,
            17651421096191521225ull,
            17672695835677497117ull,
            17693104758469582053ull,
            17714112312332317726ull,
            17735521743809190035ull,
            17755874544938401463ull,
            17776811946722545253ull,
            17798352913346777343ull,
            17818650908164588863ull,
            17839519802059482767ull,
            17861102319800729651ull,
            17881433694005393440ull,
            17902235685664691751ull,
            17923734575611444145ull,
            17944222751930785103ull,
            17964959409375634595ull,
            17986376631554325963ull,
            18007017934938781343ull,
            18027690789439833159ull,
            18049028257938777432ull,
            18069819099472758615ull,
            18090429646411508013ull,
            18111689230457574264ull,
            18132626105340701739ull,
            18153175805050640182ull,
            18174359330060692740ull,
            18195438815636345890ull,
            18215929094224398635ull,
            18237038342832094069ull,
            18258257096662166825ull,
            18278689346810878068ull,
            18299726059869396625ull,
            18321080817854176026ull,
            18341456399605092833ull,
            18362422277166368345ull,
            18383909851708478456ull,
            18404230093227174134ull,
            18425126795498173235ull,
            0ull,
            20266198323167232ull,
            41095346599755776ull,
            62628182318120960ull,
            83052710315687936ull,
            103815887894609920ull,
            125266260240891904ull,
            145845407061114880ull,
            166544160130596864ull,
            187914001840078848ull,
            208644143604301824ull,
            229279982113783808ull,
            250571180623265792ull,
            271448778387488768ull,
            292023176896970752ull,
            313237575406452736ull,
            334259173170675712ull,
            354773571680157696ull,
            375912970189639680ull,
            397075192953862656ull,
            417530997713344640ull,
            438597154035326624ull,
            459896705901112100ull,
            480295290201609709ull,
            501289920949861224ull,
            522723583266391329ull,
            543066288212412009ull,
            563991069767567364ull,
            585555699321152770ull,
            605843834585067075ull,
            626700404037589460ull,
            648267516225871945ull,
            668627775842343981ull,
            689417731913388857ull,
            710901577374824455ull,
            731417962104134404ull,
            752142866044830149ull,
            773545396343329335ull,
            794214247003145058ull,
            814875623472796731ull,
            836198744432490825ull,
            857016487602566094ull,
            877615825526276289ull,
            898861398303543538ull,
            919824544315669143ull,
            940363297721858365ull,
            961533139852224396ull,
            982638280827289784ull,
            1003117869665587429ull,
            1024213756086088991ull,
            1045457564017150259ull,
            1065879374957116288ull,
            1086903039004703328ull,
            1108282263884979324ull,
            1128647651096105883ull,
            1149600785482643586ull,
            1171112253477387089ull,
            1191422539390818853ull,
            1212306797155238063ull,
            1233908519733391579ull,
            1254203884868855433ull,
            1275020880306987051ull,
            1296538524977281077ull,
            1316991536189981473ull,
            1337742845762597866ull,
            1359178383100997860ull,
            1379785345560999567ull,
            1400472508780573746ull,
            1421827863177670975ull,
            1442585168652615367ull,
            1463209688949296761ull,
            1484486739692778007ull,
            1505390864518252367ull,
            1525954210085546274ull,
            1547154792417293163ull,
            1568202295514769443ull,
            1588705900135395883ull,
            1609831806283808438ull,
            1631019327225036594ull,
            1651464591077433086ull,
            1672517571265558206ull,
            1693841828382325303ull,
            1714230118828247236ull,
            1735211882258279158ull,
            1756669670796471001ull,
            1777002323150132624ull,
            1797914538964839156ull,
            1819502729281766104ull,
            1839781047560954766ull,
            1860625345782570098ull,
            1882177118932218767ull,
            1902566139246129209ull,
            1923344111693241415ull,
            1944812977624761177ull,
            1965357448972663320ull,
            1986070650155612318ull,
            2007458552006928069ull,
            2028154831005212731ull,
            2048804779000502346ull,
            2070113614367243869ull,
            2090958143024105210ull,
            2111546320328321208ull,
            2132777942331220710ull,
            2153767246045285840ull,
            2174295100409000260ull,
            2195451318736272789ull,
            2216582004342138493ull,
            2237050949584269340ull,
            2258133531509562403ull,
            2279402285369139606ull,
            2299813702172223996ull,
            2320824373548708987ull,
            2342227959687301325ull,
            2362583196374129408ull,
            2383523642605294016ull,
            2405058900891362072ull,
            2425359274183408606ull,
            2446231141171096277ull,
            2467817375278335371ull,
            2488141781296763767ull,
            2508946676366993492ull,
            2530449195577410153ull,
            2550930567027380610ull,
            2571670059834467810ull,
            2593090826215956315ull,
            2613725484220167065ull,
            2634401107629654143ull,
            2655742037264142495ull,
            2676526389168978531ull,
            2697139640119871740ull,
            2718402604181117755ull,
            2739333141535783173ull,
            2759885481882580806ull,
            2781072307688707352ull,
            2802145604271721775ull,
            2822638461606707322ull,
            2843750933648068761ull,
            2864963643540017760ull,
            2885398411996280568ull,
            2906438272939238582ull,
            2927787128640694001ull,
            2948165169676329134ull,
            2969134121343502553ull,
            2990615931937054088ull,
            3010938575100982506ull,
            3031838279428522532ull,
            3053449928783886679ull,
            3073718472463726508ull,
            3094550552436155799ull,
            3116087052774321917ull,
            3136504709609762142ull,
            3157270750172903606ull,
            3178724701249459939ull,
            3199297137950418510ull,
            3219998686902927330ull,
            3241372023466192858ull,
            3262095612379571688ull,
            3282734181243572066ull,
            3304028792696202043ull,
            3324899991192022533ull,
            3345477056063338886ull,
            3366694787525113831ull,
            3387710136003787505ull,
            3408227138382248365ull,
            3429369791727953944ull,
            3450525911674257679ull,
            3470984259274539347ull,
            3492053594147520935ull,
            3513347186230182153ull,
            3533748253773648203ull,
            3554745988575610269ull,
            3576173830791433090ull,
            3596518960779415139ull,
            3617446773637022204ull,
            3639005719498510653ull,
            3659296222967465357ull,
            3680155752676288240ull,
            3701726565184946348ull,
            3722079886700714091ull,
            3742872733647052422ull,
            3764360192702604840ull,
            3784869801942945753ull,
            3805597529004045263ull,
            3827003588203049155ull,
            3847665822174418554ull,
            3868329955597589528ull,
            3889656522749182750ull,
            3910467804309447155ull,
            3931069834570578544ull,
            3952318772769622284ull,
            3973275608615916967ull,
            3993816991257869073ull,
            4014990119932938709ull,
            4036089098636684837ull,
            4056571255088032175ull,
            4077670351024845850ull,
            4098908141112821904ull,
            4119332459487406773ull,
            4140359257828267362ull,
            4161732605908655453ull,
            4182100441786401972ull,
            4203056637006214625ull,
            4224562365938567597ull,
            4244875043127995416ull,
            4265762289987409694ull,
            4287367748934307046ull,
            4307656108378376208ull,
            4328476022854588947ull,
            4349997316322484376ull,
            4370443486039682143ull,
            4391197646235424631ull,
            4412636746852732245ull,
            4433237028164782165ull,
            4453926975196002922ull,
            4475285809357658373ull,
            4496036590274056099ull,
            4516663829136798604ull,
            4537944278087856239ull,
            4558842031274124869ull,
            4579408031691087830ull,
            4600611932584921036ull,
            4621653213378485472ull,
            4642159410625741847ull,
            4663288557557441821ull,
            4684470002030006066ull,
            4704917797744345855ull,
            4725973942759900095ull,
            4747292265825237591ull,
            4767683028792588525ull,
            4788667882874406696ull,
            4810119876440499321ull,
            4830454943365868951ull,
            4851370177395210493ull,
            4872952708559696798ull,
            4893233384819069062ull,
            4914080630515913895ull,
            4935636088009599441ull,
            4956018200178440739ull,
            4976799051019331755ull,
            4998271514943075030ull,
            5018809240055558086ull,
            5039525252169931703ull,
            5060916667685528229ull,
            5081606358563286439ull,
            5102259051608795409ull,
            5123571318288311125ull,
            5144409413233720853ull,
            5165000271251041691ull,
            5186235244145322241ull,
            5207218264938047905ull,
            5227748737185653769ull,
            5248908227867790603ull,
            5270032777808285735ull,
            5290504279577654321ull,
            5311590057161994557ull,
            5332852819160858310ull,
            5353266732572573304ull,
            5374280524709846550ull,
            5395678259421960909ull,
            5416035934203154817ull,
            5436979428052276705ull,
            5458508972054674861ull,
            5478811726298250520ull,
            5499686569475349598ull,
            5521276523819352949ull,
            5541593954393848361ull,
            5562401755899050164ull,
            5583907908153181920ull,
            5604382467646186572ull,
            5625124798768676191ull,
            5646549113044417719ull,
            5667177118746904051ull,
            5687855513948776303ull,
            5709199908323746123ull,
            5729977763840179407ull,
            5750593721619573763ull,
            5771860069216446211ull,
            5792784262441812066ull,
            5813339246175817850ull,
            5834529376215954585ull,
            5855596477360199904ull,
            5876091916128005912ull,
            5897207614960392925ull,
            5918414274619168970ull,
            5938851564005920509ull,
            5959894576111989436ull,
            5981237523382611894ull,
            6001618026264427427ull,
            6022590055239326348ull,
            6044066095880892567ull,
            6064391143191481533ull,
            6085293852702347245ull,
            6106899867338975732ull,
            6127170758818288753ull,
            6148005773540059533ull,
            6169545942314902512ull,
            6189956720831573622ull,
            6210725627360868884ull,
            6232183160895117465ull,
            6252748880487903071ull,
            6273453228235483959ull,
            6294830063292589573ull,
            6315547092530018243ull,
            6336188394592331188ull,
            6357486422542851873ull,
            6378351215105127285ull,
            6398930949115420754ull,
            6420152017000917094ull,
            6441161109685113152ull,
            6461680718644606352ull,
            6482826630216602356ull,
            6503976640988611544ull,
            6524437534078182606ull,
            6545510050812775938ull,
            6566797676904915137ull,
            6587201230277765362ull,
            6608202072366457646ull,
            6629624088419661309ull,
            6649971645975401340ull,
            6670902493292705883ull,
            6692455749542261561ull,
            6712748623682854919ull,
            6733611116731226121ull,
            6755185633414319627ull,
            6775532009603020999ull,
            6796327750435636985ull,
            6817818826849036471ull,
            6838321653543414130ull,
            6859052206665331663ull,
            6880461798440358083ull,
            6901117408831685242ull,
            6921784302079873816ull,
            6943114319012739038ull,
            6963919132233118443ull,
            6984523857635868581ull,
            7005776164761935759ull,
            7026726683870061497ull,
            7047270698486250664ull,
            7068447117129116625ull,
            7089539927143244643ull,
            7110024653881932860ull,
            7131126962677922635ull,
            7152358728654943503ull,
            7172785557075759698ull,
            7193815492974409447ull,
            7215182958133942864ull,
            7235553245228712164ull,
            7256512504469803293ull,
            7278012488362259122ull,
            7298327559318310751ull,
            7319217798386004791ull,
            7340826997593251844ull,
            7361108344049165315ull,
            7381931180603776259ull,
            7403456126669669444ull,
            7423895447765621419ull,
            7444652461553549653ull,
            7466095129161089451ull,
            7486688722366454027ull,
            7507381456108793677ull,
            7528743773659347745ull,
            7549488023221560564ull,
            7570117983481880113ull,
            7591401834179909054ull,
            7612293209090606487ull,
            7632861867122390780ull,
            7654069090034750651ull,
            7675104142043577589ull,
            7695612934617807922ull,
            7716745325708225343ull,
            7737920687383194375ull,
            7758371017596532169ull,
            7779430330735833916ull,
            7800742713569144837ull,
            7821135951633173511ull,
            7842123899585838856ull,
            7863570092144093029ull,
            7883907576156062014ull,
            7904825831543652750ull,
            7926402697661421817ull,
            7946685734356926263ull,
            7967535930598936325ull,
            7989095076274078406ull,
            8009470273102688700ull,
            8030254005335342635ull,
            8051730070998789557ull,
            8072261042849328273ull,
            8092979868822845366ull,
            8114374801662371235ull,
            8135057897557761926ull,
            8155713338512590695ull,
            8177029040078756161ull,
            8197860694611697609ull,
            8218454236134213563ull,
            8239692563409988010ull,
            8260669294737412618ull,
            8281202387595560588ull,
            8302365154040875056ull,
            8323483561925412126ull,
            8343957622884763237ull,
            8365046599456581630ull,
            8386303363353923839ull,
            8406719775974606143ull,
            8427736692123088527ull,
            8449128569314185753ull,
            8469488684729136799ull,
            8490435229370455111ull,
            8511959053137484972ull,
            8532264190812464088ull,
            8553142013278817486ull,
            8574735691734388737ull,
            8595046139599694337ull,
            8615856850567058561ull,
            8637366639648893345ull,
            8657834380089954821ull,
            8678579552484087430ull,
            8700007418349382695ull,
            8720628764821455768ull,
            8741309934702666879ull,
            8762657797426810270ull,
            8783429149788543107ull,
            8804047817215729316ull,
            8825317551872341580ull,
            8846235394360695280ull,
            8866793024235122796ull,
            8887986461950786695ull,
            8909047361203418580ull,
            8929545384092730185ull,
            8950664313076999196ull,
            8971864916200996497ull,
            8992304729143905845ull,
            9013350895695172035ull,
            9034687928381049626ull,
            9055070895673175520ull,
            9076046005160962392ull,
            9097516269840863703ull,
            9117843723802146381ull,
            9138749441626379232ull,
            9160349815675444332ull,
            9180623057399575431ull};
      }
      std::array<uint64_t, lookup_dbl_pow5_table_len_ * 2> ret{};
      uint1024_t val(1);
      constexpr auto one = big_float_t<version_v>::float_from_i(1);
      for (uintlen_t i{1}; i < lookup_dbl_pow5_table_len_; i++) {
        val *= uint64_t(5);
        auto pow5_to_i = big_float_t<version_v>::float_from_big(val);
        ret[lookup_dbl_pow5_table_len_ + i] =
            pos_df_to_data_table_impl_(pow5_to_i);
        ret[lookup_dbl_pow5_table_len_ - i] =
            pos_df_to_data_table_impl_(one / pow5_to_i);
      }
      val *= uint64_t(5);
      ret[0] = pos_df_to_data_table_impl_(
          one / big_float_t<version_v>::float_from_big(val));
      ret[lookup_dbl_pow5_table_len_] = pos_df_to_data_table_impl_(one);
      return ret;
    }();
    static inline constexpr const uint64_t *const lookup_dbl_pow5_table_ptr_ =
        lookup_dbl_pow5_table_.data() + lookup_dbl_pow5_table_len_;
    MJZ_CX_FN big_float_t<version_v> static pos_real_dbl_to_bf_impl_(
        double val) noexcept {
      // In the IEEE 754 standard binary64
      const uint64_t u64_val = std::bit_cast<uint64_t>(val);
      constexpr uint64_t exp_mask = ((uint64_t(1) << 11) - 1) << 52;
      constexpr uint64_t mantisa_mask = ((uint64_t(1) << 52) - 1);
      asserts(asserts.assume_rn, !(u64_val >> 63));
      // no nanny or infs
      asserts(asserts.assume_rn, (u64_val & exp_mask) != exp_mask);
      const bool is_subnormal = !(u64_val & exp_mask);
      const int64_t exponent =
          int64_t(u64_val >> 52) - 1023 - 52 + is_subnormal;
      const int64_t coeffient =
          int64_t((mantisa_mask & u64_val) | (uint64_t(!is_subnormal) << 52));
      big_float_t<version_v> ret{};
      ret.m_coeffient = coeffient;
      ret.m_exponent = exponent;
      return ret;
    }
    MJZ_CX_FN int64_t static exponent_log10_and_component_(
        big_float_t<version_v> &val) noexcept {
      big_float_t<version_v> f_val = val;
      if (f_val.m_coeffient == 0) {
        return 0;
      }
      asserts(asserts.assume_rn, 0 < f_val.m_coeffient);
      int64_t exponent_log10{};
      if (big_float_t<version_v>::float_from_i(10) <= f_val) {
        for (intlen_t i{intlen_t(max_pow_pow10_double - 1)}; 0 <= i; i--) {
          if (powers_of_ten_table[size_t(i)][0] <= f_val) {
            exponent_log10 += int64_t(1) << i;
            f_val = f_val * powers_of_ten_table[size_t(i)][1];
          }
        }
      } else if (f_val < big_float_t<version_v>::float_from_i(1)) {
        for (intlen_t i{intlen_t(max_pow_pow10_double - 1)}; 0 <= i; i--) {
          if (f_val <= powers_of_ten_table[size_t(i)][1]) {
            exponent_log10 -= int64_t(1) << i;
            f_val = f_val * powers_of_ten_table[size_t(i)][0];
          }
        }
        if (f_val < big_float_t<version_v>::float_from_i(1)) {
          exponent_log10 -= 1;
          f_val = f_val * powers_of_ten_table[0][0];
        }
      }
      val = f_val;
      asserts(asserts.assume_rn,
              !(f_val < big_float_t<version_v>::float_from_i(1) ||
                big_float_t<version_v>::float_from_i(10) <= f_val));
      return exponent_log10;
    }
    // 1+floor(log_10(x)) , x=0 -> 0
    MJZ_CX_AL_FN static int
    dec_width_dbl_(const big_float_t<version_v> x_pos_real_) noexcept {
      uint64_t x = uint64_t(x_pos_real_.m_coeffient);
      const int32_t log2_exp = int32_t(x_pos_real_.m_exponent);
      const bool had_1bit = std::has_single_bit(x);
      const int32_t log2_ceil =
          int32_t(std::bit_width(x)) - had_1bit + log2_exp;
      const int32_t log10_2_bx = 19729;
      const int32_t bx = 16;
      bool is_neg_log = log2_ceil < 0;
      const int32_t correct_or_1_plus_correct_abs =
          int32_t((uint32_t(is_neg_log ? +(!had_1bit) - log2_ceil : log2_ceil) *
                   log10_2_bx) >>
                  bx);
      const int32_t correct_or_1_plus_correct =
          is_neg_log ? -correct_or_1_plus_correct_abs
                     : correct_or_1_plus_correct_abs;
      big_float_t<version_v> dbl = data_table_to_bf_impl_(
          *(lookup_dbl_pow5_table_ptr_ + correct_or_1_plus_correct));
      dbl.m_exponent += correct_or_1_plus_correct;

      const bool is_correct = dbl <= x_pos_real_;
      return correct_or_1_plus_correct + is_correct;
    }

    MJZ_CX_FN int64_t static exponent_log10_and_component_aprox_(
        big_float_t<version_v> &val) noexcept {
      constexpr const big_float_t<version_v> inv_ten =
          *big_float_t<version_v>::float_from(0.1);
      constexpr const big_float_t<version_v> ten =
          big_float_t<version_v>::float_from_i(10);
      constexpr const big_float_t<version_v> one =
          big_float_t<version_v>::float_from_i(1);
      if constexpr (true) {
        if (val.m_coeffient == 0) {
          return 0;
        }
        big_float_t<version_v> dbl{};
        dbl.m_coeffient = val.m_coeffient;
        dbl.m_exponent = val.m_exponent;
        int64_t ret = int64_t(dec_width_dbl_(dbl)) - 1;
        val = val * data_table_to_bf_impl_(*(lookup_dbl_pow5_table_ptr_ - ret));
        val.m_exponent -= ret;

        uint64_t v = uint64_t(val.m_coeffient);
        const int shift_amount =
            std::countl_zero(v) -
            1; // making the bit past the signed 1 , so the value is always
               // bigger or eq to 2^62 and less than 2^63
        val.m_coeffient = int64_t(v <<= shift_amount);
        val.m_exponent -= shift_amount;
        asserts(asserts.assume_rn, val.m_exponent < 0);
        uint64_t abs_val = uint64_t(-val.m_exponent);
        bool less_than_1{true};
        bool more_than_eq_10{};
        if ((abs_val & 63) == abs_val) {
          v >>= abs_val;
          less_than_1 = v < 1;
          more_than_eq_10 = 10 <= v;
        }
        if constexpr (false) {
          // i dont think this should trigger
          asserts(
              asserts.believe_rn, !(less_than_1 || more_than_eq_10),
              "exponent_log10_and_component_aprox_: why did the logic fail?  "
              "was comparison imprecise?!!!");
        }
        if (more_than_eq_10) {
          val = val * inv_ten;
          ret++;
          return ret;
        }
        if (less_than_1) {
          val = val * ten;
          ret--;
        }
        return ret;
      }

      big_float_t<version_v> f_val = val;
      if (f_val.m_coeffient == 0) {
        return 0;
      } // based on desmos , log10_floor_prox is either floor(log10(x)) or
        // floor(log10(x))+1 or floor(log10(x))-1

      /*
      g\left(x\right)=x-1,
      f\left(x\right)=\operatorname{floor}\left(\frac{\log\left(x\right)}{\log\left(2\right)}\right),
      k\left(x\right)=x-\operatorname{floor}\left(x\right),
      m\left(x\right)=\frac{\operatorname{floor}\left(2^{32+k\left(\frac{\log\left(x\right)}{\log2}\right)}\right)}{2^{32}},
      h\left(x\right)=f\left(x\right)+g\left(m\left(x\right)\right),

      graph:

      \operatorname{floor}\left(\log
      x\right)-\operatorname{floor}\left(h\left(x\right)\cdot\log2\right)

      */
      asserts(asserts.assume_rn, 0 < f_val.m_coeffient);
      const int cnt = std::countl_zero(uint64_t(f_val.m_coeffient)) - 1;
      f_val.m_coeffient <<= cnt;
      f_val.m_exponent -= cnt;
      int64_t log2_floor = f_val.m_exponent + 62;
      asserts(asserts.assume_rn, int32_t(log2_floor) == log2_floor);
      int64_t mantisa_ = int64_t(uint32_t(uint64_t(f_val.m_coeffient) >>
                                          30) /* the msb goes away*/) +
                         (log2_floor << 32);
      big_float_t<version_v> log2_val{};
      log2_val.m_coeffient = mantisa_;
      log2_val.m_exponent = -32;
      constexpr const big_float_t<version_v> log10_2 =
          *big_float_t<version_v>::float_from(
              0.30102999566398119521373889472449);

      const big_float_t<version_v> log10_val = log2_val * log10_2;

      asserts(asserts.assume_rn, log10_val.m_exponent < 64);
      const int64_t log10_floor_prox =
          log10_val.m_exponent <= -64
              ? 0
              : (log10_val.m_exponent < 0
                     ? log10_val.m_coeffient >> (-log10_val.m_exponent)
                     : log10_val.m_coeffient << log10_val.m_exponent);

      const int64_t abs_log10_floor_prox{
          std::max(log10_floor_prox, -log10_floor_prox)};
      double inv_pow5_of_log10_floor_prox_d{1.0};
      for (uintlen_t i{}; i < max_pow_pow10_double; i++) {
        inv_pow5_of_log10_floor_prox_d = branchless_teranary(
            !!((int64_t(1) << i) & abs_log10_floor_prox),
            inv_pow5_of_log10_floor_prox_d *
                powers_of_5_table[abs_log10_floor_prox == log10_floor_prox][i],
            inv_pow5_of_log10_floor_prox_d);
      }
      big_float_t<version_v> inv_pow10_of_log10_floor_prox =
          pos_real_dbl_to_bf_impl_(inv_pow5_of_log10_floor_prox_d);
      inv_pow10_of_log10_floor_prox.m_exponent -= log10_floor_prox;
      f_val = f_val * inv_pow10_of_log10_floor_prox;
      int64_t ret{};
      if (ten <= f_val) {
        f_val = f_val * inv_ten;
        ret = log10_floor_prox + 1;
      } else if (f_val < one) {
        f_val = f_val * ten;
        ret = log10_floor_prox - 1;
      } else {
        ret = log10_floor_prox;
      }
      val = f_val;
      asserts(asserts.assume_rn, int32_t(ret) == ret);
      return ret;
    }
    constexpr static auto const fn_number_extract =
        [](uintN_t<version_v, 128> number) noexcept {
          number.nth_word(1) = 0;
          number <<= 1;
          number += number << 2;
          return number;
        };

    MJZ_CX_AL_FN static uintlen_t from_dec_positive_float_fill_sientific_impl_(
        char *const f_buf, const uintlen_t f_len,
        big_float_t<version_v> /* normalized */ f_val, int64_t exponent_log10,
        uint8_t f_accuracacy, bool upper_case,
        char (&buffer_1_)[64 /*do not reduce*/]) noexcept {
      char *const buffer_ = buffer_1_;
      char *ptr = buffer_;
      if (0 < f_val.m_exponent) {
        f_val.m_coeffient <<= f_val.m_exponent;
        f_val.m_exponent = 0;
      }
      f_accuracacy = std::min<uint8_t>(f_accuracacy, 32);
      uintN_t<version_v, 128> number{0 /*float error*/,
                                     uint64_t(f_val.m_coeffient)};
      number >>= uintlen_t(-f_val.m_exponent);
      *ptr++ = char(number.nth_word(1) + '0');
      *ptr++ = '.';
      constexpr uintN_t<version_v, 128> ten_p1(10);
      constexpr uintN_t<version_v, 128> ten_p2(100);
      {
        uintlen_t i{};
        if (f_accuracacy & 1) {
          number.nth_word(1) = 0;
          number *= ten_p1;
          *ptr++ = char(char(number.nth_word(1)) | '0');
        }
        f_accuracacy >>= 1;
        for (; i < f_accuracacy; i++) {
          number.nth_word(1) = 0;
          number *= ten_p2;
          cpy_bitcast(
              ptr,
              details_ns ::radix_ascii_p2_v_[uint32_t(number.nth_word(1))]);
          ptr += 2;
        }
      }
      bool needs_rounding{(uint64_t(1) << 63) < number.nth_word(0)};
      if (number.nth_word(0) == (uint64_t(1) << 63)) {
        needs_rounding = !!(number.nth_word(1) & 1);
      }
      if (needs_rounding) {
        ptr--;
        while (*ptr == '9') {
          ptr--;
        }
        if (*ptr == '.') {
          char *dot_ptr{ptr--};
          while (*ptr == '9') {
            if (ptr != buffer_) {
              *ptr-- = '0';
              continue;
            }
            *ptr = '0';
            exponent_log10++;
            break;
          }
          (*ptr)++;
          ptr = --dot_ptr;
        } else {
          (*ptr)++;
        }
        ptr++;
      } else {
        ptr--;
        while (*ptr == '0') {
          ptr--;
        }
        if (*ptr == '.') {
          ptr--;
        }
        ptr++;
      }
      *ptr++ = upper_case ? 'E' : 'e';
      if (exponent_log10 < 0) {
        *ptr++ = '-';
        exponent_log10 = -exponent_log10;
      } else {
        *ptr++ = '+';
      }
      asserts(asserts.assume_rn, exponent_log10 < 512);
      uint32_t ret_0_ = details_ns::iota_3digits(uint16_t(exponent_log10));
      const size_t num_high_0ch =
          std::min<size_t>(2, size_t((std::endian::big == std::endian::native
                                          ? std::countl_zero(ret_0_)
                                          : std::countr_zero(ret_0_)) >>
                                     3));
      ret_0_ |= std::bit_cast<uint64_t>(
          std::array{'0', '0', '0', '0', '0', '0', '0', '0'});
      if constexpr (std::endian::big != std::endian::native) {
        ret_0_ >>= num_high_0ch << 3;
      } else {
        ret_0_ <<= num_high_0ch << 3;
      }
      cpy_bitcast(ptr, ret_0_);
      ptr += 4 - num_high_0ch;
      if (f_len < uintlen_t(ptr - buffer_))
        return {};
      memcpy(f_buf, buffer_, uintlen_t(ptr - buffer_));
      return uintlen_t(ptr - buffer_);
    }
    MJZ_NCX_FN static uintlen_t
    ncx_from_dec_positive_float_fill_sientific_impl_(
        char *const f_buf, const uintlen_t f_len,
        big_float_t<version_v> /* normalized */ f_val, int64_t exponent_log10,
        uint8_t f_accuracacy, bool upper_case) noexcept {
      MJZ_DISABLE_ALL_WANINGS_START_;
      struct buffer_0_t_ {
        MJZ_NCX_FN buffer_0_t_() noexcept {} // ctor does not initialize 'i'
        alignas(16) char buffer_0_[64 /*do not reduce*/];
      } a;
      MJZ_DISABLE_ALL_WANINGS_END_;
      return from_dec_positive_float_fill_sientific_impl_(
          f_buf, f_len, f_val, exponent_log10, f_accuracacy, upper_case,
          a.buffer_0_);
    }
    MJZ_CX_FN static uintlen_t from_dec_positive_float_fill_sientific(
        char *const f_buf, const uintlen_t f_len,
        big_float_t<version_v> /* normalized */ f_val, int64_t exponent_log10,
        uint8_t f_accuracacy, bool upper_case) noexcept {
      MJZ_IF_CONSTEVAL {
        alignas(16) char buffer_0_[64 /*do not reduce*/]{};
        return from_dec_positive_float_fill_sientific_impl_(
            f_buf, f_len, f_val, exponent_log10, f_accuracacy, upper_case,
            buffer_0_);
      }
      else {
        return ncx_from_dec_positive_float_fill_sientific_impl_(
            f_buf, f_len, f_val, exponent_log10, f_accuracacy, upper_case);
      }
    }
    MJZ_DEPRECATED
    MJZ_CX_FN static uintlen_t from_dec_positive_float_fill_general(
        char *const f_buf, const uintlen_t f_len,
        big_float_t<version_v> /* normalized */ f_val, int64_t exponent_log10,
        uint8_t f_accuracacy) noexcept {
      char *ptr = f_buf;
      const char *const ptr_end = f_buf + f_len;
      big_float_t<version_v> frac_ = f_val;

      uintN_t<version_v, 128> number{0 /*float error*/,
                                     uint64_t(frac_.m_coeffient)};
      number >>= uintlen_t(-frac_.m_exponent);
      int64_t number_of_chars_rem =
          std::max(exponent_log10, -exponent_log10) + 1 + f_accuracacy;
      if (ptr_end - ptr < number_of_chars_rem + 2) {
        return {};
      }
      if (0 <= exponent_log10) {
        for (; 0 <= exponent_log10; exponent_log10--) {
          *ptr++ = char(number.nth_word(1) + '0');
          number = fn_number_extract(number);
          if (!number.nth_word(0)) {
            if (ptr_end - ptr < exponent_log10) {
              return {};
            }
            memset(ptr, uintlen_t(exponent_log10), '0');
            ptr += exponent_log10;
            return uintlen_t(ptr - f_buf);
          }
        }
        number_of_chars_rem -= exponent_log10;
      } else {
        *ptr++ = '0';
        number_of_chars_rem -= 1;
      }
      if (!number_of_chars_rem)
        return uintlen_t(ptr - f_buf);
      *ptr++ = '.';
      auto remove_stupid_zeros = [&ptr]() noexcept {
        ptr--;
        while (*ptr == '0') {
          ptr--;
        }
        if (*ptr == '.') {
          ptr--;
        }
        ptr++;
      };
      if (exponent_log10 < 0) {
        memset(ptr, uintlen_t(-exponent_log10), '0');
        number_of_chars_rem += exponent_log10;
        ptr -= exponent_log10;
        exponent_log10 = 0;
        ptr--;
      }

      for (; number_of_chars_rem; number_of_chars_rem--) {
        *ptr++ = char(number.nth_word(1) + '0');
        number = fn_number_extract(number);
        if (!number.nth_word(0)) {
          remove_stupid_zeros();
          return uintlen_t(ptr - f_buf);
        }
      }

      if (!((uint64_t(1) << 63) < number.nth_word(0))) {
        // remove_stupid_zeros();
        return uintlen_t(ptr - f_buf);
      }
      ptr--;
      while (*ptr == '9') {
        ptr--;
      }
      if (*ptr != '.') {
        (*ptr++)++;
        return uintlen_t(ptr - f_buf);
      }
      char *dot_ptr{ptr--};
      while (*ptr == '9') {
        if (ptr != f_buf) {
          *ptr-- = '0';
          continue;
        }
        memomve_overlap(ptr + 1, ptr, uintlen_t(dot_ptr - ptr));
        dot_ptr++;
        break;
      }
      (*ptr++)++;
      return uintlen_t(/*dont include dot*/ dot_ptr - f_buf);
    }

    MJZ_CX_FN static uintlen_t from_dec_float_fill(
        char *f_buf, uintlen_t f_len, double val,
        const uint8_t f_accuracacy = 6, bool upper_case = true,
        floating_format_e floating_format = floating_format_e::general,
        bool add_prefix = true) noexcept {
      if (!f_len || !f_buf) {
        return {};
      }
      // IEEE 754 double-precision binary floating-point format: binary64
      const uint64_t bval = std::bit_cast<uint64_t>(val);

      const uint64_t sign_mask = uint64_t(1) << 63;
      uintlen_t ret_{};
      if (bval & sign_mask) {
        *f_buf++ = '-';
        f_len--;
        ret_++;
        val = -val;
      }
      const uint64_t exp_mask = ((uint64_t(1) << 11) - 1) << 52;
      const uint64_t mantisa_mask = ((uint64_t(1) << 52) - 1);
      const uint64_t sleepy_nan_mask = (uint64_t(1) << 51);
      if ((exp_mask & bval) == exp_mask) {
        // from: charconv standard header Copyright (c) Microsoft Corporation.
        // SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
        const char *str_ptr_{};
        size_t str_len_{};
        const uint64_t mantisa = bval & mantisa_mask;
        if (mantisa == 0) {
          str_ptr_ = "inf";
          str_len_ = 3;
        } else if (bool(bval & sign_mask) && mantisa == sleepy_nan_mask) {
          str_ptr_ = "nan(ind)";
          str_len_ = 8;
        } else if (bool(mantisa & sleepy_nan_mask)) {
          str_ptr_ = "nan";
          str_len_ = 3;
        } else {
          str_ptr_ = "nan(snan)";
          str_len_ = 9;
        }
        if (f_len < str_len_) {
          return 0;
        }
        memcpy(f_buf, str_ptr_, str_len_);
        return ret_ + str_len_;
      }
      big_float_t<version_v> f_val{pos_real_dbl_to_bf_impl_(val)};
      if (f_val.m_coeffient == 0) {
        *f_buf = '0';
        return ret_ + 1;
      }

      if (floating_format == floating_format_e::hex) {
        uintlen_t ret =
            from_float_fill_hex(f_buf, f_len, val, upper_case, '.', add_prefix);
        return ret ? ret_ + ret : 0;
      }
      int64_t exponent_log10 = exponent_log10_and_component_aprox_(f_val);
      if (floating_format_e::general == floating_format) {
        floating_format =
            (exponent_log10 < int64_t(-4) ||
             int64_t(f_accuracacy) < exponent_log10 ||
             f_len < numeric_fill_size_t{exponent_log10, f_accuracacy}
                         .number_of_chars)
                ? floating_format_e::scientific
                : floating_format_e::fixed;
      }
      if (floating_format_e::scientific == floating_format) {
        uintlen_t ret = from_dec_positive_float_fill_sientific(
            f_buf, f_len, f_val, exponent_log10, f_accuracacy, upper_case);

        return ret ? ret_ + ret : 0;
      } else {
        uintlen_t ret = from_dec_positive_float_fill_general_parallel(
            f_buf, f_len, f_val, exponent_log10, f_accuracacy);
        return ret ? ret_ + ret : 0;
      }
    }
    /*
    2 u64 muls (*10000,*(1/10000)).
    2 u64 muls (*100,*(1/100)).
    2 u64 muls (*10,*(1/10)).

    */
    template <bool native_endian = true>
    MJZ_CX_AL_FN static uint64_t
    dec_from_uint_backwards_parallel_less_than_pow10_8_pair_impl_(
        const uint32_t lower_half, const uint32_t upper_half) noexcept {
      asserts(asserts.assume_rn, upper_half < 10000 && lower_half < 10000);
      constexpr uint64_t inv25_16b = 2622;

      constexpr uint64_t inv5_8b = 52;

      constexpr uint64_t mask_16b =
          uint64_t(uint16_t(-1)) | (uint64_t(uint16_t(-1)) << 32);
      constexpr uint64_t mask_8b =
          uint64_t(uint8_t(-1)) | (uint64_t(uint8_t(-1)) << 16) |
          (uint64_t(uint8_t(-1)) << 32) | (uint64_t(uint8_t(-1)) << 48);

      /*
      D\left(x\right)=\operatorname{floor}\left(\frac{\operatorname{ceil}\left(\frac{2^{16}}{25}\right)\operatorname{floor}\left(x\right)}{2^{16}}\right)

      f\left(x\right)=D\left(\operatorname{floor}\left(\frac{x}{4}\right)\right)-\operatorname{floor}\left(\frac{x}{100}\right)

      \int_{0}^{100^{2}}f\left(x\right)dx=0

      */
      /*
      D\left(x\right)=\operatorname{floor}\left(\frac{\operatorname{ceil}\left(\frac{2^{8}}{5}\right)\operatorname{floor}\left(x\right)}{2^{8}}\right)

      f\left(x\right)=D\left(\operatorname{floor}\left(\frac{x}{2}\right)\right)-\operatorname{floor}\left(\frac{x}{10}\right)

      \int_{0}^{10^{2}}f\left(x\right)dx=0
      */
      if constexpr (native_endian) {
        const uint64_t div_2parellel_old =
            ((uint64_t(upper_half) << 32) | uint64_t(lower_half));

        const uint64_t div_2parallel =
            ((((div_2parellel_old >> 2) & mask_16b) * inv25_16b) >> 16) &
            mask_16b;

        const uint64_t modulo_2parallel =
            div_2parellel_old - 100 * div_2parallel;

        const uint64_t div_4parellel_old =
            modulo_2parallel | (div_2parallel << 16);

        const uint64_t div_4parellel =
            ((((div_4parellel_old >> 1) & mask_8b) * inv5_8b) >> 8) & mask_8b;

        const uint64_t modulo_4parallel =
            div_4parellel_old - 10 * div_4parellel;
        return modulo_4parallel | (div_4parellel << 8);
      } else {
        const uint64_t div_2parellel_old =
            (uint64_t(upper_half) | (uint64_t(lower_half) << 32));

        const uint64_t div_2parallel =
            ((((div_2parellel_old >> 2) & mask_16b) * inv25_16b) >> 16) &
            mask_16b;

        const uint64_t modulo_2parallel =
            div_2parellel_old - 100 * div_2parallel;

        const uint64_t div_4parellel_old =
            div_2parallel | (modulo_2parallel << 16);

        const uint64_t div_4parellel =
            ((((div_4parellel_old >> 1) & mask_8b) * inv5_8b) >> 8) & mask_8b;

        const uint64_t modulo_4parallel =
            div_4parellel_old - 10 * div_4parellel;
        return div_4parellel | (modulo_4parallel << 8);
      }
    }

    MJZ_CX_FN static uintlen_t
    dec_from_uint_backwards_parallel_less_than_pow10_8_impl_(
        char *end_ptr /*at leat 8 bytes in length in back*/,
        const uint32_t number_less_than_pow10_8) noexcept {
      asserts(asserts.assume_rn, number_less_than_pow10_8 < 100000000);

      constexpr uint64_t zero_8parallel_ascii =
          cpy_bitcast<uint64_t>("00000000");
      const uint64_t awnser_8parallel =
          details_ns::simd_8digit_conv_u64(uint64_t(number_less_than_pow10_8));
      const uint8_t num_0ch =
          uint8_t(std::min(std::countl_zero(awnser_8parallel) >> 3, 7));
      const uint64_t awnser_8parallel_ascii =
          awnser_8parallel | zero_8parallel_ascii;
      alignas(8) char awnser_8ch[8]{};
      cpy_bitcast(awnser_8ch, awnser_8parallel_ascii);
      if constexpr (version_v.is_LE()) {
        mem_byteswap(awnser_8ch, 8);
      }
      const uintlen_t count_len = 8 - uintlen_t(num_0ch);
      memcpy(end_ptr - 8, awnser_8ch, 8);
      return count_len;
    }

    MJZ_CX_FN static uintlen_t
    dec_from_uint_impl_parallel_impl_(char *out_buf, uintlen_t out_len,
                                      uint64_t number_0_,
                                      char *modolo10) noexcept {
      constexpr const uint64_t least_parrellel = 100000000;
      uintlen_t ret{};
      do {
        uint32_t less_least_parrellel{uint32_t(number_0_)};
        if (least_parrellel <= number_0_) {
          less_least_parrellel = uint32_t(number_0_ % least_parrellel);
          number_0_ = number_0_ / least_parrellel;
        } else {
          number_0_ = 0;
        }
        ret += dec_from_uint_backwards_parallel_less_than_pow10_8_impl_(
            modolo10 + 24 - ret, less_least_parrellel);
      } while (number_0_);
      if (out_len < ret)
        return 0;
      memcpy(out_buf, modolo10 + 24 - ret, ret);
      return ret;
    }

    template <std::unsigned_integral T>
    constexpr static const uintlen_t
        dec_from_uint_impl_semi_parallel_impl_count_max =
            sizeof(T) == 1 ? 1
                           : (sizeof(T) == 2 ? 1 : (sizeof(T) == 4 ? 2 : 3));
    template <std::unsigned_integral T>
    MJZ_CX_AL_FN static tuple_t<
        std::array<uint64_t,
                   dec_from_uint_impl_semi_parallel_impl_count_max<T>>,
        uintlen_t, uintlen_t>
    dec_from_uint_impl_semi_parallel_impl_(const T number_) noexcept {
      constexpr uint64_t zero_8parallel_ascii =
          cpy_bitcast<uint64_t>("00000000");
      constexpr uint64_t parallel_half = 10000;
      constexpr uint64_t parallel_full = parallel_half * parallel_half;
      constexpr uint64_t count_max =
          dec_from_uint_impl_semi_parallel_impl_count_max<T>;
      intlen_t iteration_count_backwards{count_max};
      std::array<uint64_t, count_max> str_int_buf{};
      uint64_t number_0_ = number_;
      for (size_t i{}; i < count_max; i++) {
        asserts(asserts.assume_rn, !!iteration_count_backwards);
        iteration_count_backwards--;
        uint64_t u64ch_{};
        uint32_t number_less_than_pow10_8{};
        if (number_0_ < parallel_full) {
          number_less_than_pow10_8 = uint32_t(number_0_);
          number_0_ = 0;
        } else {
          number_less_than_pow10_8 = uint32_t(number_0_ % parallel_full);
          number_0_ = number_0_ / parallel_full;
        }
        u64ch_ = details_ns::simd_8digit_conv_u64(
            uint64_t(number_less_than_pow10_8));

        const uint64_t u64ch = u64ch_;
        uint64_t u64ch_ascii = u64ch | zero_8parallel_ascii;
        str_int_buf[size_t(iteration_count_backwards)] = u64ch_ascii;
        if (number_0_)
          continue;
        const uint64_t num_high_0ch =
            uint64_t((version_v.is_BE() ? std::countl_zero(uint64_t(u64ch))
                                        : std::countr_zero(uint64_t(u64ch))) >>
                     3);
        const uintlen_t num_0ch{num_high_0ch +
                                (iteration_count_backwards << 3)};
        const uintlen_t num_ch =
            std::max<uintlen_t>(uintlen_t(sizeof(str_int_buf)) - num_0ch, 1);
        return {str_int_buf, uintlen_t(num_ch),
                uintlen_t(std::min<uintlen_t>(count_max * 8 - 1, num_0ch))};
      };

      return {};
    }

    template <std::unsigned_integral T>
    MJZ_CX_AL_FN static uintlen_t
    dec_from_uint_impl_semi_parallel(char *outbuf, uintlen_t outlen,
                                     T number_0_) noexcept {
      const auto [str_int_buf, num_ch, offset] =
          dec_from_uint_impl_semi_parallel_impl_(number_0_);
      if (outlen < num_ch)
        return 0;
      MJZ_IF_CONSTEVAL {
        auto temp = make_bitcast(str_int_buf);
        memcpy(outbuf, temp.data() + offset, num_ch);
        return num_ch;
      }
      memcpy(outbuf, reinterpret_cast<const char *>(&str_int_buf) + offset,
             num_ch);
      return num_ch;
    }
    struct numeric_fill_size_t {
      MJZ_CX_FN numeric_fill_size_t(intlen_t exponent_log10,
                                    uintlen_t accuracacy) noexcept {
        intlen_t nint = exponent_log10 + 1;
        intlen_t nnumeric = intlen_t(accuracacy) + 1;
        intlen_t n = nnumeric - nint;
        constexpr intlen_t zero = 0;
        num_zero_after_dot = uintlen_t(std::max(zero, -nint));
        num_zero_before_dot = uintlen_t(std::max(zero, -n));
        num_digit_after_dot = uintlen_t(std::max(zero, n));
        num_digit_before_dot = uintlen_t(std::max(zero, nint));
        if (!num_digit_before_dot) {
          num_digit_before_dot = num_zero_before_dot = 1;
        }
        if (num_digit_after_dot) {
          number_of_chars++;
        }
        number_of_chars += num_digit_before_dot + num_digit_after_dot;
        num_numeric_before_dot = num_digit_before_dot - num_zero_before_dot;
        num_numeric_after_dot = num_digit_after_dot - num_zero_after_dot;
      }
      uintlen_t num_digit_before_dot{};
      uintlen_t num_zero_before_dot{};
      uintlen_t num_numeric_before_dot{};

      uintlen_t num_digit_after_dot{};
      uintlen_t num_zero_after_dot{};
      uintlen_t num_numeric_after_dot{};

      uintlen_t number_of_chars{};
    };
    MJZ_CX_FN static uintlen_t from_dec_positive_float_fill_general_parallel(
        char *const f_buf, const uintlen_t f_len,
        big_float_t<version_v> /* normalized */ f_val, int64_t exponent_log10,
        uint8_t f_accuracacy) noexcept {
      char *ptr = f_buf;
      const char *const ptr_end = f_buf + f_len;
      big_float_t<version_v> frac_ = f_val;

      constexpr uintN_t<version_v, 128> ten_p1(10);
      constexpr uintN_t<version_v, 128> ten_p2(100);
      uintN_t<version_v, 128> number{0 /*float error*/,
                                     uint64_t(frac_.m_coeffient)};
      number >>= uintlen_t(-frac_.m_exponent);

      numeric_fill_size_t nfc{exponent_log10, f_accuracacy};

      if (uintlen_t(ptr_end - ptr) < nfc.number_of_chars + 2) {
        return {};
      }
      uint64_t buf{};
      uintlen_t buf_len{};
      auto push_buf = [&](auto chs) noexcept {
        const auto ubuf =
            uint64_t(std::bit_cast<uint_sizeof_t<sizeof(chs)>>(chs));
        if constexpr (std::endian::big == std::endian::native) {
          buf <<= sizeof(chs) * 8;
          buf |= ubuf;
        } else {
          buf >>= sizeof(chs) * 8;
          buf |= ubuf << (64 - sizeof(chs) * 8);
        }
        buf_len += sizeof(chs);
      };
      auto pop_buf = [&](auto &chs) noexcept {
        uint64_t ubuf{};

        buf_len -= sizeof(chs);
        if constexpr (std::endian::big == std::endian::native) {
          ubuf = buf >> (buf_len * 8);
        } else {
          ubuf = (buf << (buf_len * 8)) >> (64 - sizeof(chs) * 8);
        }
        chs = std::bit_cast<std::remove_cvref_t<decltype(chs)>>(
            uint_sizeof_t<sizeof(chs)>(ubuf));
      };

      if (nfc.number_of_chars & 1) {
        push_buf(char(char(number.nth_word(1)) | '0'));
      } else {
        number *= ten_p1;
        push_buf(details_ns::radix_ascii_p2_v_[uint32_t(number.nth_word(1))]);
      }

      if (nfc.num_numeric_before_dot) {
        if (nfc.num_numeric_before_dot & 1) {
          pop_buf(*ptr++);
        }
        nfc.num_numeric_before_dot >>= 1;
        for (uintlen_t i{}; i < nfc.num_numeric_before_dot; i++) {
          number.nth_word(1) = 0;
          number *= ten_p2;
          push_buf(
              details_ns ::radix_ascii_p2_v_[uint32_t(number.nth_word(1))]);
          uint16_t b_{};
          pop_buf(b_);
          cpy_bitcast(ptr, b_);
          ptr += 2;
        }
      }

      if (!nfc.num_digit_after_dot) {
        memset(ptr, nfc.num_zero_before_dot, '0');
        ptr += nfc.num_zero_before_dot;
      } else {
        memset(ptr, nfc.num_zero_before_dot + 1 + nfc.num_zero_after_dot, '0');
        ptr += nfc.num_zero_before_dot;
        *ptr++ = '.';
        ptr += nfc.num_zero_after_dot;
      }

      if (nfc.num_numeric_after_dot) {
        if (nfc.num_numeric_after_dot & 1) {
          if (buf_len) {
            pop_buf(*ptr++);
          } else {
            number.nth_word(1) = 0;
            number *= ten_p1;
            *ptr++ = char(char(number.nth_word(1)) | '0');
          }
        }
        nfc.num_numeric_after_dot >>= 1;
        for (uintlen_t i{}; i < nfc.num_numeric_after_dot; i++) {
          number.nth_word(1) = 0;
          number *= ten_p2;
          push_buf(
              details_ns ::radix_ascii_p2_v_[uint32_t(number.nth_word(1))]);
          uint16_t b_{};
          pop_buf(b_);
          cpy_bitcast(ptr, b_);
          ptr += 2;
        }
      }

      bool needs_rounding{};

      if (!buf_len) {
        number.nth_word(1) = 0;
        const uint64_t w0_{number.nth_word(0)};
        const bool last_odd_{ptr != f_buf && ((uint8_t(ptr[-1]) - '0') & 1)};
        needs_rounding = (uint64_t(1) << 63) < w0_ ||
                         ((uint64_t(1) << 63) == w0_ && last_odd_);
      } else {
        char pend{};
        pop_buf(pend);
        const uint64_t dropped{uint64_t(uint8_t(pend - '0'))};
        const bool last_odd_{ptr != f_buf && ((uint8_t(ptr[-1]) - '0') & 1)};
        needs_rounding = 5 < dropped ||
                         (5 == dropped && (!!number.nth_word(0) || last_odd_));
      }

      if (!nfc.num_digit_after_dot) {
        if (needs_rounding) {
          char *curs = ptr;
          do {
            char &c = *--curs;
            if (c != '9') {
              c++;
              return uintlen_t(ptr - f_buf);
            }
            c = '0';
          } while (curs != f_buf);
          memomve_overlap(f_buf + 1, f_buf, uintlen_t(ptr - f_buf));
          *f_buf = '1';
          ptr++;
        }
        return uintlen_t(ptr - f_buf);
      }
      if (!needs_rounding) {
        ptr--;
        while (*ptr == '0') {
          ptr--;
        }
        if (*ptr == '.') {
          ptr--;
        }
        ptr++;
        return uintlen_t(ptr - f_buf);
      }
      ptr--;
      while (*ptr == '9') {
        ptr--;
      }
      if (*ptr != '.') {
        (*ptr++)++;
        return uintlen_t(ptr - f_buf);
      }
      char *dot_ptr{ptr--};
      while (*ptr == '9') {
        if (ptr != f_buf) {
          *ptr-- = '0';
          continue;
        }
        memomve_overlap(ptr + 1, ptr, uintlen_t(dot_ptr - ptr));
        dot_ptr++;
        break;
      }
      (*ptr++)++;
      return uintlen_t(/*dont include dot*/ dot_ptr - f_buf);
    }
  };

} // namespace mjz::bstr_ns
#endif // MJZ_BYTE_STRING_traits_LIB_HPP_FILE_
