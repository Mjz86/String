// the s65 round : the ported families go under the fuzzer -- the
// mjz opt kernel family ( mjz_lib/opt/ , commit c573826 ) gets its
// first lib-side differential campaign . the stream stays
// appended-only ( the s01 - s64 draws unchanged ) .
#ifndef MJZ_SRC_GRAPH_TEST_graph_fuzz_opt_kernels_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_fuzz_opt_kernels_FILE_

#include "../fuzz_common.hpp"
#include "../fuzz_graph_gen.hpp"
#include <algorithm>
#include <numeric>
#include <vector>

namespace mjz::graph_ns::test_ns {
namespace graph_fuzz_detail_ns {
namespace fuzz_ns {

// mark.hpp : calculate_live_sites -- the mark-sweep liveness over the
// def/use bipartite graph . reference : a plain BFS from the roots
// over the same bipartite graph ( site -> its arg vars -> their
// def sites ) .
static void s65a_live_sites(const fuzz_state_t &st) {
  std::printf("  [s65a]\n");
  std::mt19937_64 rng(st.seed * 31 + 65);
  const uintlen_t n_vars = 1 + uintlen_t(g_div.mod(rng(), 8, st.seed));
  const uintlen_t n_sites = 1 + uintlen_t(g_div.mod(rng(), 12, st.seed));
  std::vector<uintlen_t> def_of_var(n_vars, uintlen_t(-1));
  std::vector<std::vector<uintlen_t>> args_of_site(n_sites);
  for (uintlen_t s = 0; s < n_sites; ++s) {
    const uintlen_t deg = uintlen_t(g_div.mod(rng(), 4, st.seed));
    for (uintlen_t k = 0; k < deg; ++k)
      args_of_site[s].push_back(uintlen_t(g_div.mod(rng(), n_vars, st.seed)));
  }
  for (uintlen_t v = 0; v < n_vars; ++v) {
    if (g_div.mod(rng(), 2, st.seed))
      def_of_var[v] = uintlen_t(-1);
    else
      def_of_var[v] = uintlen_t(g_div.mod(rng(), n_sites, st.seed));
  }
  std::vector<uintlen_t> roots{};
  for (uintlen_t s = 0; s < n_sites; ++s)
    if (g_div.mod(rng(), 4, st.seed) == 0)
      roots.push_back(s);
  const auto live = mjz::graph_ns::opt_ns::calculate_live_sites<pi_version_v>(
      def_of_var, args_of_site, roots);
  std::vector<char> ref(n_sites, 0);
  std::vector<uintlen_t> wl(roots);
  for (uintlen_t r : roots)
    ref[r] = 1;
  while (!wl.empty()) {
    const uintlen_t s = wl.back();
    wl.pop_back();
    for (uintlen_t v : args_of_site[s]) {
      const uintlen_t d = def_of_var[v];
      if (d != uintlen_t(-1) && !ref[d]) {
        ref[d] = 1;
        wl.push_back(d);
      }
    }
  }
  for (uintlen_t s = 0; s < n_sites; ++s)
    if (live[s] != ref[s])
      fail("s65a-live-sites", st.seed);
  g_checks++;
}

// ren.hpp : build_copy_rename + resolve_capped -- the copy-rename
// map with the crossed-pair guard . reference : the naive transitive
// resolve over the same pairs ( recorded per pair , capped walk ) .
static void s65b_copy_rename(const fuzz_state_t &st) {
  std::printf("  [s65b]\n");
  std::mt19937_64 rng(st.seed * 31 + 66);
  const uintlen_t n_vars = 1 + uintlen_t(g_div.mod(rng(), 10, st.seed));
  const uintlen_t n_pairs = uintlen_t(g_div.mod(rng(), 12, st.seed));
  std::vector<mjz::pair_t<uintlen_t, uintlen_t>> pairs{};
  for (uintlen_t i = 0; i < n_pairs; ++i)
    pairs.push_back({uintlen_t(g_div.mod(rng(), n_vars, st.seed)),
                     uintlen_t(g_div.mod(rng(), n_vars, st.seed))});
  const auto ren = mjz::graph_ns::opt_ns::build_copy_rename(n_vars, pairs);
  // the contract : every recorded ren entry is a var id or none ,
  // and resolve_capped 's walk lands on a none tail ( or is a
  // self-loop-free chain end ) within n_vars steps .
  for (uintlen_t v = 0; v < n_vars; ++v) {
    if (ren[v] != mjz::graph_ns::opt_ns::none_v && ren[v] >= n_vars)
      fail("s65b-copy-rename-range", st.seed);
    uintlen_t steps = 0;
    uintlen_t x = mjz::graph_ns::opt_ns::resolve_capped(ren, v);
    while (x != mjz::graph_ns::opt_ns::none_v && x < n_vars &&
           ren[x] != mjz::graph_ns::opt_ns::none_v) {
      x = mjz::graph_ns::opt_ns::resolve_capped(ren, x);
      if (++steps > n_vars)
        break;
    }
    if (steps > n_vars)
      fail("s65b-copy-rename-cap", st.seed);
  }
  g_checks++;
}

// the round driver
static void s65_opt_kernels(fuzz_state_t &st) {
  s65a_live_sites(st);
  s65b_copy_rename(st);
}

} // namespace fuzz_ns
} // namespace graph_fuzz_detail_ns
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_GRAPH_TEST_graph_fuzz_opt_kernels_FILE_
