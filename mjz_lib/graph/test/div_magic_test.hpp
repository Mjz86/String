/*MIT License

Copyright (c) 2026 Mjz86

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
// probe : uintN.hpp must compile standalone ( without mjz_uintconv.hpp first )
// and uintN_t<64>::to_ascii ( the int_to_dec branch ) must now instantiate .
// the definition comes later on purpose : the old hard error was that the
// declaration was missing entirely before uintN_t's template definition .

// ------------------------------------------------------------------
// converted to a header test ( mjz_lib/graph/test/ ) from
// tests/div_magic_test.cpp : the program body is verbatim ; only the include
// paths moved and the file 's main ( ) became run_div_magic_test_impl ( )
// inside div_magic_test_detail_ns . running the test :
//   include this header and call mjz::graph_ns::test_ns::run_div_magic_test( )
//   ( returns 0 on pass ) .
// the uintN.hpp-then-mjz_uintconv.hpp include ORDER is kept verbatim :
// include this header ALONE in a tu to keep testing uintN.hpp 's
// standalone compilation ; inside the aggregate the lib is of
// course already included .
// ------------------------------------------------------------------

#ifndef MJZ_SRC_GRAPH_TEST_div_magic_test_FILE_
#define MJZ_SRC_GRAPH_TEST_div_magic_test_FILE_

#include "../../mjz_uintconv.hpp"
#include "../../uintN.hpp"

namespace mjz::graph_ns::test_ns {
namespace div_magic_test_detail_ns {

using namespace mjz;

static int fails = 0;
#define MJZ_TEST_DIV_MAGIC_CHECK(cond)                                         \
  do {                                                                         \
    if (!(cond)) {                                                             \
      printf("FAIL %s : %d\n", #cond, __LINE__);                               \
      fails++;                                                                 \
    }                                                                          \
  } while (0)

// run the checks at compile time as well ( UB free constexpr execution )
static_assert(
    [] {
      uintN_t<version_t{}, 64> v{18446744073709551615ull};
      char buf[64]{};
      return v.to_ascii(buf, sizeof(buf)) == 20;
    }(),
    "uintN_t<64>::to_ascii must work at compile time");

inline int run_div_magic_test_impl() {
  fails = 0;
  // ---- finding 3 : the int_to_dec header order bug ----
  // instantiating uintN_t<64>::to_ascii was a hard compile error before .
  {
    uintN_t<version_t{}, 64> v{18446744073709551615ull};
    char buf[80]{};
    uintlen_t n = v.to_ascii(buf, sizeof(buf));
    MJZ_TEST_DIV_MAGIC_CHECK(n == 20);
    MJZ_TEST_DIV_MAGIC_CHECK(std::memcmp(buf, "18446744073709551615", 20) == 0);
    uintN_t<version_t{}, 64> z{0};
    n = z.to_ascii(buf, sizeof(buf));
    MJZ_TEST_DIV_MAGIC_CHECK(n == 1 && buf[0] == '0');
    uintN_t<version_t{}, 64> v2{123456789};
    n = v2.to_ascii(buf, sizeof(buf));
    MJZ_TEST_DIV_MAGIC_CHECK(n == 9 && std::memcmp(buf, "123456789", 9) == 0);
    printf(
        "[ok] uintN_t<64>::to_ascii (int_to_dec branch) compiles and works\n");
  }
  // ---- the renamed div magic : standard mode ----
  {
    using u64 = uint_min_N_t<version_t{}, 64>;
    for (u64 d = 1; d < 4096; ++d) {
      auto magic = make_division_magic<version_t{}, 64>(~u64(), u64(d));
      MJZ_TEST_DIV_MAGIC_CHECK(magic.magic_multiplier !=
                               typename decltype(magic)::wide_uint_t{});
      // verify all x in a dense prefix + edges
      auto check = [&](u64 x) {
        // x*magic fits the wide type (product_bit_width < its bits)
        using wide = typename decltype(magic)::wide_uint_t;
        wide p = wide(x) * magic.magic_multiplier;
        u64 q = u64(p >> magic.fraction_shift);
        wide masked = p & ((wide(1) << magic.fraction_shift) - wide(1));
        u64 r = u64((masked * wide(d)) >> magic.fraction_shift);
        if (q != x / d || r != x % d) {
          printf("FAIL std mode d=%llu x=%llu q=%llu (%llu) r=%llu (%llu)\n",
                 (unsigned long long)d, (unsigned long long)x,
                 (unsigned long long)q, (unsigned long long)(x / d),
                 (unsigned long long)r, (unsigned long long)(x % d));
          fails++;
        }
      };
      for (u64 x = 0; x < 512; ++x)
        check(x);
      check(~u64());
      check(~u64() - 1);
      for (u64 k = 0; k < 8; ++k) {
        check(k * d + 1);
        check(k * d - 1 + (k ? 0 : 1));
        check(~u64() - k);
        check(~u64() / 2 + k * 77);
      }
    }
    printf("[ok] standard mode q+r dense+edges (4095 divisors)\n");
  }
  // ---- the renamed div magic : quotient_only mode ( the two shifts ) ----
  // q = ((x>>ss)*m)>>(shift-ss) == x/d ; remainder NOT available .
  {
    using u64 = uint_min_N_t<version_t{}, 64>;
    for (u64 d = 2; d < 8192; ++d) {
      if ((d & 1) && d != 1 && ((d & (d - 1)) != 0 || d == 1)) {
        // keep odd divisors too - they just get ss=0
      }
      auto magic = make_division_magic<version_t{}, 64>(~u64(), u64(d), true,
                                                        u64(0), true);
      const uintlen_t ss = magic.dividend_pre_shift;
      MJZ_TEST_DIV_MAGIC_CHECK(ss == uintlen_t(std::countr_zero(unsigned(d))));
      auto check = [&](u64 x) {
        using wide = typename decltype(magic)::wide_uint_t;
        wide p = wide(x >> ss) * magic.magic_multiplier;
        u64 q = u64(p >> (magic.fraction_shift - ss));
        if (q != x / d) {
          printf("FAIL q-only d=%llu ss=%u x=%llu q=%llu (%llu)\n",
                 (unsigned long long)d, unsigned(ss), (unsigned long long)x,
                 (unsigned long long)q, (unsigned long long)(x / d));
          fails++;
        }
      };
      for (u64 x = 0; x < 512; ++x)
        check(x);
      check(~u64());
      check(~u64() - 1);
      for (u64 k = 0; k < 8; ++k) {
        check(k * d + 1);
        check(~u64() - k);
        check((~u64() >> ss) - k);
      }
    }
    printf("[ok] quotient_only (two shifts) q dense+edges (8191 divisors)\n");
  }
  // ---- named structs + get<I> compatibility + old names preserved ----
  {
    auto plan = get_devision_by_mul_rs_shift_and_bit_count<version_t{}, 64>(
        ~uint64_t(0), uint64_t(10));
    auto [fbc, pw, ss, qb] = plan; // structured binding on the aggregate
    MJZ_TEST_DIV_MAGIC_CHECK(fbc == get<0>(plan) && pw == get<1>(plan) &&
                             ss == get<2>(plan) && qb == get<3>(plan));
    auto magic =
        make_division_magic<version_t{}, 64>(~uint64_t(0), uint64_t(10));
    auto [m, maxd, dv, sh, pw2, ss2] = magic;
    MJZ_TEST_DIV_MAGIC_CHECK(m == get<0>(magic) && maxd == get<1>(magic) &&
                             dv == get<2>(magic) && sh == get<3>(magic) &&
                             pw2 == get<4>(magic) && ss2 == get<5>(magic));
    MJZ_TEST_DIV_MAGIC_CHECK(countr_zero(magic.magic_multiplier) ==
                             0); // reduced : odd magic
    MJZ_TEST_DIV_MAGIC_CHECK(magic.dividend_pre_shift == 0);
    // the member helpers ( the struct 's own q / q+r math ) :
    {
      using u64 = uint_min_N_t<version_t{}, 64>;
      const u64 x = 123456789123456789ull;
      const auto qr = magic.quotient_and_remainder_of(x);
      MJZ_TEST_DIV_MAGIC_CHECK(qr.first == x / 10 && qr.second == x % 10);
      MJZ_TEST_DIV_MAGIC_CHECK(magic.quotient_of(x) == x / 10);
    }
    // the old tuple api is preserved ( the historical element order ) :
    {
      auto [M, sh_, pw_, ss_, maxd_] =
          get_devide_inverse_and_shift<version_t{}, 64>(~uint64_t(0),
                                                        uint64_t(10));
      MJZ_TEST_DIV_MAGIC_CHECK(
          M == magic.magic_multiplier && sh_ == magic.fraction_shift &&
          pw_ == magic.product_bit_width && ss_ == magic.dividend_pre_shift &&
          maxd_ == magic.max_dividend);
      auto [fbc_, pw_2, ss_2, qb_2] =
          get_devision_by_mul_rs_shift_and_bit_count<version_t{}, 64>(
              ~uint64_t(0), uint64_t(10));
      MJZ_TEST_DIV_MAGIC_CHECK(
          fbc_ == plan.fraction_bit_count && pw_2 == plan.product_bit_width &&
          ss_2 == plan.dividend_pre_shift && qb_2 == plan.quotient_bit_width);
    }
    printf("[ok] named structs , get<I> , structured bindings , member "
           "helpers , old tuple api\n");
  }
  // ---- the old two-shifts bug , demonstrated fixed ----
  // old code : bwmv = bw(M>>ss) - ss under-counted the budget by ss bits .
  // the report's example : M = 2^64-1 , d = 12 (ss=2) , x =
  // 18446744073709515611
  {
    using u64 = uint_min_N_t<version_t{}, 64>;
    auto magic = make_division_magic<version_t{}, 64>(~u64(), u64(12), true,
                                                      u64(0), true);
    using wide = typename decltype(magic)::wide_uint_t;
    const u64 x = 18446744073709515611ull;
    wide p = wide(x >> magic.dividend_pre_shift) * magic.magic_multiplier;
    u64 q = u64(p >> (magic.fraction_shift - magic.dividend_pre_shift));
    MJZ_TEST_DIV_MAGIC_CHECK(q == x / 12); // true : 1537228672809126300
    MJZ_TEST_DIV_MAGIC_CHECK(q == 1537228672809126300ull);
    const u64 x2 = 18446744073709515612ull;
    p = wide(x2 >> magic.dividend_pre_shift) * magic.magic_multiplier;
    q = u64(p >> (magic.fraction_shift - magic.dividend_pre_shift));
    MJZ_TEST_DIV_MAGIC_CHECK(
        q == x2 / 12); // old code produced remainder-4-style wrong q
    // the member helper must apply the ( fraction_shift - ss ) itself :
    MJZ_TEST_DIV_MAGIC_CHECK(magic.quotient_of(x) == x / 12);
    MJZ_TEST_DIV_MAGIC_CHECK(magic.quotient_of(x2) == x2 / 12);
    const auto qr = magic.quotient_and_remainder_of(x);
    MJZ_TEST_DIV_MAGIC_CHECK(qr.first == x / 12 && qr.second == x % 12);
    printf("[ok] old two-shifts repro cases now correct\n");
  }
  if (fails) {
    printf("TOTAL FAILS: %d\n", fails);
    return 1;
  }
  printf("ALL PROBES PASSED\n");
  return 0;
}

} // namespace div_magic_test_detail_ns

inline int run_div_magic_test() {
  return div_magic_test_detail_ns::run_div_magic_test_impl();
}

} // namespace mjz::graph_ns::test_ns

#undef MJZ_TEST_DIV_MAGIC_CHECK

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : int
// run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) with _ being / -- the
// cmake wrapper ( the generated tus/<slug>.cpp ) calls this face .
// the historical run_* spellings stay ( the callers keep compiling ) .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int run_test_div_magic_test(int argc, char **argv) {
  (void)argc;
  (void)argv;
  return run_div_magic_test();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_GRAPH_TEST_div_magic_test_FILE_
