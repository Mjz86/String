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

// the s56 round of the graph fuzz campaign : the ENGINE-anchored table
// differential -- the callback-driven rename engine ( graph_ns::
// rename_ssa , ssa.hpp ) driving a table-collecting adapter ( the
// same adapter face the consumer tree carries since the table half
// moved out of the lib : the Cytron walk as pure data is CLIENT
// bureaucracy now ) over a RANDOM dominator forest ( arbitrary
// parent arrays : multi-root , idom-NONE leaves , deep chains -- the
// walk 's own contract ) with random phi rows and random use/def
// streams , against a fully independent recursive reference : every
// reaching-def , every def ordinal , every phi entry ( pred + def ,
// the edge-ownership via the walk 's own positional pred rows ) , the
// phi enumeration facts , and the visit order contract ( roots
// ascending , children descending , the preorder ) .
// ( the reflow plan and the merge chain plan rounds retired with the
// table face itself -- the pure index-math halves moved to the
// consumer tree and ride ITS gates now . )
#ifndef MJZ_SRC_GRAPH_TEST_graph_fuzz_ssa_s56_rename_tables_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_fuzz_ssa_s56_rename_tables_FILE_

#include "../fuzz_common.hpp"
#include "../fuzz_state.hpp"

#include "../fuzz_seat_main.hpp"
namespace mjz::graph_ns::test_ns {
namespace graph_fuzz_detail_ns {
namespace fuzz_ns {

using namespace pi_ns;
using namespace mjz::graph_ns;

// the ssa_ns event face the adapter reads ( the kind face the
// consumer 's own streams carry -- the table half 's vocabulary )
struct s56_event_t {
  uintlen_t kind{}; // 0 = use , 1 = def
  uintlen_t var{};
  uintlen_t site{};
};
struct s56_tables_t {
  std::vector<uintlen_t> visit_order{};
  std::vector<uintlen_t> reaching_def{};
  std::vector<uintlen_t> def_ordinal{};
  std::vector<uintlen_t> phi_block{}, phi_var{}, phi_def_site{};
  std::vector<uintlen_t> phi_entry_begin{};
  std::vector<uintlen_t> phi_entry_pred{};
  std::vector<uintlen_t> phi_entry_def{};
};

// THE ADAPTER : one call over the callback engine , the tables
// collected through the callbacks ( the exact adapter shape the
// consumer tree owns since the lib 's table face moved out -- the
// walk exists ONCE in the engine , the tables are one face ) .
static s56_tables_t s56_rename_tables_of(uintlen_t var_count,
                                         uintlen_t site_count,
                                         const auto &idom_of_block,
                                         const auto &succs_of_block,
                                         const auto &phis_of_block,
                                         const auto &events_of_block) noexcept {
  constexpr version_t V = pi_version_v;
  s56_tables_t ret{};
  const uintlen_t nb = uintlen_t(std::ranges::size(idom_of_block));
  if (!nb)
    return ret;
  const basic_forest_t<V, std::vector<uintlen_t>> dom_forest =
      make_dominator_forest_given_dominators<V>(idom_of_block);
  // the positional pred rows + the succ-edge-to-pred-edge bijection
  // ( make_inv_bij 's forward-fill discipline : sources ascending ,
  // slot order within a source -- a phi entry 's index in its row
  // keeps its edge-identity meaning )
  const auto [preds_inv, bij] = succs_of_block.make_inv_bij(nb, false);
  auto pred_rows = preds_inv.range();
  // phi records : ( block ascending , row order ) , entries per pred row
  uintlen_t n_phis = 0, n_entries = 0;
  auto phi_rows = phis_of_block.range();
  for (uintlen_t b = 0; b < nb; ++b) {
    n_phis += uintlen_t(std::ranges::size(phi_rows[b]));
    n_entries += uintlen_t(std::ranges::size(phi_rows[b])) *
                 uintlen_t(std::ranges::size(pred_rows[b]));
  }
  ret.phi_block.reserve(n_phis);
  ret.phi_var.reserve(n_phis);
  ret.phi_def_site.reserve(n_phis);
  ret.phi_entry_begin.reserve(n_phis + 1);
  ret.phi_entry_pred.assign(n_entries, uintlen_t(-1));
  ret.phi_entry_def.assign(n_entries, uintlen_t(-1));
  {
    uintlen_t ord = 0, ent = 0;
    for (uintlen_t b = 0; b < nb; ++b)
      for (uintlen_t v : phi_rows[b]) {
        ret.phi_block.push_back(b);
        ret.phi_var.push_back(v);
        ret.phi_def_site.push_back(site_count + ord++);
        ret.phi_entry_begin.push_back(ent);
        ent += uintlen_t(std::ranges::size(pred_rows[b]));
      }
    ret.phi_entry_begin.push_back(ent);
  }
  ret.reaching_def.assign(site_count + n_phis, uintlen_t(-1));
  ret.def_ordinal.assign(site_count + n_phis, uintlen_t(-1));
  ret.visit_order.reserve(nb);
  // the write budget ( the engine 's arena sizing ) : the def events
  // only ( the engine adds the phi defs itself )
  uintlen_t write_count = 0;
  for (uintlen_t b = 0; b < nb; ++b)
    for (const s56_event_t &ev : events_of_block[b])
      write_count += uintlen_t(ev.kind == 1);
  // the event face : the engine reads { source , var , reads , writes }
  struct event_face_t {
    uintlen_t source_index;
    uintlen_t var_index;
    bool reads;
    bool writes;
  };
  auto events_face =
      events_of_block | std::views::transform([](auto &&events_row) noexcept {
        return std::forward<decltype(events_row)>(events_row) |
               std::views::transform([](const s56_event_t &ev) noexcept {
                 return event_face_t{ev.site, ev.var, ev.kind == 0,
                                     ev.kind == 1};
               });
      });
  // the ordinals from the engine 's own push / pop log ( the live
  // depth BEFORE the push is the version number )
  std::vector<uintlen_t> depth(var_count, 0);
  std::vector<uintlen_t> scratch{};
  rename_ssa<V>(
      scratch, var_count, site_count, write_count, idom_of_block, dom_forest,
      succs_of_block, preds_inv, bij, phis_of_block, events_face,
      /*set_phi_source : a phi def site 's reaching_def stays none*/
      [](auto &&, uintlen_t, uintlen_t, uintlen_t, uintlen_t,
         uintlen_t) noexcept {},
      /*set_phi_slot : the pred 's end-of-block stack top lands in the
        slot 's OWN entry ( pred identity + reaching def ) -- the bi
        edge 's from is the pred block , the slot is the pred row 's
        own positional index*/
      [&](auto &&, uintlen_t phi, bi_edge_id_t<V> edge, uintlen_t slot,
          uintlen_t reach, uintlen_t) noexcept {
        const uintlen_t at = ret.phi_entry_begin[phi] + slot;
        ret.phi_entry_pred[at] = edge.from;
        ret.phi_entry_def[at] = reach;
      },
      /*set_read_source*/
      [&](auto &&, uintlen_t source, uintlen_t, uintlen_t, uintlen_t reach,
          uintlen_t) noexcept { ret.reaching_def[source] = reach; },
      /*set_write_source*/
      [](auto &&, uintlen_t, uintlen_t, uintlen_t, uintlen_t) noexcept {},
      /*observe_node_event_begin_view*/
      [](auto &&, uintlen_t) noexcept {},
      /*observe_node_event_end_view*/
      [](auto &&, uintlen_t) noexcept {},
      /*observe_edge_view*/
      [](auto &&, bi_edge_id_t<V>, uintlen_t) noexcept {},
      /*start_block*/
      [&](auto &&, uintlen_t block) noexcept {
        ret.visit_order.push_back(block);
      },
      /*children_block*/ [](auto &&, uintlen_t) noexcept {},
      /*end_block*/ [](auto &&, uintlen_t) noexcept {},
      /*push_log : the live depth BEFORE this push is the ordinal*/
      [&](auto &&, uintlen_t var, uintlen_t new_source, uintlen_t) noexcept {
        ret.def_ordinal[new_source] = depth[var]++;
      },
      /*pop_log*/
      [&](auto &&, uintlen_t var, uintlen_t, uintlen_t) noexcept {
        depth[var]--;
      });
  return ret;
}

static void s56_rename_tables(fuzz_state_t &st) {
  MJZ_MAYBE_UNUSED auto &rng = st.rng;
  MJZ_MAYBE_UNUSED const uint64_t seed = st.seed;
  std::printf("  [s56]\n");
  {
    // ---- the shape : a random CFG + a random dominator-forest
    // parent array ( the walk 's only contract : idom-self roots ,
    // idom-NONE = never walked , any other node = the parent )
    const uintlen_t n = uintlen_t(2 + g_div.mod(rng(), 10, seed));
    const uintlen_t var_count = uintlen_t(1 + g_div.mod(rng(), 4, seed));
    std::vector<std::vector<uintlen_t>> succs(n);
    for (uintlen_t u = 0; u < n; ++u) {
      const uintlen_t out = uintlen_t(g_div.mod(rng(), 4, seed));
      for (uintlen_t k = 0; k < out; ++k)
        succs[u].push_back(uintlen_t(g_div.mod(rng(), n, seed)));
    }
    std::vector<uintlen_t> idom(n, uintlen_t(-1));
    for (uintlen_t b = 0; b < n; ++b) {
      const uintlen_t roll = uintlen_t(g_div.mod(rng(), 6, seed));
      if (roll == 0) {
        idom[b] = uintlen_t(-1); // a leaf the analysis never reached
      } else if (roll == 1 || b == 0) {
        idom[b] = b; // a root
      } else {
        idom[b] = uintlen_t(g_div.mod(rng(), b, seed)); // a parent below
      }
    }
    // random phi rows ( duplicate vars in one row legal -- two phis )
    std::vector<std::vector<uintlen_t>> phi_rows(n);
    for (uintlen_t b = 0; b < n; ++b) {
      const uintlen_t cnt = uintlen_t(g_div.mod(rng(), 3, seed));
      for (uintlen_t k = 0; k < cnt; ++k)
        phi_rows[b].push_back(uintlen_t(g_div.mod(rng(), var_count, seed)));
    }
    // random use/def streams : the site ids unique , ascending
    // globally ( the client 's occurrence vocabulary )
    std::vector<std::vector<s56_event_t>> evs(n);
    uintlen_t site_count = 0;
    for (uintlen_t b = 0; b < n; ++b) {
      const uintlen_t cnt = uintlen_t(g_div.mod(rng(), 5, seed));
      for (uintlen_t k = 0; k < cnt; ++k) {
        s56_event_t e{};
        e.kind = g_div.mod(rng(), 2, seed) ? 1 : 0;
        e.var = uintlen_t(g_div.mod(rng(), var_count, seed));
        e.site = site_count++;
        evs[b].push_back(e);
      }
    }
    const auto succs_f = make_basic_forest<pi_version_v>(succs);
    const auto phis_f = make_basic_forest<pi_version_v>(phi_rows);
    const auto got =
        s56_rename_tables_of(var_count, site_count, idom, succs_f, phis_f, evs);
    // ---- my own positional pred rows : sources ascending , slot
    // order within a source ( the forward-fill inverse discipline ) ,
    // as the global edge ids per target
    std::vector<std::vector<uintlen_t>> pred_edges(n);
    {
      for (auto eid_row : succs_f.edge_range())
        for (auto ei : eid_row)
          pred_edges[ei.to].push_back(ei.index);
      // rows are already ascending by ( source , slot ) : the b-walk
      // is ascending and slots append in order
    }
    const auto entry_of_edge = [&](uintlen_t e) {
      const uintlen_t t = succs_f.get_edge_to(e);
      const auto &row = pred_edges[t];
      return uintlen_t(std::find(row.begin(), row.end(), e) - row.begin());
    };
    // ---- my own phi enumeration ( block ascending , row order )
    std::vector<uintlen_t> phi_block{}, phi_var{}, phi_def_site{};
    std::vector<uintlen_t> phi_entry_begin{};
    {
      uintlen_t n_phis = 0, ent = 0;
      for (uintlen_t b = 0; b < n; ++b)
        for (uintlen_t v : phi_rows[b]) {
          phi_block.push_back(b);
          phi_var.push_back(v);
          phi_def_site.push_back(site_count + n_phis);
          phi_entry_begin.push_back(ent);
          ent += uintlen_t(pred_edges[b].size());
          ++n_phis;
        }
      phi_entry_begin.push_back(ent);
    }
    if (got.phi_block != phi_block || got.phi_var != phi_var ||
        got.phi_def_site != phi_def_site ||
        got.phi_entry_begin != phi_entry_begin)
      fail("rename-phi-enumeration", seed);
    g_checks++;
    // ---- the reference walk : recursive , per-var stacks , children
    // ASCENDING ( the parents-forest forward fill ) , roots
    // ascending ; the outputs are pure stack states so ANY child
    // order answers the same tables -- the ascending order pins the
    // visit_order contract on top
    const uintlen_t none_v = uintlen_t(-1);
    std::vector<uintlen_t> reach(site_count + phi_def_site.size(), none_v);
    std::vector<uintlen_t> ord(site_count + phi_def_site.size(), none_v);
    std::vector<uintlen_t> ent_pred(phi_entry_begin.back(), none_v);
    std::vector<uintlen_t> ent_def(phi_entry_begin.back(), none_v);
    std::vector<uintlen_t> want_order{};
    std::vector<std::vector<uintlen_t>> stack(var_count);
    std::vector<std::vector<uintlen_t>> children(n);
    for (uintlen_t b = 0; b < n; ++b) {
      const uintlen_t d = idom[b];
      if (d != none_v && d != b)
        children[d].push_back(b);
    }
    std::function<void(uintlen_t)> visit = [&](uintlen_t b) {
      want_order.push_back(b);
      const auto phi_span = phis_f.basic_index_range()[b];
      for (uintlen_t p : phi_span.iota()) {
        const uintlen_t v = phi_var[p];
        ord[phi_def_site[p]] = uintlen_t(stack[v].size());
        stack[v].push_back(phi_def_site[p]);
      }
      for (const auto &ev : evs[b]) {
        if (ev.kind == 0) {
          reach[ev.site] =
              stack[ev.var].empty() ? none_v : stack[ev.var].back();
        } else {
          ord[ev.site] = uintlen_t(stack[ev.var].size());
          stack[ev.var].push_back(ev.site);
        }
      }
      {
        // every succ edge of b ( in slot order ) seeds its OWN entry
        const uintlen_t eb = uintlen_t(succs_f.nodes_index[b]);
        auto succ_row = succs_f.range()[b];
        for (uintlen_t j = 0; j < uintlen_t(std::ranges::size(succ_row)); ++j) {
          const uintlen_t e = eb + j;
          const uintlen_t s = succs_f.get_edge_to(e);
          const uintlen_t entry = entry_of_edge(e);
          const auto phi_span_s = phis_f.basic_index_range()[s];
          for (uintlen_t p : phi_span_s.iota()) {
            const uintlen_t v = phi_var[p];
            const uintlen_t at = phi_entry_begin[p] + entry;
            ent_pred[at] = b;
            ent_def[at] = stack[v].empty() ? none_v : stack[v].back();
          }
        }
      }
      for (uintlen_t c : children[b])
        visit(c);
      // unwind : the block 's pushes , reverse order ( defs then phis )
      for (uintlen_t k = uintlen_t(evs[b].size()); k-- > 0;) {
        const auto &ev = evs[b][k];
        if (ev.kind == 1)
          stack[ev.var].pop_back();
      }
      for (uintlen_t p : phi_span.iota())
        stack[phi_var[p]].pop_back();
    };
    for (uintlen_t root = 0; root < n; ++root)
      if (idom[root] == root)
        visit(root);
    // ---- the comparison : every table
    if (got.reaching_def != reach)
      fail("rename-reaching-def", seed);
    if (got.def_ordinal != ord)
      fail("rename-def-ordinal", seed);
    if (got.phi_entry_pred != ent_pred)
      fail("rename-phi-entry-pred", seed);
    if (got.phi_entry_def != ent_def)
      fail("rename-phi-entry-def", seed);
    if (got.visit_order != want_order)
      fail("rename-visit-order", seed);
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
inline int run_test_graph_fuzz_ssa_s56_rename_tables(int argc, char **argv) {
  namespace fn = graph_fuzz_detail_ns::fuzz_ns;
  return graph_fuzz_detail_ns::run_fuzz_seat_main(
      argc, argv, "s56_rename_tables",
      [](fn::fuzz_state_t &st) { fn::s56_rename_tables(st); });
}
} // namespace mjz::graph_ns::test_ns

#endif
