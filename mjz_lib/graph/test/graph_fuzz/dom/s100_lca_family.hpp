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

// the s100 round of the graph fuzz campaign : the opt/lca family --
// the LCA query structure over ANY tree ( the least common dominator
// as the dominator-face reading ) . three seats : the cfg-derived
// idoms ( every pair against the CHK oracle 's walk-up least common
// dominator , the none cases included : the unreachable blocks and
// the cross-entry pairs ) , the euler events face ( the +-1 invariant
// , the 2r-1 length law , the first-occurrence depth = the dominator
// depth ) , and the junk parents forest ( random roots / none /
// out-of-range / cycles parents arrays against the chain-walk oracle
// , the determinism of the rebuild , the same events laws ) . appended
// , the stream stays put .
#ifndef MJZ_SRC_GRAPH_TEST_graph_fuzz_dom_s100_lca_family_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_fuzz_dom_s100_lca_family_FILE_

#include "../fuzz_common.hpp"
#include "../fuzz_oracles.hpp"
#include "../fuzz_state.hpp"

#include "../fuzz_seat_main.hpp"
namespace mjz::graph_ns::test_ns {
namespace graph_fuzz_detail_ns {
namespace fuzz_ns {

using namespace pi_ns;
using namespace mjz::graph_ns;

// the chain-walk oracle of the junk parents contract : in-forest iff the
// parent chain terminates at a root seat ( a self parent or the virtual
// root id ) , else none .
static bool s100_chain_hits_root_(const std::vector<uintlen_t> &parents,
                                  uintlen_t node) noexcept {
  const uintlen_t n = uintlen_t(parents.size());
  for (uintlen_t i = 0; i <= n; ++i) {
    const uintlen_t parent = parents[node];
    if (parent == node || parent == n)
      return true;
    if (parent == uintlen_t(-1) || n < parent)
      return false;
    node = parent;
  }
  return false;
}

static uintlen_t s100_brute_lca_(const std::vector<uintlen_t> &parents,
                                 uintlen_t lhs, uintlen_t rhs) noexcept {
  const uintlen_t n = uintlen_t(parents.size());
  if (!s100_chain_hits_root_(parents, lhs) ||
      !s100_chain_hits_root_(parents, rhs))
    return uintlen_t(-1);
  std::vector<char> ancestors_of_rhs(n, 0);
  {
    uintlen_t node = rhs;
    for (uintlen_t i = 0; i <= n; ++i) {
      ancestors_of_rhs[node] = 1;
      const uintlen_t parent = parents[node];
      if (parent == node || parent == n)
        break;
      node = parent;
    }
  }
  uintlen_t node = lhs;
  for (uintlen_t i = 0; i <= n; ++i) {
    if (ancestors_of_rhs[node])
      return node;
    const uintlen_t parent = parents[node];
    if (parent == node || parent == n)
      break;
    node = parent;
  }
  return uintlen_t(-1);
}

static void s100_lca_family(fuzz_state_t &st) {
  using namespace mjz::graph_ns::opt_ns;
  MJZ_MAYBE_UNUSED auto &rng = st.rng;
  MJZ_MAYBE_UNUSED const uint64_t seed = st.seed;
  MJZ_MAYBE_UNUSED auto &c = st.c;
  MJZ_MAYBE_UNUSED auto &f = st.c.func;
  MJZ_MAYBE_UNUSED const uintlen_t n = st.n;
  std::printf("  [s100]\n");
  {
    // 1. the cfg seat : the lib idoms as the parents , every pair against
    // the CHK oracle 's walk-up least common dominator
    const ref_dominators_t ref(c.raw_succs, c.entries);
    auto idoms =
        calculate_dominators_from_entries<pi_version_v>(c.entries, f.succs_f);
    idoms.resize(n);
    const auto query = make_lca_query_given_dominators<pi_version_v>(idoms);
    for (uintlen_t u = 0; u < n; ++u) {
      for (uintlen_t v = 0; v < n; ++v) {
        uintlen_t want = uintlen_t(-1);
        if (ref.idom[size_t(u)] != uintlen_t(-1) &&
            ref.idom[size_t(v)] != uintlen_t(-1)) {
          uintlen_t node = u;
          while (node != ref.root) {
            if (ref.dominates(node, v)) {
              want = node;
              break;
            }
            node = ref.idom[size_t(node)];
          }
        }
        const uintlen_t got = query.common_ancestor(u, v);
        if (got != want)
          fail("dom-lca-cfg-differential", seed);
        g_checks++;
      }
    }
    // 2. the events seat : the +-1 invariant , the 2r-1 law , the
    // first-occurrence depth = the dominator depth
    uintlen_t seats = 0;
    std::vector<uintlen_t> first_seat(n, uintlen_t(-1));
    std::vector<uintlen_t> first_depth(n, uintlen_t(-1));
    uintlen_t previous_depth = 0;
    const uintlen_t tour_length = for_each_lca_euler_tour_seat<pi_version_v>(
        idoms, [&](uintlen_t node, uintlen_t depth) noexcept {
          if (seats) {
            if (uintlen_t(previous_depth + 1) != depth &&
                uintlen_t(previous_depth - 1) != depth)
              fail("dom-lca-tour-not-pm1", seed);
          }
          previous_depth = depth;
          if (node < n && uintlen_t(-1) == first_seat[node]) {
            first_seat[node] = seats;
            first_depth[node] = depth;
          }
          seats++;
        });
    uintlen_t reachable = 1;
    for (uintlen_t b = 0; b < n; ++b)
      reachable += uintlen_t(ref.idom[size_t(b)] != uintlen_t(-1));
    if (tour_length != 2 * reachable - 1)
      fail("dom-lca-tour-length", seed);
    g_checks++;
    for (uintlen_t b = 0; b < n; ++b) {
      if (uintlen_t(-1) == ref.idom[size_t(b)])
        continue;
      uintlen_t dom_depth = 0;
      uintlen_t node = b;
      while (node != ref.idom[size_t(node)] && node != uintlen_t(-1)) {
        node = ref.idom[size_t(node)];
        dom_depth++;
      }
      if (uintlen_t(-1) == first_seat[b] || first_depth[b] != dom_depth)
        fail("dom-lca-first-occurrence-depth", seed);
      g_checks++;
    }
  }
  {
    // 3. the junk parents forest : the decode contract against the
    // chain-walk oracle , the rebuild determinism , the same laws
    const uintlen_t m = uintlen_t(2 + g_div.mod(rng(), 13, seed));
    std::vector<uintlen_t> parents(m);
    for (uintlen_t i = 0; i < m; ++i) {
      const uintlen_t roll = uintlen_t(g_div.mod(rng(), 100, seed));
      if (roll < 10)
        parents[i] = i;
      else if (roll < 18)
        parents[i] = uintlen_t(-1);
      else if (roll < 24)
        parents[i] = m + uintlen_t(g_div.mod(rng(), 7, seed));
      else
        parents[i] = uintlen_t(g_div.mod(rng(), m, seed));
    }
    if (g_div.mod(rng(), 10, seed))
      parents[0] = 0;
    else
      parents[0] = uintlen_t(-1);
    const auto query_a = make_lca_query<pi_version_v>(parents);
    const auto query_b = make_lca_query_given_dominators<pi_version_v>(parents);
    uintlen_t in_forest = 1;
    for (uintlen_t i = 0; i < m; ++i)
      in_forest += uintlen_t(s100_chain_hits_root_(parents, i));
    uintlen_t seats = 0;
    uintlen_t previous_depth = 0;
    const uintlen_t tour_length = for_each_lca_euler_tour_seat<pi_version_v>(
        parents, [&](uintlen_t, uintlen_t depth) noexcept {
          if (seats) {
            if (uintlen_t(previous_depth + 1) != depth &&
                uintlen_t(previous_depth - 1) != depth)
              fail("dom-lca-junk-tour-not-pm1", seed);
          }
          previous_depth = depth;
          seats++;
        });
    if (tour_length != 2 * in_forest - 1)
      fail("dom-lca-junk-tour-length", seed);
    g_checks++;
    for (uintlen_t u = 0; u < m; ++u) {
      for (uintlen_t v = 0; v < m; ++v) {
        const uintlen_t want = s100_brute_lca_(parents, u, v);
        if (query_a.common_ancestor(u, v) != want)
          fail("dom-lca-junk-differential", seed);
        if (query_b.common_ancestor(u, v) != want)
          fail("dom-lca-junk-face-identity", seed);
        g_checks++;
      }
    }
    for (uintlen_t k = 0; k < 6; ++k) {
      const uintlen_t u = uintlen_t(g_div.mod(rng(), m, seed));
      const uintlen_t v = uintlen_t(g_div.mod(rng(), m, seed));
      if (query_b.common_ancestor(u, v) != query_a.common_ancestor(u, v))
        fail("dom-lca-rebuild-determinism", seed);
      g_checks++;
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
inline int run_test_graph_fuzz_dom_s100_lca_family(int argc, char **argv) {
  namespace fn = graph_fuzz_detail_ns::fuzz_ns;
  return graph_fuzz_detail_ns::run_fuzz_seat_main(
      argc, argv, "s100_lca_family",
      [](fn::fuzz_state_t &st) { fn::s100_lca_family(st); });
}
} // namespace mjz::graph_ns::test_ns

#endif
