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
SOFTWARE.*/

// the s94 round : the author 's two new faces ( his e727fcb + 1d333b1
// asks ) -- graph/ssa.hpp 's make_copy_rename ( the renamer ) and
// calculate_live_defs ( the live-defs closure ) get their first in-tree
// fuzz . the renamer runs against the independent value-table
// interpreter ( capture-time anchoring by construction : every pair
// copies the source 's CURRENT value , junk sources copy the kill ) .
// the closure runs against the brute BFS closure over random def-use
// rows ( duplicates , self loops , junk row entries and junk roots
// tolerated ) plus the identity bridge differential vs opt/mark.hpp 's
// calculate_live_sites ( the promotion probe , now in-tree ) . the
// degenerate shapes ride the same lambdas as the live draws . the
// old-face differential retired with opt/ren.hpp 's faces ( the
// author 's 2d806e3 removal -- the sole rename face is this one ) .
// appended , the stream stays put .
#ifndef MJZ_SRC_GRAPH_TEST_graph_fuzz_ssa_s94_copy_rename_live_defs_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_fuzz_ssa_s94_copy_rename_live_defs_FILE_

#include "../../../csr.hpp"
#include "../../../ssa.hpp"
#include "../fuzz_common.hpp"
#include "../fuzz_state.hpp"

