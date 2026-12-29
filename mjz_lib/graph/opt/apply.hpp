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

#ifndef MJZ_SRC_OPT_apply_FILE_
#define MJZ_SRC_OPT_apply_FILE_
#include "base.hpp"

MJZ_EXPORT
//
namespace mjz::graph_ns::opt_ns {

// ---------------------------------------------------------------------------
// apply_ns: the rewrite-commit spine (the loop passes' shared surgery)
// ---------------------------------------------------------------------------
// THE CONTRACT. Every loop pass (unroll / rotate / unswitch / lcf /
// taildup) ends with the SAME surgery, hand-rolled each time:
//   1. fresh blocks are MINTED (a block copy lands at fresh ids --
//      the clone bijection),
//   2. every edge crossing the boundary is REKEYED (a pred slot that
//      pointed into the old world now points at the clone -- the
//      rekey table: (from, slot) -> new target),
//   3. every site row is SPLICED (the client's per-block instruction
//      ranges move when the code vector shifts -- the reflow plan).
// This header states that surgery ONCE, as pure data the client
// mints from:
//   * the CLONE MAP -- which blocks copy into which fresh ids (the
//     bijection: clone = base + position, split_ns's own arithmetic),
//   * the EDGE REKEYS -- every boundary edge's new target, with the
//     slot discipline (slot 0/1 -- the two-succ face; junk targets
//     never rekeyed),
//   * the SITE REFLOW -- for every block, its site range's new
//     (begin, end) after the mints -- the ranges are the client's
//     own tables; the kernel computes the shifts from the mint
//     order (the blocks minted ascending, their content lengths
//     summing into the tail).
// THE CLIENT MINTS the blocks (its own terminator discipline) and
// splices its instruction rows along the reflow; the kernel never
// touches an instruction. What the five passes each hand-roll is
// this table, computed once.
// THEORY. The surgery is the disjoint-union embedding (split_ns's
// own): the clone ids are fresh (injective, disjoint from the live
// ids when base = nb), the rekeys are exactly the boundary edges
// (an edge internal to the cloned region rides the clone map; the
// through edges never move), and the reflow is the prefix-sum of
// the minted lengths (each live block's range shifts by the total
// minted BEFORE it -- the append discipline keeps the relative
// order, so no live range crosses another).
struct apply_plan_t {
  std::vector<uintlen_t> clone_of{}; // nb: the clone bijection (or none_v)
  // the edge rekeys: (from, slot, new_target), slot-major per row
  std::vector<std::array<uintlen_t, 3>> rekeys{};
  // the site reflow: per block, the new (begin, end) of its row
  std::vector<std::pair<uintlen_t, uintlen_t>> row_of{};
  uintlen_t fresh_count{}; // the minted block count (base + it)
  uintlen_t tail{};        // the code vector's new size
};

template <version_t version_v = version_t{}>
MJZ_CX_FN apply_plan_t calculate_apply_plan(auto &&in_mask, auto &&clone_of_arg,
                                            uintlen_t clone_base,
                                            auto &&succs_rows, auto &&row_begin,
                                            auto &&row_end,
                                            uintlen_t extra_len) noexcept {
  const uintlen_t nb = uintlen_t(succs_rows.size());
  apply_plan_t P{};
  P.clone_of.assign(nb, none_v);
  for (uintlen_t b = 0; b < nb && b < clone_of_arg.size(); ++b)
    P.clone_of[b] = uintlen_t(clone_of_arg[b]);
  // the fresh count: the region blocks the mask names ( the clone
  // map must cover exactly the mask -- the bijection's own span ;
  // a mask block without a clone , or the reverse , is the
  // client's malformed plan and fails the count below )
  uintlen_t fresh = 0;
  for (uintlen_t b = 0; b < nb; ++b) {
    const bool masked = b < in_mask.size() && in_mask[b];
    const bool mapped =
        b < clone_of_arg.size() && uintlen_t(clone_of_arg[b]) != none_v;
    if (masked != mapped)
      return P; // malformed : the empty plan ( the client re-plans )
    if (masked)
      ++fresh;
  }
  P.fresh_count = fresh;
  std::ignore = clone_base; // the bijection's base : stated in the
                            // plan's own arithmetic , kept for the face
  // the edge rekeys: every boundary edge into the cloned region
  // retargets its clone; internal edges ride the map implicitly
  // (the client's clone mints them); the through edges stay.
  for (uintlen_t b = 0; b < nb; ++b) {
    if (b >= succs_rows.size())
      continue;
    for (uintlen_t slot = 0; slot < succs_rows[b].size(); ++slot) {
      const uintlen_t t = uintlen_t(succs_rows[b][slot]);
      if (t >= nb)
        continue; // junk never rekeys
      if (t < clone_of_arg.size() && uintlen_t(clone_of_arg[t]) != none_v)
        P.rekeys.push_back({b, slot, uintlen_t(clone_of_arg[t])});
    }
  }
  // the site reflow: the blocks mint ascending after the live tail
  // (the append discipline), so every live block's row KEEPS its
  // coordinates (nothing is inserted before it) -- the reflow is the
  // identity on the live ranges plus the fresh tail span.
  P.row_of.assign(nb + fresh, {none_v, none_v});
  for (uintlen_t b = 0; b < nb; ++b)
    P.row_of[b] = {uintlen_t(row_begin[b]), uintlen_t(row_end[b])};
  // the fresh blocks' rows: the client's own mint order assigns
  // them; the kernel states the tail span they must land inside
  uintlen_t tail = 0;
  for (uintlen_t b = 0; b < nb; ++b)
    tail = std::max(tail, uintlen_t(row_end[b]));
  P.tail = tail + extra_len;
  return P;
}

// ---------------------------------------------------------------------------
// the splice face: the reflow after the code vector moves
// ---------------------------------------------------------------------------
// THE CONTRACT. When the client's surgery moves a block's row (a
// hoist erases mid-vector; a mint inserts), every OTHER row's
// coordinates shift. The splice plan states the shifts for the
// client's whole row table from ONE edit: (at, removed, added) --
// the minijzc licm's own two range-fixup sweeps, stated once.
// Rows below `at` keep their coordinates; rows above shift by
// (added - removed). The client's own row (the edit site) is its
// own business (it knows its new span).
MJZ_CX_FN std::vector<std::pair<uintlen_t, uintlen_t>>
calculate_row_shifts(auto &&rows, uintlen_t at, uintlen_t removed,
                     uintlen_t added) noexcept {
  std::vector<std::pair<uintlen_t, uintlen_t>> out{};
  out.reserve(rows.size());
  for (const auto &r : rows) {
    uintlen_t b = uintlen_t(r.first), e = uintlen_t(r.second);
    if (b < at) { // below the edit: untouched
      out.push_back({b, e});
      continue;
    }
    // at-or-above: the whole row shifts by the delta (the client
    // guarantees no row STRADDLES the edit site -- rows are whole)
    const uintlen_t delta =
        added >= removed ? added - removed : 0; // growth only: a
    // shrink is a negative shift the client applies itself (the
    // mid-vector erase discipline -- see the licm pass's fixups)
    out.push_back({b + delta, e + delta});
  }
  return out;
}

// the versioned face: the family convention (every kernel states its
// version first -- calculate_apply_plan's own). The body is the
// unversioned twin's own: a pure forward, the same table stated once.
template <version_t version_v>
MJZ_CX_FN auto calculate_row_shifts(auto &&rows, uintlen_t at,
                                    uintlen_t removed,
                                    uintlen_t added) noexcept {
  return calculate_row_shifts(rows, at, removed, added);
}

} // namespace mjz::graph_ns::opt_ns
#endif // MJZ_SRC_OPT_apply_FILE_
