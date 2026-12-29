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
// the s66 round : the second port batch 's lib-side campaign -- the
// cse kernel family ( mjz_lib/graph/opt/cse.hpp ) and the region
// family ( mjz_lib/graph/opt/region.hpp ) go under the fuzzer ,
// differentially against plain references . the stream stays
// appended-only ( the s01 - s65 draws unchanged ) .
#ifndef MJZ_SRC_GRAPH_TEST_graph_fuzz_opt_kernels_2_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_fuzz_opt_kernels_2_FILE_

#include "../fuzz_common.hpp"
#include "../fuzz_graph_gen.hpp"

#include "../fuzz_seat_main.hpp"
namespace mjz::graph_ns::test_ns {
namespace graph_fuzz_detail_ns {
namespace fuzz_ns {

// cse.hpp : calculate_dominator_scoped_memo_hits -- the
// dominator-scoped memo table . reference : a plain dom-tree DFS
// that carries its own scoped table ( the definition ) , plus the
// DOMINANCE contract : every hit 's entry site dominates the
// query site in the same tree .
static void s66a_dom_scoped_memo(const fuzz_state_t &st) {
  std::printf("  [s66a]\n");
  std::mt19937_64 rng(st.seed * 31 + 66);
  const uintlen_t nb = 1 + uintlen_t(g_div.mod(rng(), 8, st.seed));
  const uintlen_t n_sites = 1 + uintlen_t(g_div.mod(rng(), 16, st.seed));
  // a random dom tree : every block b != 0 gets a random idom in
  // [0, b) ( a valid tree by construction , root at 0 )
  std::vector<uintlen_t> idom(nb, uintlen_t(-1));
  for (uintlen_t b = 1; b < nb; ++b)
    idom[b] = uintlen_t(g_div.mod(rng(), b, st.seed));
  auto dom_forest =
      ::mjz::graph_ns::make_dominator_forest_given_dominators<pi_version_v>(
          idom);
  // the sites : distributed over the blocks , in per-block order
  std::vector<uintlen_t> site_of_ord(n_sites, uintlen_t(-1));
  std::vector<std::vector<uintlen_t>> sites_of_block(nb);
  {
    uintlen_t ord = 0;
    for (uintlen_t b = 0; b < nb && ord < n_sites; ++b) {
      const uintlen_t cnt = uintlen_t(g_div.mod(rng(), 4, st.seed));
      for (uintlen_t k = 0; k < cnt && ord < n_sites; ++k, ++ord) {
        sites_of_block[b].push_back(ord);
        site_of_ord[ord] = b;
      }
    }
    for (; ord < n_sites; ++ord) { // leftovers land on the root
      sites_of_block[0].push_back(ord);
      site_of_ord[ord] = 0;
    }
  }
  // the queries : small key space so hits actually fire , the
  // args drawn from a tiny var pool ( the arity is part of the key )
  const uintlen_t n_keys = 1 + uintlen_t(g_div.mod(rng(), 4, st.seed));
  const uintlen_t n_vals = 1 + uintlen_t(g_div.mod(rng(), 6, st.seed));
  std::vector<mjz::graph_ns::opt_ns::cse_query_t> queries(n_sites);
  std::vector<std::vector<uintlen_t>> args_of_site(n_sites);
  for (uintlen_t s = 0; s < n_sites; ++s) {
    queries[s].key_a = uintlen_t(g_div.mod(rng(), n_keys, st.seed));
    queries[s].key_b = uintlen_t(g_div.mod(rng(), 2, st.seed));
    queries[s].val = uintlen_t(g_div.mod(rng(), n_vals, st.seed));
    queries[s].eligible = g_div.mod(rng(), 4, st.seed) != 0;
    const uintlen_t arity = uintlen_t(g_div.mod(rng(), 3, st.seed));
    for (uintlen_t k = 0; k < arity; ++k)
      args_of_site[s].push_back(uintlen_t(g_div.mod(rng(), 4, st.seed)));
  }
  const auto hits =
      mjz::graph_ns::opt_ns::calculate_dominator_scoped_memo_hits<pi_version_v>(
          dom_forest, sites_of_block, args_of_site, queries);
  if (hits.size() != n_sites)
    fail("s66a-memo-count", st.seed);
  // the reference : an explicit dom-tree DFS with its own scoped
  // table ( the definition the kernel implements ) -- site-indexed
  // like the kernel 's output , the junk site ids skipped
  {
    struct ref_ent_t {
      uintlen_t key_a{}, key_b{}, val{}, site{};
      std::vector<uintlen_t> args{};
    };
    std::vector<ref_ent_t> table{};
    std::vector<mjz::graph_ns::opt_ns::cse_hit_t> ref(n_sites);
    auto rows = dom_forest.range();
    struct fr_t {
      uintlen_t b, ci, mark;
    };
    std::vector<fr_t> stk;
    stk.push_back({0, 0, uintlen_t(table.size())});
    while (!stk.empty()) {
      const uintlen_t b = stk.back().b;
      if (stk.back().ci == 0) {
        for (const auto &ss : sites_of_block[b]) {
          const uintlen_t s = uintlen_t(ss);
          if (s >= n_sites)
            continue;
          const auto &q = queries[s];
          if (!q.eligible)
            continue;
          const ref_ent_t *hit = nullptr;
          for (const ref_ent_t &e : table)
            if (e.key_a == q.key_a && e.key_b == q.key_b &&
                e.args == args_of_site[s]) {
              hit = &e;
              break;
            }
          if (hit)
            ref[s] = {true, hit->val, hit->site};
          else {
            ref_ent_t e{};
            e.key_a = q.key_a;
            e.key_b = q.key_b;
            e.val = q.val;
            e.site = s;
            e.args = args_of_site[s];
            table.push_back(std::move(e));
          }
        }
      }
      auto ch = rows[b];
      if (stk.back().ci < uintlen_t(ch.size())) {
        const uintlen_t next = uintlen_t(ch[intlen_t(stk.back().ci++)]);
        stk.push_back({next, 0, uintlen_t(table.size())});
        continue;
      }
      table.resize(stk.back().mark);
      stk.pop_back();
    }
    for (uintlen_t s = 0; s < n_sites; ++s)
      if (hits[s].found != ref[s].found ||
          (ref[s].found &&
           (hits[s].val != ref[s].val || hits[s].site != ref[s].site)))
        fail("s66a-memo-hit", st.seed);
    // the dominance contract : every hit 's entry site sits in a
    // block that dominates the query site 's block ( the idom walk
    // from the query reaches the entry 's block )
    auto dominates = [&](uintlen_t d, uintlen_t x) {
      while (x != uintlen_t(-1)) {
        if (x == d)
          return true;
        x = (x == 0) ? uintlen_t(-1) : idom[x];
      }
      return false;
    };
    for (uintlen_t s = 0; s < n_sites; ++s)
      if (hits[s].found && site_of_ord[hits[s].site] != uintlen_t(-1) &&
          !dominates(site_of_ord[hits[s].site], site_of_ord[s]))
        fail("s66a-memo-dominance", st.seed);
  }
  g_checks++;
}

// cse.hpp : calculate_fixpoint_rounds -- the round driver . the
// contract : the driver stops at the FIRST quiet round , never
// runs more than the cap , and reports the rounds that ran .
static void s66b_fixpoint_rounds(const fuzz_state_t &st) {
  std::printf("  [s66b]\n");
  std::mt19937_64 rng(st.seed * 31 + 67);
  const uintlen_t noisy =
      uintlen_t(g_div.mod(rng(), 5, st.seed)); // rounds that change
  const uintlen_t cap = 1 + uintlen_t(g_div.mod(rng(), 12, st.seed));
  uintlen_t calls = 0;
  uintlen_t ran =
      mjz::graph_ns::opt_ns::calculate_fixpoint_rounds<pi_version_v>(
          [&](uintlen_t) noexcept {
            ++calls;
            return uintlen_t(calls) <= noisy; // quiet after `noisy` rounds
          },
          cap);
  // the expected rounds : min ( noisy , cap ) ran rounds ( a
  // quiet round runs but is not counted as a round that ran ) ,
  // and the calls are ran + 1 when a quiet round fired inside the
  // cap , else exactly the cap
  const uintlen_t want = std::min(noisy, cap);
  if (ran != want)
    fail("s66b-fixpoint-rounds", st.seed);
  if (calls != std::min(noisy + 1, cap))
    fail("s66b-fixpoint-calls", st.seed);
  g_checks++;
}

// region.hpp : calculate_skip_region -- the skip-mask forward
// flood . reference : the transitive closure over the same rows
// with the same skip discipline ( the set definition ) , the
// duplicate-seed and junk-row defenses pinned , and the SELF-LOOP +
// cross-skip shapes exercised ( rotate 's after-loop region and
// unswitch 's false-path region are the shapes this serves ) .
static void s66c_skip_region(const fuzz_state_t &st) {
  std::printf("  [s66c]\n");
  std::mt19937_64 rng(st.seed * 31 + 68);
  const uintlen_t nb = 1 + uintlen_t(g_div.mod(rng(), 9, st.seed));
  std::vector<std::vector<uintlen_t>> succs(nb);
  for (uintlen_t b = 0; b < nb; ++b) {
    const uintlen_t deg = uintlen_t(g_div.mod(rng(), 4, st.seed));
    for (uintlen_t k = 0; k < deg; ++k)
      succs[b].push_back(
          uintlen_t(g_div.mod(rng(), nb + 2, st.seed))); // junk too
    if (g_div.mod(rng(), 5, st.seed) == 0)
      succs[b].push_back(b); // self-loops
  }
  std::vector<char> skip(nb, 0);
  for (uintlen_t b = 0; b < nb; ++b)
    skip[b] = char(g_div.mod(rng(), 3, st.seed) == 0);
  std::vector<uintlen_t> seeds{};
  {
    const uintlen_t cnt = uintlen_t(g_div.mod(rng(), 3, st.seed));
    for (uintlen_t k = 0; k < cnt; ++k)
      seeds.push_back(uintlen_t(g_div.mod(rng(), nb + 1, st.seed))); // junk too
    if (!seeds.empty())
      seeds.push_back(seeds[0]); // a duplicate seed
  }
  const auto mask = mjz::graph_ns::opt_ns::calculate_skip_region<pi_version_v>(
      succs, seeds, skip);
  // the reference : the same closure by definition
  {
    std::vector<char> ref(nb, 0);
    std::vector<uintlen_t> wl{};
    for (const auto &e : seeds) {
      const uintlen_t s = uintlen_t(e);
      if (s < nb && !(s < skip.size() && skip[s]) && !ref[s]) {
        ref[s] = 1;
        wl.push_back(s);
      }
    }
    while (!wl.empty()) {
      const uintlen_t b = wl.back();
      wl.pop_back();
      for (const auto &t : succs[b]) {
        const uintlen_t x = uintlen_t(t);
        if (x < nb && !(x < skip.size() && skip[x]) && !ref[x]) {
          ref[x] = 1;
          wl.push_back(x);
        }
      }
    }
    for (uintlen_t b = 0; b < nb; ++b)
      if (mask[b] != ref[b])
        fail("s66c-skip-region", st.seed);
  }
  // the skipped blocks are never marked , whatever the rows say
  for (uintlen_t b = 0; b < nb; ++b)
    if (skip[b] && mask[b])
      fail("s66c-skip-leak", st.seed);
  g_checks++;
}

// region.hpp : calculate_loop_member_flags + calculate_dead_node_remap
// -- the membership mask and the compaction plan . reference : the
// set union ( header + row ) and the ascending prefix scan .
static void s66d_flags_and_remap(const fuzz_state_t &st) {
  std::printf("  [s66d]\n");
  std::mt19937_64 rng(st.seed * 31 + 69);
  const uintlen_t nb = 1 + uintlen_t(g_div.mod(rng(), 10, st.seed));
  const uintlen_t header = uintlen_t(g_div.mod(rng(), nb, st.seed));
  std::vector<uintlen_t> row{};
  {
    const uintlen_t cnt = uintlen_t(g_div.mod(rng(), 8, st.seed));
    for (uintlen_t k = 0; k < cnt; ++k)
      row.push_back(uintlen_t(g_div.mod(rng(), nb + 2, st.seed))); // junk too
  }
  const auto in_loop =
      mjz::graph_ns::opt_ns::calculate_loop_member_flags<pi_version_v>(
          nb, header, row);
  if (in_loop.size() != nb)
    fail("s66d-flags-size", st.seed);
  {
    std::vector<char> ref(nb, 0);
    ref[header] = 1;
    for (const auto &b : row)
      if (uintlen_t(b) < nb)
        ref[uintlen_t(b)] = 1;
    for (uintlen_t b = 0; b < nb; ++b)
      if (in_loop[b] != ref[b])
        fail("s66d-flags", st.seed);
  }
  std::vector<char> survivor(nb, 0);
  for (uintlen_t b = 0; b < nb; ++b)
    survivor[b] = char(g_div.mod(rng(), 2, st.seed));
  const auto [remap, count] =
      mjz::graph_ns::opt_ns::calculate_dead_node_remap<pi_version_v>(survivor);
  {
    uintlen_t next = 0;
    for (uintlen_t b = 0; b < nb; ++b) {
      if (survivor[b]) {
        if (remap[b] != next)
          fail("s66d-remap-dense", st.seed);
        ++next;
      } else if (remap[b] != mjz::graph_ns::opt_ns::none_v) {
        fail("s66d-remap-dead", st.seed);
      }
    }
    if (count != next)
      fail("s66d-remap-count", st.seed);
  }
  g_checks++;
}

// the round driver
static void s66_opt_kernels_2(fuzz_state_t &st) {
  s66a_dom_scoped_memo(st);
  s66b_fixpoint_rounds(st);
  s66c_skip_region(st);
  s66d_flags_and_remap(st);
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
inline int run_test_graph_fuzz_opt_s66_opt_kernels_2(int argc, char **argv) {
  namespace fn = graph_fuzz_detail_ns::fuzz_ns;
  return graph_fuzz_detail_ns::run_fuzz_seat_main(
      argc, argv, "s66_opt_kernels_2",
      [](fn::fuzz_state_t &st) { fn::s66_opt_kernels_2(st); });
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_GRAPH_TEST_graph_fuzz_opt_kernels_2_FILE_
