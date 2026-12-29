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
SOFTWARE."*/

// s118_reach_family.hpp -- THE REACH FAMILY ROUND ( the worklist batch ) :
// the reachability_checker_t family of mjz_lib/graph/reach.hpp -- every
// worklist symbol CALLED DIRECTLY ( the checker is a struct , its
// "private" helpers are plain public members ) :
// ( s118a ) the swar pair -- tighten_max_byte_8x8 vs a plain per-byte max
//   loop , tighten_forward / tighten_backward vs the half-preservation +
//   byte-max mirror , plus the swap-composition law ;
// ( s118b ) the power family -- representitive_power_impl / _forward /
//   _backward , the four tuple fields recomputed by hand ( the capped
//   byte cardinals , the bottleneck , the harmonic-mean bit_width shift ,
//   the center-distance wave score ) + the alias law ;
// ( s118c ) rand_gen_t ( the ctor + next mirrored : 0xdeadbeef , the
//   phi multiply , the xorshift-multiply , MY OWN bitswap ) feeding
//   make_forward / make_backward -- the 8 byte pack mirrored from the
//   same generator state through my own countr_zero , the halves pinned ,
//   the swap-composition law ;
// ( s118d ) bijective_mix ( the injectivity law over drawn pairs ) +
//   maximizer_compress_pass_fn ( the walked chain vs the flatten ) ;
// ( s118e ) THE RANDOM BOARDS -- 3 faces ( sparse / dense / the harness
//   cfg rows ) against a plain-c++ closure mirror : the cold sweep calls
//   structured_may_reach + may_reach DIRECTLY ( never a wrong definite ,
//   the exact no for undirected-disconnected pairs ) , the wave_seq
//   board vs my own mutual-reach scc partition + kahn layers , the scc +
//   undirected dsu boards , the front / behind representative boards (
//   the ctor 's inline sweeps -- read as members : range , same-scc
//   constancy , reachability of the picks , the power monotonicity ) ,
//   dominance implies reachability , traverse_representitives + the
//   definite-stability law , traverse + the row / column exactness ,
//   cache_reach + the warming law , can_reach exact on every pair ;
// ( s118f ) THE DEGENERATE BOARDS -- the empty graph , the bare + the
//   self-looped single node , the full cycle ( self-only dominance ) ,
//   the disconnected islands ( a chain + a cycle , the cross pairs an
//   exact no , the dominance board vs the CHK reference ) ;
// ( s118g ) the acyclic dag ( make_acyclic_graph ) -- the wave mirror ,
//   the dominance board vs the CHK reference over the pred-less entries ,
//   the representative boards , can_reach exact .
// NOTE the garbage-edge face is deliberately NOT fed to this checker :
// the reaches assert ( not skip ) on out-of-range targets , so every
// board here is clean rows only -- the junk arms live in the seats
// whose kernels skip ( the dom rounds ) , this one aborts .
#ifndef MJZ_SRC_GRAPH_TEST_graph_fuzz_reach_s118_reach_family_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_fuzz_reach_s118_reach_family_FILE_

#include "../../../reach.hpp"
#include "../fuzz_common.hpp"
#include "../fuzz_graph_gen.hpp"
#include "../fuzz_oracles.hpp"
#include "../fuzz_state.hpp"

