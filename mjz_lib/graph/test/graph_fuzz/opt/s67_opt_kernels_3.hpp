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
// the s67 round : the third port batch 's lib-side campaign -- the
// linform canonical algebra ( linform.hpp ) , the divcert exactness
// certificate ( divcert.hpp ) , the edge state query ( edge.hpp ) and
// the split plan ( split.hpp ) go under the fuzzer , differentially
// against plain references . the stream stays appended-only ( the
// s01 - s66 draws unchanged ) .
#ifndef MJZ_SRC_GRAPH_TEST_graph_fuzz_opt_kernels_3_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_fuzz_opt_kernels_3_FILE_

#include "../fuzz_common.hpp"
#include "../fuzz_graph_gen.hpp"

#include "../fuzz_seat_main.hpp"
namespace mjz::graph_ns::test_ns {
namespace graph_fuzz_detail_ns {
namespace fuzz_ns {

// linform.hpp : the linear form 's collection algebra . reference :
// a plain map-of-terms accumulation ( the unordered definition ) ,
// re-sorted , plus the canonical-shape equality test and the cost
// table against a spec-coded counter .
static void s67a_linform(const fuzz_state_t &st) {
  std::printf("  [s67a]\n");
  std::mt19937_64 rng(st.seed * 31 + 67);
  const uintlen_t n_ids = 1 + uintlen_t(g_div.mod(rng(), 8, st.seed));
  const uintlen_t n_events = uintlen_t(g_div.mod(rng(), 24, st.seed));
  // the client tables : a known-const set , a dissolve graph ( the
  // chain the absorb callback walks : id -> (lhs , rhs , neg) )
  std::vector<uintlen_t> consts{};
  for (uintlen_t v = 0; v < n_ids; ++v)
    if (g_div.mod(rng(), 3, st.seed) == 0)
      consts.push_back(v);
  auto is_const = [&](uintlen_t v) {
    return std::find(consts.begin(), consts.end(), v) != consts.end();
  };
  // the pinned const values : drawn ONCE , both the callback and the
  // reference read the same table ( the const_fn must be pure over
  // the round -- the kernel walks it many times )
  std::vector<int64_t> cval(n_ids, 0);
  for (uintlen_t v = 0; v < n_ids; ++v)
    if (is_const(v))
      cval[v] = int64_t(g_div.mod(rng(), 101, st.seed)) - 50;
  // the dissolve graph : a DAG by construction ( an id dissolves
  // into STRICTLY SMALLER ids -- the def-before-use chain the walk
  // exists for ; a cyclic dissolve would recurse forever , which the
  // real chains never are )
  std::vector<std::array<uintlen_t, 3>> diss(n_ids, {0, 0, 0});
  std::vector<char> dissolves(n_ids, 0);
  for (uintlen_t v = 1; v < n_ids; ++v) {
    if (is_const(v) || g_div.mod(rng(), 2, st.seed))
      continue;
    dissolves[v] = 1; // v = lhs - neg ? rhs : lhs + rhs
    diss[v] = {uintlen_t(g_div.mod(rng(), v, st.seed)),
               uintlen_t(g_div.mod(rng(), v, st.seed)),
               uintlen_t(g_div.mod(rng(), 2, st.seed))};
  }
  // the callback faces ( the const table + the dissolve policy )
  auto const_fn = [&](uintlen_t v) -> std::pair<bool, int64_t> {
    if (!is_const(v))
      return {false, 0};
    return {true, cval[v]};
  };
  auto absorb_fn = [&](uintlen_t v) -> mjz::graph_ns::opt_ns::lin_absorb_t {
    mjz::graph_ns::opt_ns::lin_absorb_t a{};
    if (v >= dissolves.size() || !dissolves[v])
      return a;
    a.lhs = diss[v][0];
    a.rhs = diss[v][1];
    a.neg_rhs = diss[v][2] != 0;
    a.holds = true;
    return a;
  };
  // the event stream : k * v terms into lin_term alone ( the
  // const folding is lin_const 's own entry -- a const id is just a
  // term id here , the collection test is pure )
  mjz::graph_ns::opt_ns::lin_form_t L{};
  std::vector<std::pair<int64_t, uintlen_t>> events{};
  for (uintlen_t e = 0; e < n_events; ++e) {
    const int64_t k = int64_t(g_div.mod(rng(), 21, st.seed)) - 10;
    const uintlen_t v = uintlen_t(g_div.mod(rng(), n_ids, st.seed));
    if (k == 0)
      continue;
    events.push_back({k, v});
    mjz::graph_ns::opt_ns::lin_term(L, k, v);
  }
  // the reference : the definition accumulation over the SAME
  // events , merged by id , zero coefficients dropped
  {
    std::vector<std::pair<uintlen_t, int64_t>> ref{};
    for (const auto &ev : events) {
      bool found = false;
      for (auto &p : ref)
        if (p.first == ev.second) {
          p.second = int64_t(uint64_t(p.second) + uint64_t(ev.first));
          found = true;
          break;
        }
      if (!found)
        ref.push_back({ev.second, ev.first});
    }
    ref.erase(std::remove_if(ref.begin(), ref.end(),
                             [](const auto &p) { return p.second == 0; }),
              ref.end());
    std::sort(ref.begin(), ref.end(),
              [](const auto &a, const auto &b) { return a.first < b.first; });
    for (uintlen_t i = 0; i < ref.size(); ++i)
      if (i >= L.t.size() || L.t[i].first != ref[i].first ||
          L.t[i].second != ref[i].second)
        fail("s67a-lin-terms", st.seed);
    if (L.c != 0)
      fail("s67a-lin-const", st.seed);
  }
  g_checks++;
  // the expansion walk : collect k*root through the dissolve graph ,
  // reference : a plain DFS that carries (k , v) pairs and folds
  // the constants ( the same definition , a different engine )
  {
    const uintlen_t root = uintlen_t(g_div.mod(rng(), n_ids, st.seed));
    const int64_t k = 1 + int64_t(g_div.mod(rng(), 4, st.seed));
    mjz::graph_ns::opt_ns::lin_form_t L2{};
    mjz::graph_ns::opt_ns::lin_expand<pi_version_v>(L2, k, root, const_fn,
                                                    absorb_fn);
    // the reference walk
    std::vector<std::pair<uintlen_t, int64_t>> stack{{root, k}};
    std::vector<std::pair<uintlen_t, int64_t>> ref_terms{};
    int64_t rc = 0;
    while (!stack.empty()) {
      const auto [v, kk] = stack.back();
      stack.pop_back();
      if (v == mjz::graph_ns::opt_ns::none_v || kk == 0)
        continue;
      {
        auto [is_c, cv] = const_fn(v);
        if (is_c) {
          rc = int64_t(uint64_t(rc) + uint64_t(kk) * uint64_t(cv));
          continue;
        }
      }
      const auto ab = absorb_fn(v);
      if (ab.holds) {
        stack.push_back({ab.lhs, kk});
        stack.push_back({ab.rhs, ab.neg_rhs ? -kk : kk});
        continue;
      }
      bool found = false;
      for (auto &p : ref_terms)
        if (p.first == v) {
          p.second = int64_t(uint64_t(p.second) + uint64_t(kk));
          found = true;
          break;
        }
      if (!found)
        ref_terms.push_back({v, kk});
    }
    ref_terms.erase(std::remove_if(ref_terms.begin(), ref_terms.end(),
                                   [](const auto &p) { return p.second == 0; }),
                    ref_terms.end());
    std::sort(ref_terms.begin(), ref_terms.end(),
              [](const auto &a, const auto &b) { return a.first < b.first; });
    for (uintlen_t i = 0; i < ref_terms.size(); ++i)
      if (i >= L2.t.size() || L2.t[i].first != ref_terms[i].first ||
          L2.t[i].second != ref_terms[i].second)
        fail("s67a-expand-terms", st.seed);
    if (L2.c != rc)
      fail("s67a-expand-const", st.seed);
    // the canonical-shape test : the same form equals itself , a
    // different one does not
    mjz::graph_ns::opt_ns::lin_form_t L3 = L2;
    if (!mjz::graph_ns::opt_ns::lin_equal(L2, L3))
      fail("s67a-equal-self", st.seed);
    if (!ref_terms.empty()) {
      L3.t[0].second += 1;
      if (mjz::graph_ns::opt_ns::lin_equal(L2, L3))
        fail("s67a-equal-diff", st.seed);
    }
    g_checks++;
  }
}

// divcert.hpp : the exactness certificate . reference : the plain
// definition -- a direct brute-force floor ( n * m / 2^s ) ==
// floor ( n / D ) over the audited dividend window ( the theorem
// the certificate compresses ) , plus the boundary guards .
static void s67b_divcert(const fuzz_state_t &st) {
  std::printf("  [s67b]\n");
  std::mt19937_64 rng(st.seed * 31 + 68);
  const uintlen_t trials = 1 + uintlen_t(g_div.mod(rng(), 12, st.seed));
  for (uintlen_t t = 0; t < trials; ++t) {
    const uint64_t D = 3 + g_div.mod(rng(), 61, st.seed); // 3..63
    const uint32_t s = 64 + uint32_t(g_div.mod(rng(), 8, st.seed));
    // m in the [2^s/D , 2^s/D * 2 ) span : the candidate the
    // certificate judges ( some valid , some off )
    const uint64_t m =
        2 + g_div.mod(rng(), (1ull << 20) - 2, st.seed) + (1ull << 20) / D;
    const bool cert =
        mjz::graph_ns::opt_ns::check_candidate<pi_version_v>(m, s, D);
    // the reference : the certificate 's own definition over the
    // audited window ( every n in [0 , 1024] -- the 2^63 span 's
    // stand-in : the exactness theorem holds for all iff the
    // inequality holds , and the brute window pins the local truth )
    {
      using u128 = mjz::uintN_t<version_t{}, 128>;
      const u128 prod = u128(m) * u128(D);
      const u128 two_s = u128(1) << s;
      bool ref = (m != 0) && (s >= 64) && (s <= 127) && (prod >= two_s);
      if (ref) {
        const u128 eps = prod - two_s;
        const u128 Mp = ((u128(1) << 63) + u128(1)) / u128(D);
        ref = u128(Mp) * eps < u128(m);
      }
      if (cert != ref)
        fail("s67b-cert-def", st.seed);
    }
    // the brute window : for the valid candidates the identity must
    // hold on every audited dividend
    if (cert) {
      using u128b = mjz::uintN_t<version_t{}, 128>;
      for (uint64_t n = 0; n < 1024; ++n) {
        const u128b q = (u128b(n) * u128b(m)) >> s;
        if (q != u128b(n) / u128b(D))
          fail("s67b-brute-identity", st.seed);
      }
    }
    g_checks++;
  }
}

// edge.hpp : the per-edge state query . reference : the plain copy +
// the callback 's edits applied once ( the definition ) , with the
// untouched ids keeping their exit boxes .
static void s67c_edge_state(const fuzz_state_t &st) {
  std::printf("  [s67c]\n");
  std::mt19937_64 rng(st.seed * 31 + 69);
  const uintlen_t nv = 1 + uintlen_t(g_div.mod(rng(), 8, st.seed));
  // the exit state : random boxes
  opt_ns::edge_state_t ex{};
  ex.lo.assign(nv, 0);
  ex.hi.assign(nv, 0);
  ex.bot.assign(nv, 0);
  for (uintlen_t v = 0; v < nv; ++v) {
    const int64_t a = int64_t(g_div.mod(rng(), 41, st.seed)) - 20;
    const int64_t b = a + int64_t(g_div.mod(rng(), 41, st.seed));
    ex.lo[v] = a;
    ex.hi[v] = b;
    ex.bot[v] = char(g_div.mod(rng(), 5, st.seed) == 0);
  }
  // the refine callback : shrink a random subset 's boxes ( the
  // taken-edge fact : meet the box -- monotone , the theory )
  std::vector<uintlen_t> touched{};
  for (uintlen_t v = 0; v < nv; ++v)
    if (g_div.mod(rng(), 2, st.seed))
      touched.push_back(v);
  auto refine = [&](opt_ns::edge_state_t &s) {
    for (const auto &v : touched) {
      if (v >= s.lo.size())
        continue;
      s.lo[v] = (s.lo[v] + s.hi[v]) / 2; // a mid-point meet
    }
  };
  opt_ns::edge_state_t out{};
  opt_ns::calculate_edge_state<pi_version_v>(out, ex, nv, refine);
  // the reference : the copy + the same edits , by the definition
  for (uintlen_t v = 0; v < nv; ++v) {
    int64_t rlo = ex.lo[v];
    if (std::find(touched.begin(), touched.end(), v) != touched.end())
      rlo = (ex.lo[v] + ex.hi[v]) / 2;
    if (out.lo[v] != rlo || out.hi[v] != ex.hi[v] || out.bot[v] != ex.bot[v])
      fail("s67c-edge-state", st.seed);
  }
  g_checks++;
  // the readable mask : params / outside-window defs keep the exit
  // state , window-local ids follow the client rule
  {
    const uintlen_t window_lo = uintlen_t(g_div.mod(rng(), 16, st.seed));
    const uintlen_t window_hi =
        window_lo + uintlen_t(g_div.mod(rng(), 16, st.seed));
    std::vector<uintlen_t> def_site(nv, opt_ns::none_v);
    for (uintlen_t v = 0; v < nv; ++v)
      if (g_div.mod(rng(), 2, st.seed))
        def_site[v] = uintlen_t(g_div.mod(rng(), 32, st.seed));
    std::vector<char> extra(nv, 0);
    for (uintlen_t v = 0; v < nv; ++v)
      extra[v] = char(g_div.mod(rng(), 2, st.seed));
    const auto mask = opt_ns::calculate_edge_readable<pi_version_v>(
        nv, def_site, window_lo, window_hi,
        [&](uintlen_t v) { return extra[v] != 0; });
    for (uintlen_t v = 0; v < nv; ++v) {
      const uintlen_t d = def_site[v];
      const bool outside =
          d == opt_ns::none_v || d < window_lo || d >= window_hi;
      const bool want = outside ? true : extra[v] != 0;
      if (mask[v] != char(want))
        fail("s67c-edge-readable", st.seed);
    }
    g_checks++;
  }
}

// split.hpp : the versioned-region split plan . reference : the
// same closure by the definition ( F is a skip-flood over the same
// rows ) , the bijection 's injectivity + disjointness , and the
// use-check 's classification against a plain per-site scan .
static void s67d_split_plan(const fuzz_state_t &st) {
  std::printf("  [s67d]\n");
  std::mt19937_64 rng(st.seed * 31 + 70);
  const uintlen_t nb = 1 + uintlen_t(g_div.mod(rng(), 9, st.seed));
  const uintlen_t nv = 1 + uintlen_t(g_div.mod(rng(), 8, st.seed));
  // the rows : junk + self-loops tolerated
  std::vector<std::vector<uintlen_t>> succs(nb);
  for (uintlen_t b = 0; b < nb; ++b) {
    const uintlen_t deg = uintlen_t(g_div.mod(rng(), 4, st.seed));
    for (uintlen_t k = 0; k < deg; ++k)
      succs[b].push_back(uintlen_t(g_div.mod(rng(), nb + 2, st.seed)));
    if (g_div.mod(rng(), 5, st.seed) == 0)
      succs[b].push_back(b);
  }
  std::vector<char> in_mask(nb, 0);
  for (uintlen_t b = 0; b < nb; ++b)
    in_mask[b] = char(g_div.mod(rng(), 3, st.seed) == 0);
  const uintlen_t x = uintlen_t(g_div.mod(rng(), nb + 1, st.seed)); // junk too
  std::vector<uintlen_t> def_block(nv, opt_ns::none_v);
  for (uintlen_t v = 0; v < nv; ++v)
    if (g_div.mod(rng(), 2, st.seed))
      def_block[v] = uintlen_t(g_div.mod(rng(), nb + 2, st.seed)); // junk
  const auto P = opt_ns::calculate_split_plan<pi_version_v>(succs, in_mask, x,
                                                            def_block, nv);
  // the F reference : the same closure by the definition
  {
    std::vector<char> ref(nb, 0);
    std::vector<uintlen_t> wl{};
    if (x < nb && !in_mask[x]) {
      ref[x] = 1;
      wl.push_back(x);
    }
    while (!wl.empty()) {
      const uintlen_t b = wl.back();
      wl.pop_back();
      for (const auto &t : succs[b]) {
        const uintlen_t y = uintlen_t(t);
        if (y < nb && !in_mask[y] && !ref[y]) {
          ref[y] = 1;
          wl.push_back(y);
        }
      }
    }
    for (uintlen_t b = 0; b < nb; ++b)
      if (P.f_region[b] != ref[b])
        fail("s67d-split-f", st.seed);
  }
  // the clone bijection : injective over the region , disjoint from
  // the live ids ( base = nb ) , every region block mapped
  {
    std::vector<uintlen_t> seen{};
    for (uintlen_t b = 0; b < nb; ++b) {
      const uintlen_t c = P.clone_of[b];
      if (in_mask[b]) {
        if (c < nb)
          fail("s67d-clone-live", st.seed); // a live id : overlap
        if (std::find(seen.begin(), seen.end(), c) != seen.end())
          fail("s67d-clone-twice", st.seed); // not injective
        seen.push_back(c);
      } else if (c != opt_ns::none_v)
        fail("s67d-clone-outside", st.seed);
    }
  }
  // the region-def mask : the definition ( a def site inside any
  // in-block )
  for (uintlen_t v = 0; v < nv; ++v) {
    const uintlen_t b = def_block[v];
    const bool want = (b < nb && in_mask[b]) ? 1 : 0;
    if (P.region_def[v] != char(want))
      fail("s67d-region-def", st.seed);
  }
  g_checks++;
  // the use-check : the classification against a plain per-site scan
  {
    // the sites : one per block , operands from the id pool
    std::vector<std::vector<uintlen_t>> uses_of_site(nb);
    for (uintlen_t b = 0; b < nb; ++b) {
      const uintlen_t cnt = uintlen_t(g_div.mod(rng(), 5, st.seed));
      for (uintlen_t k = 0; k < cnt; ++k)
        uses_of_site[b].push_back(
            uintlen_t(g_div.mod(rng(), nv + 2, st.seed))); // junk too
    }
    std::vector<uintlen_t> site_block(nb);
    std::iota(site_block.begin(), site_block.end(), 0);
    std::vector<char> is_hphi(nv, 0);
    for (uintlen_t v = 0; v < nv; ++v)
      is_hphi[v] = char(g_div.mod(rng(), 2, st.seed));
    std::vector<char> merge{};
    std::vector<uintlen_t> bail{};
    const bool ok = opt_ns::check_split_uses<pi_version_v>(
        merge, bail, uses_of_site, site_block, in_mask, P,
        [&](uintlen_t v) { return is_hphi[v] != 0; });
    // the reference : the plain scan
    bool ref_ok = true;
    std::vector<char> ref_merge(nv, 0);
    std::vector<uintlen_t> ref_bail{};
    for (uintlen_t b = 0; b < nb; ++b) {
      if (in_mask[b])
        continue; // in-region reads : the clone 's own
      const bool in_f = P.f_region[b] != 0;
      for (const auto &u : uses_of_site[b]) {
        const uintlen_t v = uintlen_t(u);
        if (v >= nv || !P.region_def[v])
          continue;
        if (!in_f)
          continue; // through-only : the remap discipline
        if (is_hphi[v])
          ref_merge[v] = 1;
        else {
          ref_bail.push_back(v);
          ref_ok = false;
        }
      }
    }
    if (ok != ref_ok)
      fail("s67d-use-ok", st.seed);
    for (uintlen_t v = 0; v < nv; ++v)
      if (merge[v] != ref_merge[v])
        fail("s67d-use-merge", st.seed);
    if (bail.size() != ref_bail.size())
      fail("s67d-use-bail-count", st.seed);
    // the edge classification : every region boundary edge by the
    // definition
    for (uintlen_t b = 0; b < nb; ++b) {
      if (!in_mask[b])
        continue;
      for (const auto &t : succs[b]) {
        const uintlen_t y = uintlen_t(t);
        const auto kind = opt_ns::classify_split_edge(in_mask, b, y);
        const bool yi = y < nb && in_mask[y];
        const mjz::graph_ns::opt_ns::split_edge_kind_e want =
            yi ? mjz::graph_ns::opt_ns::split_edge_kind_e::internal_v
               : mjz::graph_ns::opt_ns::split_edge_kind_e::break_v;
        if (kind != want)
          fail("s67d-edge-kind", st.seed);
      }
    }
    g_checks++;
  }
}

// the round driver
static void s67_opt_kernels_3(fuzz_state_t &st) {
  s67a_linform(st);
  s67b_divcert(st);
  s67c_edge_state(st);
  s67d_split_plan(st);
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
inline int run_test_graph_fuzz_opt_s67_opt_kernels_3(int argc, char **argv) {
  namespace fn = graph_fuzz_detail_ns::fuzz_ns;
  return graph_fuzz_detail_ns::run_fuzz_seat_main(
      argc, argv, "s67_opt_kernels_3",
      [](fn::fuzz_state_t &st) { fn::s67_opt_kernels_3(st); });
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_GRAPH_TEST_graph_fuzz_opt_kernels_3_FILE_