#include "../fuzz_seat_main.hpp"
namespace mjz::graph_ns::test_ns {
namespace graph_fuzz_detail_ns {
namespace fuzz_ns {

using namespace pi_ns;
using namespace mjz::graph_ns;

// make_copy_rename : the version-honest SSA copy rename against the
// value-table interpreter ( an original-var id or the kill , -1 ) ,
// the sole rename face since the old opt/ren.hpp pair retired ( the
// author 's 2d806e3 removal ) .
static void s94a_copy_rename(fuzz_state_t &st) {
  MJZ_MAYBE_UNUSED auto &rng = st.rng;
  MJZ_MAYBE_UNUSED const uint64_t seed = st.seed;
  std::printf("  [s94a]\n");
  const uintlen_t n_vars = uintlen_t(g_div.mod(rng(), 9, seed));
  const uintlen_t n_pairs = uintlen_t(g_div.mod(rng(), 14, seed));
  std::vector<mjz::pair_t<uintlen_t, uintlen_t>> pairs{};
  for (uintlen_t i = 0; i < n_pairs; ++i) {
    uintlen_t d = uintlen_t(g_div.mod(rng(), n_vars + 2, seed));
    uintlen_t s = uintlen_t(g_div.mod(rng(), n_vars + 2, seed));
    if (n_vars && g_div.mod(rng(), 6, seed) == 0)
      s = n_vars + 1;
    if (n_vars && g_div.mod(rng(), 8, seed) == 0)
      d = n_vars + 1;
    pairs.push_back({d, s});
  }
  // the value oracle : val_of_var [ v ] = the original var whose value
  // flows , or the kill ( -1 ) . every pair mints the dest 's next
  // value as the source 's CURRENT value -- the capture-time
  // anchoring , with no slot machine and no root walk anywhere near
  // the oracle .
  std::vector<uintlen_t> val_of_var(n_vars);
  for (uintlen_t v = 0; v < n_vars; ++v)
    val_of_var[v] = v;
  for (const auto &pr : pairs) {
    const uintlen_t d = uintlen_t(pr.first), s = uintlen_t(pr.second);
    if (n_vars <= d)
      continue;
    val_of_var[d] = s < n_vars ? val_of_var[s] : uintlen_t(-1);
  }
  const auto got = make_copy_rename<pi_version_v>(n_vars, pairs);
  if (got != val_of_var)
    fail("s94a-copy-rename-value", seed);
  g_checks++;
}

// calculate_live_defs : the two-range IDF closure over random def-use
// rows against the brute BFS closure , then the identity bridge -- the
// same bipartite tables that feed opt_ns 's calculate_live_sites feed
// the closure through each site 's arg-def rows , and the answers must
// agree on every site . the degenerate shapes ( the empty forest , the
// lone node , the all-junk roots ) ride the same lambda .
static void s94b_live_defs(fuzz_state_t &st) {
  MJZ_MAYBE_UNUSED auto &rng = st.rng;
  MJZ_MAYBE_UNUSED const uint64_t seed = st.seed;
  std::printf("  [s94b]\n");
  auto closure_face_ = [&](const std::vector<std::vector<uintlen_t>> &rows_,
                           const std::vector<uintlen_t> &roots_,
                           const char *tag) {
    const uintlen_t n = uintlen_t(rows_.size());
    const auto forest = make_basic_forest<pi_version_v>(rows_);
    const auto got = calculate_live_defs<pi_version_v>(forest, roots_);
    std::vector<uintlen_t> want{};
    std::vector<uintlen_t> wl{};
    {
      std::vector<uint8_t> live(n, 0);
      for (uintlen_t r : roots_)
        if (r < n && !live[size_t(r)]) {
          live[size_t(r)] = 1;
          wl.push_back(r);
        }
      for (uintlen_t h = 0; h < wl.size(); ++h)
        for (uintlen_t t : rows_[size_t(wl[size_t(h)])])
          if (t < n && !live[size_t(t)]) {
            live[size_t(t)] = 1;
            wl.push_back(t);
          }
      for (uintlen_t d = 0; d < n; ++d)
        if (live[size_t(d)])
          want.push_back(d);
    }
    if (got != want)
      fail(tag, seed);
    g_checks++;
  };
  {
    const uintlen_t n = uintlen_t(g_div.mod(rng(), 10, seed));
    std::vector<std::vector<uintlen_t>> rows(n);
    for (uintlen_t d = 0; d < n; ++d) {
      const uintlen_t out = uintlen_t(g_div.mod(rng(), 4, seed));
      for (uintlen_t k = 0; k < out; ++k) {
        uintlen_t t = uintlen_t(g_div.mod(rng(), n + 1, seed));
        if (g_div.mod(rng(), 5, seed) == 0 && t < n)
          rows[size_t(d)].push_back(t);
        rows[size_t(d)].push_back(t);
      }
    }
    std::vector<uintlen_t> roots{};
    for (uintlen_t d = 0; d < n; ++d)
      if (g_div.mod(rng(), 3, seed) == 0)
        roots.push_back(d);
    if (g_div.mod(rng(), 4, seed) == 0)
      roots.push_back(n + 3);
    closure_face_(rows, roots, "s94b-live-defs-closure");
    closure_face_(std::vector<std::vector<uintlen_t>>{},
                  std::vector<uintlen_t>{}, "s94b-live-defs-empty");
    closure_face_(std::vector<std::vector<uintlen_t>>{{}},
                  std::vector<uintlen_t>{0}, "s94b-live-defs-lone");
    closure_face_(std::vector<std::vector<uintlen_t>>{},
                  std::vector<uintlen_t>{2}, "s94b-live-defs-junk-roots");
  }
  {
    // the identity bridge : the e4644fa promotion probe in-tree . the
    // junk draws ( junk arg vars , junk def sites , junk roots ) are
    // dropped by BOTH faces -- the old face 's own guards and the
    // bridge 's row filter agree , the answers must too .
    const uintlen_t n_vars = 1 + uintlen_t(g_div.mod(rng(), 8, seed));
    const uintlen_t n_sites = 1 + uintlen_t(g_div.mod(rng(), 12, seed));
    std::vector<uintlen_t> def_of_var(n_vars, uintlen_t(-1));
    std::vector<std::vector<uintlen_t>> args_of_site(n_sites);
    for (uintlen_t s = 0; s < n_sites; ++s) {
      const uintlen_t deg = uintlen_t(g_div.mod(rng(), 4, seed));
      for (uintlen_t k = 0; k < deg; ++k)
        args_of_site[size_t(s)].push_back(
            uintlen_t(g_div.mod(rng(), n_vars + 2, seed)));
    }
    for (uintlen_t v = 0; v < n_vars; ++v)
      def_of_var[size_t(v)] =
          g_div.mod(rng(), 2, seed)
              ? uintlen_t(-1)
              : uintlen_t(g_div.mod(rng(), n_sites + 2, seed));
    std::vector<uintlen_t> roots{};
    for (uintlen_t s = 0; s < n_sites; ++s)
      if (g_div.mod(rng(), 4, seed) == 0)
        roots.push_back(s);
    if (g_div.mod(rng(), 5, seed) == 0)
      roots.push_back(n_sites + 7);
    const auto live = mjz::graph_ns::opt_ns::calculate_live_sites<pi_version_v>(
        def_of_var, args_of_site, roots);
    std::vector<std::vector<uintlen_t>> bridge_rows(n_sites);
    for (uintlen_t s = 0; s < n_sites; ++s)
      for (uintlen_t v : args_of_site[size_t(s)])
        if (v < n_vars) {
          const uintlen_t d = def_of_var[size_t(v)];
          if (d != uintlen_t(-1) && d < n_sites)
            bridge_rows[size_t(s)].push_back(d);
        }
    const auto bridge_forest = make_basic_forest<pi_version_v>(bridge_rows);
    const auto live_ids =
        calculate_live_defs<pi_version_v>(bridge_forest, roots);
    std::vector<char> mask(n_sites, 0);
    for (uintlen_t id : live_ids)
      if (id < n_sites)
        mask[size_t(id)] = 1;
    if (mask != live)
      fail("s94b-identity-bridge", seed);
    g_checks++;
  }
}

static void s94_copy_rename_live_defs(fuzz_state_t &st) {
  s94a_copy_rename(st);
  s94b_live_defs(st);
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
inline int run_test_graph_fuzz_ssa_s94_copy_rename_live_defs(int argc,
                                                             char **argv) {
  namespace fn = graph_fuzz_detail_ns::fuzz_ns;
  return graph_fuzz_detail_ns::run_fuzz_seat_main(
      argc, argv, "s94_copy_rename_live_defs",
      [](fn::fuzz_state_t &st) { fn::s94_copy_rename_live_defs(st); });
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_GRAPH_TEST_graph_fuzz_ssa_s94_copy_rename_live_defs_FILE_
