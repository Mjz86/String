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

// s109_dominator_faces_family.hpp -- THE OTHER FACES ROUND ( the s109
// worklist batch ) : the dominator faces the s1 / s105 rounds do not draw
// this way -- the ror core ( calculate_dominators_from_entry_and_ranges )
// + the two from_entry CSR overloads + the post from_exit face + the
// from_entries / from_exits pair with calculate_dominators_from_entries_impl
// driven DIRECT ( a public free function despite the name ) + the
// deprecated sorted-sccs face , every one against the campaign 's oracle (
// st.ref for the multi-entry board , fresh ref_dominators_t instances for
// the single-entry / single-exit / drawn-exits boards -- my own transposed
// rows for the post side ) :
// ( s109a ) the ror core -- the clean draw + the append face ( the
//   ret_offset contract ) + the garbage rows ( the >= total skip rule owns
//   the junk on BOTH sides ) + the empty board ( the early return , the
//   ret untouched ) ;
// ( s109b ) the CSR from_entry pair -- the void append face + the value
//   face , both against the fresh single-entry oracle , plus the
//   cross-face tie ( the value face == the ror core 's idoms ) ;
// ( s109c ) the post from_exit face vs the REVERSED-graph oracle ( my own
//   transpose , the drawn exit the single entry of the reversed board ) ;
// ( s109d ) the multi-entry pair ( from_entries + the impl direct ) vs
//   st.ref -- the SAME oracle instance the s1 round fills -- + the
//   singleton board vs the fresh single-entry oracle + the empty-entries
//   draw ( the oracle 's own empty board agrees : every idom -1 ) ;
// ( s109e ) the from_exits face over the drawn exits ( the empty-exits
//   draw included ) vs the reversed-graph oracle + the single-exit tie
//   with the from_exit face ;
// ( s109f ) the pred family on the SINGLETON boards ( one entry / one
//   exit -- the draw s105 does not make , its board is the full entries )
//   through all three overloads each : the singleton board MUST equal the
//   single-entry oracle AND the from_entry / from_exit results ( the
//   cross-family tie ) ;
// ( s109g ) the deprecated sorted-sccs face -- my OWN scc partition ( the
//   closure , no lib code ) + my OWN condensation sort ( sinks first :
//   every inter-scc edge a->b wants b 's row earlier , the pred-side rows
//   processed first ) + the entry-dfs preorder within the rows ( a
//   same-scc dominator is a dfs-tree ancestor , discovered earlier )
//   checked against the single-entry oracle ; the trivially-sorted
//   singleton rows over a local DAG board ; the empty condensation (
//   only the entry owns a dom , the rest stay -1 ) .
#ifndef MJZ_SRC_GRAPH_TEST_graph_fuzz_dom_s109_dominator_faces_family_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_fuzz_dom_s109_dominator_faces_family_FILE_

#include "../../../dom_dominators.hpp"
#include "../fuzz_common.hpp"
#include "../fuzz_graph_gen.hpp"
#include "../fuzz_oracles.hpp"
#include "../fuzz_state.hpp"

