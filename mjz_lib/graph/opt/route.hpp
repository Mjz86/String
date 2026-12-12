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

#ifndef MJZ_SRC_OPT_route_FILE_
#define MJZ_SRC_OPT_route_FILE_
#include "../use_lists.hpp"
#include "base.hpp"

MJZ_EXPORT
//
namespace mjz::graph_ns::opt_ns {

// ---------------------------------------------------------------------------
// route_ns: the supplier-routing fixpoint (tail duplication's mini
// SSA construction), generic over arity
// ---------------------------------------------------------------------------
// THE CONTRACT. Two SOURCE regions (0 and 1) supply a value; every
// block reads it from SOME supplier: the source that dominates it,
// or a phi BORN at a join of routes. Inputs: pred rows (RAW, any
// arity), the blocks that are DEAD to the routing (the duplicated
// tail and its preds -- client policy), a dominance mask per
// source (a block dominated by exactly one source reads it
// outright), and MAX_JOIN_ARITY -- the phi arity the client's IR
// can spell (the 2-arg IR passes 2; an N-ary-phi IR passes its
// own bound; the founding rule: the kernel never assumes two).
// The fixpoint (the worklist driver: a block is READY once its
// last pending pred resolves, the successor transpose wakes
// exactly those blocks, trailing sweep pending -> dead for
// cycles) resolves, per block: a pending pred blocks it; no
// preds / a dead pred / more preds than the arity bound -> dead
// (no phi possible there); one pred or all preds on ONE route ->
// inherit it; else a phi is BORN at the join (site id 2+k, pred
// order preserved). OUTPUT: route[b] = route_dead_v | 0 | 1 |
// 2+site, and the born sites -- their blocks and their pred
// routes at birth -- in creation order (the moment the last
// pending pred resolved, the wake order): the order the client
// must mint their phis. A site's OWN pred list is the input row
// preds[site_block[k]] verbatim (the birth snapshot only the
// ROUTES need); an out-of-range pred is dead to the routing
// (route's own junk rule, NOT a skip).
inline constexpr uintlen_t route_pending_v = uintlen_t(-2);
inline constexpr uintlen_t route_dead_v = none_v;
inline constexpr uintlen_t route_born_base_v = 2;
template <version_t version_v> struct route_plan_t {
  std::vector<uintlen_t> route{};
  // per born site: its block (its pred list is the input row of
  // that block, verbatim -- the old per-site preds copy is gone)
  std::vector<uintlen_t> site_block{};
  // per born site: its preds' routes at birth, pred order -- one
  // flat CSR arena for every site's row (the old per-site
  // vector pair is gone)
  graph_ns::treversal_result_t<version_v> site_proutes{};
};
template <version_t version_v>
MJZ_CX_FN route_plan_t<version_v>
calculate_supplier_routes(const auto &preds, const auto &dead_blocks,
                          const auto &dom0, const auto &dom1,
                          uintlen_t max_join_arity) noexcept {
  route_plan_t<version_v> R{};
  const uintlen_t nb = uintlen_t(preds.size());
  R.route.assign(nb, route_pending_v);
  for (uintlen_t b = 0; b < nb; ++b) {
    if (b < dead_blocks.size() && dead_blocks[b]) {
      R.route[b] = route_dead_v;
      continue;
    }
    const bool d0 = b < dom0.size() && dom0[b];
    const bool d1 = b < dom1.size() && dom1[b];
    if (d0 && !d1)
      R.route[b] = 0;
    else if (d1 && !d0)
      R.route[b] = 1;
  }
  R.site_block.reserve(nb);
  R.site_proutes.nodes_index.reserve(nb + 1);
  R.site_proutes.edges.reserve(nb);
  // the successor transpose over the in-range pred arcs (the
  // canonical inversion kernel over filtered row views -- an
  // out-of-range pred is dead to the routing, so it wakes nobody):
  // waking a resolved block's successors on ITS resolution is the
  // old round robin's whole-space sweep, one arc at a time.
  const auto succ = graph_ns::make_basic_inv_forest<version_v>(
      std::views::iota(uintlen_t(0), nb) |
          std::views::transform([&](uintlen_t b) noexcept {
            return preds[b] | std::views::filter([&](const auto &pp) noexcept {
                     return uintlen_t(pp) < nb;
                   });
          }),
      nb);
  const auto succ_rows = succ.range();
  // the pending pred counts: a block is READY at zero (its
  // in-range preds all resolved; the resolved-at-init ones never
  // counted, the junk ones never counted).
  std::vector<uintlen_t> pending_count(nb, 0);
  for (uintlen_t b = 0; b < nb; ++b) {
    if (R.route[b] != route_pending_v)
      continue;
    for (const auto &pp : preds[b])
      if (uintlen_t(pp) < nb && R.route[uintlen_t(pp)] == route_pending_v)
        ++pending_count[b];
  }
  graph_ns::dedup_worklist_t<version_v> work{nb};
  for (uintlen_t b = 0; b < nb; ++b)
    if (R.route[b] == route_pending_v && !pending_count[b])
      work.push(b);
  while (work.has_next()) {
    const uintlen_t b = work.pop_next();
    if (R.route[b] != route_pending_v)
      continue; // resolved since it was queued (a stale wake)
    const auto &ps = preds[b];
    bool any_dead = false;
    for (const auto &pp : ps) {
      const uintlen_t p = uintlen_t(pp);
      if (p >= nb || R.route[p] == route_dead_v)
        any_dead = true; // out-of-range pred: dead to the routing
    }
    if (!ps.empty() && !any_dead && ps.size() <= max_join_arity) {
      bool all_same = true;
      for (uintlen_t k = 1; k < uintlen_t(ps.size()); ++k)
        all_same &= R.route[uintlen_t(ps[0])] == R.route[uintlen_t(ps[k])];
      if (uintlen_t(ps.size()) == 1 || all_same) {
        R.route[b] = R.route[uintlen_t(ps[0])];
      } else {
        R.site_block.push_back(b);
        R.site_proutes.nodes_index.push_back(
            uintlen_t(R.site_proutes.edges.size()));
        for (const auto &pp : ps)
          R.site_proutes.edges.push_back(R.route[uintlen_t(pp)]);
        R.route[b] = route_born_base_v + uintlen_t(R.site_block.size() - 1);
      }
    } else {
      R.route[b] = route_dead_v;
    }
    // this resolution is one more pred gone for its successors:
    // the last one wakes the block (the pending flag dedups the
    // ring against the stale wakes).
    for (const auto ss : succ_rows[b]) {
      const uintlen_t s = uintlen_t(ss);
      if (R.route[s] == route_pending_v && !--pending_count[s])
        work.push(s);
    }
  }
  for (uintlen_t b = 0; b < nb; ++b)
    if (R.route[b] == route_pending_v)
      R.route[b] = route_dead_v; // cycles among unresolved blocks
  return R;
}
// THE NEED CLOSURE. Given the born sites and the list of (route,
// value) READS the client's use scan found, compute which values
// each SOURCE must carry (need[src][val]) and which values each
// born site must merge (bvals[site], first-appearance order). The
// walk is a DFS over the born-site DAG: reading through a born
// site needs its preds' suppliers, recursively -- pushed in pred
// order so the LAST pred's closure is processed first (the
// original 2-pred emission order, generalized). The site rows
// arrive as the plan's own CSR (the born site k's pred routes =
// plan.site_proutes rows, its block = plan.site_block[k]).
// THE CSR CANON : the born site 's val rows are the lib 's own row
// shape ( a treversal_result_t -- one nodes_index + one edges array )
// , in FIRST-APPEARANCE order ( the merge order the born site must
// keep ) . THE BUILD : the walk records each ( site , val ) first
// appearance in ONE flat stream through a seen bitmatrix ( n_sites
// x n_vals bits -- the O ( 1 ) dedup the old linear row scans paid
// avg-row-length per hit for ) , then the count-prefix-fill packs
// once -- ONE exact allocation , no per-site little vectors .
template <version_t version_v>
MJZ_CX_FN void
calculate_route_needs(uintlen_t n_sources, uintlen_t n_vals,
                      const route_plan_t<version_v> &plan, const auto &reads,
                      std::vector<std::vector<char>> &need,
                      treversal_result_t<version_v> &bvals) noexcept {
  const auto &site_block = plan.site_block;
  const auto proute_rows = plan.site_proutes.range();
  const uintlen_t n_sites = uintlen_t(site_block.size());
  need.assign(n_sources, std::vector<char>(n_vals, 0));
  const size_t row_words = (size_t(n_vals) + 63) / 64;
  std::vector<uint64_t> seen(size_t(n_sites) * row_words, 0);
  auto seen_has = [&](uintlen_t k, uintlen_t v) noexcept {
    return bool(
        (seen[size_t(k) * row_words + size_t(v) / 64] >> uint64_t(v % 64)) & 1);
  };
  auto seen_set = [&](uintlen_t k, uintlen_t v) noexcept {
    seen[size_t(k) * row_words + size_t(v) / 64] |=
        (uint64_t(1) << uint64_t(v % 64));
  };
  std::vector<std::pair<uintlen_t, uintlen_t>> first{};
  for (const auto &rr : reads) {
    const uintlen_t r = uintlen_t(rr.first);
    const uintlen_t di = uintlen_t(rr.second);
    std::vector<uintlen_t> stack{r};
    while (!stack.empty()) {
      const uintlen_t x = stack.back();
      stack.pop_back();
      if (x < n_sources) {
        need[x][di] = 1;
        continue;
      }
      const uintlen_t k = x - route_born_base_v;
      if (k >= n_sites)
        continue;
      if (!seen_has(k, di)) { // the first appearance owns the slot
        seen_set(k, di);
        first.push_back({k, di});
      }
      for (const auto &pr : proute_rows[k])
        stack.push_back(uintlen_t(pr));
    }
  }
  bvals.nodes_index.assign(n_sites + 1, 0);
  for (const auto &kv : first)
    ++bvals.nodes_index[kv.first + 1];
  for (uintlen_t k = 0; k < n_sites; ++k)
    bvals.nodes_index[k + 1] += bvals.nodes_index[k];
  bvals.edges.assign(first.size(), 0);
  {
    std::vector<uintlen_t> fill(bvals.nodes_index.begin(),
                                bvals.nodes_index.end() - 1);
    for (const auto &kv : first)
      bvals.edges[fill[kv.first]++] = kv.second;
  }
  bvals.nodes_index.pop_back(); // the lib 's own BEGIN-only discipline
}

};     // namespace mjz::graph_ns::opt_ns
#endif // MJZ_SRC_OPT_route_FILE_
