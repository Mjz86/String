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
// the s73 round : the copy-alias closure + the positional escape
// scan + the mark-sweep live-site mask ( mjz_lib/graph/opt/escape.hpp
// + mjz_lib/graph/opt/mark.hpp ) go under the fuzzer -- the closure
// differentially against the OLD rescan fixpoint ( the very algorithm
// the BFS face replaced , the honest oracle ) , the scan and the
// mark sweep against their own definitions .
#ifndef MJZ_SRC_GRAPH_TEST_graph_fuzz_opt_kernels_6_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_fuzz_opt_kernels_6_FILE_

#include "../fuzz_common.hpp"
#include "../fuzz_state.hpp"

#include "../fuzz_seat_main.hpp"
namespace mjz::graph_ns::test_ns {
namespace graph_fuzz_detail_ns {
namespace fuzz_ns {

// escape.hpp : calculate_copy_closure -- the copy-alias closure as
// the BFS face , differentially against the rescan fixpoint ( the
// old engine , the order-independent least fixpoint by definition ) .
static void s73a_copy_closure(fuzz_state_t &st) {
  std::printf("  [s73a]\n");
  std::mt19937_64 rng(st.seed * 31 + 73);
  const uintlen_t n_vars = 1 + uintlen_t(g_div.mod(rng(), 12, st.seed));
  const uintlen_t n_copies = uintlen_t(g_div.mod(rng(), 20, st.seed));
  std::vector<uintlen_t> src(n_copies), dst(n_copies);
  for (uintlen_t i = 0; i < n_copies; ++i) {
    // junk endpoints ride in ( none_v and past-the-end both ) : the
    // keep face must drop them , the oracle must skip them
    src[i] = uintlen_t(g_div.mod(rng(), n_vars + 3, st.seed));
    dst[i] = uintlen_t(g_div.mod(rng(), n_vars + 3, st.seed));
  }
  const uintlen_t n_seeds = uintlen_t(g_div.mod(rng(), 6, st.seed));
  std::vector<uintlen_t> seeds(n_seeds);
  for (uintlen_t k = 0; k < n_seeds; ++k) {
    seeds[k] = uintlen_t(g_div.mod(rng(), n_vars + 2, st.seed)); // junk too
    if (k && g_div.mod(rng(), 4, st.seed) == 0)
      seeds[k] = seeds[0]; // a duplicate seed enters once
  }
  const auto got = mjz::graph_ns::opt_ns::calculate_copy_closure<pi_version_v>(
      src, dst, seeds, n_vars);
  // the reference : the rescan fixpoint verbatim ( the replaced
  // engine -- the least fixpoint containing the seeds )
  std::vector<char> want(n_vars, 0);
  for (const auto &ss : seeds) {
    const uintlen_t v = uintlen_t(ss);
    if (v < n_vars)
      want[v] = 1;
  }
  for (bool grew = true; grew;) {
    grew = false;
    for (uintlen_t i = 0; i < n_copies; ++i) {
      if (src[i] >= n_vars || dst[i] >= n_vars)
        continue;
      if (want[src[i]] && !want[dst[i]]) {
        want[dst[i]] = 1;
        grew = true;
      }
    }
  }
  if (got.size() != n_vars)
    fail("s73a-closure-size", st.seed);
  for (uintlen_t v = 0; v < n_vars; ++v)
    if (bool(got[v]) != bool(want[v]))
      fail("s73a-closure-member", st.seed);
  // a chain shape is the worst case the rescan engine paid a round
  // per link for -- the BFS face must not miss it
  {
    const uintlen_t chain_len = 2 + uintlen_t(g_div.mod(rng(), 10, st.seed));
    std::vector<uintlen_t> csrc(chain_len), cdst(chain_len);
    for (uintlen_t i = 0; i < chain_len; ++i) {
      csrc[i] = i;
      cdst[i] = i + 1;
    }
    const auto chain =
        mjz::graph_ns::opt_ns::calculate_copy_closure<pi_version_v>(
            csrc, cdst, std::vector<uintlen_t>{0}, chain_len + 1);
    if (chain.size() != chain_len + 1)
      fail("s73a-chain-size", st.seed);
    for (uintlen_t v = 0; v <= chain_len; ++v)
      if (!chain[v])
        fail("s73a-chain-full", st.seed);
  }
  // the degenerates : no copies , no seeds , junk-only copies
  {
    const auto empty_g =
        mjz::graph_ns::opt_ns::calculate_copy_closure<pi_version_v>(
            std::vector<uintlen_t>{}, std::vector<uintlen_t>{},
            std::vector<uintlen_t>{}, 4);
    if (empty_g.size() != 4 || empty_g[0])
      fail("s73a-empty", st.seed);
    const auto seed_only =
        mjz::graph_ns::opt_ns::calculate_copy_closure<pi_version_v>(
            std::vector<uintlen_t>{}, std::vector<uintlen_t>{},
            std::vector<uintlen_t>{3}, 4);
    if (!seed_only[3] || seed_only[0])
      fail("s73a-seed-only", st.seed);
    const auto junk =
        mjz::graph_ns::opt_ns::calculate_copy_closure<pi_version_v>(
            std::vector<uintlen_t>{0}, std::vector<uintlen_t>{9},
            std::vector<uintlen_t>{0}, 4);
    // the junk COPY is dropped ( 9 >= n_vars ) , but the seed var is a
    // member regardless : ali [ 0 ] == 1 , everything else stays 0
    if (!junk[0] || junk[1] || junk[2] || junk[3] || junk.size() != 4)
      fail("s73a-junk-copy", st.seed);
  }
  g_checks++;
}

// escape.hpp : scan_position_escapes -- a closure member observed at
// an unsafe position . the oracle : the definitional per-site ,
// per-position scan with the flag fallback ( a missing flag is
// unsafe , the fail-closed rule ) .
static void s73b_position_escapes(fuzz_state_t &st) {
  std::printf("  [s73b]\n");
  std::mt19937_64 rng(st.seed * 37 + 74);
  const uintlen_t n_vars = 1 + uintlen_t(g_div.mod(rng(), 8, st.seed));
  const uintlen_t n_sites = uintlen_t(g_div.mod(rng(), 10, st.seed));
  std::vector<std::vector<uintlen_t>> args(n_sites);
  std::vector<std::vector<uintlen_t>> safe(n_sites);
  for (uintlen_t s = 0; s < n_sites; ++s) {
    const uintlen_t arity = uintlen_t(g_div.mod(rng(), 4, st.seed));
    for (uintlen_t k = 0; k < arity; ++k)
      args[s].push_back(
          uintlen_t(g_div.mod(rng(), n_vars + 2, st.seed))); // junk too
    const uintlen_t flags = uintlen_t(g_div.mod(rng(), arity + 2, st.seed));
    for (uintlen_t k = 0; k < flags; ++k)
      safe[s].push_back(g_div.mod(rng(), 2, st.seed)); // shorter is the rule
  }
  std::vector<char> alias(n_vars, 0);
  for (uintlen_t v = 0; v < n_vars; ++v)
    alias[v] = char(g_div.mod(rng(), 2, st.seed) != 0);
  const bool got =
      mjz::graph_ns::opt_ns::scan_position_escapes(args, safe, alias);
  bool want = false;
  for (uintlen_t s = 0; s < n_sites && !want; ++s)
    for (uintlen_t j = 0; j < args[s].size(); ++j) {
      const uintlen_t v = args[s][j];
      const bool is_safe = j < safe[s].size() ? bool(safe[s][j]) : false;
      if (!is_safe && v < n_vars && alias[v]) {
        want = true;
        break;
      }
    }
  if (got != want)
    fail("s73b-escape-scan", st.seed);
  g_checks++;
}

// mark.hpp : calculate_live_sites -- the mark-sweep liveness over the
// def/use bipartite graph , against the definitional worklist ( the
// same fixpoint , an independent spelling ) .
static void s73c_live_sites(fuzz_state_t &st) {
  std::printf("  [s73c]\n");
  std::mt19937_64 rng(st.seed * 41 + 75);
  const uintlen_t n_vars = uintlen_t(g_div.mod(rng(), 14, st.seed));
  const uintlen_t n_sites = 1 + uintlen_t(g_div.mod(rng(), 12, st.seed));
  std::vector<uintlen_t> def_of_var(n_vars, mjz::graph_ns::opt_ns::none_v);
  for (uintlen_t v = 0; v < n_vars; ++v)
    if (g_div.mod(rng(), 3, st.seed) == 0)
      def_of_var[v] =
          uintlen_t(g_div.mod(rng(), n_sites + 2, st.seed)); // junk defs too
  std::vector<std::vector<uintlen_t>> args(n_sites);
  for (uintlen_t s = 0; s < n_sites; ++s) {
    const uintlen_t arity = uintlen_t(g_div.mod(rng(), 4, st.seed));
    for (uintlen_t k = 0; k < arity; ++k)
      args[s].push_back(
          uintlen_t(g_div.mod(rng(), n_vars + 2, st.seed))); // junk vars too
  }
  const uintlen_t n_roots = uintlen_t(g_div.mod(rng(), n_sites + 1, st.seed));
  std::vector<uintlen_t> roots(n_roots);
  for (uintlen_t k = 0; k < n_roots; ++k) {
    roots[k] = uintlen_t(g_div.mod(rng(), n_sites + 2, st.seed)); // junk roots
    if (k && g_div.mod(rng(), 3, st.seed) == 0)
      roots[k] = roots[0]; // a duplicate root enters once
  }
  const auto got = mjz::graph_ns::opt_ns::calculate_live_sites<pi_version_v>(
      def_of_var, args, roots);
  // the reference : the definitional mark-sweep ( a plain stack ,
  // the mask set at push -- independent of the worklist 's ring )
  std::vector<char> want(n_sites, 0);
  std::vector<uintlen_t> stk{};
  for (const auto &r : roots) {
    const uintlen_t s = uintlen_t(r);
    if (s < n_sites && !want[s]) {
      want[s] = 1;
      stk.push_back(s);
    }
  }
  while (!stk.empty()) {
    const uintlen_t i = stk.back();
    stk.pop_back();
    for (const auto &vv : args[i]) {
      const uintlen_t v = uintlen_t(vv);
      if (v >= n_vars)
        continue;
      const uintlen_t d = uintlen_t(def_of_var[v]);
      if (d != mjz::graph_ns::opt_ns::none_v && d < n_sites && !want[d]) {
        want[d] = 1;
        stk.push_back(d);
      }
    }
  }
  if (got.size() != n_sites)
    fail("s73c-live-size", st.seed);
  for (uintlen_t s = 0; s < n_sites; ++s)
    if (bool(got[s]) != bool(want[s]))
      fail("s73c-live-member", st.seed);
  g_checks++;
}

// the round driver
static void s73_escape_kernels(fuzz_state_t &st) {
  s73a_copy_closure(st);
  s73b_position_escapes(st);
  s73c_live_sites(st);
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
inline int run_test_graph_fuzz_opt_s73_escape_kernels(int argc, char **argv) {
  namespace fn = graph_fuzz_detail_ns::fuzz_ns;
  return graph_fuzz_detail_ns::run_fuzz_seat_main(
      argc, argv, "s73_escape_kernels",
      [](fn::fuzz_state_t &st) { fn::s73_escape_kernels(st); });
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_GRAPH_TEST_graph_fuzz_opt_kernels_6_FILE_