#include "../dom/s01_dominators_from_entries.hpp"
#include "../fuzz_seat_main.hpp"
namespace mjz::graph_ns::test_ns {
namespace graph_fuzz_detail_ns {
namespace fuzz_ns {

using namespace pi_ns;
using namespace mjz::graph_ns;

static void s109_dominator_faces_family(fuzz_state_t &st) {
  MJZ_MAYBE_UNUSED auto &rng = st.rng;
  MJZ_MAYBE_UNUSED const uint64_t seed = st.seed;
  MJZ_MAYBE_UNUSED auto &c = st.c;
  MJZ_MAYBE_UNUSED auto &f = st.c.func;
  MJZ_MAYBE_UNUSED const uintlen_t n = st.n;
  MJZ_MAYBE_UNUSED auto &ref = st.ref;
  std::printf("  [s109]\n");

  // the want mapping ( the s105 ruling ) : the virtual root maps to the
  // node itself , the unreached stay -1
  const auto want_of = [](const ref_dominators_t &r,
                          uintlen_t b) noexcept -> uintlen_t {
    if (r.idom[size_t(b)] == uintlen_t(-1))
      return uintlen_t(-1);
    return (r.idom[size_t(b)] == r.root) ? b : r.idom[size_t(b)];
  };

  // my own transposed rows ( the reversed-graph board , junk-free )
  std::vector<std::vector<uintlen_t>> pred_rows(n);
  for (uintlen_t u = 0; u < n; ++u)
    for (uintlen_t v : c.raw_succs[size_t(u)])
      if (v < n)
        pred_rows[size_t(v)].push_back(u);
  auto preds_f = f.succs_f.make_inv(n); // the CSR pred forest

  // the drawn boards : one entry , one exit , the exits list
  const uintlen_t entry = uintlen_t(g_div.mod(rng(), n, seed));
  const uintlen_t pex = uintlen_t(g_div.mod(rng(), n, seed));
  std::vector<uintlen_t> exits{};
  {
    const uintlen_t exit_count = uintlen_t(1 + g_div.mod(rng(), 3, seed));
    for (uintlen_t i = 0; i < exit_count; ++i)
      exits.push_back(uintlen_t(g_div.mod(rng(), n, seed)));
    if (g_div.mod(rng(), 4, seed) == 0)
      exits.clear(); // the empty-exits draw
  }

  // the fresh oracles ( the single-entry / single-exit / drawn-exits
  // boards -- the reversed side over my own transposed rows )
  const ref_dominators_t single_ref(c.raw_succs, std::vector<uintlen_t>{entry});
  const ref_dominators_t post_single_ref(pred_rows,
                                         std::vector<uintlen_t>{pex});
  const ref_dominators_t post_ref(pred_rows, exits);

  std::vector<uintlen_t> clean_ror{};
  std::vector<uintlen_t> single_idoms{};
  std::vector<uintlen_t> post_exit_idoms{};

  // ( s109a ) the ror core : the clean draw + the append face + the
  // garbage rows + the empty board
  {
    std::vector<uintlen_t> idr{};
    calculate_dominators_from_entry_and_ranges<pi_version_v>(
        idr, entry, c.raw_succs, pred_rows);
    for (uintlen_t b = 0; b < n; ++b) {
      if (idr[size_t(b)] != want_of(single_ref, b))
        fail("ror-clean", seed);
      g_checks++;
    }
    clean_ror = idr;
  }
  {
    // the append face : the pre-filled ret keeps its prefix , the idoms
    // land after the offset
    std::vector<uintlen_t> pre{uintlen_t(0x5c1), uintlen_t(0x5c2),
                               uintlen_t(0x5c3)};
    calculate_dominators_from_entry_and_ranges<pi_version_v>(
        pre, entry, c.raw_succs, pred_rows);
    if (pre.size() != size_t(3 + n))
      fail("ror-append-size", seed);
    if (pre[0] != 0x5c1 || pre[1] != 0x5c2 || pre[2] != 0x5c3)
      fail("ror-append-prefix", seed);
    g_checks += 2;
    for (uintlen_t b = 0; b < n; ++b) {
      if (pre[size_t(3 + b)] != clean_ror[size_t(b)])
        fail("ror-append-tail", seed);
      g_checks++;
    }
  }
  {
    // the garbage rows : junk on BOTH sides , the idoms identical to the
    // clean draw 's ( the >= total_node_count skip rule owns the junk )
    std::vector<std::vector<uintlen_t>> junk_succs = c.raw_succs;
    std::vector<std::vector<uintlen_t>> junk_preds = pred_rows;
    for (uintlen_t b = 0; b < n; ++b) {
      if (g_div.mod(rng(), 3, seed) != 0)
        continue;
      junk_succs[size_t(b)].push_back(uintlen_t(-1));
      junk_succs[size_t(b)].push_back(n + 1);
      junk_preds[size_t(b)].push_back(n + 2);
      junk_preds[size_t(b)].push_back(uintlen_t(1)
                                      << (sizeof(uintlen_t) * 8 - 1));
    }
    std::vector<uintlen_t> junk_ror{};
    calculate_dominators_from_entry_and_ranges<pi_version_v>(
        junk_ror, entry, junk_succs, junk_preds);
    for (uintlen_t b = 0; b < n; ++b) {
      if (junk_ror[size_t(b)] != clean_ror[size_t(b)])
        fail("ror-garbage", seed);
      g_checks++;
    }
  }
  {
    // the empty board : the early return , the ret untouched
    std::vector<std::vector<uintlen_t>> no_rows{};
    std::vector<uintlen_t> keep{uintlen_t(0x1f), uintlen_t(0x2f)};
    calculate_dominators_from_entry_and_ranges<pi_version_v>(keep, entry,
                                                             no_rows, no_rows);
    if (keep.size() != size_t(2))
      fail("ror-empty-size", seed);
    if (keep[0] != 0x1f || keep[1] != 0x2f)
      fail("ror-empty-prefix", seed);
    g_checks += 2;
  }

  // ( s109b ) the CSR from_entry pair : the value face + the void append
  // face + the cross-face tie with the ror core
  {
    single_idoms = calculate_dominators_from_entry<pi_version_v>(
        entry, f.succs_f, preds_f);
    if (single_idoms.size() != size_t(n))
      fail("csr-value-size", seed);
    g_checks++;
    for (uintlen_t b = 0; b < n; ++b) {
      if (single_idoms[size_t(b)] != want_of(single_ref, b))
        fail("csr-value", seed);
      if (single_idoms[size_t(b)] != clean_ror[size_t(b)])
        fail("csr-vs-ror", seed);
      g_checks += 2;
    }
    std::vector<uintlen_t> pre2{uintlen_t(0x7a), uintlen_t(0x7b),
                                uintlen_t(0x7c)};
    calculate_dominators_from_entry<pi_version_v>(pre2, entry, f.succs_f,
                                                  preds_f);
    if (pre2.size() != size_t(3 + n))
      fail("csr-append-size", seed);
    if (pre2[0] != 0x7a || pre2[1] != 0x7b || pre2[2] != 0x7c)
      fail("csr-append-prefix", seed);
    g_checks += 2;
    for (uintlen_t b = 0; b < n; ++b) {
      if (pre2[size_t(3 + b)] != single_idoms[size_t(b)])
        fail("csr-append-tail", seed);
      g_checks++;
    }
  }

  // ( s109c ) the post from_exit face : the dominators of the reversed
  // graph from the drawn exit
  {
    post_exit_idoms = calculate_post_dominators_from_exit<pi_version_v>(
        pex, f.succs_f, preds_f);
    if (post_exit_idoms.size() != size_t(n))
      fail("post-exit-size", seed);
    g_checks++;
    for (uintlen_t b = 0; b < n; ++b) {
      if (post_exit_idoms[size_t(b)] != want_of(post_single_ref, b))
        fail("post-exit", seed);
      g_checks++;
    }
  }

  // ( s109d ) the multi-entry pair : from_entries + the impl driven
  // direct , the multi board vs st.ref , the singleton vs the fresh
  // oracle , the empty-entries draw
  {
    const auto multi_e =
        calculate_dominators_from_entries<pi_version_v>(c.entries, f.succs_f);
    const auto multi_i = calculate_dominators_from_entries_impl<pi_version_v>(
        c.entries, make_basic_forest<pi_version_v>(c.raw_succs));
    const auto solo_e = calculate_dominators_from_entries<pi_version_v>(
        std::vector<uintlen_t>{entry}, f.succs_f);
    const auto solo_i = calculate_dominators_from_entries_impl<pi_version_v>(
        std::vector<uintlen_t>{entry},
        make_basic_forest<pi_version_v>(c.raw_succs));
    const auto empty_e = calculate_dominators_from_entries<pi_version_v>(
        std::vector<uintlen_t>{}, f.succs_f);
    const auto empty_i = calculate_dominators_from_entries_impl<pi_version_v>(
        std::vector<uintlen_t>{}, make_basic_forest<pi_version_v>(c.raw_succs));
    const ref_dominators_t empty_ref(c.raw_succs, std::vector<uintlen_t>{});
    for (uintlen_t b = 0; b < n; ++b) {
      if (multi_e[size_t(b)] != want_of(ref, b))
        fail("from-entries-multi", seed);
      if (multi_i[size_t(b)] != want_of(ref, b))
        fail("impl-multi", seed);
      if (solo_e[size_t(b)] != want_of(single_ref, b))
        fail("from-entries-solo", seed);
      if (solo_i[size_t(b)] != want_of(single_ref, b))
        fail("impl-solo", seed);
      if (empty_e[size_t(b)] != want_of(empty_ref, b))
        fail("from-entries-empty", seed);
      if (empty_i[size_t(b)] != want_of(empty_ref, b))
        fail("impl-empty", seed);
      g_checks += 6;
    }
  }

  // ( s109e ) the from_exits face : the drawn exits vs the reversed-graph
  // oracle + the single-exit tie with the from_exit face
  {
    const auto many_x =
        calculate_post_dominators_from_exits<pi_version_v>(exits, f.succs_f);
    for (uintlen_t b = 0; b < n; ++b) {
      if (many_x[size_t(b)] != want_of(post_ref, b))
        fail("post-exits-many", seed);
      g_checks++;
    }
    const auto solo_x = calculate_post_dominators_from_exits<pi_version_v>(
        std::vector<uintlen_t>{pex}, f.succs_f);
    for (uintlen_t b = 0; b < n; ++b) {
      if (solo_x[size_t(b)] != want_of(post_single_ref, b))
        fail("post-exits-solo", seed);
      if (solo_x[size_t(b)] != post_exit_idoms[size_t(b)])
        fail("post-exits-vs-exit", seed);
      g_checks += 2;
    }
  }

  // ( s109f ) the pred family on the SINGLETON boards : one entry / one
  // exit through all three overloads each , the singleton board tied to
  // the single-entry oracle AND to the from_entry / from_exit results
  {
    auto is_only_entry = [entry](uintlen_t b) noexcept { return b == entry; };
    std::vector<uintlen_t> sp{}; // the ror void face
    calculate_dominators_from_entries_pred<pi_version_v>(
        sp, is_only_entry, c.raw_succs, pred_rows);
    std::vector<uintlen_t> sc{}; // the CSR void face
    calculate_dominators_from_entries_pred<pi_version_v>(sc, is_only_entry,
                                                         f.succs_f, preds_f);
    const auto sv = calculate_dominators_from_entries_pred<pi_version_v>(
        is_only_entry, f.succs_f, preds_f); // the value face
    auto is_only_exit = [pex](uintlen_t b) noexcept { return b == pex; };
    std::vector<uintlen_t> xp{}; // the ror void face
    calculate_post_dominators_from_exits_pred<pi_version_v>(
        xp, is_only_exit, c.raw_succs, pred_rows);
    std::vector<uintlen_t> xc{}; // the CSR void face
    calculate_post_dominators_from_exits_pred<pi_version_v>(xc, is_only_exit,
                                                            f.succs_f, preds_f);
    const auto xv = calculate_post_dominators_from_exits_pred<pi_version_v>(
        is_only_exit, f.succs_f, preds_f); // the value face
    for (uintlen_t b = 0; b < n; ++b) {
      if (sp[size_t(b)] != want_of(single_ref, b))
        fail("pred-solo-ror", seed);
      if (sc[size_t(b)] != want_of(single_ref, b))
        fail("pred-solo-csr", seed);
      if (sv[size_t(b)] != want_of(single_ref, b))
        fail("pred-solo-value", seed);
      if (sp[size_t(b)] != single_idoms[size_t(b)])
        fail("pred-solo-vs-entry", seed);
      if (xp[size_t(b)] != want_of(post_single_ref, b))
        fail("post-pred-solo-ror", seed);
      if (xc[size_t(b)] != want_of(post_single_ref, b))
        fail("post-pred-solo-csr", seed);
      if (xv[size_t(b)] != want_of(post_single_ref, b))
        fail("post-pred-solo-value", seed);
      if (xp[size_t(b)] != post_exit_idoms[size_t(b)])
        fail("post-pred-solo-vs-exit", seed);
      g_checks += 8;
    }
  }

  // ( s109g ) the deprecated sorted-sccs face -- the local silencing of
  // the deprecation warning , the face itself still live
#if defined(__GNUC__) || defined(__clang__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wdeprecated-declarations"
#endif
#if defined(_MSC_VER)
#pragma warning(push)
#pragma warning(disable : 4996)
#endif
  {
    // my own scc partition + condensation sort + preorder rows
    std::vector<std::vector<uintlen_t>> scc_rows{};
    {
      // the closure ( u ~ v iff mutual reach , no lib code )
      std::vector<std::vector<uint8_t>> reach(n, std::vector<uint8_t>(n, 0));
      for (uintlen_t s = 0; s < n; ++s) {
        reach[size_t(s)][size_t(s)] = 1;
        std::vector<uintlen_t> stack{s};
        while (!stack.empty()) {
          const uintlen_t u = stack.back();
          stack.pop_back();
          for (uintlen_t v : c.raw_succs[size_t(u)]) {
            if (v >= n || reach[size_t(s)][size_t(v)])
              continue;
            reach[size_t(s)][size_t(v)] = 1;
            stack.push_back(v);
          }
        }
      }
      std::vector<uintlen_t> scc_of(n, (uintlen_t)(-1));
      uintlen_t scc_count{};
      for (uintlen_t u = 0; u < n; ++u) {
        if (scc_of[size_t(u)] != uintlen_t(-1))
          continue;
        scc_of[size_t(u)] = scc_count;
        for (uintlen_t v = u + 1; v < n; ++v)
          if (scc_of[size_t(v)] == uintlen_t(-1) &&
              reach[size_t(u)][size_t(v)] && reach[size_t(v)][size_t(u)])
            scc_of[size_t(v)] = scc_count;
        ++scc_count;
      }
      // the condensation sort : sinks first ( every inter-scc edge a->b
      // wants b 's row earlier -- the pred-side rows processed first )
      std::vector<std::vector<uint8_t>> cond =
          std::vector<std::vector<uint8_t>>(
              (size_t)(scc_count),
              std::vector<uint8_t>((size_t)(scc_count), 0));
      for (uintlen_t u = 0; u < n; ++u)
        for (uintlen_t v : c.raw_succs[size_t(u)])
          if (v < n && scc_of[size_t(u)] != scc_of[size_t(v)])
            cond[size_t(scc_of[size_t(u)])][size_t(scc_of[size_t(v)])] = 1;
      std::vector<uintlen_t> scc_order{};
      std::vector<uint8_t> placed =
          std::vector<uint8_t>((size_t)(scc_count), 0);
      for (uintlen_t round = 0; round < scc_count; ++round) {
        for (uintlen_t a = 0; a < scc_count; ++a) {
          if (placed[size_t(a)])
            continue;
          bool ready = true;
          for (uintlen_t b = 0; b < scc_count; ++b)
            if (cond[size_t(a)][size_t(b)] && !placed[size_t(b)]) {
              ready = false;
              break;
            }
          if (!ready)
            continue;
          placed[size_t(a)] = 1;
          scc_order.push_back(a);
          break;
        }
      }
      // the entry-dfs preorder ( the within-row order : a same-scc
      // dominator is a dfs-tree ancestor , discovered earlier )
      std::vector<uintlen_t> disc(n, (uintlen_t)(-1));
      {
        uintlen_t disc_timer{};
        std::vector<std::pair<uintlen_t, uintlen_t>> frames{};
        std::vector<uint8_t> seen(n, 0);
        const auto dfs = [&](uintlen_t root) noexcept {
          if (seen[size_t(root)])
            return;
          seen[size_t(root)] = 1;
          disc[size_t(root)] = disc_timer++;
          frames.emplace_back(root, uintlen_t(0));
          while (!frames.empty()) {
            auto &[u, i] = frames.back();
            if (size_t(i) < c.raw_succs[size_t(u)].size()) {
              const uintlen_t v = c.raw_succs[size_t(u)][size_t(i++)];
              if (v < n && !seen[size_t(v)]) {
                seen[size_t(v)] = 1;
                disc[size_t(v)] = disc_timer++;
                frames.emplace_back(v, uintlen_t(0));
              }
              continue;
            }
            frames.pop_back();
          }
        };
        dfs(entry);
        for (uintlen_t r = 0; r < n; ++r)
          dfs(r);
      }
      // the rows : the comps in the sorted order , the members by the
      // dfs preorder
      std::vector<std::vector<uintlen_t>> members{size_t(scc_count)};
      for (uintlen_t u = 0; u < n; ++u)
        members[size_t(scc_of[size_t(u)])].push_back(u);
      for (uintlen_t a : scc_order) {
        auto &row = members[size_t(a)];
        std::sort(row.begin(), row.end(), [&](uintlen_t x, uintlen_t y) {
          return disc[size_t(x)] < disc[size_t(y)];
        });
        scc_rows.push_back(row);
      }
    }
    const auto scc_idoms =
        calculate_dominators_given_sorted_sccs_from_entry<pi_version_v>(
            entry, make_basic_forest<pi_version_v>(scc_rows), preds_f);
    for (uintlen_t b = 0; b < n; ++b) {
      if (scc_idoms[size_t(b)] != want_of(single_ref, b))
        fail("scc-sorted", seed);
      g_checks++;
    }

    // the trivially-sorted singleton rows over a local DAG board ( the
    // edges only u -> v with u < v , the rows descending : every edge
    // wants the target 's row earlier )
    {
      const uintlen_t dn = uintlen_t(2 + g_div.mod(rng(), 5, seed));
      std::vector<std::vector<uintlen_t>> dag(dn);
      for (uintlen_t u = 0; u + 1 < dn; ++u) {
        const uintlen_t outs = uintlen_t(g_div.mod(rng(), 3, seed));
        for (uintlen_t k = 0; k < outs; ++k)
          dag[size_t(u)].push_back(
              uintlen_t(1 + u + g_div.mod(rng(), dn - 1 - u, seed)));
      }
      std::vector<std::vector<uintlen_t>> trivial_rows{};
      for (uintlen_t v = dn; v-- > 0;)
        trivial_rows.push_back(std::vector<uintlen_t>{v});
      const auto dag_forest = make_basic_forest<pi_version_v>(dag);
      const auto dag_preds = dag_forest.make_inv();
      const ref_dominators_t dag_ref(dag, std::vector<uintlen_t>{0});
      const auto trivial_idoms =
          calculate_dominators_given_sorted_sccs_from_entry<pi_version_v>(
              uintlen_t(0), make_basic_forest<pi_version_v>(trivial_rows),
              dag_preds);
      for (uintlen_t b = 0; b < dn; ++b) {
        if (trivial_idoms[size_t(b)] != want_of(dag_ref, b))
          fail("scc-trivial", seed);
        g_checks++;
      }
    }

    // the empty condensation : no row at all , only the entry owns a
    // dom , the rest stay -1 , no crash
    {
      std::vector<std::vector<uintlen_t>> no_sccs{};
      const auto empty_idoms =
          calculate_dominators_given_sorted_sccs_from_entry<pi_version_v>(
              entry, make_basic_forest<pi_version_v>(no_sccs), preds_f);
      for (uintlen_t b = 0; b < n; ++b) {
        const uintlen_t want = (b == entry) ? entry : uintlen_t(-1);
        if (empty_idoms[size_t(b)] != want)
          fail("scc-empty", seed);
        g_checks++;
      }
    }
  }
#if defined(__GNUC__) || defined(__clang__)
#pragma GCC diagnostic pop
#endif
#if defined(_MSC_VER)
#pragma warning(pop)
#endif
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
inline int run_test_graph_fuzz_dom_s109_dominator_faces_family(int argc,
                                                               char **argv) {
  namespace fn = graph_fuzz_detail_ns::fuzz_ns;
  return graph_fuzz_detail_ns::run_fuzz_seat_main(
      argc, argv, "s109_dominator_faces_family", [](fn::fuzz_state_t &st) {
        fn::s01_dominators_from_entries(st); // the s1 round 's filler : st.ref
        fn::s109_dominator_faces_family(st);
      });
}
} // namespace mjz::graph_ns::test_ns

#endif