#include "../fuzz_seat_main.hpp"
namespace mjz::graph_ns::test_ns {
namespace graph_fuzz_detail_ns {
namespace fuzz_ns {

using namespace pi_ns;
using namespace mjz::graph_ns;

static void s118_reach_family(fuzz_state_t &st) {
  MJZ_MAYBE_UNUSED auto &rng = st.rng;
  MJZ_MAYBE_UNUSED const uint64_t seed = st.seed;
  MJZ_MAYBE_UNUSED auto &c = st.c;
  MJZ_MAYBE_UNUSED auto &f = st.c.func;
  MJZ_MAYBE_UNUSED const uintlen_t n = st.n;
  std::printf("  [s118]\n");

  using checker_t = reachability_checker_t<pi_version_v>;
  using u128_t = uintN_t<pi_version_v, 128>;
  const uint32_t phi32 = uint32_t(checker_t::phi_128);

  // the plain per-byte max ( the swar oracle )
  auto byte_max = [](uint64_t a, uint64_t b) noexcept -> uint64_t {
    uint64_t r = 0;
    for (uintlen_t i = 0; i < 8; ++i) {
      const uint64_t x = (a >> (8 * i)) & 0xffu;
      const uint64_t y = (b >> (8 * i)) & 0xffu;
      r |= (x > y ? x : y) << (8 * i);
    }
    return r;
  };
  // the full 32-bit reversal ( MY OWN bitswap for the rng mirror )
  auto rev32 = [](uint32_t x) noexcept -> uint32_t {
    uint32_t r = 0;
    for (int b = 0; b < 32; ++b) {
      r = (r << 1) | (x & 1u);
      x >>= 1;
    }
    return r;
  };
  // the brute closure ( the plain-c++ reachability mirror , the s60 idiom )
  auto brute_closure = [](const std::vector<std::vector<uintlen_t>> &rows) {
    const uintlen_t m = uintlen_t(rows.size());
    std::vector<std::vector<uint8_t>> r(m, std::vector<uint8_t>(m, 0));
    for (uintlen_t s = 0; s < m; ++s) {
      r[s][s] = 1;
      std::vector<uintlen_t> stack{s};
      while (!stack.empty()) {
        const uintlen_t u = stack.back();
        stack.pop_back();
        for (uintlen_t v : rows[u])
          if (!r[s][v]) {
            r[s][v] = 1;
            stack.push_back(v);
          }
      }
    }
    return r;
  };
  // the undirected components ( my own union-find-free bfs both ways )
  auto undirected_comps = [](const std::vector<std::vector<uintlen_t>> &rows) {
    const uintlen_t m = uintlen_t(rows.size());
    std::vector<uintlen_t> comp(m, uintlen_t(-1));
    uintlen_t next{};
    for (uintlen_t s = 0; s < m; ++s) {
      if (comp[s] != uintlen_t(-1))
        continue;
      std::vector<uintlen_t> stack{s};
      comp[s] = next;
      while (!stack.empty()) {
        const uintlen_t u = stack.back();
        stack.pop_back();
        for (uintlen_t v : rows[u])
          if (comp[v] == uintlen_t(-1)) {
            comp[v] = next;
            stack.push_back(v);
          }
        for (uintlen_t p = 0; p < m; ++p)
          for (uintlen_t v : rows[p])
            if (v == u && comp[p] == uintlen_t(-1)) {
              comp[p] = next;
              stack.push_back(p);
            }
      }
      ++next;
    }
    return comp;
  };
  // the wave mirror : the scc partition by mutual reach + the kahn layers
  // over my own condensation ( duplicate arcs counted ) -- returns the
  // layer count , fills the per-node waves
  auto my_waves = [](const std::vector<std::vector<uintlen_t>> &rows,
                     const std::vector<std::vector<uint8_t>> &reach,
                     std::vector<intlen_t> &wave_out) -> intlen_t {
    const uintlen_t m = uintlen_t(rows.size());
    std::vector<uintlen_t> scc_of(m, uintlen_t(-1));
    uintlen_t scc_count{};
    for (uintlen_t u = 0; u < m; ++u)
      if (scc_of[u] == uintlen_t(-1)) {
        for (uintlen_t v = u; v < m; ++v)
          if (reach[u][v] && reach[v][u])
            scc_of[v] = scc_count;
        ++scc_count;
      }
    std::vector<uintlen_t> members(scc_count, 0);
    std::vector<uint8_t> cyclic(scc_count, 0);
    for (uintlen_t u = 0; u < m; ++u)
      ++members[scc_of[u]];
    for (uintlen_t u = 0; u < m; ++u) {
      if (members[scc_of[u]] > 1)
        cyclic[scc_of[u]] = 1;
      for (uintlen_t v : rows[u])
        if (v == u)
          cyclic[scc_of[u]] = 1;
    }
    std::vector<intlen_t> in_deg(scc_count, 0);
    for (uintlen_t u = 0; u < m; ++u)
      for (uintlen_t v : rows[u])
        if (scc_of[u] != scc_of[v])
          ++in_deg[scc_of[v]];
    std::vector<uintlen_t> layer(scc_count, 0);
    std::vector<uintlen_t> frontier{};
    for (uintlen_t s = 0; s < scc_count; ++s)
      if (!in_deg[s])
        frontier.push_back(s);
    intlen_t wave_count = 0;
    while (!frontier.empty()) {
      ++wave_count;
      std::vector<uintlen_t> next_frontier{};
      for (uintlen_t s : frontier) {
        layer[s] = uintlen_t(wave_count);
        for (uintlen_t u = 0; u < m; ++u) {
          if (scc_of[u] != s)
            continue;
          for (uintlen_t v : rows[u]) {
            const uintlen_t d = scc_of[v];
            if (d == s)
              continue;
            if (--in_deg[d] == 0)
              next_frontier.push_back(d);
          }
        }
      }
      frontier = std::move(next_frontier);
    }
    wave_out.assign(m, 0);
    for (uintlen_t u = 0; u < m; ++u)
      wave_out[u] = cyclic[scc_of[u]] ? -intlen_t(layer[scc_of[u]])
                                      : intlen_t(layer[scc_of[u]]);
    return wave_count;
  };
  // the power mirror : the four fields recomputed from the raw halves
  struct pw_t {
    u128_t harmonic{};
    uint64_t bottleneck{};
    u128_t card{};
    uint64_t wave_score{};
  };
  auto power_mirror = [&](u128_t t, intlen_t wave, intlen_t mw) -> pw_t {
    const uint64_t f_hll = uint64_t(t), b_hll = uint64_t(t >> 64);
    uint64_t f_card = 0, b_card = 0;
    for (uintlen_t i = 0; i < 8; ++i) {
      f_card += uint64_t(1)
                << std::min<uint64_t>((f_hll >> (8 * i)) & 0xffu, 60);
      b_card += uint64_t(1)
                << std::min<uint64_t>((b_hll >> (8 * i)) & 0xffu, 60);
    }
    const uint64_t bottleneck = f_card < b_card ? f_card : b_card;
    const u128_t card = u128_t(f_card) * u128_t(b_card);
    const u128_t one_or = u128_t(1) | (u128_t(f_card) + u128_t(b_card));
    const uint64_t ow = uint64_t(one_or), oh = uint64_t(one_or >> 64);
    const uintlen_t bw =
        oh ? 64 + uintlen_t(std::bit_width(oh)) : uintlen_t(std::bit_width(ow));
    uint64_t wave_score = 0;
    if (mw > 1) {
      const intlen_t aw = wave < 0 ? -wave : wave;
      intlen_t dist = (mw / 2) - aw;
      if (dist < 0)
        dist = -dist;
      wave_score = uint64_t(mw - dist);
    }
    return pw_t{card >> (bw - 1), bottleneck, card, wave_score};
  };

  // ( s118a ) the swar pair : the byte-max + the tighten halves
  {
    for (uintlen_t draw = 0; draw < 32; ++draw) {
      const uint64_t x = rng(), y = rng();
      if (checker_t::tighten_max_byte_8x8(x, y) != byte_max(x, y))
        fail("swar-byte-max", seed);
      if (checker_t::tighten_max_byte_8x8(y, x) != byte_max(x, y))
        fail("swar-byte-max-commutative", seed);
      g_checks += 2;
    }
    // the pinned swar corners : the msb-only , the all-bits , the equal
    {
      const uint64_t corners[4][2] = {
          {0, ~uint64_t(0)},
          {0x8080808080808080ull, 0x7f7f7f7f7f7f7f7full},
          {0xdeadbeefcafe1234ull, 0xdeadbeefcafe1234ull},
          {0xffffffffffffffffull, 0x0}};
      for (const auto &cr : corners) {
        if (checker_t::tighten_max_byte_8x8(cr[0], cr[1]) !=
            byte_max(cr[0], cr[1]))
          fail("swar-byte-max-corner", seed);
        g_checks++;
      }
    }
    for (uintlen_t draw = 0; draw < 24; ++draw) {
      u128_t a{}, b{};
      a.nth_word(0) = rng();
      a.nth_word(1) = rng();
      b.nth_word(0) = rng();
      b.nth_word(1) = rng();
      const uint64_t a_lo = uint64_t(a), a_hi = uint64_t(a >> 64);
      const uint64_t b_lo = uint64_t(b), b_hi = uint64_t(b >> 64);
      // the forward : the high half preserved , the low bytemaxed
      const u128_t fwd = checker_t::tighten_forward(a, b);
      if (uint64_t(fwd >> 64) != a_hi || uint64_t(fwd) != byte_max(a_lo, b_lo))
        fail("tighten-forward-mirror", seed);
      // the backward : the low half preserved , the high bytemaxed
      const u128_t bwd = checker_t::tighten_backward(a, b);
      if (uint64_t(bwd) != a_lo || uint64_t(bwd >> 64) != byte_max(a_hi, b_hi))
        fail("tighten-backward-mirror", seed);
      // the composition : backward == swap ( forward ( swap , swap ) )
      u128_t sa{}, sb{};
      sa.nth_word(0) = a_hi;
      sa.nth_word(1) = a_lo;
      sb.nth_word(0) = b_hi;
      sb.nth_word(1) = b_lo;
      const u128_t comp = checker_t::tighten_forward(sa, sb);
      if (uint64_t(comp) != uint64_t(bwd >> 64) ||
          uint64_t(comp >> 64) != uint64_t(bwd))
        fail("tighten-composition", seed);
      g_checks += 3;
    }
  }

  // ( s118b ) the power family : the mirror + the alias law
  {
    for (uintlen_t draw = 0; draw < 24; ++draw) {
      u128_t t{};
      t.nth_word(0) = rng();
      t.nth_word(1) = rng();
      const intlen_t mw = intlen_t(1 + g_div.mod(rng(), 8, seed));
      const intlen_t wave =
          intlen_t(g_div.mod(rng(), uint64_t(2 * mw + 1), seed)) - mw;
      const pw_t want = power_mirror(t, wave, mw);
      auto [h1, b1, c1, w1] = checker_t::representitive_power_impl(t, wave, mw);
      auto [h2, b2, c2, w2] =
          checker_t::representitive_power_forward(t, wave, mw);
      auto [h3, b3, c3, w3] =
          checker_t::representitive_power_backward(t, wave, mw);
      if (h1 != want.harmonic || b1 != want.bottleneck || c1 != want.card ||
          w1 != want.wave_score)
        fail("power-impl-mirror", seed);
      if (h2 != want.harmonic || b2 != want.bottleneck || c2 != want.card ||
          w2 != want.wave_score)
        fail("power-forward-mirror", seed);
      if (h3 != want.harmonic || b3 != want.bottleneck || c3 != want.card ||
          w3 != want.wave_score)
        fail("power-backward-mirror", seed);
      if (h1 != h2 || b1 != b2 || c1 != c2 || w1 != w2 || h1 != h3 ||
          b1 != b3 || c1 != c3 || w1 != w3)
        fail("power-alias-law", seed);
      g_checks += 4;
    }
    // the pinned wave corners : max_wave 1 ( the score off ) + the ends
    {
      u128_t t{};
      t.nth_word(0) = 0x0f0f0f0f0f0f0f0full;
      t.nth_word(1) = 0x3c3c3c3c3c3c3c3cull;
      const pw_t want = power_mirror(t, 0, 1);
      auto [h1, b1, c1, w1] = checker_t::representitive_power_forward(t, 0, 1);
      auto [h2, b2, c2, w2] = checker_t::representitive_power_backward(t, 0, 1);
      if (h1 != want.harmonic || b1 != want.bottleneck ||
          w1 != want.wave_score || h2 != want.harmonic ||
          b2 != want.bottleneck || w2 != want.wave_score || c1 != want.card ||
          c2 != want.card)
        fail("power-corner", seed);
      g_checks++;
    }
  }

  // ( s118c ) the rng + the make pair : the recurrence mirrored by hand ,
  // the byte pack mirrored through my own countr_zero
  {
    checker_t::rand_gen_t rgm{};
    checker_t::rand_gen_t rg2{};
    std::array<uint32_t, 64> mir{};
    {
      uint32_t s = 0xdeadbeefu * phi32;
      for (uintlen_t i = 0; i < 64; ++i) {
        s ^= s >> 16;
        s *= phi32;
        mir[i] = rev32(s);
      }
    }
    for (uintlen_t i = 0; i < 64; ++i) {
      if (rgm.rand_generator[i] != mir[i] || rg2.rand_generator[i] != mir[i])
        fail("rand-gen-ctor-mirror", seed);
      g_checks++;
    }
    for (uintlen_t rounds = 0; rounds < 3; ++rounds) {
      rgm.next();
      for (auto &w : mir) {
        w ^= w >> 16;
        w *= phi32;
      }
      for (uintlen_t i = 0; i < 64; ++i) {
        if (rgm.rand_generator[i] != mir[i])
          fail("rand-gen-next-mirror", seed);
        g_checks++;
      }
    }
    // the countr_zero of the bit-cast 256-bit words , mirrored from the
    // raw uint32 stream ( little-endian limbs , the first non-zero word )
    auto ctz256 = [&](const std::array<uint32_t, 64> &w,
                      uintlen_t i) noexcept -> uintlen_t {
      for (uintlen_t j = 0; j < 4; ++j) {
        const uint64_t limb =
            uint64_t(w[8 * i + 2 * j]) | (uint64_t(w[8 * i + 2 * j + 1]) << 32);
        if (limb)
          return 64 * j + uintlen_t(std::countr_zero(limb));
      }
      return 256;
    };
    auto pack_of = [&](const std::array<uint32_t, 64> &w) noexcept -> uint64_t {
      uint64_t pack = 0;
      for (uintlen_t i = 0; i < 8; ++i)
        pack |= uint64_t(uint8_t(ctz256(w, i))) << (8 * i);
      return pack;
    };
    for (uintlen_t draw = 0; draw < 8; ++draw) {
      checker_t::rand_gen_t rgf{}, rgbk{};
      u128_t t{};
      t.nth_word(0) = rng();
      t.nth_word(1) = rng();
      const uint64_t t_lo = uint64_t(t), t_hi = uint64_t(t >> 64);
      rgf.next(); // the ctor 's own order : next ( ) then the read
      rgbk.next();
      const auto snapf = rgf.rand_generator;
      const auto snapb = rgbk.rand_generator;
      const uint64_t pack = pack_of(snapf);
      const uint64_t packb = pack_of(snapb);
      u128_t got = t;
      checker_t::make_forward(got, rgf);
      if (uint64_t(got >> 64) != t_hi || uint64_t(got) != (t_lo | pack))
        fail("make-forward-mirror", seed);
      u128_t gotb = t;
      checker_t::make_backward(gotb, rgbk);
      if (uint64_t(gotb) != t_lo || uint64_t(gotb >> 64) != (t_hi | packb))
        fail("make-backward-mirror", seed);
      // the composition : backward == swap ( forward ( swap ) ) over the
      // same state ( rgf untouched by the read-only calls )
      u128_t sw{};
      sw.nth_word(0) = t_hi;
      sw.nth_word(1) = t_lo;
      u128_t comp = sw;
      checker_t::make_forward(comp, rgf);
      if (uint64_t(comp) != uint64_t(gotb >> 64) ||
          uint64_t(comp >> 64) != uint64_t(gotb))
        fail("make-composition", seed);
      g_checks += 3;
    }
  }

  // ( s118d ) the mix + the compress : the injectivity , the flatten
  {
    const uintlen_t mp = 8;
    std::vector<uintlen_t> us(mp), vs(mp);
    for (uintlen_t i = 0; i < mp; ++i) {
      us[i] = uintlen_t(g_div.mod(rng(), 40, seed));
      vs[i] = uintlen_t(g_div.mod(rng(), 40, seed));
    }
    us[0] = 0;
    vs[0] = 0; // the corner pairs
    us[1] = 0;
    vs[1] = 1;
    us[2] = 1;
    vs[2] = 0;
    us[3] = 39;
    vs[3] = 39;
    for (uintlen_t i = 0; i < mp; ++i) {
      const u128_t mi = checker_t::bijective_mix(us[i], vs[i]);
      for (uintlen_t j = 0; j < mp; ++j) {
        const u128_t mj = checker_t::bijective_mix(us[j], vs[j]);
        const bool same = (us[i] == us[j] && vs[i] == vs[j]);
        if ((mi == mj) != same)
          fail("bijective-mix-injectivity", seed);
        g_checks++;
      }
    }
    for (uintlen_t draw = 0; draw < 12; ++draw) {
      const uintlen_t m = uintlen_t(2 + g_div.mod(rng(), 9, seed));
      std::vector<uintlen_t> arr(m);
      if (g_div.mod(rng(), 2, seed) != 0) {
        // the chain face : i -> i+1 , the tail self-pointing
        for (uintlen_t i = 0; i + 1 < m; ++i)
          arr[i] = i + 1;
        arr[m - 1] = m - 1;
      } else {
        // the random forest face : arr [ i ] <= i , every walk ends
        for (uintlen_t i = 0; i < m; ++i)
          arr[i] = uintlen_t(g_div.mod(rng(), i + 1, seed));
      }
      const uintlen_t start = uintlen_t(g_div.mod(rng(), m, seed));
      // the mirror : walk the chain to the fixpoint , remember the path
      std::vector<uintlen_t> want = arr;
      std::vector<uintlen_t> path{};
      {
        uintlen_t cur = start;
        while (true) {
          path.push_back(cur);
          if (want[cur] == cur)
            break;
          cur = want[cur];
        }
      }
      const uintlen_t root = path.back();
      const uintlen_t got = checker_t::maximizer_compress_pass_fn(arr, start);
      if (got != root)
        fail("compress-root", seed);
      std::vector<uint8_t> on_path(m, 0);
      for (uintlen_t node : path) {
        on_path[node] = 1;
        if (arr[node] != root)
          fail("compress-path", seed);
      }
      for (uintlen_t i = 0; i < m; ++i)
        if (!on_path[i] && arr[i] != want[i])
          fail("compress-untouched", seed);
      g_checks++;
    }
  }

  // ( s118e ) THE RANDOM BOARDS : the cold sweep + the boards + the
  // exact faces , all against the closure mirror
  for (uintlen_t face = 0; face < 3; ++face) {
    std::vector<std::vector<uintlen_t>> rows{};
    if (face == 2) {
      rows = c.raw_succs; // the harness cfg rows ( clean targets )
    } else {
      const uintlen_t m = uintlen_t(3 + g_div.mod(rng(), 11, seed));
      rows.assign(m, {});
      const uintlen_t out_max = face == 0
                                    ? uintlen_t(1 + g_div.mod(rng(), 2, seed))
                                    : uintlen_t(3 + g_div.mod(rng(), 3, seed));
      for (uintlen_t u = 0; u < m; ++u) {
        const uintlen_t out = uintlen_t(g_div.mod(rng(), out_max + 1, seed));
        for (uintlen_t k = 0; k < out; ++k)
          rows[u].push_back(uintlen_t(g_div.mod(rng(), m, seed)));
        if (g_div.mod(rng(), 6, seed) == 0)
          rows[u].push_back(u); // the singleton scc face
      }
    }
    const uintlen_t m = uintlen_t(rows.size());
    if (!m)
      continue;
    const auto reach = brute_closure(rows);
    const auto comp = undirected_comps(rows);
    std::vector<intlen_t> mwv{};
    const intlen_t mw = my_waves(rows, reach, mwv);
    reachability_checker_t<pi_version_v> rc(rows);
    // the wave board : the first m slots of wave_seq are the node waves
    for (uintlen_t i = 0; i < m; ++i)
      if (rc.wave_seq[i] != mwv[i])
        fail("reach-wave-mirror", seed);
    g_checks++;
    // the undirected board : the dsu sets == my components
    for (uintlen_t u = 0; u < m; ++u)
      for (uintlen_t v = 0; v < m; ++v) {
        if (rc.undirected_dsu.is_united(u, v) != (comp[u] == comp[v]))
          fail("reach-undirected-mirror", seed);
        g_checks++;
      }
    // the scc board : find ( x ) == find ( y ) iff the mutual reach
    for (uintlen_t u = 0; u < m; ++u)
      for (uintlen_t v = 0; v < m; ++v) {
        if ((rc.scc_dsu.find_and_cache_root(u) ==
             rc.scc_dsu.find_and_cache_root(v)) !=
            bool(reach[u][v] && reach[v][u]))
          fail("reach-scc-mirror", seed);
        g_checks++;
      }
    // the representative boards ( the ctor 's inline sweeps , read as
    // members ) : the range , the reachability of the picks , the power
    // monotonicity of both sweeps
    for (uintlen_t x = 0; x < m; ++x) {
      const uintlen_t r = rc.scc_dsu.find_and_cache_root(x);
      const uintlen_t fw = rc.forward_hyper_log_log_representitive_front[x];
      const uintlen_t bw = rc.backward_hyper_log_log_representitive_behind[x];
      if (fw >= m || bw >= m)
        fail("reach-representative-range", seed);
      if (!reach[x][fw] || !reach[bw][x])
        fail("reach-representative-reach", seed);
      if (checker_t::representitive_power_forward(rc.hyper_log_log[fw],
                                                  rc.wave_seq[fw], mw) <
          checker_t::representitive_power_forward(rc.hyper_log_log[r],
                                                  rc.wave_seq[r], mw))
        fail("reach-forward-power-monotone", seed);
      if (checker_t::representitive_power_backward(rc.hyper_log_log[bw],
                                                   rc.wave_seq[bw], mw) <
          checker_t::representitive_power_backward(rc.hyper_log_log[r],
                                                   rc.wave_seq[r], mw))
        fail("reach-backward-power-monotone", seed);
      g_checks += 4;
    }
    for (uintlen_t x = 0; x < m; ++x)
      for (uintlen_t y = 0; y < m; ++y)
        if (reach[x][y] && reach[y][x])
          if (rc.forward_hyper_log_log_representitive_front[x] !=
                  rc.forward_hyper_log_log_representitive_front[y] ||
              rc.backward_hyper_log_log_representitive_behind[x] !=
                  rc.backward_hyper_log_log_representitive_behind[y])
            fail("reach-representative-constancy", seed);
    g_checks++;
    // the dominance board : a claimed dominator must reach its subject
    for (uintlen_t u = 0; u < m; ++u)
      for (uintlen_t v = 0; v < m; ++v) {
        if (rc.is_dominator_impl_(u, v) && !reach[u][v])
          fail("reach-dominance-implies-reach", seed);
        g_checks++;
      }
    // the cold sweep : the shuffled pair order ( the s60 idiom -- a
    // different cold pair first every draw ) , structured + may called
    // DIRECTLY , soundness + the exact no for the disconnected
    std::vector<uintlen_t> order{};
    order.reserve(size_t(m) * size_t(m));
    for (uintlen_t u = 0; u < m; ++u)
      for (uintlen_t v = 0; v < m; ++v)
        order.push_back(u * m + v);
    for (uintlen_t i = uintlen_t(order.size()); i > 1; --i) {
      const uintlen_t j = uintlen_t(g_div.mod(rng(), i, seed));
      std::swap(order[i - 1], order[j]);
    }
    std::vector<uint8_t> definite((size_t)(m)*size_t(m), 0);
    for (uintlen_t pair : order) {
      const uintlen_t u = pair / m, v = pair % m;
      const may_bool_t sm = rc.structured_may_reach(u, v);
      const may_bool_t mr = rc.may_reach(u, v);
      if (reach[u][v]) {
        if (sm == may_bool_t::no || mr == may_bool_t::no)
          fail("reach-cold-unsound-no", seed);
      } else {
        if (sm == may_bool_t::yes || mr == may_bool_t::yes)
          fail("reach-cold-false-yes", seed);
      }
      if (comp[u] != comp[v] && (sm != may_bool_t::no || mr != may_bool_t::no))
        fail("reach-disconnected-exact-no", seed);
      definite[pair] = mr == may_bool_t::yes
                           ? uint8_t(1)
                           : (mr == may_bool_t::no ? uint8_t(2) : uint8_t(0));
      g_checks++;
    }
    // the representative traversal ( DIRECT ) + the stability law : the
    // definites never flip , the soundness never breaks
    for (uintlen_t k = 0; k < 2; ++k)
      rc.traverse_representitives(uintlen_t(g_div.mod(rng(), m, seed)));
    for (uintlen_t u = 0; u < m; ++u)
      for (uintlen_t v = 0; v < m; ++v) {
        const may_bool_t mr = rc.may_reach(u, v);
        if (reach[u][v] ? (mr == may_bool_t::no) : (mr == may_bool_t::yes))
          fail("reach-post-rep-unsound", seed);
        if (definite[size_t(u) * m + v] == 1 && mr != may_bool_t::yes)
          fail("reach-yes-flip", seed);
        if (definite[size_t(u) * m + v] == 2 && mr != may_bool_t::no)
          fail("reach-no-flip", seed);
        g_checks++;
      }
    // the traverse ( DIRECT ) : the flag observable + the row / column
    // exactness ( the dfs cache answers the whole row and column )
    const uintlen_t u0 = uintlen_t(g_div.mod(rng(), m, seed));
    const uintlen_t v0 = uintlen_t(g_div.mod(rng(), m, seed));
    rc.traverse(u0);
    rc.traverse(v0);
    if (!rc.traversed_roots[rc.scc_dsu.find_and_cache_root(u0)])
      fail("reach-traversed-flag", seed);
    g_checks++;
    for (uintlen_t w = 0; w < m; ++w) {
      if (rc.may_reach(u0, w) !=
          (reach[u0][w] ? may_bool_t::yes : may_bool_t::no))
        fail("reach-traverse-row-exact", seed);
      if (rc.may_reach(w, v0) !=
          (reach[w][v0] ? may_bool_t::yes : may_bool_t::no))
        fail("reach-traverse-col-exact", seed);
      g_checks += 2;
    }
    // the cache_reach ( DIRECT ) : a truly reachable pair warmed to yes
    for (uintlen_t k = 0; k < 3; ++k) {
      const uintlen_t u = uintlen_t(g_div.mod(rng(), m, seed));
      std::vector<uintlen_t> targets{};
      for (uintlen_t w = 0; w < m; ++w)
        if (reach[u][w])
          targets.push_back(w);
      const uintlen_t v =
          targets[size_t(g_div.mod(rng(), uint64_t(targets.size()), seed))];
      rc.cache_reach(u, v);
      if (rc.may_reach(u, v) != may_bool_t::yes)
        fail("reach-cache-direct", seed);
      g_checks++;
    }
    // the final gate : can_reach exact on every pair
    for (uintlen_t u = 0; u < m; ++u)
      for (uintlen_t v = 0; v < m; ++v)
        if (rc.can_reach(u, v) != bool(reach[u][v]))
          fail("reach-can-reach", seed);
    g_checks++;
  }

  // ( s118f ) THE DEGENERATE BOARDS : empty , single , cycle , islands
  {
    // the empty board : every array empty , the ctor survives
    {
      std::vector<std::vector<uintlen_t>> rows{};
      reachability_checker_t<pi_version_v> rc(rows);
      if (rc.dominance_interval_end.size() || rc.hyper_log_log.size() ||
          rc.forward_hyper_log_log_representitive_front.size() ||
          rc.backward_hyper_log_log_representitive_behind.size() ||
          rc.wave_seq.size() || rc.traversed_roots.size())
        fail("reach-empty-board", seed);
      g_checks++;
    }
    // the single node : bare + self-looped ( the wave -1 face )
    for (uintlen_t loop = 0; loop < 2; ++loop) {
      std::vector<std::vector<uintlen_t>> rows(1);
      if (loop)
        rows[0].push_back(0);
      const auto reach = brute_closure(rows);
      std::vector<intlen_t> mwv{};
      MJZ_MAYBE_UNUSED const intlen_t mw = my_waves(rows, reach, mwv);
      reachability_checker_t<pi_version_v> rc(rows);
      if (rc.wave_seq[0] != mwv[0])
        fail("reach-single-wave", seed);
      if (rc.may_reach(0, 0) != may_bool_t::yes)
        fail("reach-single-self", seed);
      if (!rc.is_dominator_impl_(0, 0))
        fail("reach-single-dominance", seed);
      if (rc.forward_hyper_log_log_representitive_front[0] != 0 ||
          rc.backward_hyper_log_log_representitive_behind[0] != 0)
        fail("reach-single-representative", seed);
      if (!rc.can_reach(0, 0))
        fail("reach-single-can-reach", seed);
      g_checks += 5;
    }
    // the full cycle : one scc , every node a structural root -- the
    // dominance is the identity , every pair mutually reachable
    {
      const uintlen_t m = uintlen_t(2 + g_div.mod(rng(), 5, seed));
      std::vector<std::vector<uintlen_t>> rows(m);
      for (uintlen_t i = 0; i < m; ++i)
        rows[i] = {(i + 1) % m};
      const auto reach = brute_closure(rows);
      std::vector<intlen_t> mwv{};
      MJZ_MAYBE_UNUSED const intlen_t mw = my_waves(rows, reach, mwv);
      reachability_checker_t<pi_version_v> rc(rows);
      for (uintlen_t i = 0; i < m; ++i)
        if (rc.wave_seq[i] != mwv[i])
          fail("reach-cycle-wave", seed);
      g_checks++;
      for (uintlen_t u = 0; u < m; ++u)
        for (uintlen_t v = 0; v < m; ++v) {
          if (rc.is_dominator_impl_(u, v) != (u == v))
            fail("reach-cycle-dominance", seed);
          if (rc.may_reach(u, v) == may_bool_t::no)
            fail("reach-cycle-unsound", seed);
          g_checks += 2;
        }
      for (uintlen_t x = 1; x < m; ++x)
        if (rc.forward_hyper_log_log_representitive_front[x] !=
                rc.forward_hyper_log_log_representitive_front[0] ||
            rc.backward_hyper_log_log_representitive_behind[x] !=
                rc.backward_hyper_log_log_representitive_behind[0])
          fail("reach-cycle-representative-constancy", seed);
      g_checks++;
      for (uintlen_t u = 0; u < m; ++u)
        for (uintlen_t v = 0; v < m; ++v)
          if (rc.can_reach(u, v) != bool(reach[u][v]))
            fail("reach-cycle-can-reach", seed);
      g_checks++;
    }
    // the islands : a chain island + a cycle island , no bridges -- the
    // cross pairs an EXACT no , the dominance board vs the CHK reference
    // over the structural roots ( the chain head + the whole cycle )
    {
      const uintlen_t a = uintlen_t(2 + g_div.mod(rng(), 3, seed));
      const uintlen_t b = uintlen_t(2 + g_div.mod(rng(), 3, seed));
      const uintlen_t m = a + b;
      std::vector<std::vector<uintlen_t>> rows(m);
      for (uintlen_t i = 0; i + 1 < a; ++i)
        rows[i] = {i + 1};
      for (uintlen_t j = 0; j < b; ++j)
        rows[a + j] = {a + (j + 1) % b};
      const auto reach = brute_closure(rows);
      const auto comp = undirected_comps(rows);
      std::vector<intlen_t> mwv{};
      MJZ_MAYBE_UNUSED const intlen_t mw = my_waves(rows, reach, mwv);
      reachability_checker_t<pi_version_v> rc(rows);
      for (uintlen_t i = 0; i < m; ++i)
        if (rc.wave_seq[i] != mwv[i])
          fail("reach-islands-wave", seed);
      g_checks++;
      std::vector<uintlen_t> entries{0};
      for (uintlen_t j = 0; j < b; ++j)
        entries.push_back(a + j);
      const ref_dominators_t dref(rows, entries);
      for (uintlen_t u = 0; u < m; ++u)
        for (uintlen_t v = 0; v < m; ++v) {
          if (rc.is_dominator_impl_(u, v) != dref.dominates(u, v))
            fail("reach-islands-dominance", seed);
          if (comp[u] != comp[v] && rc.may_reach(u, v) != may_bool_t::no)
            fail("reach-islands-cross-no", seed);
          if (rc.may_reach(u, v) == may_bool_t::no && reach[u][v])
            fail("reach-islands-unsound", seed);
          if (rc.may_reach(u, v) == may_bool_t::yes && !reach[u][v])
            fail("reach-islands-false-yes", seed);
          g_checks += 4;
        }
      for (uintlen_t u = 0; u < m; ++u)
        for (uintlen_t v = 0; v < m; ++v)
          if (rc.can_reach(u, v) != bool(reach[u][v]))
            fail("reach-islands-can-reach", seed);
      g_checks++;
    }
  }

  // ( s118g ) the acyclic dag : the wave mirror + the dominance board vs
  // the CHK reference over the pred-less entries + the boards + exact
  {
    const uintlen_t m = uintlen_t(4 + g_div.mod(rng(), 8, seed));
    const std::vector<std::vector<uintlen_t>> rows =
        make_acyclic_graph(rng, seed, m, 4, 8);
    const auto reach = brute_closure(rows);
    const auto comp = undirected_comps(rows);
    std::vector<intlen_t> mwv{};
    const intlen_t mw = my_waves(rows, reach, mwv);
    reachability_checker_t<pi_version_v> rc(rows);
    for (uintlen_t i = 0; i < m; ++i)
      if (rc.wave_seq[i] != mwv[i])
        fail("reach-dag-wave", seed);
    g_checks++;
    // the structural roots of a dag == the pred-less rows
    std::vector<uintlen_t> entries{};
    {
      std::vector<uint8_t> has_pred(m, 0);
      for (uintlen_t u = 0; u < m; ++u)
        for (uintlen_t v : rows[u])
          has_pred[v] = 1;
      for (uintlen_t u = 0; u < m; ++u)
        if (!has_pred[u])
          entries.push_back(u);
    }
    const ref_dominators_t dref(rows, entries);
    for (uintlen_t u = 0; u < m; ++u)
      for (uintlen_t v = 0; v < m; ++v) {
        if (rc.is_dominator_impl_(u, v) != dref.dominates(u, v))
          fail("reach-dag-dominance", seed);
        g_checks++;
      }
    // the boards : singleton sccs , the picks reachable , the sweeps
    // power-monotone , the dominance-reachability implication
    for (uintlen_t x = 0; x < m; ++x) {
      const uintlen_t r = rc.scc_dsu.find_and_cache_root(x);
      const uintlen_t fw = rc.forward_hyper_log_log_representitive_front[x];
      const uintlen_t bw = rc.backward_hyper_log_log_representitive_behind[x];
      if (r != x || fw >= m || bw >= m)
        fail("reach-dag-scc-range", seed);
      if (!reach[x][fw] || !reach[bw][x])
        fail("reach-dag-representative-reach", seed);
      if (checker_t::representitive_power_forward(rc.hyper_log_log[fw],
                                                  rc.wave_seq[fw], mw) <
          checker_t::representitive_power_forward(rc.hyper_log_log[r],
                                                  rc.wave_seq[r], mw))
        fail("reach-dag-forward-power-monotone", seed);
      if (checker_t::representitive_power_backward(rc.hyper_log_log[bw],
                                                   rc.wave_seq[bw], mw) <
          checker_t::representitive_power_backward(rc.hyper_log_log[r],
                                                   rc.wave_seq[r], mw))
        fail("reach-dag-backward-power-monotone", seed);
      g_checks += 4;
    }
    for (uintlen_t u = 0; u < m; ++u)
      for (uintlen_t v = 0; v < m; ++v) {
        const may_bool_t mr = rc.may_reach(u, v);
        if (reach[u][v]) {
          if (mr == may_bool_t::no)
            fail("reach-dag-unsound-no", seed);
        } else {
          if (mr == may_bool_t::yes)
            fail("reach-dag-false-yes", seed);
          if (comp[u] != comp[v] && mr != may_bool_t::no)
            fail("reach-dag-disconnected-no", seed);
        }
        g_checks++;
      }
    for (uintlen_t u = 0; u < m; ++u)
      for (uintlen_t v = 0; v < m; ++v)
        if (rc.can_reach(u, v) != bool(reach[u][v]))
          fail("reach-dag-can-reach", seed);
    g_checks++;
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
inline int run_test_graph_fuzz_reach_s118_reach_family(int argc, char **argv) {
  namespace fn = graph_fuzz_detail_ns::fuzz_ns;
  return graph_fuzz_detail_ns::run_fuzz_seat_main(
      argc, argv, "s118_reach_family",
      [](fn::fuzz_state_t &st) { fn::s118_reach_family(st); });
}
} // namespace mjz::graph_ns::test_ns

#endif
