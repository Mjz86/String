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
// the s65 round : the ported families go under the fuzzer -- the
// mjz opt kernel family ( mjz_lib/opt/ , commit c573826 ) gets its
// first lib-side differential campaign . the stream stays
// appended-only ( the s01 - s64 draws unchanged ) .
#ifndef MJZ_SRC_GRAPH_TEST_graph_fuzz_opt_kernels_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_fuzz_opt_kernels_FILE_

#include "../fuzz_common.hpp"
#include "../fuzz_graph_gen.hpp"

#include "../fuzz_seat_main.hpp"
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

// the round driver ( s65b retired with the old face -- the note below )
static void s65_opt_kernels(fuzz_state_t &st) { s65a_live_sites(st); }

// ren.hpp : RETIRED this round -- build_copy_rename + resolve_capped
// removed with the file 's content ( the author 's 2d806e3 call : the
// version-conflating face is the broken one ; the sole rename face is
// graph/ssa.hpp 's make_copy_rename , fuzzed by the s94a value-table
// oracle ) .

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
inline int run_test_graph_fuzz_opt_s65_opt_kernels(int argc, char **argv) {
  namespace fn = graph_fuzz_detail_ns::fuzz_ns;
  return graph_fuzz_detail_ns::run_fuzz_seat_main(
      argc, argv, "s65_opt_kernels",
      [](fn::fuzz_state_t &st) { fn::s65_opt_kernels(st); });
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_GRAPH_TEST_graph_fuzz_opt_kernels_FILE_
