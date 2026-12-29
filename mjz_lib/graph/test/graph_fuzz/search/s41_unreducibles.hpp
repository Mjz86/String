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

// the s41 round of the graph fuzz campaign .
// part of the split of the graph_fuzz monolith ( session 10 ) ;
// a proper standalone header since the independence round : the
// section carries its own includes ( the shared fuzz harness and
// the std headers it uses ) ; ../graph_fuzz.hpp still pulls every
// section in the monolith order .
#ifndef MJZ_SRC_GRAPH_TEST_graph_fuzz_search_s41_unreducibles_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_fuzz_search_s41_unreducibles_FILE_

#include "../fuzz_common.hpp"
#include "../fuzz_graph_gen.hpp"
#include "../fuzz_state.hpp"

#include "../fuzz_seat_main.hpp"
namespace mjz::graph_ns::test_ns {
namespace graph_fuzz_detail_ns {
namespace fuzz_ns {

using namespace pi_ns;
using namespace mjz::graph_ns;

// the oracle body shared by the make_fuzz_graph round and the
// controlled-generator round : the reference DFS / dominance intervals ,
// the interval-vs-chain cross checks , the for_each / count / union
// kernels against the brute predicate and the DSU-vs-closure union .
static void unreducible_round(const fuzz_graph_t &g, uint64_t seed) {
  auto idoms =
      calculate_dominators_from_entries<pi_version_v>(g.entries, g.succs_f);
  idoms.resize(g.n); // drop the synthetic root
  // the reference DFS intervals ( the entry order first )
  std::vector<uintlen_t> fbegin(g.n, 0);
  std::vector<uintlen_t> fend(g.n, 0);
  std::vector<uintlen_t> fparent(g.n, uintlen_t(-1));
  uintlen_t ftimer{};
  auto fdfs = [&](auto &&self, uintlen_t u) noexcept -> void {
    fbegin[u] = ++ftimer;
    for (uintlen_t v : g.succs[u])
      if (!fbegin[v]) {
        fparent[v] = u;
        self(self, v);
      }
    fend[u] = ++ftimer;
  };
  for (uintlen_t root : g.entries)
    if (!fbegin[root]) {
      fparent[root] = uintlen_t(-1);
      fdfs(fdfs, root);
    }
  for (uintlen_t root = 0; root < g.n; ++root)
    if (!fbegin[root]) {
      fparent[root] = uintlen_t(-1);
      fdfs(fdfs, root);
    }
  // the reference dominance intervals ( a dom-tree walk : every node
  // gets an interval , the -1 nodes are singleton roots )
  std::vector<std::vector<uintlen_t>> dom_children(g.n);
  for (uintlen_t b = 0; b < g.n; ++b)
    if (idoms[b] != uintlen_t(-1) && idoms[b] != b)
      dom_children[idoms[b]].push_back(b);
  std::vector<uintlen_t> dbegin(g.n, 0);
  std::vector<uintlen_t> dend(g.n, 0);
  uintlen_t dtimer{};
  auto ddfs = [&](auto &&self, uintlen_t u) noexcept -> void {
    dbegin[u] = ++dtimer;
    for (uintlen_t v : dom_children[u])
      self(self, v);
    dend[u] = ++dtimer;
  };
  for (uintlen_t root = 0; root < g.n; ++root)
    if (!dbegin[root])
      ddfs(ddfs, root);
  // the interval predicates vs the chain walks
  auto dom_of = [&](uintlen_t dom, uintlen_t sub) noexcept -> bool {
    if (dbegin[dom] == 0 || dbegin[sub] == 0)
      return false;
    return dbegin[dom] <= dbegin[sub] && dend[sub] <= dend[dom];
  };
  auto dfs_anc = [&](uintlen_t anc, uintlen_t sub) noexcept -> bool {
    if (fbegin[anc] == 0 || fbegin[sub] == 0)
      return false;
    return fbegin[anc] <= fbegin[sub] && fend[sub] <= fend[anc];
  };
  auto dom_chain = [&](uintlen_t dom, uintlen_t sub) noexcept -> bool {
    uintlen_t runner = sub;
    while (runner != uintlen_t(-1)) {
      if (runner == dom)
        return true;
      if (idoms[runner] == runner)
        break;
      runner = idoms[runner];
    }
    return false;
  };
  auto dfs_chain = [&](uintlen_t anc, uintlen_t sub) noexcept -> bool {
    uintlen_t runner = sub;
    while (runner != uintlen_t(-1)) {
      if (runner == anc)
        return true;
      if (fparent[runner] == runner)
        break;
      runner = fparent[runner];
    }
    return false;
  };
  for (uintlen_t a = 0; a < g.n; ++a) {
    for (uintlen_t b = 0; b < g.n; ++b) {
      if (dom_of(a, b) != dom_chain(a, b))
        fail("reduc-interval-dom", seed);
      if (dfs_anc(a, b) != dfs_chain(a, b))
        fail("reduc-interval-dfs", seed);
    }
    g_checks++;
  }
  // the kernel round : the full node range as the visit range -- every
  // reported edge carries its OWN flat csr id ( the commit face )
  std::vector<uintlen_t> cunred{};
  std::vector<uintlen_t> cred{};
  const uintlen_t kcount =
      for_each_unreducibles_given_depth_first_and_dominance_intervals<
          pi_version_v>(
          dbegin, dend, fbegin, fend, g.succs_f,
          std::views::iota(uintlen_t(0), g.n),
          [&](edge_id_t<pi_version_v> edge_id) noexcept {
            cunred.push_back(edge_id.from);
            cunred.push_back(edge_id.index);
            cunred.push_back(edge_id.to);
          },
          [&](edge_id_t<pi_version_v> edge_id, bool is_anc,
              bool is_dom) noexcept {
            cred.push_back(edge_id.from);
            cred.push_back(edge_id.index);
            cred.push_back(edge_id.to);
            cred.push_back(is_anc ? uintlen_t(1) : 0);
            cred.push_back(is_dom ? uintlen_t(1) : 0);
          });
  uintlen_t want_count{};
  std::vector<uintlen_t> wunred{};
  std::vector<uintlen_t> wred{};
  for (uintlen_t u = 0; u < g.n; ++u) {
    const uintlen_t row_begin = uintlen_t(g.succs_f.nodes_index[u]);
    for (uintlen_t k = 0; k < g.succs[u].size(); ++k) {
      const uintlen_t v = g.succs[u][k];
      const uintlen_t e = row_begin + k;
      const bool is_anc = dfs_anc(v, u);
      const bool is_dom = dom_of(v, u);
      if (!is_anc || is_dom) {
        wred.push_back(u);
        wred.push_back(e);
        wred.push_back(v);
        wred.push_back(is_anc ? uintlen_t(1) : 0);
        wred.push_back(is_dom ? uintlen_t(1) : 0);
        continue;
      }
      want_count++;
      wunred.push_back(u);
      wunred.push_back(e);
      wunred.push_back(v);
    }
  }
  if (kcount != want_count)
    fail("unreducible-count", seed);
  if (cunred != wunred || cred != wred)
    fail("unreducible-streams", seed);
  g_checks++;
  // the count-only wrapper
  const uintlen_t ccount =
      count_unreducibles_given_dfs_and_dominance_intervals<pi_version_v>(
          dbegin, dend, fbegin, fend, g.succs_f,
          std::views::iota(uintlen_t(0), g.n));
  if (ccount != want_count)
    fail("unreducible-count-only", seed);
  g_checks++;
  // the DSU union : the transitive closure of the unreducible edges
  std::vector<uintlen_t> store(2 * g.n);
  disjoint_set_union_t<pi_version_v, std::span<uintlen_t>> dsu{
      std::span<uintlen_t>(store)};
  union_unreducibles_given_depth_first_and_dominance_intervals<pi_version_v>(
      dsu, dbegin, dend, fbegin, fend, g.succs_f,
      std::views::iota(uintlen_t(0), g.n));
  std::vector<uintlen_t> brute(g.n);
  for (uintlen_t i = 0; i < g.n; ++i)
    brute[i] = i;
  auto bfind = [&](uintlen_t x) noexcept {
    while (brute[x] != x)
      x = brute[x];
    return x;
  };
  for (uintlen_t i = 0; i + 2 < wunred.size(); i += 3)
    brute[bfind(wunred[i])] = bfind(wunred[i + 2]);
  for (uintlen_t a = 0; a < g.n; ++a)
    for (uintlen_t b = 0; b < g.n; ++b)
      if (dsu.is_united(a, b) != (bfind(a) == bfind(b)))
        fail("unreducible-union", seed);
  g_checks++;
}

static void s41_unreducibles(fuzz_state_t &st) {
  MJZ_MAYBE_UNUSED auto &rng = st.rng;
  MJZ_MAYBE_UNUSED const uint64_t seed = st.seed;
  MJZ_MAYBE_UNUSED auto &c = st.c;
  MJZ_MAYBE_UNUSED auto &f = st.c.func;
  MJZ_MAYBE_UNUSED const uintlen_t n = st.n;
  MJZ_MAYBE_UNUSED const uintlen_t first_entry = st.first_entry;
  MJZ_MAYBE_UNUSED auto &ref = st.ref;
  MJZ_MAYBE_UNUSED auto &rr = st.rr;
  std::printf("  [s41]\n");
  // 41. the search reducibility round : for_each / count / union
  //     unreducibles against the brute predicate — the edge ( u -> v )
  //     is UNREDUCIBLE iff v is a DFS ancestor of u AND v does not
  //     dominate u — with the DFS intervals from a reference walk and
  //     the dominance intervals from a reference dom-tree walk ( both
  //     cross checked against the chain walks ) , and the DSU union ==
  //     the transitive closure of the unreducible edges .
  {
    fuzz_graph_t g = make_fuzz_graph(rng, seed, 3, 12, 4);
    unreducible_round(g, seed);
  }
  // the controlled generator round : the common generator 's full knob
  // surface ( the node count , the edge density , the cycle probability ,
  // the path exponent , the dominance density , the reducible vs
  // irreducible back edges , the entry count , the duplicate / self loop
  // rates ) drives the same oracle -- the reducible knob draws the back
  // edges into the segment heads , the irreducible one the uniform cross
  // edges , both faces land in the same predicate .
  {
    controlled_knobs_t kn{};
    kn.node_count = uintlen_t(2 + g_div.mod(rng(), 11, seed));
    kn.edge_density = double(g_div.mod(rng(), 100, seed)) / 100.0;
    kn.cycle_probability = double(g_div.mod(rng(), 100, seed)) / 100.0;
    kn.path_exponent = double(g_div.mod(rng(), 5, seed)) / 2.0; // 0 .. 2
    kn.reducible = g_div.mod(rng(), 2, seed) == 0;
    kn.dominance_density = double(g_div.mod(rng(), 100, seed)) / 100.0;
    kn.entry_count = uintlen_t(1 + g_div.mod(rng(), 2, seed));
    kn.duplicate_rate = 0.15; // the multigraph face
    kn.self_loop_rate = 0.05; // the self loop face
    fuzz_graph_t g = make_controlled_graph(rng, seed, kn);
    unreducible_round(g, seed);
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
inline int run_test_graph_fuzz_search_s41_unreducibles(int argc, char **argv) {
  namespace fn = graph_fuzz_detail_ns::fuzz_ns;
  return graph_fuzz_detail_ns::run_fuzz_seat_main(
      argc, argv, "s41_unreducibles",
      [](fn::fuzz_state_t &st) { fn::s41_unreducibles(st); });
}
} // namespace mjz::graph_ns::test_ns

#endif
