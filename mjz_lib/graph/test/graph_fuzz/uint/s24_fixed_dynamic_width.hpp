/*MIT License

Copyright (c) 2026 Mjz86

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software") to deal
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

// the s24 round of the graph fuzz campaign .
// part of the split of the graph_fuzz monolith ( session 10 ) ;
// a proper standalone header since the independence round : the
// section carries its own includes ( the shared fuzz harness and
// the std headers it uses ) ; ../graph_fuzz.hpp still pulls every
// section in the monolith order .
//
// the 128 / 256-bit references are schoolbook uint64 limbs : no
// compiler specific big ints anywhere ( msvc has no __int128 and the
// clang-cl / msvc-runtime link has no __udivti3 for its division ) --
// the lib 's own uintN_t / uint_dyn_t stay the code under test , so
// the references stay hand rolled .
#ifndef MJZ_SRC_GRAPH_TEST_graph_fuzz_uint_s24_fixed_dynamic_width_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_fuzz_uint_s24_fixed_dynamic_width_FILE_

#include "../fuzz_common.hpp"
#include "../fuzz_state.hpp"

#include "../fuzz_seat_main.hpp"
namespace mjz::graph_ns::test_ns {
namespace graph_fuzz_detail_ns {
namespace fuzz_ns {

using namespace pi_ns;
using namespace mjz::graph_ns;

static void s24_fixed_dynamic_width(fuzz_state_t &st) {
  MJZ_MAYBE_UNUSED auto &rng = st.rng;
  MJZ_MAYBE_UNUSED const uint64_t seed = st.seed;
  MJZ_MAYBE_UNUSED auto &c = st.c;
  MJZ_MAYBE_UNUSED auto &f = st.c.func;
  MJZ_MAYBE_UNUSED const uintlen_t n = st.n;
  MJZ_MAYBE_UNUSED const uintlen_t first_entry = st.first_entry;
  MJZ_MAYBE_UNUSED auto &ref = st.ref;
  MJZ_MAYBE_UNUSED auto &rr = st.rr;
  std::printf("  [s24]\n");
  {
    // 24. the fixed width and dynamic width unsigned integers vs their
    // independent references .
    {
      using u64 = uintN_t<pi_version_v, 64>;
      for (uintlen_t round = 0; round < 24; ++round) {
        // one draw per statement : the declarator order stays pinned .
        const uint64_t x = rng();
        const uint64_t y = rng() | 1;
        u64 a{}, b{}, q{}, m{}, s{}, t{}, o{}, an{}, e{}, r{};
        a.nth_word(0) = x;
        b.nth_word(0) = y;
        q.nth_word(0) = x / y;
        m.nth_word(0) = x % y;
        s.nth_word(0) = uint64_t(x) << (y & 63);
        t.nth_word(0) = x >> (y & 63);
        o.nth_word(0) = x | y;
        an.nth_word(0) = x & y;
        e.nth_word(0) = x ^ y;
        r.nth_word(0) = ~x;
        if (uint64_t(a + b) != x + y || uint64_t(a - b) != x - y ||
            uint64_t(a * b) != x * y || uint64_t(a / b) != x / y ||
            uint64_t(a % b) != x % y ||
            uint64_t(a << (y & 63)) != (x << (y & 63)) ||
            uint64_t(a >> (y & 63)) != (x >> (y & 63)) ||
            uint64_t(a | b) != (x | y) || uint64_t(a & b) != (x & y) ||
            uint64_t(a ^ b) != (x ^ y) || uint64_t(~a) != ~x ||
            ((a < b) != (x < y)) || ((a == b) != (x == y)) ||
            ((a > b) != (x > y)) || uint64_t(q) != x / y ||
            uint64_t(m) != x % y || uint64_t(s) != (x << (y & 63)) ||
            uint64_t(t) != (x >> (y & 63)) || uint64_t(o) != (x | y) ||
            uint64_t(an) != (x & y) || uint64_t(e) != (x ^ y) ||
            uint64_t(r) != ~x)
          fail("uint64-arithmetic", seed);
        g_checks++;
      }

      // ---------- the schoolbook reference helpers ----------
      // 64x64 -> 128 via the 32-bit halves ; the 128-bit add / sub /
      // compare / multiply / divide are plain limb code -- the draws
      // and the arithmetic read the same on every host .
      struct ref128_t {
        uint64_t w[2]{};
      };
      const auto ref128_cmp = [](const ref128_t &a,
                                 const ref128_t &b) noexcept {
        if (a.w[1] != b.w[1])
          return a.w[1] <=> b.w[1];
        return a.w[0] <=> b.w[0];
      };
      const auto ref64_mul = [](uint64_t a, uint64_t b) noexcept {
        const uint64_t mask_ = uint64_t(0xffffffffu);
        const uint64_t a0_ = a & mask_, a1_ = a >> 32;
        const uint64_t b0_ = b & mask_, b1_ = b >> 32;
        const uint64_t p00_ = a0_ * b0_;
        const uint64_t p01_ = a0_ * b1_;
        const uint64_t p10_ = a1_ * b0_;
        const uint64_t p11_ = a1_ * b1_;
        const uint64_t mid_ = (p00_ >> 32) + (p01_ & mask_) + (p10_ & mask_);
        return ref128_t{{(p00_ & mask_) | (mid_ << 32),
                         p11_ + (p01_ >> 32) + (p10_ >> 32) + (mid_ >> 32)}};
      };
      const auto ref128_add = [](const ref128_t &a,
                                 const ref128_t &b) noexcept {
        ref128_t r_{};
        r_.w[0] = a.w[0] + b.w[0];
        const uint64_t c_ = uint64_t(r_.w[0] < a.w[0]);
        r_.w[1] = a.w[1] + b.w[1] + c_; // mod 2^128 : the top carry drops
        return r_;
      };
      const auto ref128_sub = [](const ref128_t &a,
                                 const ref128_t &b) noexcept {
        ref128_t r_{};
        r_.w[0] = a.w[0] - b.w[0];
        const uint64_t br_ = uint64_t(a.w[0] < b.w[0]);
        r_.w[1] = a.w[1] - b.w[1] - br_; // mod 2^128 : the top borrow drops
        return r_;
      };
      const auto ref128_mul = [&](const ref128_t &a,
                                  const ref128_t &b) noexcept {
        // ( lo * lo ) + ( ( lo * hi ) << 64 ) + ( ( hi * lo ) << 64 )
        // mod 2^128 -- the hi * hi term vanishes modulo 2^128 .
        const ref128_t p00_ = ref64_mul(a.w[0], b.w[0]);
        const ref128_t p01_ = ref64_mul(a.w[0], b.w[1]);
        const ref128_t p10_ = ref64_mul(a.w[1], b.w[0]);
        const auto word_shl_ = [](const ref128_t &p_) noexcept {
          return ref128_t{{0, p_.w[0]}};
        };
        return ref128_add(ref128_add(p00_, word_shl_(p01_)), word_shl_(p10_));
      };
      const auto ref128_divmod = [&](const ref128_t &a,
                                     const ref128_t &b) noexcept {
        // the restoring bit-by-bit long division : 128 rounds of
        // compare - subtract on the limb pair , fully portable .
        ref128_t q_{}, r_{};
        for (intlen_t bit_ = 127; 0 <= bit_; bit_--) {
          // r = ( r << 1 ) | bit ( a , bit ) ; the old top bit of r is
          // always 0 ( r < b , and b <= a holds from the second round )
          // so the shift never loses it .
          r_.w[1] = (r_.w[1] << 1) | (r_.w[0] >> 63);
          r_.w[0] =
              (r_.w[0] << 1) | ((a.w[size_t(bit_ >> 6)] >> (bit_ & 63)) & 1);
          if (ref128_cmp(r_, b) >= 0) {
            r_ = ref128_sub(r_, b);
            q_.w[size_t(bit_ >> 6)] |= uint64_t(1) << (bit_ & 63);
          }
        }
        return std::tuple<ref128_t, ref128_t>{q_, r_};
      };
      const auto ref128_shl = [](const ref128_t &a, uintlen_t amount) noexcept {
        ref128_t r_{};
        if (amount < 64) {
          r_.w[0] = a.w[0] << amount;
          r_.w[1] =
              (a.w[1] << amount) | (amount ? (a.w[0] >> (64 - amount)) : 0);
        } else if (amount < 128) {
          r_.w[0] = 0;
          r_.w[1] = a.w[0] << (amount - 64);
        } // 128 and up : zeroed
        return r_;
      };
      const auto ref128_shr = [](const ref128_t &a, uintlen_t amount) noexcept {
        ref128_t r_{};
        if (amount < 64) {
          r_.w[1] = a.w[1] >> amount;
          r_.w[0] =
              (a.w[0] >> amount) | (amount ? (a.w[1] << (64 - amount)) : 0);
        } else if (amount < 128) {
          r_.w[1] = 0;
          r_.w[0] = a.w[1] >> (amount - 64);
        }
        return r_;
      };

      // the u128 battery vs the schoolbook reference .
      for (uintlen_t round = 0; round < 12; ++round) {
        // one draw per statement : the declarator order stays pinned .
        const uint64_t x0 = rng();
        const uint64_t x1 = rng();
        const uint64_t y0 = rng() | 1; // the divisor is never zero
        const uint64_t y1 = rng() >> 32;
        const ref128_t x{{x0, x1}};
        const ref128_t y{{y0, y1}};
        using u128 = uintN_t<pi_version_v, 128>;
        u128 a{}, b{};
        a.nth_word(0) = x0;
        a.nth_word(1) = x1;
        b.nth_word(0) = y0;
        b.nth_word(1) = y1;
        const u128 sum = a + b, dif = a - b, prd = a * b, quo = a / b,
                   rem = a % b;
        const ref128_t rs = ref128_add(x, y), rd = ref128_sub(x, y),
                       rp = ref128_mul(x, y);
        const auto [rq, rrem] = ref128_divmod(x, y);
        bool ok = true;
        ok &= sum.nth_word(0) == rs.w[0] && sum.nth_word(1) == rs.w[1];
        ok &= dif.nth_word(0) == rd.w[0] && dif.nth_word(1) == rd.w[1];
        ok &= prd.nth_word(0) == rp.w[0] && prd.nth_word(1) == rp.w[1];
        ok &= quo.nth_word(0) == rq.w[0] && quo.nth_word(1) == rq.w[1];
        ok &= rem.nth_word(0) == rrem.w[0] && rem.nth_word(1) == rrem.w[1];
        if (!ok)
          fail("uint128-arithmetic", seed);
        g_checks++;
      }
      // the 256 bit battery vs the schoolbook reference .
      struct ref256_t {
        uint64_t w[4]{};
      };
      auto ref_add = [](const ref256_t &a, const ref256_t &b) noexcept {
        // the portable carry chain : the overflow flag is a comparison
        ref256_t r{};
        uint64_t carry_ = 0;
        for (int i = 0; i < 4; ++i) {
          const uint64_t s_ = a.w[i] + b.w[i];
          const uint64_t c1_ = uint64_t(s_ < a.w[i]);
          r.w[i] = s_ + carry_;
          carry_ = c1_ | uint64_t(r.w[i] < s_);
        }
        return r;
      };
      auto ref_mul = [&ref64_mul](const ref256_t &a,
                                  const uint64_t c) noexcept {
        // limb * 64-bit via the 32-bit halves ; the running carry is
        // one word per limb .
        ref256_t r{};
        uint64_t carry_ = 0;
        for (int i = 0; i < 4; ++i) {
          const ref128_t p_ = ref64_mul(a.w[i], c);
          const uint64_t t_ = p_.w[0] + carry_;
          const uint64_t c1_ = uint64_t(t_ < p_.w[0]);
          r.w[i] = t_;
          carry_ = p_.w[1] + c1_;
        }
        return r;
      };
      auto ref_shl = [](const ref256_t &a, uintlen_t sh) noexcept {
        // the plain limb shift : whole words then the bit remainder .
        ref256_t r{};
        const uintlen_t limb = sh / 64, bit = sh % 64;
        for (int i = 3; i >= 0; --i) {
          const int src = i - int(limb);
          const uint64_t v = (src >= 0) ? a.w[src] : 0;
          const uint64_t hi = (src - 1 >= 0) ? a.w[src - 1] : 0;
          r.w[i] = bit ? ((v << bit) | (hi >> (64 - bit))) : v;
        }
        return r;
      };
      for (uintlen_t round = 0; round < 12; ++round) {
        using u256 = uintN_t<pi_version_v, 256>;
        ref256_t x{};
        u256 a{};
        for (int w = 0; w < 4; ++w) {
          x.w[w] = rng() >> 4; // keep the top small so sums never carry out
          a.nth_word(w) = x.w[w];
        }
        const uint64_t k = uint64_t(rng() >> 32) | 1;
        const uintlen_t sh = uintlen_t(g_div.mod(rng(), 200, seed));
        u256 cb{};
        cb.nth_word(0) = k;
        ref256_t rx = ref_add(x, x);
        u256 sum = a + a;
        ref256_t rm = ref_mul(x, k);
        u256 prd = a * cb;
        ref256_t rs = ref_shl(x, sh);
        u256 shf = a << sh;
        bool ok = true;
        for (int w = 0; w < 4; ++w) {
          ok &= sum.nth_word(w) == rx.w[w];
          ok &= prd.nth_word(w) == rm.w[w];
          ok &= shf.nth_word(w) == rs.w[w];
        }
        if (!ok)
          fail("uint256-arithmetic", seed);
        g_checks++;
      }
      // the dynamic widths : the span view type against the schoolbook
      // reference .
      for (uintlen_t round = 0; round < 8; ++round) {
        uint64_t wa[2] = {rng() >> 6, rng() >> 40};
        uint64_t wb[2] = {rng() >> 6, 0};
        wb[0] &= wa[0] | (uint64_t(1) << 62);
        wb[1] = 0;
        const ref128_t a{{wa[0], wa[1]}};
        const ref128_t b{{wb[0], 0}};
        uint64_t va[2] = {wa[0], wa[1]}, vb[2] = {wb[0], wb[1]};
        uint_dyn_t<pi_version_v, false> u(std::span<uint64_t>(va, 2));
        const uint_dyn_t<pi_version_v, true> v(
            std::span<const uint64_t>(vb, 2));
        u += v;
        ref128_t want = ref128_add(a, b);
        if ((uint64_t)u.nth_word(0) != want.w[0] ||
            (uint64_t)u.nth_word(1) != want.w[1])
          fail("uintdyn-add", seed);
        u *= uint64_t(3);
        want = ref128_mul(want, ref128_t{{3, 0}});
        if ((uint64_t)u.nth_word(0) != want.w[0] ||
            (uint64_t)u.nth_word(1) != want.w[1])
          fail("uintdyn-mul", seed);
        // the division routine : the static quotient + remainder pair .
        {
          uint64_t dq[2] = {}, dmn[2] = {want.w[0], want.w[1]};
          uint64_t drv[2] = {uint64_t(rng() >> 24) | 1, 0};
          uint_dyn_t<pi_version_v, false> dvq(std::span<uint64_t>(dq, 2));
          uint_dyn_t<pi_version_v, false> dvm(std::span<uint64_t>(dmn, 2));
          uint_dyn_t<pi_version_v, false> dvr(std::span<uint64_t>(drv, 2));
          std::ignore =
              uint_dyn_t<pi_version_v, false>::operator_modulo_and_devide(
                  dvq, dvm, dvr);
          const auto [rq, rrem] = ref128_divmod(want, ref128_t{{drv[0], 0}});
          if (dq[0] != rq.w[0] || dq[1] != rq.w[1] || dmn[0] != rrem.w[0] ||
              dmn[1] != rrem.w[1])
            fail("uintdyn-division", seed);
        }
        // shifts , bit ops and comparisons on fresh values .
        uint64_t sa[2] = {rng() >> 6, rng() >> 50};
        uint64_t sb[2] = {rng() >> 6, rng() >> 50};
        const uintlen_t amount = uintlen_t(g_div.mod(rng(), 40, seed));
        const ref128_t sref{{sa[0], sa[1]}};
        const ref128_t tref{{sb[0], sb[1]}};
        uint64_t pva[2] = {sa[0], sa[1]}, pvb[2] = {sb[0], sb[1]};
        uint_dyn_t<pi_version_v, false> p(std::span<uint64_t>(pva, 2));
        const uint_dyn_t<pi_version_v, true> qv(
            std::span<const uint64_t>(pvb, 2));
        p <<= amount;
        const ref128_t want_shl = ref128_shl(sref, amount);
        if ((uint64_t)p.nth_word(0) != want_shl.w[0] ||
            (uint64_t)p.nth_word(1) != want_shl.w[1])
          fail("uintdyn-shl", seed);
        p >>= amount;
        const ref128_t want_shr = ref128_shr(want_shl, amount);
        if ((uint64_t)p.nth_word(0) != want_shr.w[0] ||
            (uint64_t)p.nth_word(1) != want_shr.w[1])
          fail("uintdyn-shr", seed);
        p &= qv;
        const ref128_t want_and{{sref.w[0] & tref.w[0], sref.w[1] & tref.w[1]}};
        if ((uint64_t)p.nth_word(0) != want_and.w[0] ||
            (uint64_t)p.nth_word(1) != want_and.w[1])
          fail("uintdyn-and", seed);
        p |= qv;
        const ref128_t want_or{
            {want_and.w[0] | tref.w[0], want_and.w[1] | tref.w[1]}};
        if ((uint64_t)p.nth_word(0) != want_or.w[0] ||
            (uint64_t)p.nth_word(1) != want_or.w[1])
          fail("uintdyn-or", seed);
        p ^= qv;
        const ref128_t want_xor{
            {want_or.w[0] ^ tref.w[0], want_or.w[1] ^ tref.w[1]}};
        if ((uint64_t)p.nth_word(0) != want_xor.w[0] ||
            (uint64_t)p.nth_word(1) != want_xor.w[1])
          fail("uintdyn-xor", seed);
        g_checks++;
      }
      // the ascii round trips .
      for (uintlen_t round = 0; round < 8; ++round) {
        const uint64_t x = rng();
        char buf1[32]{}, buf2[32]{};
        u64 a{};
        a.nth_word(0) = x;
        const uintlen_t len = a.to_ascii(buf1, sizeof(buf1));
        std::snprintf(buf2, sizeof(buf2), "%llu", (unsigned long long)x);
        if (std::string(buf1, len) != std::string(buf2))
          fail("uint64-to-ascii", seed);
        u64 back{};
        back.unchecked_from_ascii(std::span<const char>(buf1, len));
        if (back.nth_word(0) != x)
          fail("uint64-from-ascii", seed);
        using u128 = uintN_t<pi_version_v, 128>;
        u128 big{}, big2{};
        // one draw per statement : the word order stays pinned ( the
        // old single-expression wiring was an unspecified-order draw ) .
        const uint64_t v_hi = rng();
        const uint64_t v_lo = rng();
        big.nth_word(0) = v_lo;
        big.nth_word(1) = v_hi;
        char b3[48]{};
        const uintlen_t l3 = big.to_ascii(b3, sizeof(b3));
        big2.unchecked_from_ascii(std::span<const char>(b3, l3));
        if (big2.nth_word(0) != v_lo || big2.nth_word(1) != v_hi)
          fail("uint128-ascii-roundtrip", seed);
        g_checks++;
      }
    }
  }
}

} // namespace fuzz_ns
} // namespace graph_fuzz_detail_ns
} // namespace mjz::graph_ns::test_ns

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : a TU per fuzz
// file , every main = int run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv)
// with _ being / . the cmake wrapper ( the generated tus/<slug>.cpp )
// calls this face ; the driver rides fuzz_seat_main.hpp . the
// monolith graph_fuzz.hpp keeps the byte-identical campaign .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int run_test_graph_fuzz_uint_s24_fixed_dynamic_width(int argc,
                                                            char **argv) {
  namespace fn = graph_fuzz_detail_ns::fuzz_ns;
  return graph_fuzz_detail_ns::run_fuzz_seat_main(
      argc, argv, "s24_fixed_dynamic_width",
      [](fn::fuzz_state_t &st) { fn::s24_fixed_dynamic_width(st); });
}
} // namespace mjz::graph_ns::test_ns

#endif
