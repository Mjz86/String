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

// the s55 round of the graph fuzz campaign : the minimum-arc-set
// family -- the exact feedback arc set ( survivors + removed = all
// arcs , the survivors are a DAG , the weight is the removed sum ,
// and a tiny-graph permutation sweep confirms the minimum ) , the
// transitive reduction ( reachability preserved exactly , every kept
// arc load-bearing on tiny graphs , the DAG contract ) , the minimum
// equivalent arc set ( reachability preserved , the arc count bound )
// , and the cycle nodes vs the SCC definition .
#ifndef MJZ_SRC_GRAPH_TEST_graph_fuzz_rmas_s55_rmas_family_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_fuzz_rmas_s55_rmas_family_FILE_

#include "../fuzz_common.hpp"
#include "../fuzz_state.hpp"

#include "../fuzz_seat_main.hpp"
namespace mjz::graph_ns::test_ns {
namespace graph_fuzz_detail_ns {
namespace fuzz_ns {

using namespace pi_ns;
using namespace mjz::graph_ns;

static void s55_rmas_family(fuzz_state_t &st) {
  MJZ_MAYBE_UNUSED auto &rng = st.rng;
  MJZ_MAYBE_UNUSED const uint64_t seed = st.seed;
  std::printf("  [s55]\n");
  {
    // a tiny general digraph ( cycles likely ) : n <= 6 for the
    // permutation sweeps
    const uintlen_t n = uintlen_t(3 + g_div.mod(rng(), 4, seed));
    std::vector<std::vector<uintlen_t>> succs(n);
    std::vector<pair_t<uintlen_t, uintlen_t>> arcs{};
    for (uintlen_t u = 0; u < n; ++u) {
      const uintlen_t out = uintlen_t(g_div.mod(rng(), 4, seed));
      for (uintlen_t k = 0; k < out; ++k) {
        const uintlen_t v = uintlen_t(g_div.mod(rng(), n, seed));
        succs[u].push_back(v);
        arcs.push_back({u, v});
      }
    }
    const uintlen_t m = uintlen_t(arcs.size());
    std::vector<uintlen_t> w(m);
    for (uintlen_t e = 0; e < m; ++e)
      w[e] = uintlen_t(1 + g_div.mod(rng(), 9, seed));
    auto g = make_basic_forest<pi_version_v>(succs);
    // the reachability closure of an arc subset ( the u==v diagonal
    // counts as reached : every node reaches itself ) -- the arc list
    // rides along ( the general face and the DAG face differ )
    const auto closure_of =
        [&](const std::vector<pair_t<uintlen_t, uintlen_t>> &es,
            const std::vector<char> &keep) {
          std::vector<std::vector<char>> reach(n, std::vector<char>(n, 0));
          for (uintlen_t u = 0; u < n; ++u)
            reach[u][u] = 1;
          for (uintlen_t e = 0; e < es.size(); ++e)
            if (keep[e])
              reach[es[e].first][es[e].second] = 1;
          for (uintlen_t k = 0; k < n; ++k)
            for (uintlen_t i = 0; i < n; ++i)
              if (reach[i][k])
                for (uintlen_t j = 0; j < n; ++j)
                  if (reach[k][j])
                    reach[i][j] = 1;
          return reach;
        };
    std::vector<char> keep_all(m, 1);
    const auto full_reach = closure_of(arcs, keep_all);
    // ---- the feedback arc set
    {
      const auto fas = calculate_minimum_feedback_arc_set<pi_version_v>(g, w);
      std::vector<char> removed(m, 0);
      uintlen_t removed_w = 0;
      for (uintlen_t e : fas.removed_arcs) {
        if (e >= m || removed[e]) {
          fail("fas-removed-ids", seed);
          break;
        }
        removed[e] = 1;
        removed_w += w[e];
      }
      if (removed_w != fas.total_weight)
        fail("fas-weight-sum", seed);
      // the survivors are a DAG ( the Kahn count )
      {
        std::vector<uintlen_t> indeg(n, 0);
        uintlen_t kept = 0;
        for (uintlen_t e = 0; e < m; ++e)
          if (!removed[e]) {
            ++indeg[arcs[e].second];
            ++kept;
          }
        std::vector<uintlen_t> work{};
        for (uintlen_t u = 0; u < n; ++u)
          if (!indeg[u])
            work.push_back(u);
        uintlen_t done = 0;
        while (!work.empty()) {
          const uintlen_t u = work.back();
          work.pop_back();
          ++done;
          for (uintlen_t e = 0; e < m; ++e)
            if (!removed[e] && arcs[e].first == u)
              if (--indeg[arcs[e].second] == 0)
                work.push_back(arcs[e].second);
        }
        if (done != n)
          fail("fas-survivors-not-a-dag", seed);
        (void)kept;
      }
      // the order is a permutation of the nodes respecting survivors
      if (fas.order.size() != n)
        fail("fas-order-shape", seed);
      {
        std::vector<char> seen(n, 0);
        for (uintlen_t u : fas.order) {
          if (u >= n || seen[u]) {
            fail("fas-order-permutation", seed);
            break;
          }
          seen[u] = 1;
        }
        std::vector<uintlen_t> pos(n, 0);
        for (uintlen_t i = 0; i < n; ++i)
          pos[fas.order[i]] = i;
        for (uintlen_t e = 0; e < m; ++e)
          if (!removed[e] && pos[arcs[e].first] >= pos[arcs[e].second])
            fail("fas-order-respects-survivors", seed);
      }
      // the tiny-graph brute : the least backward weight over every
      // node order ( an arc is backward under an order iff pos[u] >
      // pos[v] ; a self loop always is )
      if (n <= 6) {
        std::vector<uintlen_t> perm(n);
        for (uintlen_t i = 0; i < n; ++i)
          perm[i] = i;
        uintlen_t brute = ~uintlen_t(0);
        do {
          uintlen_t pos[6]{};
          for (uintlen_t i = 0; i < n; ++i)
            pos[perm[i]] = i;
          uintlen_t bw = 0;
          for (uintlen_t e = 0; e < m; ++e)
            if (arcs[e].first == arcs[e].second ||
                pos[arcs[e].first] > pos[arcs[e].second])
              bw += w[e];
          brute = bw < brute ? bw : brute;
        } while (std::next_permutation(perm.begin(), perm.end()));
        if (fas.total_weight != brute)
          fail("fas-vs-permutation-sweep", seed);
        g_checks++;
      }
      g_checks++;
    }
    // ---- the transitive reduction on the DAG face
    {
      std::vector<std::vector<uintlen_t>> dsuccs(n);
      std::vector<pair_t<uintlen_t, uintlen_t>> darcs{};
      for (uintlen_t u = 0; u + 1 < n; ++u) {
        const uintlen_t out = uintlen_t(g_div.mod(rng(), 3, seed));
        for (uintlen_t k = 0; k < out; ++k) {
          const uintlen_t v =
              uintlen_t(1 + u + g_div.mod(rng(), n - 1 - u, seed));
          dsuccs[u].push_back(v);
          darcs.push_back({u, v});
        }
      }
      const uintlen_t dm = uintlen_t(darcs.size());
      auto dg = make_basic_forest<pi_version_v>(dsuccs);
      const auto tr = calculate_transitive_reduction_dag<pi_version_v>(dg);
      std::vector<char> keep(dm, 0);
      for (uintlen_t e : tr.keep_edges) {
        if (e >= dm) {
          fail("tr-keep-ids", seed);
          break;
        }
        keep[e] = 1;
      }
      // ascending keep list
      {
        bool asc = true;
        for (uintlen_t i = 1; i < tr.keep_edges.size(); ++i)
          asc = asc && tr.keep_edges[i - 1] < tr.keep_edges[i];
        if (!asc)
          fail("tr-keep-ascending", seed);
      }
      // reachability preserved exactly
      std::vector<char> keep_all_d(dm, 1);
      const auto want = closure_of(darcs, keep_all_d);
      const auto got = closure_of(darcs, keep);
      for (uintlen_t i = 0; i < n; ++i)
        for (uintlen_t j = 0; j < n; ++j)
          if (got[i][j] != want[i][j])
            fail("tr-reachability-preserved", seed);
      g_checks++;
      // every kept arc is load-bearing ( the reduction is MINIMAL ) :
      // dropping it alone loses a reachability pair
      if (dm <= 12) {
        for (uintlen_t e = 0; e < dm; ++e)
          if (keep[e]) {
            std::vector<char> minus = keep;
            minus[e] = 0;
            const auto got2 = closure_of(darcs, minus);
            bool load_bearing = false;
            for (uintlen_t i = 0; i < n && !load_bearing; ++i)
              for (uintlen_t j = 0; j < n && !load_bearing; ++j)
                if (want[i][j] && !got2[i][j])
                  load_bearing = true;
            if (!load_bearing)
              fail("tr-arc-not-load-bearing", seed);
          }
        g_checks++;
      }
    }
    // ---- the minimum equivalent arc set : reachability preserved ,
    // and the count == the condensation TR + the in/out-tree bound
    // per SCC
    {
      const auto meg = calculate_minimum_equivalent_arc_set<pi_version_v>(g);
      std::vector<char> keep(m, 0);
      for (uintlen_t e : meg.keep_edges) {
        if (e >= m) {
          fail("meg-keep-ids", seed);
          break;
        }
        keep[e] = 1;
      }
      const auto got = closure_of(arcs, keep);
      for (uintlen_t i = 0; i < n; ++i)
        for (uintlen_t j = 0; j < n; ++j)
          if (got[i][j] != full_reach[i][j])
            fail("meg-reachability-preserved", seed);
      g_checks++;
      // the count bound : the kept arcs per SCC are at most
      // 2 * ( |S| - 1 ) , and between SCCs exactly the condensation
      // 's transitive-reduction arc count ( one original arc per
      // condensed arc ) -- the cheap global check : keep <= 2*(n-1)
      // is NOT always true ( disconnected DAGs can need more ) ; the
      // sound global check is the reachability one above plus the
      // documented per-SCC bound
      {
        const auto scc =
            calculate_strongly_connected_components<pi_version_v>(g);
        std::vector<uintlen_t> comp(n, 0);
        uintlen_t nc = 0;
        {
          auto rows = scc.range();
          for (uintlen_t c = 0; c < uintlen_t(std::ranges::size(rows)); ++c)
            for (uintlen_t u : rows[c]) {
              comp[u] = c;
              nc = c + 1;
            }
        }
        std::vector<uintlen_t> comp_size(nc, 0);
        for (uintlen_t u = 0; u < n; ++u)
          ++comp_size[comp[u]];
        std::vector<uintlen_t> kept_in_scc(nc, 0);
        uintlen_t kept_between = 0;
        for (uintlen_t e = 0; e < m; ++e)
          if (keep[e]) {
            if (comp[arcs[e].first] == comp[arcs[e].second])
              ++kept_in_scc[comp[arcs[e].first]];
            else
              ++kept_between;
          }
        for (uintlen_t c = 0; c < nc; ++c) {
          const uintlen_t bound =
              comp_size[c] >= 2 ? 2 * (comp_size[c] - 1) : 0;
          if (kept_in_scc[c] > bound)
            fail("meg-scc-bound", seed);
        }
        // between SCCs : at most one arc per condensed-arc pair
        {
          std::vector<std::vector<uint8_t>> seen(nc,
                                                 std::vector<uint8_t>(nc, 0));
          for (uintlen_t e = 0; e < m; ++e)
            if (keep[e] && comp[arcs[e].first] != comp[arcs[e].second]) {
              if (seen[comp[arcs[e].first]][comp[arcs[e].second]])
                fail("meg-duplicate-condensed-arc", seed);
              seen[comp[arcs[e].first]][comp[arcs[e].second]] = 1;
            }
        }
        (void)kept_between;
        g_checks++;
      }
    }
    // ---- the cycle nodes vs the SCC definition
    {
      const auto cyc = calculate_cycle_nodes<pi_version_v>(g);
      const auto scc = calculate_strongly_connected_components<pi_version_v>(g);
      std::vector<char> want(n, 0);
      {
        auto rows = scc.range();
        for (auto &&row : rows) {
          if (std::ranges::size(row) > 1)
            for (uintlen_t u : row)
              want[u] = 1;
        }
      }
      for (uintlen_t u = 0; u < n; ++u)
        if (bool(cyc[u]) !=
            bool(want[u] || std::find(succs[u].begin(), succs[u].end(), u) !=
                                succs[u].end()))
          fail("cycle-nodes-vs-scc", seed);
      g_checks++;
    }
    // ---- the reducible family : the ramachandran engine vs the exact
    // sweep . the generator is reducible BY CONSTRUCTION : a rooted
    // tree ( every node ' s idom is its tree parent ) plus back arcs (
    // descendant -> ancestor , the ancestor dominates the source -- the
    // reducible back-arc rule ) . every cycle owns exactly one header
    // ( the tree ancestor the back arc climbs to ) , so the contract
    // holds and the engine must answer exactly .
    {
      const uintlen_t rn = uintlen_t(3 + g_div.mod(rng(), 4, seed));
      std::vector<std::vector<uintlen_t>> rsuccs(rn);
      std::vector<pair_t<uintlen_t, uintlen_t>> rarcs{};
      std::vector<uintlen_t> rparent(rn, uintlen_t(-1));
      for (uintlen_t u = 1; u < rn; ++u) {
        const uintlen_t p = uintlen_t(g_div.mod(rng(), u, seed));
        rparent[u] = p;
        rsuccs[p].push_back(u);
        rarcs.push_back({p, u});
      }
      const uintlen_t back = uintlen_t(g_div.mod(rng(), 6, seed));
      for (uintlen_t k = 0; k < back; ++k) {
        uintlen_t u = uintlen_t(1 + g_div.mod(rng(), rn - 1, seed));
        uintlen_t a = u;
        for (uintlen_t step = g_div.mod(rng(), 3, seed); step--;)
          if (rparent[a] != uintlen_t(-1))
            a = rparent[a];
        if (a == u)
          continue; // a self loop is not a back arc here
        rsuccs[u].push_back(a);
        rarcs.push_back({u, a});
      }
      const uintlen_t rm = uintlen_t(rarcs.size());
      std::vector<uintlen_t> rw(rm);
      for (uintlen_t e = 0; e < rm; ++e)
        rw[e] = uintlen_t(1 + g_div.mod(rng(), 9, seed));
      auto rg = make_basic_forest<pi_version_v>(rsuccs);
      // the forest renumbers the arcs row-major : rebuild the ( from ,
      // to ) table on the FOREST ' s own edge ids ( the generator ' s
      // push order is NOT the forest order -- the same row/id trap )
      std::vector<pair_t<uintlen_t, uintlen_t>> rfarcs(rm, {0, 0});
      {
        auto redge_ids = rg.index_range();
        for (uintlen_t u = 0; u < rn; ++u)
          for (uintlen_t e : redge_ids[u])
            rfarcs[e] = {u, rg.get_edge_to(e)};
      }
      // the engine 's two forms : the standalone ( dominators computed
      // inside ) and the given-dominators form ( the tree fact : a
      // tree + back-arc graph ' s idoms ARE the tree parents , the
      // root answering 0 -- the back arcs cannot shortcut domination
      // , they only climb ) . the two must agree byte for byte .
      std::vector<uintlen_t> ridoms(rn, 0);
      for (uintlen_t u = 1; u < rn; ++u)
        ridoms[u] = rparent[u];
      const auto rstd =
          calculate_minimum_feedback_arc_set_reducible<pi_version_v>(0, rg, rw);
      const auto rgiven =
          calculate_minimum_feedback_arc_set_reducible_given_dominators<
              pi_version_v>(0, rg, rw, ridoms);
      if (rstd.reducible != rgiven.reducible ||
          rstd.total_weight != rgiven.total_weight ||
          rstd.packing_weight != rgiven.packing_weight ||
          rstd.removed_arcs != rgiven.removed_arcs ||
          rstd.order != rgiven.order)
        fail("rfas-two-forms-disagree", seed);
      g_checks++;
      if (!rstd.reducible)
        fail("rfas-construction-not-reducible", seed);
      else {
        // the shape checks : removed ids unique + in range , the
        // weight is their sum , the packing bounds from below
        std::vector<char> rremoved(rm, 0);
        uintlen_t rremoved_w = 0;
        for (uintlen_t e : rstd.removed_arcs) {
          if (e >= rm || rremoved[e]) {
            fail("rfas-removed-ids", seed);
            break;
          }
          rremoved[e] = 1;
          rremoved_w += rw[e];
        }
        if (rremoved_w != rstd.total_weight)
          fail("rfas-weight-sum", seed);
        if (rstd.packing_weight > rstd.total_weight)
          fail("rfas-packing-bounds", seed);
        // the survivors are a DAG and the order respects them
        {
          std::vector<uintlen_t> pos(rn, 0);
          if (rstd.order.size() != rn)
            fail("rfas-order-shape", seed);
          else {
            for (uintlen_t i = 0; i < rn; ++i)
              pos[rstd.order[i]] = i;
            for (uintlen_t e = 0; e < rm; ++e)
              if (!rremoved[e] && pos[rfarcs[e].first] >= pos[rfarcs[e].second])
                fail("rfas-order-respects-survivors", seed);
          }
        }
        g_checks++;
        // THE EXACTNESS PIN : the committed answer vs the exact 2^V
        // sweep on the same graph -- the ramachandran engine ' s own
        // contract on reducible inputs
        const auto sweep =
            calculate_minimum_feedback_arc_set<pi_version_v>(rg, rw);
        if (rstd.total_weight != sweep.total_weight)
          fail("rfas-vs-exact-sweep", seed);
        g_checks++;
      }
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
inline int run_test_graph_fuzz_rmas_s55_rmas_family(int argc, char **argv) {
  namespace fn = graph_fuzz_detail_ns::fuzz_ns;
  return graph_fuzz_detail_ns::run_fuzz_seat_main(
      argc, argv, "s55_rmas_family",
      [](fn::fuzz_state_t &st) { fn::s55_rmas_family(st); });
}
} // namespace mjz::graph_ns::test_ns

#endif
