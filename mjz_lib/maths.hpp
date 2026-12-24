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
#include "uintN.hpp"
#ifndef MJZ_MATHS_LIB_HPP_FILE_
#define MJZ_MATHS_LIB_HPP_FILE_

MJZ_EXPORT namespace mjz {
  template <version_t version_v, uint64_t... exclude_>
  struct exclusive_math_helper_t_ {
    template <uint64_t rhs_v>
    MJZ_CX_FN static bool divide_modulo_impl(pair_t<uint64_t, uint64_t> &ret,
                                             const uint64_t lhs,
                                             const uint64_t rhs) noexcept {
      if (rhs != rhs_v) {
        return false;
      }
      if constexpr (std::has_single_bit(rhs_v)) {
        ret = pair_t<uint64_t, uint64_t>{lhs / rhs_v, lhs % rhs_v};
        return true;
      }
      ret = pair_t<uint64_t, uint64_t>{lhs / rhs_v, lhs % rhs_v};
      return true;
    }

    MJZ_CX_FN static pair_t<uint64_t, uint64_t>
    divide_modulo(const uint64_t lhs, const uint64_t rhs) noexcept {
      pair_t<uint64_t, uint64_t> ret{};
      if ((divide_modulo_impl<exclude_>(ret, lhs, rhs) || ...))
        return ret;
      return {lhs / rhs, lhs % rhs};
    }
    MJZ_CX_ND_FN static pair_t<int64_t, int64_t>
    signed_divide_modulo(int64_t lhs, int64_t rhs) noexcept {
      if (!rhs)
        return {};
      bool is_neg = int(lhs < 0) != int(rhs < 0);
      const uint64_t ulhs{lhs < 0 ? 1 + ~uint64_t(lhs) : uint64_t(lhs)};
      const uint64_t urhs{rhs < 0 ? 1 + ~uint64_t(rhs) : uint64_t(rhs)};
      auto [mul, r] = divide_modulo(ulhs, urhs);
      int64_t q = int64_t(mul);
      int64_t m = int64_t(r);
      q = is_neg ? int64_t(1 + ~uint64_t(q)) : q;
      m = is_neg ? int64_t(1 + ~uint64_t(m)) : m;
      return {q, m};
    }
  };
  template <version_t version_v>
  using parse_math_helper_t_ =
      exclusive_math_helper_t_<version_v, 10, 2, 4, 8, 16, 32>;
  template <version_t version_v = version_t{}>
  struct big_float_t : parse_math_helper_t_<version_v> {
    using parse_math_helper_t_<version_v>::divide_modulo;
    using parse_math_helper_t_<version_v>::signed_divide_modulo;

    MJZ_CX_FN static big_float_t
    float_from_big(fixed_extended_ingeral_c auto u) noexcept {
      big_float_t ret{};
      const uintlen_t real_bw = bit_width(u);
      ret.m_exponent = intlen_t(real_bw);
      if (62 < real_bw) {
        const auto shift = real_bw - 62;
        const auto trunc_v = u >> shift;
        const auto rest_v = u - (trunc_v << shift);
        u = rest_v ? (trunc_v | decltype(u)(1)) : trunc_v;
      }
      ret.m_coeffient = int64_t(uint64_t(u));
      ret.m_exponent -= std::bit_width(uint64_t(ret.m_coeffient));
      return ret;
    }

  private:
    template <std::floating_point T>
    MJZ_CX_FN static std::optional<bit_range_t> get_sign_range() noexcept {
      std::optional<bit_range_t> b = bit_range_t::get_bit_range<T>(
          T(1), [&](uint64_t) noexcept { return true; },
          [](T f) noexcept { return f < 0; },
          [](T f) noexcept { return f < 0; });
      if (!b)
        return b;
      b->len = 1;
      return b;
    }

    template <std::floating_point T>
    MJZ_CX_FN static std::optional<bit_range_t>
    get_coeffient_bit_range() noexcept {
      bool saw_beg{};
      bool saw_cof{};
      return bit_range_t::get_bit_range<T>(
          T(0), [&](uint64_t) noexcept { return true; },
          [&](T f) noexcept {
            if (f >= std::numeric_limits<T>().denorm_min() &&
                f < std::numeric_limits<T>().min()) {
              if (saw_beg)
                return false;
              saw_beg = true;
              return saw_beg;
            }
            return false;
          },
          [&](T f) noexcept {
            if (f >= std::numeric_limits<T>().denorm_min() &&
                f < std::numeric_limits<T>().min()) {
              return false;
            }
            if (!saw_beg || saw_cof || f <= T())
              return false;
            saw_cof = true;
            return saw_cof;
          });
    }
    template <std::floating_point T>
    MJZ_CX_FN static std::optional<bit_range_t>
    get_exponent_bit_range() noexcept {
      bool saw_beg{};
      bool saw_exp{};
      return bit_range_t::get_bit_range<T>(
          T(0), [&](uint64_t) noexcept { return true; },
          [&](T f) noexcept {
            if ((f >= std::numeric_limits<T>().denorm_min() &&
                 f < std::numeric_limits<T>().min()) ||
                f <= T(0) || saw_beg)
              return false;
            saw_beg = true;
            return saw_beg;
          },
          [&](T f) noexcept {
            if (saw_beg && !saw_exp &&
                (f <= T(0) || (f >= std::numeric_limits<T>().denorm_min() &&
                               f < std::numeric_limits<T>().min()))) {
              saw_exp = true;
              return saw_exp;
            }
            return false;
          });
    }
    template <std::floating_point T>
    MJZ_CX_FN static std::optional<pair_t<int64_t, bool>>
    get_exponent(MJZ_MAYBE_UNUSED T val) noexcept {
      constexpr std::optional<bit_range_t> exp_range =
          get_exponent_bit_range<T>();
      if constexpr (!exp_range) {
        return std::nullopt;
      } else {
        constexpr bit_range_t exp_range_v = *exp_range;
        constexpr int64_t offset{-int64_t(~(
            (uint64_t(-1) >> (exp_range_v.len - 1)) << (exp_range_v.len - 1)))};
        constexpr uint64_t bitcopy_len{
            std::min<uint64_t>(exp_range_v.len, uint64_t(63))};
        uint64_t ret{};
        std::array<char, sizeof(T)> a = get_XE_bitcast<T, false, false>(val);
        for (uint64_t ip{}, i{exp_range_v.i}; ip < bitcopy_len; ip++, i++) {
          ret |= uint64_t(!!(uint64_t(a[uintptr_t(i / 8)]) &
                             uint64_t(uint64_t(1) << (i % 8))))
                 << (ip);
        }
        return pair_t<int64_t, bool>(int64_t(ret) + offset, ret == 0);
      }
    }
    template <std::floating_point T>
    MJZ_CX_FN static std::optional<bool>
    set_exponent_get_normaity(MJZ_MAYBE_UNUSED T &val, int64_t exp) noexcept {
      constexpr std::optional<bit_range_t> exp_range =
          get_exponent_bit_range<T>();
      if constexpr (!exp_range) {
        return std::nullopt;
      } else {
        constexpr bit_range_t exp_range_v = *exp_range;
        constexpr int64_t offset{-int64_t(~(
            (uint64_t(-1) >> (exp_range_v.len - 1)) << (exp_range_v.len - 1)))};
        exp -= offset;
        if (uint64_t(exp_range_v.len) <
            log2_ceil_of_val_create(uint64_t(exp))) {
          return std::nullopt;
        }

        constexpr uint64_t bitcopy_len{
            std::min<uint64_t>(exp_range_v.len, uint64_t(63))};
        std::array<char, sizeof(T)> a = get_XE_bitcast<T, false, false>(val);
        for (uint64_t ip{}, i{exp_range_v.i}; ip < bitcopy_len; ip++, i++) {
          uint8_t bit = uint8_t(uint8_t(1) << (i % 8));
          a[uintptr_t(i / 8)] =
              char((a[uintptr_t(i / 8)] & ~bit) |
                   ((uint64_t(exp) & (uint64_t(1) << ip)) ? bit : uint8_t()));
        }
        val = from_XE_bitcast<T, false, false>(a);

        return exp != 0;
      }
    }
    template <std::floating_point T>
    MJZ_CX_FN static std::optional<big_float_t>
    get_big_float_from(T val) noexcept {
      if constexpr (std::same_as<long double, T>) {
        return get_big_float_from_impl_<double>(double(val));
      } else {
        return get_big_float_from_impl_<T>(val);
      }
    }
    template <std::floating_point T>
    MJZ_CX_FN static std::optional<big_float_t>
    get_big_float_from_impl_(T val) noexcept {
      constexpr uint64_t num_exp_log{get_exponent_bit_range<T>()->len};
      constexpr auto coeffient_range{get_coeffient_bit_range<T>()};
      constexpr auto sign_bit{get_sign_range<T>()};
      if constexpr (62 < num_exp_log || !coeffient_range || !sign_bit) {
        return std::nullopt;
      }
      constexpr uint64_t bitcopy_len{
          std::min<uint64_t>(coeffient_range->len, uint64_t(62))};
      big_float_t ret{};
      bool normal_mantisa{true};
      if (auto exp = get_exponent<T>(val)) {
        ret.m_exponent = exp->first - int64_t(bitcopy_len) +
                         (exp->second ? int64_t(1) : int64_t(0));
        normal_mantisa = !exp->second;
      } else {
        return std::nullopt;
      }
      std::array<char, sizeof(T)> a = get_XE_bitcast<T, false, false>(val);
      uint64_t ip{};
      uint64_t i{coeffient_range->i + coeffient_range->len - bitcopy_len};
      for (; ip < bitcopy_len; ip++, i++) {
        uint8_t bit = uint8_t(uint8_t(1) << (i % uint64_t(8)));
        ret.m_coeffient |= int64_t(
            uint64_t(bool(a[uintptr_t(uint64_t(i) / uint64_t(8))] & bit))
            << ip);
      }
      if (normal_mantisa) {
        ret.m_coeffient |= int64_t(uint64_t(1) << ip);
      }
      bool is_neg{!!(a[(size_t)(sign_bit->i / 8)] &
                     uint8_t(uint8_t(1) << (sign_bit->i % 8)))};
      if (is_neg)
        ret.m_coeffient = int64_t(1 + ~uint64_t(ret.m_coeffient));
      if (is_neg && !ret.m_coeffient)
        ret.m_exponent = neg_zero_sentinel_;
      return ret;
    }

  private:
    static constexpr int64_t neg_zero_sentinel_{
        std::numeric_limits<int64_t>::min()};
    template <std::floating_point T>
    MJZ_CX_FN std::optional<T> to_float_() noexcept {
      constexpr auto exp_range{get_exponent_bit_range<T>()};
      constexpr auto coeffient_range{get_coeffient_bit_range<T>()};
      constexpr auto sign_bit{get_sign_range<T>()};
      if constexpr (!exp_range || uint64_t(62) < exp_range->len ||
                    !coeffient_range || !sign_bit) {
        return std::nullopt;
      }
      if (!m_coeffient) {
        T z{};
        if (m_exponent == neg_zero_sentinel_) {
          std::array<char, sizeof(T)> za = get_XE_bitcast<T, false, false>(z);
          za[uintptr_t(sign_bit->i / 8)] |=
              char(uint8_t(1) << (sign_bit->i % 8));
          z = from_XE_bitcast<T, false, false>(za);
        }
        return z;
      }
      bool is_neg{};
      if (m_coeffient < 0) {
        is_neg = true;
        m_coeffient = int64_t(1 + ~uint64_t(m_coeffient));
      }
      {
        const int64_t raw_floor{int64_t(log2_of_val_create(
            uint64_t(m_coeffient < 0 ? -m_coeffient : m_coeffient)))};
        constexpr int64_t min_exp_probe{
            -int64_t(~((uint64_t(-1) >> (uint64_t(exp_range->len) - 1))
                       << (uint64_t(exp_range->len) - 1)))};
        if (m_exponent + raw_floor <= min_exp_probe) {
          normalize<62>();
        } else {
          normalize<std::min<uint64_t>(coeffient_range->len + 1, 62)>();
        }
      }
      constexpr int64_t min_exponent{
          -int64_t(~((uint64_t(-1) >> (uint64_t(exp_range->len) - 1))
                     << (uint64_t(exp_range->len) - 1)))};
      auto ceil_log_cof = log2_ceil_of_val_create(uint64_t(m_coeffient));
      auto floor_log_cof = log2_of_val_create(uint64_t(m_coeffient));
      int64_t exp = m_exponent + floor_log_cof;
      uint64_t sub_range_delta_exp = 0;
      auto return_signed_zero = [&]() noexcept -> T {
        T z{};
        if (is_neg) {
          std::array<char, sizeof(T)> za = get_XE_bitcast<T, false, false>(z);
          za[uintptr_t(sign_bit->i / 8)] |=
              char(uint8_t(uint8_t(1) << (sign_bit->i % 8)));
          z = from_XE_bitcast<T, false, false>(za);
        }
        return z;
      };
      if (exp <= min_exponent) {
        if (exp < min_exponent - 62) {
          return return_signed_zero();
        }
        sub_range_delta_exp =
            uint64_t(min_exponent + 1 - exp) +
            uint64_t(int64_t(floor_log_cof) - int64_t(coeffient_range->len));
        if (uint64_t(63) < sub_range_delta_exp) {
          return return_signed_zero();
        }
        {
          const uint64_t lost_mask =
              (uint64_t(1) << sub_range_delta_exp) - uint64_t(1);
          const uint64_t lost = uint64_t(m_coeffient) & lost_mask;
          const uint64_t half = uint64_t(1) << (sub_range_delta_exp - 1);
          m_coeffient >>= sub_range_delta_exp;
          if (half < lost ||
              (half == lost && (uint64_t(m_coeffient) & uint64_t(1)))) {
            m_coeffient += 1;
            if (uint64_t(coeffient_range->len) < uint64_t(63) &&
                uint64_t(m_coeffient) ==
                    (uint64_t(1) << uint64_t(coeffient_range->len))) {
              sub_range_delta_exp = 0;
              m_coeffient = 0;
              exp = min_exponent + 1;
            }
          }
        }
        if (!m_coeffient && sub_range_delta_exp) {
          return return_signed_zero();
        }
        if (sub_range_delta_exp) {
          exp = min_exponent;
        }
      }
      T ret_val{};
      if (!set_exponent_get_normaity(ret_val, exp))
        return std::nullopt;
      std::array<char, sizeof(T)> a = get_XE_bitcast<T, false, false>(ret_val);
      uint64_t bitnum = (uint64_t)std::bit_width(uint64_t(m_coeffient));
      if (!sub_range_delta_exp) {
        bitnum = std::max<uint64_t>(1, bitnum) - 1;
        if (ceil_log_cof == floor_log_cof) {
          bitnum = 0;
        }
      } else {
        bitnum = std::min<uint64_t>(bitnum, uint64_t(coeffient_range->len));
      }
      for (uint64_t ip{}; ip < bitnum; ip++) {
        uint64_t i{coeffient_range->i + ip};
        uint8_t bit = uint8_t(uint8_t(1) << (i % 8));
        bool bit_on = !!(uint64_t(m_coeffient) & (uint64_t(1) << (ip)));
        char &c = a[uintptr_t(i / 8)];
        c &= ~bit;
        c |= char(bit_on ? bit : uint8_t());
      }
      if (is_neg) {
        a[uintptr_t(sign_bit->i / 8)] |= char(uint8_t(1) << (sign_bit->i % 8));
      }

      ret_val = from_XE_bitcast<T, false, false>(a);
      return ret_val;
    }

  public:
    template <int64_t cof_log_dest>
      requires(0 < cof_log_dest && cof_log_dest < 63)
    MJZ_CX_AL_FN void normalize() noexcept {
      bool is_neg{};
      m_exponent = !m_coeffient ? 0 : m_exponent;
      is_neg = m_coeffient < 0;
      m_coeffient = is_neg ? int64_t(1 + ~uint64_t(m_coeffient)) : m_coeffient;
      uint64_t cof_log = uint64_t(std::bit_width(uint64_t(m_coeffient)));
      int64_t cof_log_delta{cof_log_dest - int64_t(cof_log)};
      m_exponent -= cof_log_delta;
      uint64_t coeffient = uint64_t(m_coeffient);
      if (cof_log_delta < 0) {
        const uint64_t sh = uint64_t(-cof_log_delta);
        const uint64_t lost = coeffient & ((uint64_t(1) << sh) - uint64_t(1));
        const uint64_t half = uint64_t(1) << (sh - 1);
        coeffient >>= sh;
        if (half < lost || (half == lost && (coeffient & uint64_t(1)))) {
          coeffient += 1;
        }
      } else {
        coeffient <<= uint64_t(cof_log_delta);
      }
      m_coeffient = int64_t(coeffient);
      m_coeffient = is_neg ? int64_t(1 + ~uint64_t(m_coeffient)) : m_coeffient;
    };

  private:
    MJZ_CX_FN static big_float_t normalize_add_impl_(big_float_t hs) noexcept {
      bool is_neg = hs.m_coeffient < 0;
      const int shift_amount =
          std::countl_zero(is_neg ? 1 + ~uint64_t(hs.m_coeffient)
                                  : uint64_t(hs.m_coeffient)) -
          2;
      hs.m_coeffient = shift_amount < 0 ? hs.m_coeffient >> (-shift_amount)
                                        : hs.m_coeffient << shift_amount;
      hs.m_exponent -= shift_amount;
      return hs;
    }
    MJZ_CX_FN static big_float_t add(big_float_t lhs,
                                     big_float_t rhs) noexcept {
      if (!lhs.m_coeffient || !rhs.m_coeffient) {
        if (!lhs.m_coeffient && !rhs.m_coeffient) {
          if (lhs.m_exponent == neg_zero_sentinel_ &&
              rhs.m_exponent == neg_zero_sentinel_)
            return lhs;
          return big_float_t{};
        }
        return !lhs.m_coeffient ? rhs : lhs;
      }
      lhs = normalize_add_impl_(lhs);
      rhs = normalize_add_impl_(rhs);
      const int64_t delta_exp = lhs.m_exponent - rhs.m_exponent;
      std::swap(lhs, delta_exp < 0 ? rhs : lhs);
      const int64_t abs_delta_exp = lhs.m_exponent - rhs.m_exponent;
      if (abs_delta_exp < 63) {
        const bool rhs_neg = rhs.m_coeffient < 0;
        const uint64_t mag = rhs_neg ? 1 + ~uint64_t(rhs.m_coeffient)
                                     : uint64_t(rhs.m_coeffient);
        uint64_t quot = mag;
        if (abs_delta_exp) {
          quot >>= uint64_t(abs_delta_exp);
          const uint64_t rem =
              mag & ((uint64_t(1) << uint64_t(abs_delta_exp)) - uint64_t(1));
          quot |= uint64_t(rem != 0);
        }
        lhs.m_coeffient += rhs_neg ? -int64_t(quot) : int64_t(quot);
      } else if (rhs.m_coeffient) {
        lhs.m_coeffient |= int64_t(1);
      }
      return lhs;
    }
    MJZ_CX_FN static big_float_t muliply(big_float_t lhs,
                                         big_float_t rhs) noexcept {
      const bool is_neg{(rhs.m_coeffient < 0) != (lhs.m_coeffient < 0)};
      rhs.m_coeffient = rhs.m_coeffient < 0
                            ? int64_t(1 + ~uint64_t(rhs.m_coeffient))
                            : rhs.m_coeffient;
      lhs.m_coeffient = lhs.m_coeffient < 0
                            ? int64_t(1 + ~uint64_t(lhs.m_coeffient))
                            : lhs.m_coeffient;
      uintN_t<version_v, 128> i1{rhs.m_coeffient}, i2{lhs.m_coeffient},
          i3{i1 * i2};
      auto ret = float_from_big(i3);
      ret.m_exponent += lhs.m_exponent + rhs.m_exponent;
      ret.m_coeffient =
          is_neg ? int64_t(1 + ~uint64_t(ret.m_coeffient)) : ret.m_coeffient;
      return ret;
    }
    MJZ_CX_FN static std::optional<big_float_t>
    devide(big_float_t lhs, big_float_t rhs) noexcept {
      if (!rhs.m_coeffient)
        return nullopt;

      bool is_neg{(rhs.m_coeffient < 0) != (lhs.m_coeffient < 0)};
      rhs.m_coeffient = rhs.m_coeffient < 0
                            ? int64_t(1 + ~uint64_t(rhs.m_coeffient))
                            : rhs.m_coeffient;
      lhs.m_coeffient = lhs.m_coeffient < 0
                            ? int64_t(1 + ~uint64_t(lhs.m_coeffient))
                            : lhs.m_coeffient;
      lhs.normalize<62>();
      rhs.normalize<62>();
      uintN_t<version_v, 128> dividend =
          (uintN_t<version_v, 128>(uint64_t(lhs.m_coeffient)) << uintlen_t(62));
      const uintN_t<version_v, 128> divisor{uint64_t(rhs.m_coeffient)};
      const uintN_t<version_v, 128> quot =
          dividend.to_modulo_ret_devide(divisor);
      auto ret =
          float_from_big(dividend ? (quot | uintN_t<version_v, 128>(1)) : quot);
      ret.m_coeffient =
          is_neg ? int64_t(1 + ~uint64_t(ret.m_coeffient)) : ret.m_coeffient;
      ret.m_exponent += lhs.m_exponent - 62 - rhs.m_exponent;
      return ret;
    }

  public:
    int64_t m_coeffient;
    int64_t m_exponent;

  public:
    template <std::floating_point T>
    MJZ_CX_FN std::optional<T> to_float(bool allow_nan = true) const noexcept {
      if constexpr (std::same_as<long double, T>) {
        std::optional<double> d = to_float<double>(allow_nan);
        if (!d)
          return std::nullopt;
        return T(*d);
      } else {
        if (!allow_nan) {
          constexpr auto exp_range_ = get_exponent_bit_range<T>();
          constexpr auto coeff_range_ = get_coeffient_bit_range<T>();
          if constexpr (exp_range_ && coeff_range_ &&
                        uint64_t(coeff_range_->len) < uint64_t(63)) {
            constexpr int64_t min_exp_{
                -int64_t(~((uint64_t(-1) >> (uint64_t(exp_range_->len) - 1))
                           << (uint64_t(exp_range_->len) - 1)))};
            constexpr int64_t len_ = int64_t(coeff_range_->len);
            big_float_t cutoff_{};
            cutoff_.m_coeffient =
                int64_t((uint64_t(1) << uint64_t(len_ + 2)) - 1);
            cutoff_.m_exponent = -min_exp_ - len_ - 1;
            if (cutoff_ < *this)
              return std::nullopt;
          } else {
            constexpr auto maxed =
                *get_big_float_from<T>(std::numeric_limits<T>().max());
            if (maxed < *this)
              return std::nullopt;
          }
        }
        return big_float_t(*this).to_float_<T>();
      }
    }
    template <std::floating_point T>
    MJZ_CX_FN static std::optional<big_float_t>
    float_from(T val, bool allow_nan = true) noexcept {
      constexpr auto maxed =
          *get_big_float_from<T>(std::numeric_limits<T>().max());
      auto ret = get_big_float_from<T>(val);
      if (!allow_nan && maxed < ret)
        return std::nullopt;
      return ret;
    }
    template <std::integral T>
      requires(sizeof(T) <= sizeof(int64_t))
    MJZ_CX_FN static big_float_t float_from_i(T val) noexcept {
      big_float_t ret{};
      if ((uint64_t(val) & ~(uint64_t(-1) >> 1)) && std::unsigned_integral<T>) {
        ret.m_exponent++;
        val >>= 1;
      }
      if constexpr (std::signed_integral<T> && sizeof(T) == sizeof(int64_t)) {
        if (val == std::numeric_limits<T>::min()) {
          ret.m_exponent++;
          val >>= 1;
        }
      }
      ret.m_coeffient = int64_t(val);
      return ret;
    }

    MJZ_CX_FN friend std::optional<big_float_t>
    operator+(std::optional<big_float_t> rhs,
              std::optional<big_float_t> lhs) noexcept {
      return (!!rhs && !!lhs) ? add(*rhs, *lhs) : std::nullopt;
    }
    MJZ_CX_FN big_float_t operator-() const noexcept {
      big_float_t ret{*this};
      ret.m_coeffient = int64_t(1 + ~uint64_t(m_coeffient));
      return ret;
    }
    MJZ_CX_FN friend std::optional<big_float_t>
    operator*(std::optional<big_float_t> rhs,
              std::optional<big_float_t> lhs) noexcept {
      return (!!rhs && !!lhs) ? std::optional<big_float_t>(muliply(*rhs, *lhs))
                              : std::nullopt;
    }

    MJZ_CX_FN friend std::optional<big_float_t>
    operator-(std::optional<big_float_t> rhs,
              std::optional<big_float_t> lhs) noexcept {
      return (!!rhs && !!lhs) ? add(*rhs, -*lhs) : std::nullopt;
    }

    MJZ_CX_FN friend std::optional<big_float_t>
    operator/(std::optional<big_float_t> rhs,
              std::optional<big_float_t> lhs) noexcept {
      return (!!rhs && !!lhs) ? devide(*rhs, *lhs) : std::nullopt;
    }
    MJZ_CX_FN friend big_float_t operator*(big_float_t rhs,
                                           big_float_t lhs) noexcept {
      return muliply(rhs, lhs);
    }

    MJZ_CX_FN friend big_float_t operator-(big_float_t rhs,
                                           big_float_t lhs) noexcept {
      return add(rhs, -lhs);
    }

    MJZ_CX_FN friend big_float_t operator/(big_float_t rhs,
                                           big_float_t lhs) noexcept {
      if (lhs.m_coeffient)
        return *devide(rhs, lhs);
      rhs.m_exponent = int32_t(uint16_t(-1));
      return rhs;
    }
    MJZ_CX_FN friend big_float_t operator+(big_float_t rhs,
                                           big_float_t lhs) noexcept {
      return add(rhs, lhs);
    }

    MJZ_CX_FN friend std::partial_ordering
    operator<=>(std::optional<big_float_t> rhs,
                std::optional<big_float_t> lhs) noexcept {
      return (!!rhs && !!lhs) ? (*rhs <=> *lhs)
                              : std::partial_ordering::unordered;
    }

    MJZ_CX_FN std::strong_ordering
    operator<=>(const big_float_t &lhs) const noexcept {
      auto r = add(*this, -lhs);
      return r.m_coeffient <=> int64_t(0);
    }
    MJZ_CX_FN friend std::optional<bool>
    operator==(std::optional<big_float_t> rhs,
               std::optional<big_float_t> lhs) noexcept {
      return (!!rhs && !!lhs) ? (*rhs == *lhs) : nullopt;
    }

    MJZ_CX_FN bool operator==(const big_float_t &lhs) const noexcept {
      auto r = add(*this, -lhs);
      return r.m_coeffient == int64_t(0);
    }
    template <int64_t cof_log_dest>
      requires(0 < cof_log_dest && cof_log_dest < 62)
    MJZ_CX_FN big_float_t make_normal() const noexcept {
      big_float_t ret{*this};
      ret.normalize<cof_log_dest>();
      return ret;
    }

    MJZ_CX_FN std::optional<pair_t<int64_t, big_float_t>>
    to_integral_and_fraction() const noexcept {
      big_float_t ret{*this};
      bool is_negative{};
      if (ret.m_coeffient < 0) {
        is_negative = true;
        ret.m_coeffient = int64_t(1 + ~uint64_t(ret.m_coeffient));
      }
      int64_t &exponent = ret.m_exponent;
      constexpr uint64_t sign_bit = ~(uint64_t(-1) >> 1);
      uint64_t integral_coeffient{uint64_t(ret.m_coeffient)};
      while (!(integral_coeffient & sign_bit) && integral_coeffient &&
             exponent) {
        if (0 < exponent) {
          integral_coeffient <<= 1;
          exponent--;
        } else {
          integral_coeffient >>= 1;
          exponent++;
        }
      }
      if (integral_coeffient & sign_bit) {
        return std::nullopt;
      }
      ret.m_coeffient = is_negative ? int64_t(1 + ~uint64_t(integral_coeffient))
                                    : int64_t(integral_coeffient);
      return pair_t<int64_t, big_float_t>(ret.m_coeffient, *this - ret);
    }

    MJZ_CX_FN pair_t<int64_t, big_float_t>
    to_log_and_coeffient(uint64_t exp_base) const noexcept {
      if (exp_base < 2 || !m_coeffient)
        return {};
      auto me{*this};
      bool is_neg{me.m_coeffient < 0};
      me.m_coeffient =
          is_neg ? int64_t(1 + ~uint64_t(me.m_coeffient)) : me.m_coeffient;
      int64_t ceil_log{};
      big_float_t fractionic_val{};
      int64_t ceil_log2 = log2_ceil_of_val_create(uint64_t(me.m_coeffient)) +
                          int64_t(me.m_exponent);
      ceil_log =
          signed_divide_modulo(ceil_log2, log2_of_val_create(exp_base)).first;
      uint64_t pow = uint64_t(ceil_log < 0 ? -ceil_log : ceil_log);

      big_float_t one = big_float_t::float_from_i(1);

      big_float_t expo = big_float_t::float_from_i(exp_base);
      big_float_t coeffient = one;
      big_float_t r{expo};
      for (; pow;) {
        if (pow & 1) {
          coeffient = coeffient * r;
        }
        r = r * r;
        pow >>= 1;
      }
      if (ceil_log < 0) {
        fractionic_val = coeffient * me;
      } else {
        fractionic_val = me / coeffient;
      }
      while (expo < fractionic_val) {
        fractionic_val = fractionic_val / expo;
        ceil_log++;
      }
      while (fractionic_val < one) {
        fractionic_val = fractionic_val * expo;
        ceil_log--;
      }
      if (is_neg) {
        fractionic_val.m_coeffient =
            int64_t(1 + ~uint64_t(fractionic_val.m_coeffient));
      }
      return {ceil_log, fractionic_val};
    }

    MJZ_CX_FN pair_t<big_float_t, big_float_t>
    to_big_and_fraction() const noexcept {
      std::optional<pair_t<int64_t, big_float_t>> small =
          to_integral_and_fraction();
      if (small)
        return pair_t<big_float_t, big_float_t>{float_from_i(small->first),
                                                small->second};
      return pair_t<big_float_t, big_float_t>{*this, big_float_t{}};
    }
    MJZ_CX_FN big_float_t() noexcept = default;
  };

  namespace float_litteral_ns {
  template <version_t version_v>
  MJZ_CX_FN std::optional<big_float_t<version_v>>
  operator_bf(long double val) noexcept {
    return big_float_t<version_v>::float_from((double)val);
  }

  }; // namespace float_litteral_ns

  template <bool B = 0> struct power2_helper_t {
    using maxfloat_t = double;

    MJZ_MCONSTANT(maxfloat_t) two { 2 };
    MJZ_MCONSTANT(maxfloat_t) one { 1 };
    MJZ_MCONSTANT(maxfloat_t) zero { 0 };
    MJZ_MCONSTANT(maxfloat_t) eps { DBL_EPSILON };
    MJZ_CX_FN static maxfloat_t small_exp(maxfloat_t x,
                                          uint32_t recursion_index) noexcept {
      uint64_t i_factorial{1};
      maxfloat_t retval{0};
      maxfloat_t x_to_i_val{1};
      for (uint64_t i{1}; i < recursion_index; i++) {
        retval += x_to_i_val / maxfloat_t(i_factorial);
        x_to_i_val *= x;
        i_factorial *= i;
      }
      return retval;
    };
    MJZ_CX_FN static maxfloat_t small_pow2(maxfloat_t x, uint32_t) noexcept {
      return x + 0.942695040889;
    };
    MJZ_CX_FN static maxfloat_t small_log2(maxfloat_t x, uint32_t) noexcept {
      return x - 0.942695040889;
    };

    MJZ_CX_FN static maxfloat_t
    get_log2(maxfloat_t input,
             uint32_t recursion_index = sizeof(maxfloat_t)) noexcept {
      uint64_t integer_log{};
      constexpr uint64_t sz{6};
      if (input <= zero) {
        return -DBL_MAX;
      }

      if (input < one) {
        return -get_log2(one / input, recursion_index);
      }
      while (two < input) {
        input /= 2;
        integer_log++;
      }
      if (recursion_index == 0) {
        maxfloat_t log2_aproximation_betwen_1_and_2{small_log2(input, 0)};
        return maxfloat_t(integer_log) + log2_aproximation_betwen_1_and_2 + eps;
      }
      for (uint64_t i{}; i < sz; i++) {
        input *= input;
      }

      return maxfloat_t(integer_log) +
             (get_log2(input, recursion_index - 1) / maxfloat_t(1ULL << sz));
    }

    MJZ_MCONSTANT(maxfloat_t) e { 2.7182818284590452353602874713527 };
    MJZ_MCONSTANT(maxfloat_t) log_e_2 { 0.69314718055994530941723212145818 };
    MJZ_MCONSTANT(maxfloat_t) log_2_e { one / log_e_2 };
    MJZ_CX_FN static maxfloat_t
    get_pow2(maxfloat_t input,
             uint32_t recursion_index = sizeof(maxfloat_t)) noexcept {
      if (input < maxfloat_t{0}) {
        return one / get_pow2(-input, recursion_index);
      }
      constexpr uint32_t sz{9};
      uint32_t int_log2_of_ret{uint32_t(input)};
      input -= maxfloat_t(int_log2_of_ret & ((1ULL << sz) - 1));
      maxfloat_t ret{1};
      maxfloat_t i_power2{2};
      for (uint32_t i{}; i < sz; i++) {
        if ((1ULL << i) & int_log2_of_ret) {
          ret *= i_power2;
        }
        i_power2 *= i_power2;
      }
      if (recursion_index == 0) {
        ret *= small_pow2(input, 0);
      } else {
        ret *= small_exp(input * log_e_2, recursion_index + 4);
      }
      return ret;
    }
  };

  MJZ_CX_FN auto log_base_e(power2_helper_t<>::maxfloat_t x) noexcept {
    MJZ_IFN_CONSTEVAL { return std::log(x); }
    using T = power2_helper_t<>::maxfloat_t;
    T ret{};
    {
      MJZ_RAII_RELEASE { ret /= power2_helper_t<>::log_2_e; };
      big_float_t<> f = *big_float_t<>::float_from(x);
      ret += T(f.m_exponent);
      f.m_exponent = 0;
      f = f.make_normal<61>();
      ret += T(f.m_exponent + 61);
      f.m_exponent = -61;
      ret += power2_helper_t<>::get_log2(*f.to_float<T>());
    }
    return ret;
  }

  MJZ_CX_FN auto pow_base_e(power2_helper_t<>::maxfloat_t x) noexcept {
    MJZ_IFN_CONSTEVAL { return std::exp(x); }
    return power2_helper_t<>::get_pow2(x * power2_helper_t<>::log_2_e, 63);
  }
  MJZ_CX_FN auto mjz_sqrt(std::floating_point auto x) noexcept -> decltype(x) {
    MJZ_IFN_CONSTEVAL { return decltype(x)(std::sqrt((double)(x))); }
    return decltype(x)(pow_base_e(log_base_e((double)(x)) / 2));
  }
  MJZ_MCONSTANT(double)
  PI_num_{3.1415926535897932384626433832795};
  MJZ_CX_FN auto mjz_cos(std::floating_point auto x) noexcept -> decltype(x);
  MJZ_CX_FN auto mjz_sin(std::floating_point auto x) noexcept -> decltype(x) {
    MJZ_IFN_CONSTEVAL { return decltype(x)(std::sin((double)(x))); }
    if (x < 0) {
      return -mjz_sin(-x);
    }
    if (decltype(x)(PI_num_) < x) {
      return mjz_sin(x - decltype(x)(PI_num_));
    }
    if (decltype(x)(PI_num_ / 2) < x) {
      return mjz_cos(decltype(x)(PI_num_ / 2) - x);
    }
    decltype(x) factorial{1}, num{x}, ret{};
    bool positive{true};
    for (uint64_t i{1}; i < 10; i++) {
      factorial /= decltype(x)(i);
      num *= x;
      if (!(i % 2)) {
        positive = !positive;
        continue;
      }
      decltype(x) add = num * factorial;
      ret += positive ? add : -add;
    }
    return ret;
  }

  MJZ_CX_FN auto mjz_cos(std::floating_point auto x) noexcept -> decltype(x) {
    MJZ_IFN_CONSTEVAL { return decltype(x)(std::cos((double)(x))); }
    if (x < 0) {
      return mjz_cos(-x);
    }
    if (decltype(x)(PI_num_) < x) {
      return mjz_cos(x - decltype(x)(PI_num_));
    }
    if (decltype(x)(PI_num_ / 2) < x) {
      return mjz_sin(decltype(x)(PI_num_ / 2) - x);
    }
    decltype(x) factorial{1}, num{x}, ret{1};
    bool positive{true};
    for (uint64_t i{1}; i < 10; i++) {
      factorial /= decltype(x)(i);
      num *= x;
      if (i % 2) {
        positive = !positive;
        continue;
      }
      decltype(x) add = num * factorial;
      ret += positive ? add : -add;
    }
    return ret;
  }
  template <class f_t> MJZ_CX_FN auto mjz_make_number(std::floating_point auto);
  template <std::floating_point f_t>
  MJZ_CX_FN auto mjz_make_number(std::floating_point auto x) noexcept {
    return f_t(x);
  }

} // namespace mjz

#endif // MJZ_MATHS_LIB_HPP_FILE_
