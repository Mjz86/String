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

// THE COMPATIBILITY WRAPPER : the table-driven rename family ( the
// mjz :: ssa_ns tables , the reflow plan , the merge chain plan ) lives
// in ssa.hpp now -- it is the ssa family 's own table face , not a
// family of its own . include ssa.hpp directly ; this header only
// keeps the old include path alive .
#ifndef MJZ_SRC_GRAPH_ssa_rename_FILE_
#define MJZ_SRC_GRAPH_ssa_rename_FILE_
#include "ssa.hpp"

// ===========================================================================
// ---- the table-driven face of the same family ------------------------------
// the ssa_ns rename tables : the Cytron walk as pure data ( the
// callback-driven graph_ns face above , the table face here ) . the
// reflow and the merge chain plans ride along -- they are the rename
// pipeline 's own repair passes . this used to be a family file of its
// own ( ssa_rename.hpp ) : it is the ssa family 's table half , so it
// lives here ( ssa_rename.hpp stays as the compatibility wrapper ) .
// ===========================================================================
MJZ_EXPORT
//
namespace mjz::ssa_ns {

inline constexpr uintlen_t ssa_none_v = uintlen_t(-1);
inline constexpr uintlen_t ssa_use_v = 0; // event kinds
inline constexpr uintlen_t ssa_def_v = 1;

// one use or def of one variable at one client site. SITE and VAR are
// the rename table's two axes, and neither can die: var is the COLUMN
// selector -- which variable's version stack the event works on, in
// [0, var_count); site is the ROW id -- the client's occurrence id in
// [0, site_count), and the OUTPUT ADDRESS: reaching_def[site] and
// def_ordinal[site] answer THIS occurrence (a def site names its own
// row, a use site names the row that reads the answer). Many sites
// share one var (every re-definition is a fresh site); one site names
// exactly one var -- so the pair is the whole vocabulary, and kind is
// the only field left.
struct ssa_event_t {
  uintlen_t kind{}; // ssa_use_v / ssa_def_v
  uintlen_t var{};
  uintlen_t site{};
};

// ---- renaming -------------------------------------------------------------
// The Cytron walk's result, pure data (see the banner). phi records are
// enumerated (block ascending, row order): phi index p belongs to
// phi_block[p], merges phi_var[p], defines phi_def_site[p], and holds
// entries [phi_entry_begin[p], phi_entry_begin[p+1]) -- one per entry of
// the block's pred row, positional: entry i is the value arriving along
// the edge that OWNS pred-row slot i (the edge bijection below decides
// ownership: the i-th succ slot of b targeting s owns the i-th b-slot
// of s's positional pred row). Entries keep their (ssa_none_v,
// ssa_none_v) initialization when never seeded: a pred the walk never
// reaches (an idom-NONE node -- a block the dominator analysis never
// reached). Duplicate-pred rows seed EVERY duplicate slot -- each
// repeated edge owns one, deterministically (the hand-rolled walk's
// last-match search seeded only the last and left the earlier dup slots
// unseeded).
template <version_t version_v> struct ssa_renaming_t {
  std::vector<uintlen_t> visit_order{};  // blocks, rename-DFS pre-order
  std::vector<uintlen_t> reaching_def{}; // site -> def site / ssa_none_v
  std::vector<uintlen_t> def_ordinal{};  // def site -> version number
  std::vector<uintlen_t> phi_block{};
  std::vector<uintlen_t> phi_var{};
  std::vector<uintlen_t> phi_def_site{};
  std::vector<uintlen_t> phi_entry_begin{}; // n_phis + 1 offsets
  std::vector<uintlen_t> phi_entry_pred{};
  std::vector<uintlen_t> phi_entry_def{};
};

// THE INPUT is the FLAT idom array (immediate dominator per block;
// uintlen_t(-1) = NONE -- the analysis's own convention), not the CSR
// dominator tree: the one-big-array form of the dominator relation the
// caller's An hub already owns. The child rows are derived in here by
// the upstream make_dominator_forest_given_dominators over the SAME
// array -- the exact construction every in-tree caller's own dom_tree
// used, so the rows (and everything keyed on their order) are the ones
// the CSR era pinned. THE ROOTS are the idom-SELF nodes (the analysis's
// entry mark): the walk starts from each of them, ASCENDING -- node 0
// is not special (an entry need not be 0, and 0 need not be an entry),
// and a multi-entry idom walks EVERY entry's subtree, each with empty
// stacks (exactly the virtual-root model: the invisible root defines
// nothing, so each entry starts fresh). idom-NONE nodes -- blocks the
// analysis never reached -- are nobody's children and are NEVER walked:
// their events keep their client-side pre-SSA state, the same root
// discipline the dominator-interval kernel applies (the idom-self
// nodes drive the DFS there too). This is why the walk takes no entry
// parameter: the root set IS derivable, from idom, and no single-entry
// assumption rides anywhere.
//
// DOES THE WALK ORDER MATTER? The tables do not care: reaching_def is
// path-local (the nearest enclosing def of the var on the site's
// dominator path), def_ordinal is the live stack depth at the push
// (path-local again), and every phi entry is edge-local (the pred's
// end-of-block stack top) -- swap sibling orders, swap root order,
// re-root the DFS: the same values come out. The only order-OBSERVABLE
// output is visit_order ITSELF, because callers mint fresh ids in it
// (this compiler's vreg allocation replays it) -- so the order is a
// CONTRACT, not an accident: roots ascending, children in the derived
// forest's row order (descending child id, make_forest_given_parents'
// backward fill).
//
// The rest of the driver contract: succs_of_block is the ONE CFG input
// -- it seeds successor phis in SLOT order with duplicates (both arms
// of a cbr), and the POSITIONAL pred rows are DERIVED inside it, by
// the forest's own inverse-bijection member over the succ forest
// itself (make_inv_ibij: csr.hpp's forward-fill inverse -- sources
// ascending, slot order within a source, exactly fn.preds' discipline
// -- so a phi entry's index in its row keeps its edge-identity
// meaning; the caller no longer passes the rows it built, and the
// consistency the parameter used to demand is now a construction).
// Targets must name blocks below nb (the family engine's own assert;
// every in-tree caller's succ forest is NONE-gated clean -- junk ids
// die at the client).
// phis_of_block is calculate_phi_placements's forest; events_of_block
// rows are the client streams. Phi def sites are [site_count,
// site_count + n_phis): the client reserves that id range.
//
// THE TWO TABLE-DRIVEN REWRITES of the hand-rolled walk (same outputs,
// better complexity -- the round-thirteen protocol):
//   * THE EDGE BIJECTION, USED AS A MAP: the graph-taking
//     make_finv_edges_bijection call hands back BOTH the positional
//     pred rows AND the bijection bij[slot] = the linear source-edge
//     index owning that slot; inverted ONCE into slot_of_edge (one big
//     array, one pass over bij), every succ-slot -> pred-entry
//     question is a pure lookup (entry = slot_of_edge[e] - the
//     target's row begin) -- no per-target cursor fill, no pred-row
//     scan, and duplicate edges are deterministic: the i-th repeated
//     edge owns the i-th duplicate slot (the old search seeded only
//     the LAST match and left earlier dup slots unseeded).
//   * THE VERSION-STACK ARENA: one big array of pushes ({var, site,
//     prev}) with head[v]/depth[v] tables -- the arena doubles as the
//     undo log (a pop restores head from the popped slot's prev), so
//     the per-var stack vectors AND the separate undo vector die: one
//     exact allocation instead of var_count + 1 growing ones.
template <version_t version_v, class Rid = std::span<const uintlen_t>,
          class Rsu = std::span<const uintlen_t>,
          class Rph = std::span<const uintlen_t>>
MJZ_CX_FN ssa_renaming_t<version_v>
rename_ssa(uintlen_t var_count, uintlen_t site_count, const Rid &idom_of_block,
           const graph_ns::basic_forest_t<version_v, Rsu> &succs_of_block,
           const graph_ns::basic_forest_t<version_v, Rph> &phis_of_block,
           const auto &events_of_block) noexcept {
  ssa_renaming_t<version_v> ret{};
  const uintlen_t nb = uintlen_t(std::ranges::size(idom_of_block));
  if (!nb)
    return ret;
  // the child rows, derived here from idom: the SAME construction every
  // caller's own dom_tree used (identical rows, identical order -- so
  // everything keyed on the walk order is what the CSR era pinned).
  // A NAMED local: the rows view captures the forest's own iterators.
  const graph_ns::basic_forest_t<version_v, std::vector<uintlen_t>> dom_forest =
      graph_ns::make_dominator_forest_given_dominators<version_v>(
          idom_of_block);
  auto dom_rows = dom_forest.range();
  auto succ_rows = succs_of_block.range();
  auto phi_rows = phis_of_block.range();
  asserts(uintlen_t(std::ranges::size(succ_rows)) == nb);
  asserts(uintlen_t(std::ranges::size(phi_rows)) == nb);
  // -- THE EDGE MAP, from the forest's own inverse-bijection member:
  // one call hands back BOTH the positional pred rows (the
  // forward-fill inverse of the succ forest -- fn.preds' discipline,
  // the phi entries' edge identity) AND the bijection bij[slot] = the
  // LINEAR source-edge index owning that slot. Inverted ONCE below:
  // slot_of_edge[e] = the inverse slot forward edge e OWNS, and the
  // seeding walk's succ-slot -> pred-entry question is entry =
  // slot_of_edge[e] - the target's row begin -- a pure lookup, O(1)
  // per slot, no cursor fill and no pred-row scan; duplicates
  // deterministic (the i-th repeated edge owns the i-th duplicate
  // slot).
  const auto [preds_inv, bij] = succs_of_block.make_inv_ibij();
  auto pred_rows = preds_inv.range();
  auto phis_block_ord = phis_of_block.basic_index_range();
  asserts(uintlen_t(std::ranges::size(pred_rows)) == nb);
  std::vector<uintlen_t> slot_of_edge(bij.size(), ssa_none_v);
  for (uintlen_t i = 0; i < bij.size(); ++i)
    slot_of_edge[bij[i]] = i;
  for (uintlen_t b = 0; b < nb; ++b) {
    const uintlen_t d = idom_of_block[b];
    asserts(d == ssa_none_v || d == b || d < nb); // the idom vocabulary
  }
  // -- phi records: (block ascending, row order); entries per pred row --
  uintlen_t n_phis = 0, n_entries = 0;
  for (uintlen_t b = 0; b < nb; ++b) {
    n_phis += uintlen_t(std::ranges::size(phi_rows[b]));
    n_entries += uintlen_t(std::ranges::size(phi_rows[b])) *
                 uintlen_t(std::ranges::size(pred_rows[b]));
  }
  ret.phi_block.reserve(n_phis);
  ret.phi_var.reserve(n_phis);
  ret.phi_def_site.reserve(n_phis);
  ret.phi_entry_begin.reserve(n_phis + 1);
  ret.phi_entry_pred.assign(n_entries, ssa_none_v);
  ret.phi_entry_def.assign(n_entries, ssa_none_v);
  {

    uintlen_t ord = 0, ent = 0;
    for (uintlen_t b = 0; b < nb; ++b) {
      for (uintlen_t v : phi_rows[b]) {
        ret.phi_block.push_back(b);
        ret.phi_var.push_back(v);
        ret.phi_def_site.push_back(site_count + ord++);
        ret.phi_entry_begin.push_back(ent);
        ent += uintlen_t(std::ranges::size(pred_rows[b]));
      }
    }
    ret.phi_entry_begin.push_back(ent);
    asserts(ent == n_entries);
  }
  ret.reaching_def.assign(site_count + n_phis, ssa_none_v);
  ret.def_ordinal.assign(site_count + n_phis, ssa_none_v);
  // -- THE VERSION-STACK ARENA, one big array: push p records
  // {var, site, prev}, prev being the var's head BEFORE the push, so a
  // pop restores it from the slot itself -- the arena IS the undo log.
  // head[v] is the live top (ssa_none_v = empty), depth[v] the classic
  // stack-depth the ordinals read. The size is the tight bound: every
  // phi def and every def event is counted up front (a block the walk
  // never visits only overcounts, never undercounts).
  uintlen_t total_pushes = n_phis;
  for (uintlen_t b = 0; b < nb; ++b)
    for (const ssa_event_t &ev : events_of_block[b])
      total_pushes += uintlen_t(ev.kind == ssa_def_v);
  struct push_t {
    uintlen_t var, site, prev;
  };
  std::vector<push_t> arena(total_pushes);
  std::vector<uintlen_t> head(var_count, ssa_none_v);
  std::vector<uintlen_t> depth(var_count, 0);
  uintlen_t pushed = 0;
  ret.visit_order.reserve(nb);
  auto top_site = [&](uintlen_t v) noexcept {
    return head[v] == ssa_none_v ? ssa_none_v : arena[head[v]].site;
  };
  auto push = [&](uintlen_t v, uintlen_t site) noexcept {
    arena[pushed] = {v, site, head[v]};
    head[v] = pushed;
    ++depth[v];
    ++pushed;
  };
  struct frame_t {
    uintlen_t block, child_idx, undo_len;
  };
  std::vector<frame_t> frames{};
  frames.reserve(nb);
  auto process = [&](uintlen_t b) noexcept {
    ret.visit_order.push_back(b);
    // phi defs first: they are the block head (the phis-first invariant)
    for (const uintlen_t phi : phis_block_ord[b].iota()) {
      const uintlen_t v = ret.phi_var[phi];
      const uintlen_t site = ret.phi_def_site[phi];
      ret.def_ordinal[site] = depth[v];
      push(v, site);
    }
    // client events in program order
    for (const ssa_event_t &ev : events_of_block[b]) {
      if (ev.kind == ssa_use_v) {
        ret.reaching_def[ev.site] = top_site(ev.var);
      } else {
        ret.def_ordinal[ev.site] = depth[ev.var];
        push(ev.var, ev.site);
      }
    }
    // seed successor phis: the value at the END of this block is the
    // stack top now; it arrives along every succ slot, and the
    // inverted bijection names each slot's OWN pred-row entry by pure
    // lookup -- duplicate edges seed their own duplicate slots (the
    // i-th repeated edge takes the i-th dup slot; the old per-phi
    // search seeded only the last match)
    uintlen_t e = uintlen_t(succs_of_block.nodes_index[b]);
    for (uintlen_t s : succ_rows[b]) {
      const uintlen_t entry = slot_of_edge[e] - preds_inv.nodes_index[s];
      asserts(entry < uintlen_t(std::ranges::size(pred_rows[s])));
      for (const uintlen_t phi : phis_block_ord[s].iota()) {
        const uintlen_t at = ret.phi_entry_begin[phi] + entry;
        ret.phi_entry_pred[at] = b;
        ret.phi_entry_def[at] = top_site(ret.phi_var[phi]);
      }
      ++e;
    }
  };
  // the frame's undo mark is the push count BEFORE the block is
  // processed, so exiting unwinds the block's OWN pushes too -- the
  // old walk's `pushed`-count epilogue, as one integer per frame.
  // THE ROOT WALK: every idom-self node starts a dominator TREE, and
  // each tree is walked with its own frame stack (the inner while
  // unwinds the whole subtree before the next root starts -- stacks
  // are empty at every root, the virtual-root semantics). Roots ascend;
  // idom-NONE nodes are nobody's children and no tree's root, so they
  // are never walked at all.
  for (uintlen_t root = 0; root < nb; ++root) {
    if (idom_of_block[root] != root)
      continue;
    const uintlen_t frame_base = uintlen_t(frames.size());
    const uintlen_t mark = pushed;
    process(root);
    frames.push_back({root, 0, mark});
    while (frames.size() > frame_base) {
      frame_t &fr = frames.back();
      auto ch = dom_rows[fr.block];
      if (fr.child_idx < uintlen_t(std::ranges::size(ch))) {
        const uintlen_t next = ch[intlen_t(fr.child_idx++)];
        const uintlen_t child_mark = pushed;
        process(next);
        frames.push_back({next, 0, child_mark});
      } else {
        const uintlen_t undo_len = fr.undo_len;
        frames.pop_back();
        while (pushed > undo_len) {
          const push_t p = arena[pushed - 1];
          head[p.var] = p.prev;
          --depth[p.var];
          --pushed;
        }
      }
    }
  }
  return ret;
}

// ---- reflow: the generic rebuild-with-removal plan -------------------------
// The flat-code-vector rebuild every SSA-shaped pass hand-rolls: some
// instructions die (keep[i] = 0), some blocks gain head instructions
// (head_count[b], the phi placeholders), some survivors gain trailing
// insertions (after_count[i], mem2reg's zero-inits after an Alloc --
// counted only where keep != 0). The plan is the pure index math: new
// block ranges and the old->new map; the client walks it to emit real
// instructions. old_to_new[i] = ssa_none_v exactly when keep[i] = 0.
template <version_t version_v> struct reflow_plan_t {
  std::vector<uintlen_t> new_begin{};
  std::vector<uintlen_t> new_end{};
  std::vector<uintlen_t> old_to_new{};
  uintlen_t total{};
};

template <version_t version_v>
MJZ_CX_FN reflow_plan_t<version_v>
calculate_reflow_plan(const auto &old_begin, const auto &old_end,
                      const auto &keep, const auto &head_count,
                      const auto &after_count) noexcept {
  const uintlen_t nb = uintlen_t(std::ranges::size(old_begin));
  const uintlen_t old_total = uintlen_t(std::ranges::size(keep));
  asserts(std::ranges::size(old_end) == std::ranges::size(old_begin));
  asserts(std::ranges::size(head_count) == std::ranges::size(old_begin));
  asserts(std::ranges::size(after_count) == keep.size());
  reflow_plan_t<version_v> ret{};
  ret.new_begin.reserve(nb);
  ret.new_end.reserve(nb);
  ret.old_to_new.assign(old_total, ssa_none_v);
  uintlen_t w = 0;
  for (uintlen_t b = 0; b < nb; ++b) {
    ret.new_begin.push_back(w);
    w += uintlen_t(head_count[b]);
    for (uintlen_t i = uintlen_t(old_begin[b]); i < uintlen_t(old_end[b]);
         ++i) {
      if (!keep[i])
        continue;
      ret.old_to_new[i] = w;
      ++w;
      w += uintlen_t(after_count[i]);
    }
    ret.new_end.push_back(w);
  }
  ret.total = w;
  return ret;
}

// ---- the multi-branch lowering: N preds -> a binary merge chain ------------
// For a binary-phi IR (this tree's), an N-pred join is lowered BEFORE SSA
// into a right-leaning chain of fresh 2-pred blocks:
//     preds p0 p1 p2 .. p(k-1) of b
//     ->  p0 -> b,  p1,p2 -> C0,  C0,p3 -> C1,  .. C(k-4),p(k-1) -> C(k-3) -> b
// (the pred_norm rewrite, expressed once as data). chain_count = k-2;
// chain block c targets b when c+1 == chain_count, else chain c+1; the
// client assigns the fresh block ids. redirect_pred/redirect_chain pair
// up: pred p_j (j >= 1) retargets its b-edge to chain redirect_chain[j].
// The N-ary phi RECORDS of rename_ssa never need this -- an N-ary-phi IR
// reads them directly -- but every binary IR does, so the shape lives
// here rather than in one client.
template <version_t version_v> struct merge_chain_plan_t {
  uintlen_t block{};       // the >2-pred join being split
  uintlen_t chain_count{}; // fresh 2-pred chain blocks (k - 2)
  std::vector<uintlen_t> redirect_pred{};
  std::vector<uintlen_t> redirect_chain{};
};

template <version_t version_v>
MJZ_CX_FN merge_chain_plan_t<version_v>
calculate_merge_chain_plan(uintlen_t block, const auto &preds_row) noexcept {
  const uintlen_t k = uintlen_t(std::ranges::size(preds_row));
  merge_chain_plan_t<version_v> ret{};
  ret.block = block;
  ret.chain_count = k >= 2 ? k - 2 : 0;
  if (k <= 2)
    return ret;
  for (uintlen_t j = 1; j < k; ++j) {
    ret.redirect_pred.push_back(uintlen_t(preds_row[j]));
    ret.redirect_chain.push_back(j <= 2 ? 0 : j - 2);
  }
  return ret;
}

}; // namespace mjz::ssa_ns

#endif // MJZ_SRC_GRAPH_ssa_rename_FILE_
