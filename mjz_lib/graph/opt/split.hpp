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

#ifndef MJZ_SRC_OPT_split_FILE_
#define MJZ_SRC_OPT_split_FILE_
#include "base.hpp"
#include "region.hpp"

MJZ_EXPORT
//
namespace mjz::opt_ns {
namespace split_ns {

// ---------------------------------------------------------------------------
// split_ns: the versioned-region split plan (loop unswitching's data)
// ---------------------------------------------------------------------------
// THE CONTRACT. A versioning split takes a REGION (the loop's block
// set, in_mask), a SEED (the false-path entry X -- the header's exit
// target on the zero-iteration edge) and states the whole rewrite as
// pure data:
//   * the FALSE REGION F -- blocks reachable from X without crossing
//     the region (region_ns::calculate_skip_region: skip = in_mask,
//     the after-loop set a header-phi read there must see its
//     preheader value in),
//   * the REGION-DEF mask -- ids defined inside the region (a def
//     site inside any in-block: the ids whose outside reads need
//     the merge/remap discipline),
//   * the CLONE MAP -- the region's blocks rekeyed to fresh ids (a
//     bijection over the region: clone = base + position, the
//     discipline the minijzc alloc_clone mints, stated as the
//     arithmetic instead of the vector),
//   * the EDGE REKEY table -- every edge crossing the boundary gets
//     its (from, to, slot) rekeyed: the primary (zero-iteration)
//     edge carries the entry values, break edges rekey from the
//     clone, through-only edges stay.
// THE CLIENT MINTS the fresh blocks from the plan (its own guard
// chain -- && vs || -- its own phi lowering); the kernel never
// touches an instruction. What the minijzc unswitch commit hand-
// rolls per shape (us_false_region + the clone map + us_rewire's
// rekey table) is THIS table, computed once.
// THEORY. The split is the disjoint-union embedding of the region
// into the CFG: clone ids are fresh (base + position is injective
// over the region and disjoint from the live ids when base = nb),
// F is the complement's reachable part (unaffected by the clone:
// its paths never cross the region), and the boundary edges are
// the only data the two worlds share -- exactly the rekey table.
struct split_plan_t {
  std::vector<char> f_region{};      // nb: reachable-from-X loop-free
  std::vector<char> region_def{};    // nv: defined inside the region
  std::vector<uintlen_t> clone_of{}; // nb: the region's bijection
  uintlen_t clone_base{};            // the fresh-id base (nb, or the
                                     // client's guard-allocation tail)
};

template <version_t version_v>
MJZ_CX_FN split_plan_t calculate_split_plan(const auto &succs_rows,
                                            const auto &in_mask,
                                            uintlen_t seed_x,
                                            const auto &def_block_of_id,
                                            uintlen_t n_ids) noexcept {
  const uintlen_t nb = uintlen_t(succs_rows.size());
  split_plan_t P{};
  // ---- F: the false-path region (skip = the region itself) ----------
  P.f_region = region_ns::calculate_skip_region<version_v>(
      succs_rows, std::vector<uintlen_t>{seed_x}, in_mask);
  // ---- the region-def mask ------------------------------------------
  P.region_def.assign(n_ids, 0);
  for (uintlen_t v = 0; v < n_ids; ++v) {
    const uintlen_t b =
        v < def_block_of_id.size() ? uintlen_t(def_block_of_id[v]) : none_v;
    if (b != none_v && b < nb && b < in_mask.size() && in_mask[b])
      P.region_def[v] = 1;
  }
  // ---- the clone bijection: base + position over the region ----------
  P.clone_base = nb;
  P.clone_of.assign(nb, none_v);
  uintlen_t position = 0;
  for (uintlen_t b = 0; b < nb; ++b) {
    if (b < in_mask.size() && in_mask[b])
      P.clone_of[b] = nb + position++;
  }
  return P;
}

// ---------------------------------------------------------------------------
// the boundary edge classification: what each crossing edge becomes
// ---------------------------------------------------------------------------
// THE CONTRACT. For one region block `from` and its out-edge slot
// `to`: an edge INTO the region stays internal (both sides clone --
// the clone's own back edge / guard chain); an edge OUT of the
// region is PRIMARY when it is the versioning edge (the
// zero-iteration exit: it carries each region-header phi's ENTRY
// value, the false-side pred), otherwise BREAK (an in-region pred
// rekeyed to the clone, the value it defined remapped); an edge
// from OUTSIDE into the region rekeys the entry pred to the clone's
// entry. The enum is data the client's rewriter switches on; the
// kernel's classification is the region arithmetic alone.
enum class split_edge_kind_e : uint8_t {
  internal_v, // region -> region: clones with the world
  break_v,    // region -> outside: rekey pred to the clone
  primary_v,  // the versioning edge: entry values, false-side pred
  entry_v,    // outside -> region: the clone's entry pred
  outside_v,  // outside -> outside: untouched
};

MJZ_CX_FN split_edge_kind_e classify_split_edge(const auto &in_mask,
                                                uintlen_t from,
                                                uintlen_t to) noexcept {
  const uintlen_t nb = uintlen_t(in_mask.size());
  const bool fi = from < nb && in_mask[from];
  const bool ti = to < nb && in_mask[to];
  if (fi && ti)
    return split_edge_kind_e::internal_v;
  if (fi && !ti)
    return split_edge_kind_e::break_v; // the caller's primary pick
  if (!fi && ti)
    return split_edge_kind_e::entry_v;
  return split_edge_kind_e::outside_v;
}

// ---------------------------------------------------------------------------
// the outside-use safety answer: can the split commit as-is?
// ---------------------------------------------------------------------------
// THE CONTRACT. The minijzc us_outside_uses_ok scan, halved: the
// GENERIC half is the window/region arithmetic (which reads of
// region-defined ids happen where, relative to F and the region);
// which ids are phi-shaped and what a phi read means stays with the
// client (hphi_face_fn: id -> is-a-region-header-phi). A read in F
// of a region header phi is MERGEABLE (it must see the preheader
// value: the mark lands in `merge_mask`); a read in F of any other
// region-defined id is UNSOUND (its value only exists after the loop
// ran -- the commit must bail); a read outside F of a region id is
// THROUGH-ONLY (remap to the clone -- sound, no bail). returns
// false with the offenders in `bail_ids` when the split cannot
// commit.
// uses_of_site: per-site operand rows (the event-stream face);
// site_block_of: which block each site lives in; read sites outside
// the region drive the classification.
template <version_t version_v>
MJZ_CX_FN bool
check_split_uses(std::vector<char> &merge_mask,
                 std::vector<uintlen_t> &bail_ids, const auto &uses_of_site,
                 const auto &site_block_of, const auto &in_mask,
                 const split_plan_t &P, const auto &hphi_face_fn) noexcept {
  const uintlen_t nb = uintlen_t(in_mask.size());
  const uintlen_t nv = P.region_def.size();
  merge_mask.assign(nv, 0);
  bail_ids.clear();
  bool ok = true;
  for (uintlen_t s = 0; s < uses_of_site.size(); ++s) {
    const uintlen_t b =
        s < site_block_of.size() ? uintlen_t(site_block_of[s]) : none_v;
    if (b == none_v || b >= nb || (b < in_mask.size() && in_mask[b]))
      continue; // in-region reads are the clone's own business
    const bool in_f = b < P.f_region.size() && P.f_region[b];
    for (const auto &u : uses_of_site[s]) {
      const uintlen_t v = uintlen_t(u);
      if (v >= nv || !P.region_def[v])
        continue; // not the region's: untouched
      if (!in_f)
        continue; // through-only: the remap discipline, no bail
      if (hphi_face_fn(v))
        merge_mask[v] = 1; // the merge candidate: entry value at X
      else {
        bail_ids.push_back(v); // a loop value read on the false path
        ok = false;
      }
    }
  }
  return ok;
}

}; // namespace split_ns
} // namespace mjz::opt_ns
#endif // MJZ_SRC_OPT_split_FILE_
