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

#ifndef MJZ_SRC_OPT_region_FILE_
#define MJZ_SRC_OPT_region_FILE_
#include "../search.hpp"
#include "base.hpp"

MJZ_EXPORT
//
namespace mjz::opt_ns {
namespace region_ns {
// the lib's own graph namespace, aliased the way the whole lib
// spells it (the compiler-side twin lives in its graph_lib.hpp)
namespace gns = ::mjz::graph_ns;

// ---------------------------------------------------------------------------
// region_ns: the skip-mask forward flood (the after-loop region, the
// false-path region, the reachable set), the four hand-rolled twins
// of rotate / unswitch / taildup / the dead-fn sweep, stated once
// ---------------------------------------------------------------------------
// THE CONTRACT. From every entry seed, walk the successor rows and
// mark every block reachable WITHOUT crossing a skipped block: a
// successor that is out of range, none_v, or SKIP-marked is not
// stepped into (the flood's own seed may sit on a skipped block --
// the rotate / unswitch shape, where X itself is outside the loop
// but the loop's blocks are). Rows are RAW (any arity, junk and
// none_v holes tolerated -- the founding rule: the kernel never
// assumes a binary terminator).
// THEORY. The skip mask is a CUT: nothing behind it is reachable
// from the seeds without crossing it, so the marked set is exactly
// the blocks whose every path from a seed avoids the cut -- the
// after-loop region F (rotate: reachable from X loop-free), the
// false-path region (unswitch: the merge-phi region), or the plain
// reachable set (dead-fn sweep: skip all-none). The walk rides the
// lib's own BFS (search.hpp -- the level array IS the mask), the
// junk discipline stays client-side in the row packing below.
template <version_t version_v>
MJZ_CX_FN std::vector<char> calculate_skip_region(const auto &succs_rows,
                                                  const auto &seeds,
                                                  const auto &skip) noexcept {
  const uintlen_t nb = uintlen_t(succs_rows.size());
  std::vector<char> mask(nb, 0);
  if (!nb)
    return mask;
  // the cut-filtered CSR -- the canonical builder over FILTERED ROW
  // VIEWS ( the standing rule : when wanting a CSR , use the
  // existing machinery 's face -- make_basic_forest pays the same two
  // sweeps with zero row-cursor scratch , and the skip / junk guards
  // live in the view 's own predicate : a skipped block 's row is
  // the empty take , an out-of-range or skip-marked target never
  // passes the filter ) .
  gns::treversal_result_t<version_v> forest{};
  {
    const auto skip_of = [&](uintlen_t b) noexcept {
      return b < skip.size() && !!skip[b];
    };
    const auto target_ok = [&](const auto &s) noexcept {
      const uintlen_t t = uintlen_t(s);
      return t < nb && !skip_of(t);
    };
    forest = gns::make_basic_forest<version_v>(
        std::views::iota(uintlen_t(), nb) |
        std::views::transform([&](uintlen_t b) noexcept {
          return succs_rows[b] |
                 std::views::take(skip_of(b)
                                      ? uintlen_t(0)
                                      : uintlen_t(succs_rows[b].size())) |
                 std::views::filter(target_ok);
        }));
  }
  // the seeds: in-range, non-skipped ones enter the visit order
  // (level stays 0 -- the BFS kernel's own visit sets it, and a
  // pre-marked seed would read as already-visited and never walk)
  std::vector<uintlen_t> level(nb, 0), order(nb, 0), entries{};
  {
    std::vector<char> took(nb, 0); // duplicate seeds enter once
    for (const auto &e : seeds) {
      const uintlen_t s = uintlen_t(e);
      if (s < nb && !took[s] && !(s < skip.size() && skip[s])) {
        took[s] = 1;
        entries.push_back(s);
      }
    }
  }
  if (entries.empty())
    return mask;
  // the lib's own BFS: level != 0 IS the mask (level 0 = unreached)
  std::ignore = gns::calculate_breadth_first_levels_no_parent<version_v>(
      level, order, forest, entries, [](uintlen_t, uintlen_t) noexcept {},
      [](gns::edge_id_t<version_v>) noexcept {},
      [](gns::edge_id_t<version_v>) noexcept {});
  for (uintlen_t b = 0; b < nb; ++b)
    mask[b] = char(!!level[b]);
  return mask;
}

// ---------------------------------------------------------------------------
// region_ns::calculate_loop_member_flags: the in-loop mask for one
// natural loop (loop_shape's in_loop_flags, the fifth twin)
// ---------------------------------------------------------------------------
// THE CONTRACT. The loop's member row (the body, WITHOUT the
// header -- the lib's natural-loop forest row) plus the header id
// give the membership mask over all blocks. The row may contain
// junk / out-of-range ids (skipped); the header is a member even
// when the row is empty (a self-loop header with an empty body row
// is still in its own loop).
template <version_t version_v>
MJZ_CX_FN std::vector<char>
calculate_loop_member_flags(uintlen_t n_blocks, uintlen_t header,
                            const auto &loop_row) noexcept {
  std::vector<char> in_loop(n_blocks, 0);
  if (header < n_blocks)
    in_loop[header] = 1;
  for (const auto &bb : loop_row) {
    const uintlen_t b = uintlen_t(bb);
    if (b < n_blocks)
      in_loop[b] = 1;
  }
  return in_loop;
}

// ---------------------------------------------------------------------------
// region_ns::calculate_dead_node_remap: the reachability-driven
// compaction plan (the dead-fn sweep's remap), stated for any node
// space
// ---------------------------------------------------------------------------
// THE CONTRACT. Given the survivor mask (a node lives iff its bit
// is set), the remap carries every survivor to its dense id in
// ASCENDING source order (the emission order the sweep's rebuild
// keeps: rows move in source order, so the renumbering is a pure
// prefix scan) and every dead node to none_v. The count is the
// remapped universe's size. The CALLER owns the graph rewrites
// (retargeting the rows, rebuilding the side tables): which field
// of which record carries a node id is client knowledge.
template <version_t version_v>
MJZ_CX_FN std::pair<std::vector<uintlen_t>, uintlen_t>
calculate_dead_node_remap(const auto &survivor_mask) noexcept {
  const uintlen_t n = uintlen_t(survivor_mask.size());
  std::vector<uintlen_t> remap(n, none_v);
  uintlen_t next = 0;
  for (uintlen_t v = 0; v < n; ++v) {
    if (survivor_mask[v]) {
      remap[v] = next;
      ++next;
    }
  }
  return {std::move(remap), next};
}

} // namespace region_ns
};     // namespace mjz::opt_ns
#endif // MJZ_SRC_OPT_region_FILE_
