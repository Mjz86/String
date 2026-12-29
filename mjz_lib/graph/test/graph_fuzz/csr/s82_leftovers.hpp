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

// the s82 round ( the aaf57dd coverage ask ) : the audit 's leftover
// faces -- ssa.hpp 's pred-block transpose family + the phis-of-block
// inverse + the trivial-phi pick + the edge-class grouped forest ,
// ssa_opt 's unreachable / dead block elimination , scc.hpp 's
// with-order thin faces , sequence.hpp 's node_to_scc_map + the topo
// sequenced components , search.hpp 's structured-edge classifier (
// the given-both face ) , bijective.hpp 's original_order_transform
// and base.hpp 's word-call-stack machine ( the sized / abs / object
// family ) . appended , the stream stays put .
#ifndef MJZ_SRC_GRAPH_TEST_graph_fuzz_csr_s82_leftovers_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_fuzz_csr_s82_leftovers_FILE_

#include "../fuzz_common.hpp"
#include "../fuzz_graph_gen.hpp"
#include "../fuzz_state.hpp"

#include "../fuzz_seat_main.hpp"
namespace mjz::graph_ns::test_ns {
namespace graph_fuzz_detail_ns {
namespace fuzz_ns {

using namespace pi_ns;
using namespace mjz::graph_ns;

static void s82_leftovers(fuzz_state_t &st) {
  MJZ_MAYBE_UNUSED auto &rng = st.rng;
  MJZ_MAYBE_UNUSED const uint64_t seed = st.seed;
  MJZ_MAYBE_UNUSED auto &c = st.c;
  MJZ_MAYBE_UNUSED auto &f = st.c.func;
  MJZ_MAYBE_UNUSED const uintlen_t n = st.n;
  MJZ_MAYBE_UNUSED const uintlen_t first_entry = st.first_entry;
  MJZ_MAYBE_UNUSED auto &ref = st.ref;
  MJZ_MAYBE_UNUSED auto &rr = st.rr;
  {
    // ---- s82a : the ssa transpose family --------------------------
    {
      const uintlen_t nsrc = 3 + uintlen_t(rng() % 4);
      const uintlen_t nvar = 2 + uintlen_t(rng() % 3);
      struct event_t {
        uintlen_t source, var;
        bool rd, wr;
      };
      std::vector<std::vector<event_t>> events(nsrc);
      for (uintlen_t s = 0; s < nsrc; ++s) {
        const uintlen_t k = rng() % 4;
        for (uintlen_t j = 0; j < k; ++j)
          events[s].push_back({uintlen_t(rng() % nsrc), uintlen_t(rng() % nvar),
                               bool(rng() % 2), bool(rng() % 2)});
      }
      // the brute transpose per predicate
      auto transpose = [&](auto pred) noexcept {
        std::vector<std::vector<uintlen_t>> rows(nvar);
        for (uintlen_t s = 0; s < nsrc; ++s)
          for (const auto &e : events[s])
            if (pred(e.rd, e.wr))
              rows[e.var].push_back(s);
        return make_basic_forest<pi_version_v>(rows);
      };
      const auto got_r =
          calculate_read_blocks_of_var<pi_version_v>(nvar, events);
      const auto want_r = transpose([](bool r, bool) noexcept { return r; });
      if (got_r.nodes_index != want_r.nodes_index ||
          got_r.edges != want_r.edges)
        fail("ssa-read-blocks", seed);
      const auto got_w =
          calculate_write_blocks_of_var<pi_version_v>(nvar, events);
      const auto want_w = transpose([](bool, bool w) noexcept { return w; });
      if (got_w.nodes_index != want_w.nodes_index ||
          got_w.edges != want_w.edges)
        fail("ssa-write-blocks", seed);
      const auto got_rw =
          calculate_read_and_write_blocks_of_var<pi_version_v>(nvar, events);
      const auto want_rw =
          transpose([](bool r, bool w) noexcept { return r && w; });
      if (got_rw.nodes_index != want_rw.nodes_index ||
          got_rw.edges != want_rw.edges)
        fail("ssa-rw-blocks", seed);
      // the phis-of-block inverse : the transpose OF the blocks-of-phis
      {
        // a random DF forest + write rows ( the blocks-of-phis inputs )
        std::vector<std::vector<uintlen_t>> df_rows(nsrc);
        for (uintlen_t b = 0; b < nsrc; ++b) {
          const uintlen_t k = rng() % 3;
          for (uintlen_t j = 0; j < k; ++j)
            df_rows[b].push_back(uintlen_t(rng() % nsrc));
        }
        std::vector<std::vector<uintlen_t>> wrows(nvar);
        for (uintlen_t v = 0; v < nvar; ++v) {
          const uintlen_t k = 1 + uintlen_t(rng() % 2);
          for (uintlen_t j = 0; j < k; ++j)
            wrows[v].push_back(uintlen_t(rng() % nsrc));
        }
        const auto df = make_basic_forest<pi_version_v>(df_rows);
        const auto wb = make_basic_forest<pi_version_v>(wrows);
        const auto got = calculate_phis_of_block<pi_version_v>(
            df, wb, make_edgeless_view_of<pi_version_v>(wb));
        const auto bop = calculate_blocks_of_phis<pi_version_v>(
            df, wb, make_edgeless_view_of<pi_version_v>(wb));
        const auto want = bop.make_inv(df.node_count());
        if (got.nodes_index != want.nodes_index || got.edges != want.edges)
          fail("ssa-phis-of-block", seed);
      }
      // the trivial phi pick
      for (int trial = 0; trial < 12; ++trial) {
        std::vector<uintlen_t> args{};
        const uintlen_t k = rng() % 4;
        const uintlen_t dst = uintlen_t(rng() % 4);
        for (uintlen_t j = 0; j < k; ++j) {
          const uintlen_t pick = rng() % 5;
          args.push_back(pick == 4 ? uintlen_t(-1) : pick);
        }
        const uintlen_t got =
            calculate_trivial_phi_picked<pi_version_v>(args, dst);
        uintlen_t want = uintlen_t(-1);
        for (uintlen_t a : args) {
          if (a == uintlen_t(-1) || a == dst)
            continue;
          if (want == uintlen_t(-1)) {
            want = a;
            continue;
          }
          if (want != a) {
            want = uintlen_t(-1);
            break;
          }
        }
        if (got != want)
          fail("ssa-trivial-pick", seed);
      }
      // the edge-class grouped forest
      {
        const uintlen_t nb2 = 2 + uintlen_t(rng() % 4);
        std::vector<std::vector<uintlen_t>> rows2(nb2);
        for (uintlen_t b = 0; b < nb2; ++b) {
          const uintlen_t k = rng() % 4;
          for (uintlen_t j = 0; j < k; ++j)
            rows2[b].push_back(uintlen_t(rng() % nb2));
        }
        const auto g2 = make_basic_forest<pi_version_v>(rows2);
        const uintlen_t ncls = 1 + uintlen_t(rng() % 3);
        const auto cls_of = [&](edge_id_t<pi_version_v> e) noexcept {
          return uintlen_t(uint64_t(e.to) % uint64_t(ncls));
        };
        const auto grp =
            make_edge_class_grouped_forest<pi_version_v>(g2, cls_of, ncls);
        // the grouped pack : per block , the classes in order , the
        // original order inside each class
        for (uintlen_t b = 0; b < nb2; ++b) {
          std::vector<uintlen_t> want_row{};
          for (uintlen_t cls = 0; cls < ncls; ++cls)
            for (const auto &e : g2.get_edge_of(b))
              if (cls_of(+e) == cls)
                want_row.push_back(e.to);
          const auto got_row = grp.result.range()[b];
          std::vector<uintlen_t> a(got_row.begin(), got_row.end());
          if (a != want_row)
            fail("ecg-row", seed);
        }
        // the slot / class pair closes on every edge
        for (uintlen_t k = 0; k < g2.edge_count(); ++k) {
          const uintlen_t s = grp.old_edge_to_new[k];
          const uintlen_t want_cls =
              uintlen_t(uint64_t(g2.get_edge_to(k)) % uint64_t(ncls));
          if (grp.class_of_slot(s) != want_cls)
            fail("ecg-class", seed);
          // slot_in_class : the position inside the class segment
          uintlen_t pos = 0;
          for (uintlen_t j = 0; j < s; ++j)
            if (grp.class_of_slot(j, grp.result.get_edge_from(s)) == want_cls)
              ++pos;
          if (grp.slot_in_class(s, want_cls) != pos)
            fail("ecg-slot", seed);
        }
      }
    }
    // ---- s82b : the eliminations ----------------------------------
    {
      const uintlen_t nb = 2 + uintlen_t(rng() % 5);
      const uintlen_t entry = 0;
      std::vector<std::vector<uintlen_t>> rows(nb);
      for (uintlen_t b = 0; b < nb; ++b) {
        const uintlen_t k = rng() % 3;
        for (uintlen_t j = 0; j < k; ++j)
          rows[b].push_back(uintlen_t(rng() % nb));
      }
      const auto g = make_basic_forest<pi_version_v>(rows);
      // the unreachable elimination : the brute BFS from the entry
      {
        std::vector<char> reach(nb, 0);
        std::vector<uintlen_t> work{entry};
        reach[entry] = 1;
        while (!work.empty()) {
          const uintlen_t b = work.back();
          work.pop_back();
          for (const auto &t : g.range()[b])
            if (!reach[uintlen_t(t)]) {
              reach[uintlen_t(t)] = 1;
              work.push_back(uintlen_t(t));
            }
        }
        const auto [kept, new_to_old] =
            eliminate_unreachable_blocks<pi_version_v>(g, std::array{entry},
                                                       dummy_lambda_t{});
        uintlen_t k = 0;
        for (uintlen_t b = 0; b < nb; ++b)
          if (reach[b])
            if (new_to_old[k++] != b)
              fail("unreach-order", seed);
        if (k != uintlen_t(new_to_old.size()))
          fail("unreach-count", seed);
        // the rows : kept blocks ' rows with dropped targets removed ,
        // the kept targets ANSWERED IN NEW IDS ( the compress remap )
        {
          std::vector<uintlen_t> old_to_new(nb, uintlen_t(-1));
          for (uintlen_t j = 0; j < new_to_old.size(); ++j)
            old_to_new[new_to_old[j]] = j;
          for (uintlen_t b = 0; b < new_to_old.size(); ++b) {
            std::vector<uintlen_t> want{};
            for (const auto &t : g.range()[new_to_old[b]])
              if (reach[uintlen_t(t)] &&
                  old_to_new[uintlen_t(t)] != uintlen_t(-1))
                want.push_back(old_to_new[uintlen_t(t)]);
            const auto got = kept.range()[b];
            std::vector<uintlen_t> a(got.begin(), got.end());
            if (a != want)
              fail("unreach-rows", seed);
          }
        }
      }
      // the dead elimination : the brute no-pred fixpoint
      {
        std::vector<char> force(nb, 0);
        for (auto &x : force)
          x = char(rng() % 4 == 0);
        const auto preds = g.make_inv(nb);
        std::vector<char> keep(nb, 1);
        std::vector<char> is_entry(nb, 0);
        is_entry[entry] = 1;
        for (bool changed = true; changed;) {
          changed = false;
          for (uintlen_t b = 0; b < nb; ++b) {
            if (!keep[b] || is_entry[b] || force[b])
              continue;
            bool any = false;
            for (const auto &p : preds.range()[b])
              if (keep[uintlen_t(p)]) {
                any = true;
                break;
              }
            if (!any) {
              keep[b] = 0;
              changed = true;
            }
          }
        }
        const auto [kept, new_to_old] = eliminate_dead_blocks<pi_version_v>(
            g, std::array{entry},
            [&](uintlen_t b) noexcept { return !!force[b]; }, dummy_lambda_t{});
        uintlen_t k = 0;
        for (uintlen_t b = 0; b < nb; ++b)
          if (keep[b])
            if (new_to_old[k++] != b)
              fail("dead-order", seed);
        if (k != uintlen_t(new_to_old.size()))
          fail("dead-count", seed);
        {
          std::vector<uintlen_t> old_to_new(nb, uintlen_t(-1));
          for (uintlen_t j = 0; j < new_to_old.size(); ++j)
            old_to_new[new_to_old[j]] = j;
          for (uintlen_t b = 0; b < new_to_old.size(); ++b) {
            std::vector<uintlen_t> want{};
            for (const auto &t : g.range()[new_to_old[b]])
              if (keep[uintlen_t(t)] &&
                  old_to_new[uintlen_t(t)] != uintlen_t(-1))
                want.push_back(old_to_new[uintlen_t(t)]);
            const auto got = kept.range()[b];
            std::vector<uintlen_t> a(got.begin(), got.end());
            if (a != want)
              fail("dead-rows", seed);
          }
        }
      }
    }
    // ---- s82c : scc 's thin with-order faces -----------------------
    {
      const uintlen_t nb = 2 + uintlen_t(rng() % 5);
      std::vector<std::vector<uintlen_t>> rows(nb);
      for (uintlen_t b = 0; b < nb; ++b) {
        const uintlen_t k = rng() % 3;
        for (uintlen_t j = 0; j < k; ++j)
          rows[b].push_back(uintlen_t(rng() % nb));
      }
      const auto g = make_basic_forest<pi_version_v>(rows);
      const auto sccs =
          calculate_strongly_connected_components<pi_version_v>(g);
      const auto order_view = std::views::iota(uintlen_t(0), nb);
      const auto with_order =
          calculate_strongly_connected_components_with_order<pi_version_v>(
              g, order_view);
      // the partition twins : every node 's scc membership agrees
      {
        std::vector<uintlen_t> map_plain(nb, uintlen_t(-1));
        node_to_scc_map<pi_version_v>(map_plain, sccs);
        std::vector<uintlen_t> map_ord(nb, uintlen_t(-1));
        node_to_scc_map<pi_version_v>(map_ord, with_order);
        // the row ORDER may differ ( the entry order drives the walk )
        // -- the PARTITION must not
        std::vector<std::vector<uintlen_t>> cells_p(nb), cells_o(nb);
        for (uintlen_t b = 0; b < nb; ++b) {
          if (map_plain[b] != uintlen_t(-1))
            cells_p[map_plain[b]].push_back(b);
          if (map_ord[b] != uintlen_t(-1))
            cells_o[map_ord[b]].push_back(b);
        }
        std::sort(cells_p.begin(), cells_p.end());
        std::sort(cells_o.begin(), cells_o.end());
        cells_p.erase(std::remove(cells_p.begin(), cells_p.end(),
                                  std::vector<uintlen_t>{}),
                      cells_p.end());
        cells_o.erase(std::remove(cells_o.begin(), cells_o.end(),
                                  std::vector<uintlen_t>{}),
                      cells_o.end());
        if (cells_p != cells_o)
          fail("scc-order-partition", seed);
      }
      // the iota face + get_scc_count : the same partition again
      {
        std::vector<uintlen_t> ret{};
        const basic_iota_forest_t<pi_version_v> iota_f =
            calculate_strongly_connected_components_with_order_iota<
                pi_version_v>(ret, g, order_view);
        // the layout : edges_index = the row starts ( BEGIN-only ,
        // scc_count entries ) , nodes_index_index = the members
        const uintlen_t scc_count = uintlen_t(iota_f.edges_index.n);
        const uintlen_t member_count = uintlen_t(iota_f.nodes_index_index.n);
        std::vector<uintlen_t> ret2{};
        const uintlen_t scc_count2 =
            calculate_strongly_connected_components_with_order_get_scc_count<
                pi_version_v>(ret2, g, order_view);
        if (scc_count != scc_count2)
          fail("scc-iota-count", seed);
        // the rows partition [ 0 , member_count )
        const uintlen_t starts = iota_f.edges_index.i;
        uintlen_t total = 0;
        for (uintlen_t s = 0; s < scc_count; ++s) {
          const uintlen_t begin_s = ret[starts + s];
          const uintlen_t end_s =
              (s + 1 < scc_count) ? ret[starts + s + 1] : member_count;
          if (begin_s > end_s)
            fail("scc-iota-row", seed);
          total += end_s - begin_s;
        }
        if (total != member_count || member_count != nb)
          fail("scc-iota-total", seed);
      }
    }
    // ---- s82d : the structured-edge classifier ---------------------
    {
      const uintlen_t nb = 2 + uintlen_t(rng() % 5);
      std::vector<std::vector<uintlen_t>> rows(nb);
      for (uintlen_t b = 0; b < nb; ++b) {
        const uintlen_t k = rng() % 3;
        for (uintlen_t j = 0; j < k; ++j)
          rows[b].push_back(uintlen_t(rng() % nb));
      }
      const auto g = make_basic_forest<pi_version_v>(rows);
      const auto preds = g.make_inv(nb);
      const std::vector<uintlen_t> idom =
          calculate_dominators_from_entries<pi_version_v>(
              std::array{uintlen_t(0)}, g);
      const std::vector<uintlen_t> ipdom =
          calculate_post_dominators_from_exit<pi_version_v>(nb - 1, g, preds);
      // the brute relations off the idom / ipdom chains
      auto rel = [](const std::vector<uintlen_t> &id, uintlen_t x,
                    uintlen_t y) noexcept -> bool {
        // does x dominate y : x on y 's idom chain ( inclusive )
        uintlen_t cur = y;
        for (uintlen_t guard = 0; guard < id.size() + 2; ++guard) {
          if (cur == x)
            return true;
          if (cur == uintlen_t(-1) || id[cur] == cur)
            return cur == x;
          cur = id[cur];
        }
        return false;
      };
      std::vector<uintlen_t> db(nb, 0), de(nb, 0), pb(nb, 0), pe(nb, 0);
      {
        const auto dom_forest =
            make_dominator_forest_given_dominators<pi_version_v>(idom);
        auto p = calculate_dominance_intervals_given_dominators_and_forest<
            pi_version_v>(dom_forest, idom);
        db = std::move(p.first);
        de = std::move(p.second);
        const auto pdom_forest =
            make_dominator_forest_given_dominators<pi_version_v>(ipdom);
        auto q = calculate_dominance_intervals_given_dominators_and_forest<
            pi_version_v>(pdom_forest, ipdom);
        pb = std::move(q.first);
        pe = std::move(q.second);
      }
      std::vector<uintlen_t> zb(nb, 0), ze(nb, 0), par(nb, 0);
      uintlen_t classified = 0;
      calculate_depth_first_intervals_given_both_dominance_intervals<
          pi_version_v>(
          db, de, pb, pe, zb, ze, par, g, std::views::iota(uintlen_t(0), nb),
          dummy_lambda_t{}, // entry
          [&](edge_id_t<pi_version_v> e, bool s) noexcept {
            ++classified;
            // the three-relations rule vs the brute chains
            const bool dom_uv = rel(idom, e.from, e.to);
            const bool dom_vu = rel(idom, e.to, e.from);
            const bool pdom_vu = rel(ipdom, e.to, e.from);
            if (s != (dom_uv || dom_vu || pdom_vu))
              fail("classifier-structured", seed);
          },
          [&](edge_id_t<pi_version_v> e, bool s) noexcept {
            ++classified;
            if (s != rel(idom, e.to, e.from))
              fail("classifier-back", seed);
          },
          [&](edge_id_t<pi_version_v>, bool) noexcept { ++classified; },
          [&](edge_id_t<pi_version_v>, bool) noexcept { ++classified; },
          dummy_lambda_t{});
      if (classified != g.edge_count())
        fail("classifier-count", seed);
    }
    // ---- s82e : bijective 's original_order_transform --------------
    {
      std::vector<uintlen_t> perm{3, 1, 0, 2};
      auto view = std::views::iota(uintlen_t(0), uintlen_t(perm.size())) |
                  original_order_transform<pi_version_v>(perm);
      for (uintlen_t i = 0; i < perm.size(); ++i)
        if (uintlen_t(view[i]) != perm[i])
          fail("original-order", seed);
    }
    // ---- s82f : base 's word-call-stack machine --------------------
    {
      std::vector<uintlen_t> buf(64, 0);
      word_call_stack_t<std::vector<uintlen_t>::iterator> ws{buf.begin()};
      // the rel / abs identity through frames + objects
      const uintlen_t base0 = ws.abs_push_frame(2);
      if (base0 != 1) // word 0 holds the saved base , the frame rides 1..
        fail("wstack-frame-base", seed);
      ws.frame_word(0) = 11;
      ws.frame_word(1) = 22;
      if (ws.word(base0) != 11 || ws.word(base0 + 1) != 22)
        fail("wstack-frame-word", seed);
      struct pair_t_ {
        uintlen_t &a;
        uintlen_t &b;
      };
      {
        const uintlen_t r0 = ws.sized_push(2);
        pair_t_ p = ws.abs_object<pair_t_>(ws.abs_sized_push(2));
        p.a = 33;
        p.b = 44;
        if (ws.abs_object<pair_t_>(ws.abs_sized_pop(2)).a != 33)
          fail("wstack-object", seed);
        ws.sized_pop(2);
        (void)r0;
      }
      // a nested frame : the abs addresses stay put , the words round-trip
      const uintlen_t base1 = ws.abs_push_frame(1);
      if (base1 <= base0)
        fail("wstack-nested-grow", seed);
      ws.frame_word(0) = 55;
      if (ws.word(base1) != 55)
        fail("wstack-nested-word", seed);
      ws.pop_frame();
      ws.pop_frame();
      if (ws.has_data())
        fail("wstack-drain", seed);
    }
    // ---- s82g : the secondary edgeless graph view ------------------
    // the non-owning zero-arc face vs the owning make_edgeless_graph
    // over a random primary : every CSR member the kernels read , the
    // invariant , and the phi-placement seats through the view -- all
    // must answer byte-identically .
    {
      const uintlen_t n2 = rng() % 8; // 0 included : the empty corner
      std::vector<std::vector<uintlen_t>> rows2(n2);
      for (uintlen_t b = 0; b < n2; ++b) {
        const uintlen_t k = rng() % 4;
        for (uintlen_t j = 0; j < k; ++j)
          rows2[b].push_back(uintlen_t(rng() % (n2 ? n2 : 1)));
      }
      const auto primary = make_basic_forest<pi_version_v>(rows2);
      const auto view = make_edgeless_view_of<pi_version_v>(primary);
      const auto owning =
          make_edgeless_graph<pi_version_v>(primary.node_count());
      if (view.node_count() != primary.node_count() ||
          view.node_count() != owning.node_count())
        fail("edgeless-view-count", seed);
      if (view.edge_count() != 0 || owning.edge_count() != 0)
        fail("edgeless-view-arcs", seed);
      if (!view.invariant() || !owning.invariant())
        fail("edgeless-view-invariant", seed);
      for (uintlen_t u : view.node_index_range()) {
        if (view.begin_of_node(u) != 0 ||
            !std::ranges::empty(view.range()[u]) ||
            !std::ranges::empty(view.get_toes_of(u)))
          fail("edgeless-view-row", seed);
        if (!std::ranges::empty(owning.range()[u]))
          fail("edgeless-owning-row", seed);
      }
      // the count form is a third spelling of the same face
      const auto by_count =
          make_edgeless_view<pi_version_v>(primary.node_count());
      if (by_count.node_count() != view.node_count() ||
          by_count.edge_count() != view.edge_count() || !by_count.invariant())
        fail("edgeless-view-count-form", seed);
      // the kernel seat : blocks-of-phis over a random DF forest ,
      // the view and the owning graph as the secondary unpack forest
      {
        std::vector<std::vector<uintlen_t>> df_rows(n2);
        for (uintlen_t b = 0; b < n2; ++b) {
          const uintlen_t k = rng() % 3;
          for (uintlen_t j = 0; j < k; ++j)
            df_rows[b].push_back(uintlen_t(rng() % (n2 ? n2 : 1)));
        }
        const uintlen_t nvar = 1 + uintlen_t(rng() % 3);
        std::vector<std::vector<uintlen_t>> wrows(nvar);
        for (uintlen_t v = 0; v < nvar; ++v) {
          const uintlen_t k = 1 + uintlen_t(rng() % 2);
          for (uintlen_t j = 0; j < k; ++j)
            wrows[v].push_back(uintlen_t(rng() % (n2 ? n2 : 1)));
        }
        const auto df = make_basic_forest<pi_version_v>(df_rows);
        const auto wb = make_basic_forest<pi_version_v>(wrows);
        const auto by_view = calculate_blocks_of_phis<pi_version_v>(
            df, wb, make_edgeless_view_of<pi_version_v>(wb));
        const auto by_owning = calculate_blocks_of_phis<pi_version_v>(
            df, wb, make_edgeless_graph<pi_version_v>(wb.node_count()));
        if (by_view.nodes_index != by_owning.nodes_index ||
            by_view.edges != by_owning.edges)
          fail("edgeless-view-phi-plain", seed);
        const auto by_view_scc =
            calculate_blocks_of_phis_scc_condensed<pi_version_v>(
                df, wb, make_edgeless_view_of<pi_version_v>(wb));
        const auto by_owning_scc =
            calculate_blocks_of_phis_scc_condensed<pi_version_v>(
                df, wb, make_edgeless_graph<pi_version_v>(wb.node_count()));
        if (by_view_scc.nodes_index != by_owning_scc.nodes_index ||
            by_view_scc.edges != by_owning_scc.edges)
          fail("edgeless-view-phi-scc", seed);
      }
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
inline int run_test_graph_fuzz_csr_s82_leftovers(int argc, char **argv) {
  namespace fn = graph_fuzz_detail_ns::fuzz_ns;
  return graph_fuzz_detail_ns::run_fuzz_seat_main(
      argc, argv, "s82_leftovers",
      [](fn::fuzz_state_t &st) { fn::s82_leftovers(st); });
}
} // namespace mjz::graph_ns::test_ns

#endif
