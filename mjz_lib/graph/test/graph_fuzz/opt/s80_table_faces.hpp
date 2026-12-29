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

// the s80 round ( the aaf57dd coverage ask ) : the opt family 's
// TABLE faces -- the audit 's remaining algorithmic members : the
// liveness fixpoint + the interference CSR ( vs the ascending-order
// brute + a naive set-pair twin ) , the shape pair ( header preds +
// the canonical loop form ) , the layout pair ( the RPO vs a
// recursive brute + the trace chains vs a naive replay ) , the
// structure pair ( make_branch_face + calculate_sese_structure -- the
// structural + the canonical-reducible faces ) , cfg 's splice plan
// ( vs a naive little-vector replay ) and inv 's
// find_unique_outside_pred . appended , the stream stays put .
#ifndef MJZ_SRC_GRAPH_TEST_graph_fuzz_opt_s80_table_faces_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_fuzz_opt_s80_table_faces_FILE_

#include "../fuzz_common.hpp"
#include "../fuzz_graph_gen.hpp"
#include "../fuzz_state.hpp"

#include "../fuzz_seat_main.hpp"
namespace mjz::graph_ns::test_ns {
namespace graph_fuzz_detail_ns {
namespace fuzz_ns {

using namespace pi_ns;
using namespace mjz::graph_ns;
using namespace mjz::graph_ns::opt_ns;

static void s80_opt_table_faces(fuzz_state_t &st) {
  MJZ_MAYBE_UNUSED auto &rng = st.rng;
  MJZ_MAYBE_UNUSED const uint64_t seed = st.seed;
  MJZ_MAYBE_UNUSED auto &c = st.c;
  MJZ_MAYBE_UNUSED auto &f = st.c.func;
  MJZ_MAYBE_UNUSED const uintlen_t n = st.n;
  MJZ_MAYBE_UNUSED const uintlen_t first_entry = st.first_entry;
  MJZ_MAYBE_UNUSED auto &ref = st.ref;
  MJZ_MAYBE_UNUSED auto &rr = st.rr;
  {
    // ---- s80a : the liveness fixpoint + the interference CSR -----
    {
      const uintlen_t nb = 2 + uintlen_t(rng() % 5);
      const uintlen_t nv = 1 + uintlen_t(rng() % 3);
      uintlen_t n_sites = 0;
      std::vector<std::pair<uintlen_t, uintlen_t>> block_sites(nb);
      std::vector<std::vector<uintlen_t>> succs_rows(nb);
      for (uintlen_t b = 0; b < nb; ++b) {
        const uintlen_t k = rng() % 3;
        for (uintlen_t j = 0; j < k; ++j)
          succs_rows[b].push_back(uintlen_t(rng() % nb));
        const uintlen_t cnt = 1 + uintlen_t(rng() % 3);
        block_sites[b] = {n_sites, n_sites + cnt};
        n_sites += cnt;
      }
      std::vector<std::vector<uintlen_t>> args_of_site(n_sites);
      std::vector<uintlen_t> def_of_site(n_sites, none_v);
      std::vector<char> skip_site(n_sites, 0);
      for (uintlen_t i = 0; i < n_sites; ++i) {
        const uintlen_t k = rng() % 3;
        for (uintlen_t j = 0; j < k; ++j)
          args_of_site[i].push_back(uintlen_t(rng() % (nv + 2))); // junk ok
        if (rng() % 3 == 0)
          def_of_site[i] = uintlen_t(rng() % (nv + 1)); // none_v + junk ok
        if (rng() % 8 == 0)
          skip_site[i] = 1;
      }
      const block_liveness_t liv = calculate_block_liveness<pi_version_v>(
          succs_rows, block_sites, args_of_site, def_of_site, skip_site, nv,
          64);
      // the brute twin : ASCENDING-order rounds to the fixpoint ( the
      // kernel walks descending -- the fixpoint is order-free )
      {
        std::vector<std::vector<char>> in(nb, std::vector<char>(nv, 0));
        std::vector<std::vector<char>> out(nb, std::vector<char>(nv, 0));
        for (int round = 0; round < 128; ++round) {
          bool changed = false;
          for (uintlen_t b = 0; b < nb; ++b) {
            std::vector<char> lo(nv, 0);
            for (const auto &ss : succs_rows[b]) {
              const uintlen_t s = uintlen_t(ss);
              if (s >= nb)
                continue;
              for (uintlen_t v = 0; v < nv; ++v)
                lo[v] = char(lo[v] | in[s][v]);
            }
            std::vector<char> live = lo;
            const uintlen_t begin = block_sites[b].first;
            const uintlen_t end = block_sites[b].second;
            for (uintlen_t i = end; i-- > begin;) {
              if (skip_site[i])
                continue;
              const uintlen_t d = def_of_site[i];
              if (d != none_v && d < nv)
                live[d] = 0;
              for (const auto &vv : args_of_site[i]) {
                const uintlen_t v = uintlen_t(vv);
                if (v < nv)
                  live[v] = 1;
              }
            }
            for (uintlen_t v = 0; v < nv; ++v) {
              if (lo[v] != out[b][v]) {
                out[b][v] = lo[v];
                changed = true;
              }
              if (live[v] != in[b][v]) {
                in[b][v] = live[v];
                changed = true;
              }
            }
          }
          if (!changed)
            break;
        }
        for (uintlen_t b = 0; b < nb; ++b)
          for (uintlen_t v = 0; v < nv; ++v)
            if (liv.live_in[b][v] != in[b][v] ||
                liv.live_out[b][v] != out[b][v])
              fail("liveness-twin", seed);
      }
      // the interference rows : a naive set-pair twin of the contract
      {
        const uintlen_t entry = 0;
        std::vector<uintlen_t> entry_defs{};
        if (nv > 1 && rng() % 2)
          entry_defs.push_back(uintlen_t(rng() % nv));
        const traversal_result_t<pi_version_v> adj =
            calculate_interference_rows<pi_version_v>(
                block_sites, args_of_site, def_of_site, skip_site, liv, nv,
                entry, entry_defs);
        std::set<std::pair<uintlen_t, uintlen_t>> want{};
        auto edge = [&](uintlen_t a, uintlen_t b) noexcept {
          if (a == b || a >= nv || b >= nv)
            return;
          want.insert({a, b});
          want.insert({b, a});
        };
        if (entry < nb) {
          std::vector<char> still(liv.live_in[entry]);
          for (const auto &dd : entry_defs) {
            const uintlen_t d = uintlen_t(dd);
            if (d >= nv)
              continue;
            for (uintlen_t u = 0; u < nv; ++u)
              if (still[u] && u != d)
                edge(d, u);
            still[d] = 0;
          }
          for (uintlen_t ai = 0; ai < entry_defs.size(); ++ai)
            for (uintlen_t bi = ai + 1; bi < entry_defs.size(); ++bi)
              edge(uintlen_t(entry_defs[ai]), uintlen_t(entry_defs[bi]));
        }
        for (uintlen_t b = 0; b < nb; ++b) {
          std::vector<char> live = liv.live_out[b];
          const uintlen_t begin = block_sites[b].first;
          const uintlen_t end = block_sites[b].second;
          for (uintlen_t i = end; i-- > begin;) {
            if (skip_site[i])
              continue;
            const uintlen_t d = def_of_site[i];
            if (d != none_v && d < nv) {
              for (uintlen_t u = 0; u < nv; ++u)
                if (live[u])
                  edge(d, u);
              live[d] = 0;
            }
            for (const auto &vv : args_of_site[i]) {
              const uintlen_t v = uintlen_t(vv);
              if (v < nv)
                live[v] = 1;
            }
          }
        }
        // the CSR discipline : every row ascending + duplicate-free +
        // symmetric + self-loop-free , and exactly the twin 's pairs
        const auto rows = adj.range();
        if (adj.node_count() != nv)
          fail("interference-shape", seed);
        std::set<std::pair<uintlen_t, uintlen_t>> got{};
        for (uintlen_t v = 0; v < nv; ++v) {
          const auto row = rows[v];
          for (uintlen_t k = 0; k + 1 < row.size(); ++k)
            if (uintlen_t(row[intlen_t(k)]) >= uintlen_t(row[intlen_t(k) + 1]))
              fail("interference-sorted", seed);
          for (uintlen_t k = 0; k < row.size(); ++k)
            got.insert({v, uintlen_t(row[intlen_t(k)])});
        }
        if (got != want)
          fail("interference-twin", seed);
      }
    }
    // ---- s80b : the shape pair -----------------------------------
    {
      const uintlen_t nb = 3 + uintlen_t(rng() % 5);
      std::vector<uintlen_t> pred_row{};
      const uintlen_t k = 1 + uintlen_t(rng() % 4);
      for (uintlen_t j = 0; j < k; ++j)
        pred_row.push_back(uintlen_t(rng() % (nb + 2))); // junk ok
      std::vector<char> in_loop(nb, 0);
      for (auto &x : in_loop)
        x = char(rng() % 2);
      const header_preds_t hp = calculate_header_preds(pred_row, in_loop);
      uintlen_t wl = none_v, wo = none_v, nl = 0, no = 0;
      for (const auto &pp : pred_row) {
        const uintlen_t p = uintlen_t(pp);
        if (p < in_loop.size() && in_loop[p]) {
          wl = p;
          ++nl;
        } else {
          wo = p;
          ++no;
        }
      }
      if (hp.latch != wl || hp.pre != wo || hp.n_in != nl || hp.n_out != no)
        fail("header-preds", seed);
      // the canonical loop form : unique in / out + the arm split
      const uintlen_t a0 = uintlen_t(rng() % (nb + 2));
      const uintlen_t a1 = uintlen_t(rng() % (nb + 2));
      const loop_shape_t sh = calculate_loop_shape(pred_row, in_loop, a0, a1);
      loop_shape_t wsh{};
      if (nl == 1 && no == 1) {
        wsh.pre = wo;
        wsh.latch = wl;
        const bool v0 = a0 < nb, v1 = a1 < nb;
        const bool i0 = v0 && in_loop[a0], i1 = v1 && in_loop[a1];
        if (i0 && !i1 && v1) {
          wsh.body = a0;
          wsh.X = a1;
        } else if (i1 && !i0 && v0) {
          wsh.body = a1;
          wsh.X = a0;
        }
        // the arm failure KEEPS the pre / latch , ok stays false
        wsh.ok = (wsh.body != none_v);
      }
      if (sh.pre != wsh.pre || sh.latch != wsh.latch || sh.body != wsh.body ||
          sh.X != wsh.X || sh.ok != wsh.ok)
        fail("loop-shape", seed);
    }
    // ---- s80c : the layout pair ----------------------------------
    {
      const uintlen_t nb = 2 + uintlen_t(rng() % 6);
      const uintlen_t entry = 0;
      std::vector<std::vector<uintlen_t>> succs_rows(nb);
      for (uintlen_t b = 0; b < nb; ++b) {
        const uintlen_t k = rng() % 3;
        for (uintlen_t j = 0; j < k; ++j)
          succs_rows[b].push_back(uintlen_t(rng() % (nb + 1))); // junk ok
      }
      std::vector<char> reach(nb, 0);
      for (auto &x : reach)
        x = char(rng() % 2);
      reach[entry] = 1;
      const auto rpo = calculate_reverse_postorder(succs_rows, reach, entry);
      // the brute twin : the recursive postorder , slot order
      {
        std::vector<uintlen_t> post{};
        std::vector<char> seen(nb, 0);
        auto dfs = [&](auto &&self, uintlen_t b) noexcept -> void {
          seen[b] = 1;
          for (const auto &ss : succs_rows[b]) {
            const uintlen_t s = uintlen_t(ss);
            if (s < nb && reach[s] && !seen[s])
              self(self, s);
          }
          post.push_back(b);
        };
        if (reach[entry] && entry < nb)
          dfs(dfs, entry);
        std::vector<uintlen_t> want(post.rbegin(), post.rend());
        if (rpo != want)
          fail("rpo-twin", seed);
      }
      // the trace chains : the naive replay ( independent structures )
      {
        std::vector<uintlen_t> score(nb, 0);
        for (auto &x : score)
          x = uintlen_t(rng() % 3);
        const trace_layout_t t =
            calculate_trace_layout(succs_rows, reach, score, rpo);
        std::vector<char> placed(nb, 0);
        std::vector<uintlen_t> order{};
        for (const auto &bb : rpo) {
          const uintlen_t b = uintlen_t(bb);
          if (b >= nb || !reach[b] || placed[b])
            continue;
          uintlen_t cur = b;
          for (;;) {
            placed[cur] = 1;
            order.push_back(cur);
            uintlen_t pick = none_v, pick_score = 0;
            for (const auto &ss : succs_rows[cur]) {
              const uintlen_t s = uintlen_t(ss);
              if (s >= nb || !reach[s] || placed[s])
                continue;
              if (pick == none_v || uintlen_t(score[s]) < pick_score) {
                pick = s;
                pick_score = uintlen_t(score[s]);
              }
            }
            if (pick == none_v)
              break;
            cur = pick;
          }
        }
        if (t.order != order)
          fail("trace-order", seed);
        for (uintlen_t b = 0; b < nb; ++b)
          if (!reach[b] && t.next[b] != none_v)
            fail("trace-next-unreach", seed);
        for (uintlen_t k = 0; k + 1 < order.size(); ++k)
          if (t.next[order[k]] != order[k + 1])
            fail("trace-next-chain", seed);
        if (!order.empty() && t.next[order.back()] != none_v)
          fail("trace-next-tail", seed);
      }
    }
    // ---- s80d : the structure pair -------------------------------
    {
      // make_branch_face : the first two distinct valid targets
      const uintlen_t nb = 2 + uintlen_t(rng() % 5);
      std::vector<uintlen_t> row{};
      const uintlen_t k = rng() % 5;
      for (uintlen_t j = 0; j < k; ++j)
        row.push_back(uintlen_t(rng() % (nb + 3))); // junk ok
      const branch_face_t face = make_branch_face(row, nb);
      branch_face_t want{};
      for (const auto &slot : row) {
        const uintlen_t v = uintlen_t(slot);
        if (v >= nb)
          continue;
        if (!want.n_valid) {
          want.arm0 = v;
          want.n_valid = 1;
          continue;
        }
        if (v == want.arm0)
          continue;
        want.arm1 = v;
        want.n_valid = 2;
        break;
      }
      if (face.arm0 != want.arm0 || face.arm1 != want.arm1 ||
          face.n_valid != want.n_valid)
        fail("branch-face", seed);
    }
    {
      // calculate_sese_structure : the structural faces + the
      // canonical reducible graph 's empty goto list + the tables vs
      // the dom.hpp reference
      std::vector<std::vector<uintlen_t>> rows{};
      if (rng() % 2) {
        // the canonical reducible family : a guarded while + a
        // diamond ( no goto territory at all )
        rows = {
            {1},    // 0 entry -> guard
            {2, 4}, // 1 guard : body / exit
            {3},    // 2 body -> latch
            {1},    // 3 latch -> guard ( the back edge )
            {5, 6}, // 4 exit -> the diamond arms
            {7},    // 5 arm a -> merge
            {7},    // 6 arm b -> merge
            {},     // 7 merge : exit
        };
      } else {
        const uintlen_t nrb = 2 + uintlen_t(rng() % 5);
        rows.assign(nrb, {});
        for (uintlen_t b = 0; b < nrb; ++b) {
          const uintlen_t k = rng() % 3;
          for (uintlen_t j = 0; j < k; ++j)
            rows[b].push_back(uintlen_t(rng() % nrb));
        }
      }
      const auto g = make_basic_forest<pi_version_v>(rows);
      const sese_structure_t<pi_version_v> sese =
          calculate_sese_structure<pi_version_v>(g, 0);
      // the removed list : ascending + distinct + valid input ids
      for (uintlen_t k = 0; k < sese.removed_edges.size(); ++k) {
        if (sese.removed_edges[k] >= g.edge_count())
          fail("sese-removed-id", seed);
        if (k && sese.removed_edges[k] <= sese.removed_edges[k - 1])
          fail("sese-removed-sorted", seed);
        if (sese.removed_is_irreducible[k] > 1)
          fail("sese-removed-reason", seed);
      }
      // the cleaned graph : the input minus exactly the removed set
      {
        std::set<uintlen_t> rm(sese.removed_edges.begin(),
                               sese.removed_edges.end());
        if (sese.cleaned.node_count() != g.node_count())
          fail("sese-nodes", seed);
        const uintlen_t nc = g.node_count();
        for (uintlen_t b = 0; b < nc; ++b) {
          const uintlen_t begin_b = uintlen_t(g.nodes_index[b]);
          const uintlen_t end_b = (b + 1 < nc) ? uintlen_t(g.nodes_index[b + 1])
                                               : uintlen_t(g.edge_count());
          std::multiset<uintlen_t> want_row{}, got_row{};
          for (uintlen_t flat = begin_b; flat < end_b; ++flat)
            if (!rm.count(flat))
              want_row.insert(g.get_edge_to(flat));
          const auto out_rows = sese.cleaned.range();
          for (const auto &t : out_rows[b])
            got_row.insert(uintlen_t(t));
          if (got_row != want_row)
            fail("sese-cleaned", seed);
        }
      }
      // the canonical family : NO removed edge at all ( fully
      // structured ) + the pdom table matches the dom.hpp reference
      if (rows.size() == 8) {
        if (!sese.removed_edges.empty())
          fail("sese-reducible-gotos", seed);
        const auto preds = g.make_inv(g.node_count());
        const std::vector<uintlen_t> pd =
            calculate_post_dominators_from_exit<pi_version_v>(uintlen_t(7), g,
                                                              preds);
        for (uintlen_t b = 0; b < g.node_count(); ++b)
          if (sese.pdom[b] != pd[b])
            fail("sese-pdom", seed);
      }
    }
    // ---- s80e : cfg 's splice plan --------------------------------
    {
      const uintlen_t nb = 2 + uintlen_t(rng() % 6);
      const uintlen_t entry = 0;
      std::vector<std::vector<uintlen_t>> succs_rows(nb);
      for (uintlen_t b = 0; b < nb; ++b) {
        const uintlen_t k = rng() % 3;
        for (uintlen_t j = 0; j < k; ++j)
          succs_rows[b].push_back(uintlen_t(rng() % nb));
      }
      // the preds the canon way ( the CSR twin )
      const auto succs = make_basic_forest<pi_version_v>(succs_rows);
      const auto preds = succs.make_inv(nb);
      std::vector<char> has_phi(nb, 0);
      for (auto &x : has_phi)
        x = char(rng() % 3 == 0);
      const splice_plan_t plan =
          calculate_splice_plan<pi_version_v>(succs, preds, entry, has_phi);
      // the naive replay : per-node little vectors , the same rules
      std::vector<std::vector<uintlen_t>> pr(nb);
      for (uintlen_t b = 0; b < nb; ++b)
        for (const auto &ss : succs_rows[b])
          pr[uintlen_t(ss)].push_back(b);
      std::vector<uintlen_t> w_abs(nb, none_v), w_merg(nb, none_v);
      for (uintlen_t b = 0; b < nb; ++b) {
        if (w_abs[b] != none_v || w_merg[b] != none_v)
          continue;
        if (succs_rows[b].size() != 1)
          continue;
        const uintlen_t s = succs_rows[b][0];
        if (s == b || s == entry || s >= nb)
          continue;
        if (w_abs[s] != none_v || w_merg[s] != none_v)
          continue;
        if (pr[s].size() != 1 || pr[s][0] != b)
          continue;
        if (has_phi[s])
          continue;
        w_abs[s] = b;
        w_merg[b] = s;
        for (const auto &tt : succs_rows[s]) {
          const uintlen_t t = uintlen_t(tt);
          if (t >= nb)
            continue;
          for (auto &x : pr[t])
            if (x == s)
              x = b;
        }
      }
      if (plan.absorbed_of != w_abs || plan.merges_of != w_merg)
        fail("splice-plan", seed);
    }
    // ---- s80f : inv 's find_unique_outside_pred ------------------
    {
      const uintlen_t nb = 2 + uintlen_t(rng() % 5);
      std::vector<uintlen_t> preds_of_header{};
      const uintlen_t k = rng() % 4;
      for (uintlen_t j = 0; j < k; ++j)
        preds_of_header.push_back(uintlen_t(rng() % nb));
      std::vector<char> in_loop(nb, 0);
      for (auto &x : in_loop)
        x = char(rng() % 2);
      const auto got = find_unique_outside_pred(preds_of_header, in_loop);
      uintlen_t wpre = none_v, wout = 0;
      for (const auto &pp : preds_of_header)
        if (!in_loop[uintlen_t(pp)]) {
          wpre = uintlen_t(pp);
          ++wout;
        }
      if (got.first != wpre || got.second != wout)
        fail("outside-pred", seed);
    }
    g_checks++;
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
inline int run_test_graph_fuzz_opt_s80_table_faces(int argc, char **argv) {
  namespace fn = graph_fuzz_detail_ns::fuzz_ns;
  return graph_fuzz_detail_ns::run_fuzz_seat_main(
      argc, argv, "s80_table_faces",
      [](fn::fuzz_state_t &st) { fn::s80_opt_table_faces(st); });
}
} // namespace mjz::graph_ns::test_ns

#endif
