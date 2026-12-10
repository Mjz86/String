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
// caller's An hub already owns. THE WALK is the ssa family's own
// callback engine ( graph_ns::rename_ssa , ssa.hpp ) -- the hand
// written engine , UNTOUCHED : the table face rides it , the callbacks
// push or set values in the pre-reserved result vectors , so the
// Cytron walk exists ONCE and the tables are one adapter , not a
// second implementation . everything the engine asks for is derived
// here ( the dominator forest over the SAME idom array -- the exact
// construction every in-tree caller 's own dom_tree used ; the write
// budget -- the phi defs plus the def events , the same scan the old
// table face paid for its own arena ; the positional pred rows and
// the succ-to-pred edge bijection from the succ forest 's own
// make_inv_bij -- fn.preds' discipline , so a phi entry's index in its
// row keeps its edge-identity meaning ).
//
// THE ROOTS are the idom-SELF nodes (the analysis's entry mark): the
// walk starts from each of them, ASCENDING -- node 0 is not special (an
// entry need not be 0, and 0 need not be an entry), and a multi-entry
// idom walks EVERY entry's subtree, each with empty stacks (exactly the
// virtual-root model: the invisible root defines nothing, so each entry
// starts fresh). idom-NONE nodes -- blocks the analysis never reached
// -- are nobody's children and are NEVER walked: their events keep
// their client-side pre-SSA state, the same root discipline the
// dominator-interval kernel applies (the idom-self nodes drive the DFS
// there too). This is why the walk takes no entry parameter: the root
// set IS derivable, from idom, and no single-entry assumption rides
// anywhere.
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
// itself (make_inv_bij: csr.hpp's forward-fill inverse -- sources
// ascending, slot order within a source, exactly fn.preds' discipline
// -- so a phi entry's index in its row keeps its edge-identity
// meaning; the caller no longer passes the rows it built, and the
// consistency the parameter used to demand is now a construction).
// Duplicate edges are deterministic: the i-th repeated edge owns the
// i-th duplicate slot (the walk's pred-row slots are positional, and
// the bijection names each slot's OWN edge by pure lookup).
// phis_of_block is calculate_phi_placements's forest; events_of_block
// rows are the client streams ( the ssa_ns event kind face , adapted
// to the engine's callback event face by one views::transform ) . Phi
// def sites are [site_count, site_count + n_phis): the client reserves
// that id range.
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
  // the dominator child rows , derived here ( the SAME construction
  // every caller 's own dom_tree used : the backward fill of
  // make_forest_given_parents_inluses over the flat idom array ) --
  // handed to the engine as it asks .
  const graph_ns::basic_forest_t<version_v, std::vector<uintlen_t>> dom_forest =
      graph_ns::make_dominator_forest_given_dominators<version_v>(
          idom_of_block);
  auto succ_rows = succs_of_block.range();
  auto phi_rows = phis_of_block.range();
  asserts(uintlen_t(std::ranges::size(succ_rows)) == nb);
  asserts(uintlen_t(std::ranges::size(phi_rows)) == nb);
  // -- THE EDGE MAP, from the forest's own inverse-bijection member:
  // one call hands back BOTH the positional pred rows AND the
  // succ-edge-to-pred-edge bijection the engine wants ( bij [ succ
  // edge ] = the linear source-edge index owning that slot -- the
  // make_inv_bij ( ... , false ) direction ) -- the engine's slot
  // arithmetic is a pure lookup, and duplicates are deterministic .
  const auto [preds_inv, bij] = succs_of_block.make_inv_bij(nb, false);
  auto pred_rows = preds_inv.range();
  asserts(uintlen_t(std::ranges::size(pred_rows)) == nb);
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
  ret.visit_order.reserve(nb);
  // -- THE WRITE BUDGET ( the engine 's arena sizing ) : the def
  // events -- the engine adds the phi defs itself , so this counts the
  // writes only ( the same scan the old table face paid for its own
  // arena ; a block the walk never visits only overcounts , never
  // undercounts ) .
  uintlen_t write_count = 0;
  for (uintlen_t b = 0; b < nb; ++b)
    for (const ssa_event_t &ev : events_of_block[b])
      write_count += uintlen_t(ev.kind == ssa_def_v);
  // -- THE ORDINALS , from the engine 's own push / pop log : the log
  // IS the version stack ( every push is a def , every pop an unwind ) ,
  // so a depth counter maintained in the callbacks answers the classic
  // stack-depth ordinal at each push -- no second stack machinery .
  std::vector<uintlen_t> depth(var_count, 0);
  // -- THE EVENT FACE : the engine reads { source , var , reads ,
  // writes } events ; the ssa_ns kind face is one views::transform
  // away ( the kind IS the read / write pair ) .
  struct event_face_t {
    uintlen_t source_index;
    uintlen_t var_index;
    bool reads;
    bool writes;
  };
  auto events_face =
      events_of_block | std::views::transform([](auto &&events_row) noexcept {
        return std::forward<decltype(events_row)>(events_row) |
               std::views::transform([](const ssa_event_t &ev) noexcept {
                 return event_face_t{ev.site, ev.var, ev.kind == ssa_use_v,
                                     ev.kind == ssa_def_v};
               });
      });
  // -- THE ENGINE , filling the pre-reserved tables through callbacks :
  // the tables are the walk 's whole output , one adapter over the one
  // walk . the scratch is one exact allocation ( the engine sizes it ,
  // restores it ) .
  std::vector<uintlen_t> scratch{};
  graph_ns::rename_ssa<version_v>(
      scratch, var_count, site_count, write_count, idom_of_block, dom_forest,
      succs_of_block, preds_inv, bij, phis_of_block, events_face,
      /*set_phi_source : the phi 's own reaching def is not a table
        ( a phi def site 's reaching_def stays ssa_none_v ) */
      [](uintlen_t, uintlen_t, uintlen_t, uintlen_t, uintlen_t) noexcept {},
      /*set_phi_slot : the pred 's end-of-block stack top lands in the
        slot 's OWN entry ( pred identity + reaching def ) */
      [&](uintlen_t phi, uintlen_t slot, uintlen_t, uintlen_t, uintlen_t from,
          uintlen_t, uintlen_t reach, uintlen_t) noexcept {
        const uintlen_t at = ret.phi_entry_begin[phi] + slot;
        ret.phi_entry_pred[at] = from;
        ret.phi_entry_def[at] = reach;
      },
      /*set_read_source : the use 's reaching def */
      [&](uintlen_t source, uintlen_t, uintlen_t, uintlen_t reach,
          uintlen_t) noexcept { ret.reaching_def[source] = reach; },
      /*set_write_source : the ordinal comes from the push log */
      [](uintlen_t, uintlen_t, uintlen_t, uintlen_t) noexcept {},
      /*start_block : the rename-DFS pre-order , the visit contract */
      [&](uintlen_t block) noexcept { ret.visit_order.push_back(block); },
      /*children_block*/ [](uintlen_t) noexcept {},
      /*end_block*/ [](uintlen_t) noexcept {},
      /*push_log : the live depth BEFORE this push is the ordinal */
      [&](uintlen_t var, uintlen_t new_source, uintlen_t) noexcept {
        ret.def_ordinal[new_source] = depth[var]++;
      },
      /*pop_log*/
      [&](uintlen_t var, uintlen_t, uintlen_t) noexcept { depth[var]--; });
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
