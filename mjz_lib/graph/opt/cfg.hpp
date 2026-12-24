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

#ifndef MJZ_SRC_OPT_cfg_FILE_
#define MJZ_SRC_OPT_cfg_FILE_
#include "base.hpp"

MJZ_EXPORT
//
namespace mjz::graph_ns::opt_ns {

// ---------------------------------------------------------------------------
// cfg_ns: the splice pairing plan
// ---------------------------------------------------------------------------
// (NOTE, ckpt 40: the reachability flood that used to open this file
// is GONE -- the String lib's search.hpp ships the BFS since the fix
// branch (calculate_breadth_first_levels_no_parent; level != 0 IS the
// mask), so the compiler-side calculate_reachable_mask became a thin
// adapter over the lib's kernel, living in the compiler tree
// (opt/opt_generic.hpp -- the junk-entry contract is client glue the
// lib's forest BFS does not promise).

// THE SPLICE PLAN: matchings only (no chains): b absorbs its single
// successor s when s is not b, not the entry, not already paired,
// entered ONLY from b, and phi-free. The sweep rekeys the preds of
// s's successors s -> b AS IT GOES (a later pair's "entered only
// from b'" check reads the rekeyed rows), so the kernel keeps its
// own mutated copy and the client never sees it -- the client's
// final preds are recomputed from succ anyway. The plan is the two
// arrays; the rebuild (concatenating code ranges, dropping the
// absorbed blocks' terminators) is IR surgery and stays with the
// caller, as do the phi t/f rekeys (derivable: for every absorber
// pair, rekey the phis of the absorbed block's successors).
struct splice_plan_t {
  std::vector<uintlen_t> absorbed_of{}; // block -> absorber / none_v
  std::vector<uintlen_t> merges_of{};   // absorber -> absorbed / none_v
};
// THE CSR CANON : the preds arrive as the lib 's own row shape ( a
// basic_forest_t ) ; the kernel 's own MUTATED copy is ONE flat edges
// buffer over the same nodes_index ( the rekey rewrites the slots in
// place -- one allocation , no per-node little vectors ) .
template <version_t version_v = version_t{},
          class Rp = std::span<const uintlen_t>,
          class Rs = std::span<const uintlen_t>>
MJZ_CX_FN splice_plan_t
    calculate_splice_plan(const basic_forest_t<version_v, Rs> &succs_of_node,
                          const basic_forest_t<version_v, Rp> &preds_of_node,
                          uintlen_t entry, const auto &has_phi) noexcept {
  splice_plan_t ret{};
  auto succs_rows = succs_of_node.range();
  const uintlen_t nb = uintlen_t(std::ranges::size(succs_rows));
  ret.absorbed_of.assign(nb, none_v);
  ret.merges_of.assign(nb, none_v);
  // the kernel 's own mutated copy ( one flat buffer , the CSR 's own
  // layout -- the client 's rows never see the rekey )
  traversal_result_t<version_v> preds{};
  preds.nodes_index.assign(preds_of_node.nodes_index.begin(),
                           preds_of_node.nodes_index.end());
  preds.edges.assign(preds_of_node.edges.begin(), preds_of_node.edges.end());
  auto pred_rows = preds.range();
  for (uintlen_t b = 0; b < nb; ++b) {
    if (ret.absorbed_of[b] != none_v || ret.merges_of[b] != none_v)
      continue; // already in a pair this sweep
    const auto &row = succs_rows[b];
    if (row.size() != 1)
      continue; // dead (0) or multi-succ
    const uintlen_t s = uintlen_t(row[0]);
    if (s == b || s == entry)
      continue; // self-loop / entry: keep
    if (s >= nb)
      continue;
    if (ret.absorbed_of[s] != none_v || ret.merges_of[s] != none_v)
      continue;
    if (std::ranges::size(pred_rows[s]) != 1 || pred_rows[s][0] != b)
      continue;
    if (has_phi[s])
      continue;
    ret.absorbed_of[s] = b;
    ret.merges_of[b] = s;
    for (const auto &tt : succs_rows[s]) { // rekey preds of s's succs
      const uintlen_t t = uintlen_t(tt);
      if (t >= nb)
        continue;
      // the flat rekey : the row 's slots ARE the nodes_index window
      // ( range ( ) is a const view -- the mutation rides the array ;
      // the LAST row 's end is the edges count , the lib 's own
      // BEGIN-only nodes_index discipline )
      const uintlen_t row_end = t + 1 < nb ? uintlen_t(preds.nodes_index[t + 1])
                                           : uintlen_t(preds.edges.size());
      for (uintlen_t i = preds.nodes_index[t]; i < row_end; ++i)
        if (preds.edges[i] == s)
          preds.edges[i] = b;
    }
  }
  return ret;
}

// ---------------------------------------------------------------------------
// cfg_ns::region_uses_escape: does anything OUTSIDE the region
// read a value defined INSIDE it?
// ---------------------------------------------------------------------------
// def_site_of_var[v] = the site defining v (none_v when none);
// args_of_site[s] = site s's operand vars, ANY order. A use at a
// site outside [lo, hi) of a var whose def site is inside [lo,
// hi) escapes: the value would not exist on a path that skips
// the region. jthread's elbow-leak scan, stated for any IR --
// the FIRST scan of the walk is order-free (a boolean OR).
MJZ_CX_FN bool region_uses_escape(const auto &def_site_of_var,
                                  const auto &args_of_site, uintlen_t lo,
                                  uintlen_t hi) noexcept {
  const uintlen_t n_sites = uintlen_t(std::ranges::size(args_of_site));
  const uintlen_t n_vars = uintlen_t(std::ranges::size(def_site_of_var));
  for (uintlen_t s = 0; s < n_sites; ++s) {
    if (lo <= s && s < hi)
      continue; // uses inside the region are fine
    for (const auto &vv : args_of_site[s]) {
      const uintlen_t v = uintlen_t(vv);
      if (v >= n_vars)
        continue;
      const uintlen_t d = uintlen_t(def_site_of_var[v]);
      if (d != none_v && lo <= d && d < hi)
        return true; // a region-local def read outside
    }
  }
  return false;
}

}; // namespace mjz::graph_ns::opt_ns
#endif // MJZ_SRC_OPT_cfg_FILE_
