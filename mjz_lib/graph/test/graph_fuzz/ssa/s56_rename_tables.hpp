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

// the s56 round of the graph fuzz campaign : the table-driven SSA
// family ( ssa_ns , the table face of the ssa family ) -- the
// Cytron walk over a RANDOM dominator
// forest ( arbitrary parent arrays : multi-root , idom-NONE leaves ,
// deep chains -- the walk 's own contract ) with random phi rows and
// random use/def streams , against a fully independent recursive
// reference : every reaching-def , every def ordinal , every phi
// entry ( pred + def , the edge-ownership via my own positional pred
// rows ) , the phi enumeration facts , and the visit order contract
// ( roots ascending , children descending , the preorder ) .
// the reflow plan ( the layout replay , the partition and the order
// contracts ) and the merge chain plan ( the binary chain rebuilt
// and walked , every pred still reaching the join ) ride along --
// every face of the family carries its own rounds .
#ifndef MJZ_SRC_GRAPH_TEST_graph_fuzz_ssa_s56_rename_tables_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_fuzz_ssa_s56_rename_tables_FILE_

#include "../fuzz_common.hpp"
#include "../fuzz_state.hpp"
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <functional>
#include <utility>
#include <vector>

namespace mjz::graph_ns::test_ns {
namespace graph_fuzz_detail_ns {
namespace fuzz_ns {

using namespace pi_ns;
using namespace mjz::graph_ns;

static void s56_rename_tables(fuzz_state_t &st) {
  [[maybe_unused]] auto &rng = st.rng;
  [[maybe_unused]] const uint64_t seed = st.seed;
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
    std::vector<std::vector<mjz::ssa_ns::ssa_event_t>> evs(n);
    uintlen_t site_count = 0;
    for (uintlen_t b = 0; b < n; ++b) {
      const uintlen_t cnt = uintlen_t(g_div.mod(rng(), 5, seed));
      for (uintlen_t k = 0; k < cnt; ++k) {
        mjz::ssa_ns::ssa_event_t e{};
        e.kind = g_div.mod(rng(), 2, seed) ? mjz::ssa_ns::ssa_def_v
                                           : mjz::ssa_ns::ssa_use_v;
        e.var = uintlen_t(g_div.mod(rng(), var_count, seed));
        e.site = site_count++;
        evs[b].push_back(e);
      }
    }
    const auto succs_f = make_basic_forest<pi_version_v>(succs);
    const auto phis_f = make_basic_forest<pi_version_v>(phi_rows);
    const auto got = mjz::ssa_ns::rename_ssa<pi_version_v>(
        var_count, site_count, idom, succs_f, phis_f, evs);
    // ---- my own positional pred rows : sources ascending , slot
    // order within a source ( the forward-fill inverse discipline ) ,
    // as the global edge ids per target
    std::vector<std::vector<uintlen_t>> pred_edges(n);
    {
      auto edge_ids = succs_f.index_range();
      for (uintlen_t b = 0; b < n; ++b)
        for (uintlen_t ei : edge_ids[b])
          pred_edges[succs_f.get_edge_to(ei)].push_back(ei);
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
    // DESCENDING ( the parents-forest backward fill ) , roots
    // ascending ; the outputs are pure stack states so ANY child
    // order answers the same tables -- the descending order pins the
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
    for (auto &row : children)
      std::ranges::reverse(row); // ascending push -> descending row
    std::function<void(uintlen_t)> visit = [&](uintlen_t b) {
      want_order.push_back(b);
      const auto phi_span = phis_f.basic_index_range()[b];
      for (uintlen_t p : phi_span.iota()) {
        const uintlen_t v = phi_var[p];
        ord[phi_def_site[p]] = uintlen_t(stack[v].size());
        stack[v].push_back(phi_def_site[p]);
      }
      for (const auto &ev : evs[b]) {
        if (ev.kind == mjz::ssa_ns::ssa_use_v) {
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
        if (ev.kind == mjz::ssa_ns::ssa_def_v)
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

  // ---- 56b. the reflow plan ( the table face ) : random block ranges
  // , keep bits , head and after counts -- the layout replayed by an
  // independent client walk , then the structural contract ( the new
  // ranges partition [ 0 , total ) , every kept slot lands inside its
  // own block , the order survives , the dropped slots ride the none )
  // .
  for (uintlen_t round = 0; round < 40; round++) {
    const uintlen_t nb = uintlen_t(1 + g_div.mod(rng(), 8, seed));
    std::vector<uintlen_t> sizes(nb);
    for (uintlen_t &s : sizes)
      s = uintlen_t(g_div.mod(rng(), 5, seed));
    std::vector<uintlen_t> old_begin(nb), old_end(nb);
    uintlen_t total = 0;
    for (uintlen_t b = 0; b < nb; b++) {
      old_begin[b] = total;
      total += sizes[b];
      old_end[b] = total;
    }
    std::vector<uint8_t> keep(total);
    std::vector<uintlen_t> after_count(total);
    for (uintlen_t i = 0; i < total; i++) {
      keep[i] = uint8_t(g_div.mod(rng(), 100, seed) < 55);
      after_count[i] = uintlen_t(g_div.mod(rng(), 3, seed));
    }
    std::vector<uintlen_t> head_count(nb);
    for (uintlen_t &h : head_count)
      h = uintlen_t(g_div.mod(rng(), 4, seed));
    const auto plan = mjz::ssa_ns::calculate_reflow_plan<pi_version_v>(
        old_begin, old_end, keep, head_count, after_count);
    // the independent client walk : the heads first , then every kept
    // slot at the next free position with its after-gap behind it .
    std::vector<uintlen_t> want_o2n(total, uintlen_t(-1));
    std::vector<uintlen_t> want_begin(nb), want_end(nb);
    uintlen_t w = 0;
    for (uintlen_t b = 0; b < nb; b++) {
      want_begin[b] = w;
      w += head_count[b];
      for (uintlen_t i = old_begin[b]; i < old_end[b]; i++) {
        if (!keep[i])
          continue;
        want_o2n[i] = w;
        w += 1 + after_count[i];
      }
      want_end[b] = w;
    }
    if (plan.total != w || plan.old_to_new != want_o2n ||
        plan.new_begin != want_begin || plan.new_end != want_end)
      fail("reflow-plan-tables", seed);
    // the partition : no holes , no overlaps , the exact span .
    for (uintlen_t b = 0; b < nb; b++) {
      if (plan.new_begin[b] > plan.new_end[b] ||
          (b + 1 < nb && plan.new_end[b] != plan.new_begin[b + 1]))
        fail("reflow-partition", seed);
      for (uintlen_t i = old_begin[b]; i < old_end[b]; i++)
        if (keep[i] && (plan.old_to_new[i] < plan.new_begin[b] ||
                        plan.old_to_new[i] >= plan.new_end[b]))
          fail("reflow-block-own", seed);
    }
    if (plan.new_begin[0] != 0 || plan.new_end[nb - 1] != plan.total)
      fail("reflow-span", seed);
    // the monotone order : the kept slots of a block keep their order .
    for (uintlen_t b = 0; b < nb; b++) {
      uintlen_t prev = 0;
      bool first = true;
      for (uintlen_t i = old_begin[b]; i < old_end[b]; i++)
        if (keep[i]) {
          if (!first && plan.old_to_new[i] <= prev)
            fail("reflow-order", seed);
          prev = plan.old_to_new[i];
          first = false;
        }
    }
    g_checks += uintlen_t(total + nb + 6);
  }

  // ---- 56c. the merge chain plan : random pred rows ( duplicates
  // included -- a switch with two arms on one pred is a legal row ) ,
  // the right-leaning binary chain rebuilt edge by edge and walked :
  // every pred still reaches the join , the chain blocks stay binary ,
  // the join keeps exactly two in-edges once the chain exists .
  for (uintlen_t round = 0; round < 40; round++) {
    const uintlen_t k = uintlen_t(g_div.mod(rng(), 10, seed));
    const uintlen_t block = uintlen_t(g_div.mod(rng(), 8, seed));
    std::vector<uintlen_t> preds(k);
    for (uintlen_t &p : preds)
      p = uintlen_t(g_div.mod(rng(), 12, seed));
    const auto plan =
        mjz::ssa_ns::calculate_merge_chain_plan<pi_version_v>(block, preds);
    const uintlen_t want_cc = k >= 2 ? k - 2 : 0;
    if (plan.block != block || plan.chain_count != want_cc)
      fail("chain-shape", seed);
    if (k <= 2) {
      // the no-rewrite contract : a binary ( or empty ) join is its
      // own merge chain , the redirect rows stay empty .
      if (!plan.redirect_pred.empty() || !plan.redirect_chain.empty())
        fail("chain-no-rewrite", seed);
      g_checks += 3;
      continue;
    }
    if (plan.redirect_pred.size() != k - 1 ||
        plan.redirect_chain.size() != k - 1)
      fail("chain-row-size", seed);
    for (uintlen_t m = 0; m + 1 < k; m++) {
      const uintlen_t j = m + 1;
      if (plan.redirect_pred[m] != preds[j] ||
          plan.redirect_chain[m] != (j <= 2 ? uintlen_t(0) : j - 2))
        fail("chain-rows", seed);
    }
    // the semantic replay : rebuild the rewritten CFG and walk it .
    const uintlen_t chain_base = 100; // the fresh ids the client mints
    std::vector<pair_t<uintlen_t, uintlen_t>> edges{};
    edges.push_back(pair_t<uintlen_t, uintlen_t>{preds[0], block});
    for (uintlen_t m = 0; m + 1 < k; m++)
      edges.push_back(pair_t<uintlen_t, uintlen_t>{
          plan.redirect_pred[m], chain_base + plan.redirect_chain[m]});
    for (uintlen_t c = 0; c < plan.chain_count; c++)
      edges.push_back(pair_t<uintlen_t, uintlen_t>{
          chain_base + c,
          c + 1 == plan.chain_count ? block : chain_base + c + 1});
    const auto reaches = [&](uintlen_t from, uintlen_t to) noexcept {
      std::vector<uintlen_t> stack{from};
      std::vector<uint8_t> seen(chain_base + plan.chain_count + 1, 0);
      if (from < seen.size())
        seen[from] = 1;
      while (!stack.empty()) {
        const uintlen_t u = stack.back();
        stack.pop_back();
        for (const auto &e : edges)
          if (e.first == u && e.second == to)
            return true;
        for (const auto &e : edges)
          if (e.first == u && e.second < seen.size() && !seen[e.second]) {
            seen[e.second] = 1;
            stack.push_back(e.second);
          }
      }
      return false;
    };
    // every pred ( but p0 , already direct ) walks to the join through
    // the chain ; the chain blocks are binary ; the join ends with
    // exactly the two in-edges ( p0 and the chain 's tail ) .
    for (uintlen_t j = 1; j < k; j++)
      if (!reaches(preds[j], block))
        fail("chain-reach", seed);
    std::vector<uintlen_t> in_deg(chain_base + plan.chain_count + 1, 0);
    for (const auto &e : edges)
      if (e.second < in_deg.size())
        in_deg[e.second]++;
    for (uintlen_t c = 0; c < plan.chain_count; c++)
      if (in_deg[chain_base + c] != 2)
        fail("chain-binary", seed);
    if (in_deg[block] != 2)
      fail("chain-join-in", seed);
    if (edges.size() != 1 + (k - 1) + plan.chain_count)
      fail("chain-edge-count", seed);
    g_checks += uintlen_t(k + plan.chain_count + 6);
  }
}

} // namespace fuzz_ns
} // namespace graph_fuzz_detail_ns
} // namespace mjz::graph_ns::test_ns

#endif
