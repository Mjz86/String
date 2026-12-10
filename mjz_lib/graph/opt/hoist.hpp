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

#ifndef MJZ_SRC_OPT_hoist_FILE_
#define MJZ_SRC_OPT_hoist_FILE_
#include "base.hpp"
#include "fix.hpp"
#include "inv.hpp"

MJZ_EXPORT
//
namespace mjz::opt_ns {
namespace hoist_ns {

// ---------------------------------------------------------------------------
// hoist_ns: the loop-invariant code motion plan
// ---------------------------------------------------------------------------
// THE CONTRACT. LICM's engine is inv_ns (the FIRST invariant site
// under the scan discipline); this header states the PASS shape
// around it, as pure data, once:
//   * calculate_hoist_plan -- every invariant site in the round, in
//     scan order (header FIRST -- an invariant header test is the
//     classic unswitch enabler -- then the member row), with its
//     const-dup list: an operand that is a Const DEFINED INSIDE the
//     loop is not invariant-available at the preheader, so the plan
//     duplicates it (the client mints the clone Const; the original
//     would not dominate the hoist point).
//   * run_hoist_rounds -- the fixpoint driver: the client's
//     build_fn recomputes its def tables after every round (a
//     hoist removes a def from the loop, which can make more
//     operands invariant); the rounds stop at the cap (the minijzc
//     pass's own 10) or the quiet round.
// THE ELIGIBILITY MASK stays client policy (purity, the trap
// discipline: a Div/Mod needs a constant divisor outside {0,-1}
// because nt proofs are control-flow-sensitive -- hoisting out of
// the guarded region breaks the proof's premise; no arena/stdin/
// call ops). The kernel never sees an opcode.
// THEORY. Hoisting moves work to the preheader: it executes ONCE,
// before the loop, even when the body would have run it zero times
// -- sound only for PURE sites with every operand invariant (absent,
// const, or defined outside by a def DOMINATING the preheader --
// inv_ns's own test). The one-site-at-a-time discipline the pass
// used is the incremental fixpoint; the plan is the SAME fixpoint
// with the batch stated at once: a round's plan is exactly the set
// the pass would have found by rescanning after each single hoist,
// BECAUSE removing site s from the loop only un-blocks sites whose
// operands transit through s (invariant monotonicity -- the plan
// order is the apply order, dominance never regresses).
struct hoist_plan_t {
  // the sites to hoist, in scan order: (block, site)
  std::vector<std::pair<uintlen_t, uintlen_t>> sites{};
  // per planned site: the operand ids that must be const-DUPED
  // (a Const defined INSIDE the loop -- the preheader clone)
  std::vector<std::vector<uintlen_t>> dup_args{};
};

template <version_t version_v>
MJZ_CX_FN hoist_plan_t calculate_hoist_plan(
    const auto &loop_row, uintlen_t header, uintlen_t preheader,
    const auto &in_loop, const auto &def_block_of_var, const auto &const_mask,
    const auto &dom_begin, const auto &dom_end, const auto &sites_of_block,
    const auto &args_of_site, const auto &eligible) noexcept {
  hoist_plan_t P{};
  const uintlen_t n_vars = uintlen_t(def_block_of_var.size());
  const uintlen_t n_blocks = uintlen_t(in_loop.size());
  auto dominates = [&](uintlen_t d, uintlen_t s) noexcept {
    if (d >= n_blocks || s >= n_blocks)
      return false;
    if (dom_begin[d] == 0 || dom_begin[s] == 0)
      return false;
    return dom_begin[d] <= dom_begin[s] && dom_end[d] >= dom_end[s];
  };
  auto invariant = [&](uintlen_t v) noexcept {
    if (v == none_v)
      return true;
    if (v >= n_vars)
      return false;
    const uintlen_t d = uintlen_t(def_block_of_var[v]);
    if (d == none_v)
      return false;
    if (const_mask[v])
      return true; // a Const's VALUE is position-independent
    if (in_loop[d])
      return false; // defined inside: not invariant
    return dominates(d, preheader);
  };
  const uintlen_t row_len = uintlen_t(std::ranges::size(loop_row));
  for (uintlen_t bi = 0; bi <= row_len; ++bi) {
    const uintlen_t B = (bi == 0) ? header : uintlen_t(loop_row[bi - 1]);
    if (bi > 0 && B == header)
      continue; // the row may carry the header itself (the loop CSR's
                // own [header]|[back-edge preds]|[rest] discipline) --
                // it is already scanned once at bi == 0; a second pass
                // would plan its sites TWICE (the batch applies every
                // planned site, and the duplicate's index goes stale
                // after the first apply)
    if (B >= n_blocks)
      continue;
    for (const auto &ss : sites_of_block[B]) {
      const uintlen_t s = uintlen_t(ss);
      if (!eligible[s])
        continue;
      bool ok = true;
      std::vector<uintlen_t> dups{};
      for (const auto &vv : args_of_site[s]) {
        const uintlen_t v = uintlen_t(vv);
        ok &= invariant(v);
        if (!ok)
          break;
        // a const operand defined INSIDE the loop needs the dup
        if (v != none_v && v < n_vars && const_mask[v] &&
            uintlen_t(def_block_of_var[v]) < n_blocks &&
            in_loop[uintlen_t(def_block_of_var[v])])
          dups.push_back(v);
      }
      if (ok) {
        P.sites.push_back({B, s});
        P.dup_args.push_back(std::move(dups));
      }
    }
  }
  return P;
}

// ---------------------------------------------------------------------------
// the round driver: the hoist fixpoint
// ---------------------------------------------------------------------------
// THE CONTRACT. One call drives the whole pass: each round rebuilds
// the client's tables (build_fn returns BOTH -- the def table and
// the const mask, one scan), computes the plan over them, and the
// apply_fn commits it (the client's surgery). Rounds repeat while
// the plan is non-empty and the cap holds. The return mirrors
// fix_ns's discipline (rounds that moved something; a quiet first
// round is zero rounds).
// THEORY. Each applied plan is one stratum of the invariant
// closure: after it commits, the defs it removed from the loop can
// only make MORE operands invariant, so the next plan is a superset
// of what remains -- monotone, terminating at the empty plan (the
// cap bounds the pathological shapes).
struct hoist_result_t {
  uintlen_t rounds{}; // rounds with a non-empty plan
  uintlen_t hoists{}; // total planned sites applied
};

// the client packing: build_fn returns BOTH tables from one scan
// (the def table and the const mask ride one pass over the instrs
// -- the minijzc pass's own discipline).
template <version_t version_v, class Build_fn, class Apply_fn>
MJZ_CX_FN hoist_result_t run_hoist_rounds(
    const auto &loop_row, uintlen_t header, uintlen_t preheader,
    const auto &in_loop, const Build_fn &build_fn, const Apply_fn &apply_fn,
    uintlen_t max_rounds, const auto &dom_begin, const auto &dom_end,
    const auto &sites_of_block, const auto &args_of_site,
    const auto &eligible) noexcept {
  hoist_result_t R{};
  for (uintlen_t r = 0; r < max_rounds; ++r) {
    auto [def_block_of_var, const_mask] = build_fn();
    const hoist_plan_t P = calculate_hoist_plan<version_v>(
        loop_row, header, preheader, in_loop, def_block_of_var, const_mask,
        dom_begin, dom_end, sites_of_block, args_of_site, eligible);
    if (P.sites.empty())
      break; // quiet: the loop is empty of invariant sites
    apply_fn(P);
    ++R.rounds;
    R.hoists += uintlen_t(P.sites.size());
  }
  return R;
}

}; // namespace hoist_ns
} // namespace mjz::opt_ns
#endif // MJZ_SRC_OPT_hoist_FILE_
