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
#ifndef MJZ_SRC_GRAPH_TEST_graph_fuzz_uint_s24_fixed_dynamic_width_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_fuzz_uint_s24_fixed_dynamic_width_FILE_

#include "../fuzz_common.hpp"
#include "../fuzz_state.hpp"
#include <cstdint>
#include <cstdio>
#include <span>
#include <string>
#include <tuple>

namespace mjz::graph_ns::test_ns {
namespace graph_fuzz_detail_ns {
namespace fuzz_ns {

using namespace pi_ns;
using namespace mjz::graph_ns;

static void s24_fixed_dynamic_width(fuzz_state_t &st) {
  [[maybe_unused]] auto &rng = st.rng;
  [[maybe_unused]] const uint64_t seed = st.seed;
  [[maybe_unused]] auto &c = st.c;
  [[maybe_unused]] auto &f = st.c.func;
  [[maybe_unused]] const uintlen_t n = st.n;
  [[maybe_unused]] const uintlen_t first_entry = st.first_entry;
  [[maybe_unused]] auto &ref = st.ref;
  [[maybe_unused]] auto &rr = st.rr;
  std::printf("  [s24]\n");
  {
    // 24. the fixed width and dynamic width unsigned integers vs their
    // independent references .
    {
      using u64 = uintN_t<pi_version_v, 64>;
      for (uintlen_t round = 0; round < 24; ++round) {
        const uint64_t x = rng(), y = rng() | 1;
        u64 a{}, b{}, q{}, m{}, s{}, t{}, o{}, n{}, e{}, r{};
        a.nth_word(0) = x;
        b.nth_word(0) = y;
        q.nth_word(0) = x / y;
        m.nth_word(0) = x % y;
        s.nth_word(0) = uint64_t(x) << (y & 63);
        t.nth_word(0) = x >> (y & 63);
        o.nth_word(0) = x | y;
        n.nth_word(0) = x & y;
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
            uint64_t(n) != (x & y) || uint64_t(e) != (x ^ y) ||
            uint64_t(r) != ~x)
          fail("uint64-arithmetic", seed);
        g_checks++;
      }
      for (uintlen_t round = 0; round < 12; ++round) {
        // the cast - free reference wiring ( no *( uint64_t * ) &__int128 ,
        // the strict aliasing hazard at - O2 ) .
        using u128 = uintN_t<pi_version_v, 128>;
        const uint64_t x0 = rng(), x1 = rng(), y0 = rng() | 1, y1 = rng() >> 32;
        const unsigned __int128 x = ((unsigned __int128)x1 << 64) | x0;
        const unsigned __int128 y = ((unsigned __int128)y1 << 64) | y0;
        u128 a{}, b{};
        a.nth_word(0) = x0;
        a.nth_word(1) = x1;
        b.nth_word(0) = y0;
        b.nth_word(1) = y1;
        const u128 sum = a + b, dif = a - b, prd = a * b, quo = a / b,
                   rem = a % b;
        const unsigned __int128 rs = x + y, rd = x - y, rp = x * y, rq = x / y,
                                rr = x % y;
        bool ok = true;
        ok &= sum.nth_word(0) == uint64_t(rs) &&
              sum.nth_word(1) == uint64_t(rs >> 64);
        ok &= dif.nth_word(0) == uint64_t(rd) &&
              dif.nth_word(1) == uint64_t(rd >> 64);
        ok &= prd.nth_word(0) == uint64_t(rp) &&
              prd.nth_word(1) == uint64_t(rp >> 64);
        ok &= quo.nth_word(0) == uint64_t(rq) &&
              quo.nth_word(1) == uint64_t(rq >> 64);
        ok &= rem.nth_word(0) == uint64_t(rr) &&
              rem.nth_word(1) == uint64_t(rr >> 64);
        if (!ok)
          fail("uint128-arithmetic", seed);
        g_checks++;
      }
      // the 256 bit battery vs the schoolbook reference .
      struct ref256_t {
        uint64_t w[4]{};
      };
      auto ref_add = [](const ref256_t &a, const ref256_t &b) noexcept {
        ref256_t r{};
        unsigned __int128 carry = 0;
        for (int i = 0; i < 4; ++i) {
          const unsigned __int128 s =
              (unsigned __int128)a.w[i] + b.w[i] + (uint64_t)carry;
          r.w[i] = (uint64_t)s;
          carry = s >> 64;
        }
        return r;
      };
      auto ref_mul = [](const ref256_t &a, const uint64_t c) noexcept {
        ref256_t r{};
        unsigned __int128 carry = 0;
        for (int i = 0; i < 4; ++i) {
          const unsigned __int128 s =
              (unsigned __int128)a.w[i] * c + (uint64_t)carry;
          r.w[i] = (uint64_t)s;
          carry = s >> 64;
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
        const uint64_t c = uint64_t(rng() >> 32) | 1;
        const uintlen_t sh = uintlen_t(g_div.mod(rng(), 200, seed));
        u256 cb{};
        cb.nth_word(0) = c;
        ref256_t rx = ref_add(x, x);
        u256 sum = a + a;
        ref256_t rm = ref_mul(x, c);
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
      // the dynamic widths : the span view type against the u128 reference .
      for (uintlen_t round = 0; round < 8; ++round) {
        uint64_t wa[2] = {rng() >> 6, rng() >> 40};
        uint64_t wb[2] = {rng() >> 6, 0};
        wb[0] &= wa[0] | (uint64_t(1) << 62);
        wb[1] = 0;
        const unsigned __int128 a = ((unsigned __int128)wa[1] << 64) | wa[0];
        const unsigned __int128 b = wb[0];
        uint64_t va[2] = {wa[0], wa[1]}, vb[2] = {wb[0], wb[1]};
        uint_dyn_t<pi_version_v, false> u(std::span<uint64_t>(va, 2));
        const uint_dyn_t<pi_version_v, true> v(
            std::span<const uint64_t>(vb, 2));
        u += v;
        unsigned __int128 want = a + b;
        if ((uint64_t)u.nth_word(0) != (uint64_t)want ||
            (uint64_t)u.nth_word(1) != (uint64_t)(want >> 64))
          fail("uintdyn-add", seed);
        u *= uint64_t(3);
        want *= 3;
        if ((uint64_t)u.nth_word(0) != (uint64_t)want ||
            (uint64_t)u.nth_word(1) != (uint64_t)(want >> 64))
          fail("uintdyn-mul", seed);
        // the division routine : the static quotient + remainder pair .
        {
          uint64_t dq[2] = {},
                   dmn[2] = {(uint64_t)want, (uint64_t)(want >> 64)};
          uint64_t drv[2] = {uint64_t(rng() >> 24) | 1, 0};
          uint_dyn_t<pi_version_v, false> dvq(std::span<uint64_t>(dq, 2));
          uint_dyn_t<pi_version_v, false> dvm(std::span<uint64_t>(dmn, 2));
          uint_dyn_t<pi_version_v, false> dvr(std::span<uint64_t>(drv, 2));
          std::ignore =
              uint_dyn_t<pi_version_v, false>::operator_modulo_and_devide(
                  dvq, dvm, dvr);
          const unsigned __int128 q = want / drv[0];
          const unsigned __int128 m = want % drv[0];
          if (dq[0] != (uint64_t)q || dq[1] != (uint64_t)(q >> 64) ||
              dmn[0] != (uint64_t)m || dmn[1] != (uint64_t)(m >> 64))
            fail("uintdyn-division", seed);
        }
        // shifts , bit ops and comparisons on fresh values .
        uint64_t sa[2] = {rng() >> 6, rng() >> 50};
        uint64_t sb[2] = {rng() >> 6, rng() >> 50};
        const uintlen_t amount = uintlen_t(g_div.mod(rng(), 40, seed));
        const unsigned __int128 sref = ((unsigned __int128)sa[1] << 64) | sa[0];
        const unsigned __int128 tref = ((unsigned __int128)sb[1] << 64) | sb[0];
        uint64_t pva[2] = {sa[0], sa[1]}, pvb[2] = {sb[0], sb[1]};
        uint_dyn_t<pi_version_v, false> p(std::span<uint64_t>(pva, 2));
        const uint_dyn_t<pi_version_v, true> qv(
            std::span<const uint64_t>(pvb, 2));
        p <<= amount;
        const unsigned __int128 want_shl = sref << amount;
        if ((uint64_t)p.nth_word(0) != (uint64_t)want_shl ||
            (uint64_t)p.nth_word(1) != (uint64_t)(want_shl >> 64))
          fail("uintdyn-shl", seed);
        p >>= amount;
        if ((uint64_t)p.nth_word(0) != (uint64_t)sref ||
            (uint64_t)p.nth_word(1) != (uint64_t)(sref >> 64))
          fail("uintdyn-shr", seed);
        p &= qv;
        const unsigned __int128 want_and = sref & tref;
        if ((uint64_t)p.nth_word(0) != (uint64_t)want_and ||
            (uint64_t)p.nth_word(1) != (uint64_t)(want_and >> 64))
          fail("uintdyn-and", seed);
        p |= qv;
        const unsigned __int128 want_or = want_and | tref;
        if ((uint64_t)p.nth_word(0) != (uint64_t)want_or ||
            (uint64_t)p.nth_word(1) != (uint64_t)(want_or >> 64))
          fail("uintdyn-or", seed);
        p ^= qv;
        const unsigned __int128 want_xor = want_or ^ tref;
        if ((uint64_t)p.nth_word(0) != (uint64_t)want_xor ||
            (uint64_t)p.nth_word(1) != (uint64_t)(want_xor >> 64))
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
        const unsigned __int128 v =
            ((unsigned __int128)(uint64_t)rng() << 64) | (uint64_t)rng();
        for (int w = 0; w < 2; ++w)
          big.nth_word(w) = ((const uint64_t *)&v)[w];
        char b3[48]{};
        const uintlen_t l3 = big.to_ascii(b3, sizeof(b3));
        big2.unchecked_from_ascii(std::span<const char>(b3, l3));
        if (big2.nth_word(0) != (uint64_t)v ||
            big2.nth_word(1) != (uint64_t)(v >> 64))
          fail("uint128-ascii-roundtrip", seed);
        g_checks++;
      }
    }
  }
}

} // namespace fuzz_ns
} // namespace graph_fuzz_detail_ns
} // namespace mjz::graph_ns::test_ns

#endif
