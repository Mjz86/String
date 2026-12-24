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
#ifndef MJZ_TEST_USERS_UX_OPT_ANALYSIS_HPP_
#define MJZ_TEST_USERS_UX_OPT_ANALYSIS_HPP_

/* First-time-user UX drive of the opt "analysis family":
 *   graph/opt/base.hpp      : none_v, for_each_dom_scoped_block
 *   graph/opt/mark.hpp       : calculate_live_sites
 *   graph/opt/liveness.hpp  : block_liveness_t, calculate_block_liveness,
 *                              calculate_interference_rows
 *   graph/opt/pressure.hpp  : calculate_pressure_profile,
 *                              calculate_live_range_splits
 *   graph/opt/region.hpp     : calculate_skip_region,
 *                              calculate_loop_member_flags,
 *                              calculate_dead_node_remap
 *   graph/opt/schedule.hpp  : calculate_critical_path_list_schedule,
 *                              calculate_recurrence_mii
 * every value below was hand-computed before running. */

#include "../../../opt/base.hpp"
#include "../../../opt/liveness.hpp"
#include "../../../opt/mark.hpp"
#include "../../../opt/pressure.hpp"
#include "../../../opt/region.hpp"
#include "../../../opt/schedule.hpp"

/* ---- the tiny check harness (ODR-safe in multiple TUs) ---- */
inline unsigned ux_oa_check_id() {
  static unsigned id = 0;
  return ++id;
}
inline unsigned long long &ux_oa_pass() {
  static unsigned long long n = 0;
  return n;
}
inline unsigned long long &ux_oa_fail() {
  static unsigned long long n = 0;
  return n;
}
inline void ux_check(bool ok, const char *what) {
  const unsigned id = ux_oa_check_id();
  if (ok) {
    ++ux_oa_pass();
    std::printf("[PASS] check %u: %s\n", id, what);
  } else {
    ++ux_oa_fail();
    std::printf("[FAIL] check %u: %s\n", id, what);
  }
}

using ux_len = mjz::graph_ns::uintlen_t;
using ux_ver = mjz::graph_ns::version_t;
using ux_forest = mjz::graph_ns::traversal_result_t<mjz::graph_ns::version_t{}>;

/* build the CSR-shaped input the opt family eats (csr.hpp builder face) */
inline ux_forest ux_rows(std::vector<std::vector<ux_len>> rows) {
  return mjz::graph_ns::make_basic_forest<ux_ver{}>(rows);
}
inline std::vector<ux_len> ux_row(const ux_forest &g, ux_len v) {
  const auto r = g.get_toes_of(v);
  return std::vector<ux_len>(r.begin(), r.end());
}
inline bool ux_rows_symmetric_selffree(const ux_forest &g, ux_len n) {
  for (ux_len v = 0; v < n; ++v)
    for (const ux_len u : ux_row(g, v)) {
      if (u == v)
        return false; // self-loop
      const auto r = ux_row(g, u);
      if (std::find(r.begin(), r.end(), v) == r.end())
        return false; // symmetry
    }
  return true;
}
inline bool ux_rows_strictly_sorted(const ux_forest &g, ux_len n) {
  for (ux_len v = 0; v < n; ++v) {
    const auto r = ux_row(g, v);
    for (std::size_t i = 1; i < r.size(); ++i)
      if (!(r[i - 1] < r[i]))
        return false; // duplicate / unsorted
  }
  return true;
}

/* =====================================================================
 * opt/base.hpp
 * ===================================================================*/
inline void ux_oa_base() {
  using namespace mjz::graph_ns;
  using namespace mjz::graph_ns::opt_ns;

  ux_check(none_v == ux_len(-1),
           "base.hpp none_v: family NONE sentinel is uintlen_t(-1)");

  // the scoped dominator walk over dom tree 0->{1,2}, 2->{3}
  {
    std::vector<ux_len> enter_seq{}, leave_seq{}, enter_depth{}, leave_marks{};
    std::vector<ux_len> arena{};
    const std::vector<std::vector<ux_len>> rows{{1, 2}, {}, {3}, {}};
    for_each_dom_scoped_block<ux_ver{}, ux_len>(
        rows, [&arena]() noexcept -> ux_len { return ux_len(arena.size()); },
        [&arena, &enter_seq, &enter_depth](ux_len b) noexcept {
          arena.push_back(b);
          enter_seq.push_back(b);
          enter_depth.push_back(ux_len(arena.size()));
        },
        [&arena, &leave_seq, &leave_marks](ux_len b, ux_len marks) noexcept {
          leave_seq.push_back(b);
          leave_marks.push_back(marks);
          arena.resize(marks);
        });
    ux_check(enter_seq == std::vector<ux_len>{0, 1, 2, 3},
             "base.hpp for_each_dom_scoped_block: preorder enter 0,1,2,3");
    ux_check(leave_seq == std::vector<ux_len>{1, 3, 2, 0},
             "base.hpp for_each_dom_scoped_block: leave order 1,3,2,0");
    // marks captured at each frame push (arena size then): 1,3,2,0 leave
    // with 1,2,1,0 -- the scope snapshot the arena restores to
    ux_check(leave_marks == std::vector<ux_len>{1, 2, 1, 0},
             "base.hpp for_each_dom_scoped_block: marks snapshot = arena size "
             "at frame push (scoped table restore)");
    ux_check(arena.empty(),
             "base.hpp for_each_dom_scoped_block: arena empty after the walk "
             "(every entry died with its subtree)");
    ux_check(enter_depth == std::vector<ux_len>{1, 2, 2, 3},
             "base.hpp for_each_dom_scoped_block: arena depth at enter "
             "1,2,2,3 (subtree scoping)");
  }
  // junk children (out-of-range + none_v) are skipped, never entered
  {
    std::vector<ux_len> enter_seq{};
    std::vector<ux_len> arena{};
    const std::vector<std::vector<ux_len>> rows{
        {1, 99, none_v, 2}, {}, {3}, {}};
    for_each_dom_scoped_block<ux_ver{}, ux_len>(
        rows, [&arena]() noexcept -> ux_len { return ux_len(arena.size()); },
        [&arena, &enter_seq](ux_len b) noexcept {
          arena.push_back(b);
          enter_seq.push_back(b);
        },
        [&arena](ux_len, ux_len marks) noexcept { arena.resize(marks); });
    ux_check(enter_seq == std::vector<ux_len>{0, 1, 2, 3},
             "base.hpp for_each_dom_scoped_block: junk/none_v children "
             "skipped (family junk rule)");
  }
  // empty rows: nothing fires
  {
    unsigned calls = 0;
    const std::vector<std::vector<ux_len>> rows{};
    for_each_dom_scoped_block<ux_ver{}, ux_len>(
        rows, []() noexcept -> ux_len { return 0; },
        [&calls](ux_len) noexcept { ++calls; },
        [&calls](ux_len, ux_len) noexcept { ++calls; });
    ux_check(calls == 0, "base.hpp for_each_dom_scoped_block: empty rows -> "
                         "no callbacks (degenerate)");
  }
  // lone root: enter once, leave once
  {
    std::vector<ux_len> enter_seq{}, leave_seq{};
    std::vector<ux_len> arena{};
    const std::vector<std::vector<ux_len>> rows{{}};
    for_each_dom_scoped_block<ux_ver{}, ux_len>(
        rows, [&arena]() noexcept -> ux_len { return ux_len(arena.size()); },
        [&arena, &enter_seq](ux_len b) noexcept {
          arena.push_back(b);
          enter_seq.push_back(b);
        },
        [&arena, &leave_seq](ux_len b, ux_len marks) noexcept {
          leave_seq.push_back(b);
          arena.resize(marks);
        });
    ux_check(enter_seq == std::vector<ux_len>{0} &&
                 leave_seq == std::vector<ux_len>{0},
             "base.hpp for_each_dom_scoped_block: lone root entered and "
             "left once");
  }
}

/* =====================================================================
 * opt/mark.hpp
 * ===================================================================*/
inline void ux_oa_mark() {
  using namespace mjz::graph_ns;
  using namespace mjz::graph_ns::opt_ns;

  // vars v0..v2, sites s0..s3; s0 defs v0; s1 defs v1 reads v0;
  // s3 is the root and reads v1, v2(undefined), 99(junk)
  {
    const std::vector<ux_len> def_of_var{0, 1, none_v};
    const std::vector<std::vector<ux_len>> args_of_site{
        {}, {0}, {}, {1, 1, 2, 99}};
    const std::vector<ux_len> roots{3, 3, 9};
    const auto live = calculate_live_sites(def_of_var, args_of_site, roots);
    ux_check(live == std::vector<char>{1, 1, 0, 1},
             "mark.hpp calculate_live_sites: root + transitive feeders "
             "live, s2 dead, junk/dups tolerated");
  }
  // no roots: everything dead
  {
    const std::vector<ux_len> def_of_var{0};
    const std::vector<std::vector<ux_len>> args_of_site{{0}};
    const std::vector<ux_len> roots{};
    const auto live = calculate_live_sites(def_of_var, args_of_site, roots);
    ux_check(live == std::vector<char>{0},
             "mark.hpp calculate_live_sites: no roots -> all dead");
  }
  // def out of range: does not mark, does not crash
  {
    const std::vector<ux_len> def_of_var{5};
    const std::vector<std::vector<ux_len>> args_of_site{{}, {0}};
    const std::vector<ux_len> roots{1};
    const auto live = calculate_live_sites(def_of_var, args_of_site, roots);
    ux_check(live == std::vector<char>{0, 1},
             "mark.hpp calculate_live_sites: out-of-range def site skipped");
  }
  // self-feeding cycle is tolerated
  {
    const std::vector<ux_len> def_of_var{0};
    const std::vector<std::vector<ux_len>> args_of_site{{0}};
    const std::vector<ux_len> roots{0};
    const auto live = calculate_live_sites(def_of_var, args_of_site, roots);
    ux_check(live == std::vector<char>{1},
             "mark.hpp calculate_live_sites: site reading its own var is "
             "still live (cycle tolerated)");
  }
  // fully empty universe
  {
    const std::vector<ux_len> def_of_var{};
    const std::vector<std::vector<ux_len>> args_of_site{};
    const std::vector<ux_len> roots{};
    const auto live = calculate_live_sites(def_of_var, args_of_site, roots);
    ux_check(live.empty(),
             "mark.hpp calculate_live_sites: empty tables -> empty mask "
             "(degenerate)");
  }
}

/* =====================================================================
 * opt/liveness.hpp
 * ===================================================================*/
inline void ux_oa_liveness() {
  using namespace mjz::graph_ns;
  using namespace mjz::graph_ns::opt_ns;

  // chain b0 -> b1; s0 defs v0; s1 reads v0; expect live_in[b1]={v0}
  {
    const std::vector<std::vector<ux_len>> succs{{1}, {}};
    const std::vector<std::pair<ux_len, ux_len>> block_sites{{0, 1}, {1, 2}};
    const std::vector<std::vector<ux_len>> args_of_site{{}, {0}};
    const std::vector<ux_len> def_of_site{0, none_v};
    const std::vector<char> skip{0, 0};
    const auto liv = calculate_block_liveness<ux_ver{}>(
        succs, block_sites, args_of_site, def_of_site, skip, 1, 8);
    ux_check(liv.live_in.size() == 2 && liv.live_out.size() == 2 &&
                 liv.live_in[0] == std::vector<char>{0} &&
                 liv.live_in[1] == std::vector<char>{1} &&
                 liv.live_out[0] == std::vector<char>{1} &&
                 liv.live_out[1] == std::vector<char>{0},
             "liveness.hpp calculate_block_liveness: chain b0->b1 "
             "live_in/live_out hand table");
  }
  // loop b0<->b1, v1 loop-carried: live_in[b0]={v1}, live_out[b1]={v1}
  {
    const std::vector<std::vector<ux_len>> succs{{1}, {0}};
    const std::vector<std::pair<ux_len, ux_len>> block_sites{{0, 2}, {2, 3}};
    const std::vector<std::vector<ux_len>> args_of_site{{}, {1}, {}};
    const std::vector<ux_len> def_of_site{0, none_v, 1};
    const std::vector<char> skip{0, 0, 0};
    const auto liv = calculate_block_liveness<ux_ver{}>(
        succs, block_sites, args_of_site, def_of_site, skip, 2, 16);
    ux_check(liv.live_in[0] == std::vector<char>{0, 1} &&
                 liv.live_in[1] == std::vector<char>{0, 0} &&
                 liv.live_out[0] == std::vector<char>{0, 0} &&
                 liv.live_out[1] == std::vector<char>{0, 1},
             "liveness.hpp calculate_block_liveness: loop-carried var fixpoint "
             "(live_in[b0]={v1}, live_out[b1]={v1})");
  }
  // skip_site hides the def: v1 never killed -> live everywhere
  {
    const std::vector<std::vector<ux_len>> succs{{1}, {0}};
    const std::vector<std::pair<ux_len, ux_len>> block_sites{{0, 2}, {2, 3}};
    const std::vector<std::vector<ux_len>> args_of_site{{}, {1}, {}};
    const std::vector<ux_len> def_of_site{0, none_v, 1};
    const std::vector<char> skip{0, 0, 1};
    const auto liv = calculate_block_liveness<ux_ver{}>(
        succs, block_sites, args_of_site, def_of_site, skip, 2, 16);
    ux_check(liv.live_in[0] == std::vector<char>{0, 1} &&
                 liv.live_in[1] == std::vector<char>{0, 1} &&
                 liv.live_out[0] == std::vector<char>{0, 1} &&
                 liv.live_out[1] == std::vector<char>{0, 1},
             "liveness.hpp calculate_block_liveness: skip_site makes the "
             "def invisible (v1 live everywhere)");
  }
  // degenerate: empty program
  {
    const std::vector<std::vector<ux_len>> succs{};
    const std::vector<std::pair<ux_len, ux_len>> block_sites{};
    const std::vector<std::vector<ux_len>> args_of_site{};
    const std::vector<ux_len> def_of_site{};
    const std::vector<char> skip{};
    const auto liv = calculate_block_liveness<ux_ver{}>(
        succs, block_sites, args_of_site, def_of_site, skip, 0, 4);
    ux_check(liv.live_in.empty() && liv.live_out.empty(),
             "liveness.hpp calculate_block_liveness: empty program -> empty "
             "tables (degenerate)");
  }
  // degenerate: max_rounds == 0 -> the runaway guard leaves all-zero
  {
    const std::vector<std::vector<ux_len>> succs{{1}, {}};
    const std::vector<std::pair<ux_len, ux_len>> block_sites{{0, 1}, {1, 2}};
    const std::vector<std::vector<ux_len>> args_of_site{{}, {0}};
    const std::vector<ux_len> def_of_site{0, none_v};
    const std::vector<char> skip{0, 0};
    const auto liv = calculate_block_liveness<ux_ver{}>(
        succs, block_sites, args_of_site, def_of_site, skip, 1, 0);
    ux_check(liv.live_in[0] == std::vector<char>{0} &&
                 liv.live_out[0] == std::vector<char>{0},
             "liveness.hpp calculate_block_liveness: max_rounds=0 -> "
             "all-zero (round cap is a guard, not a knob)");
  }
  // ---- interference: 1 block, s0 defs v0, s1 defs v2 reads v0,v1
  // live_out[b0]={}: v0 defined where v1 live -> 0-1 interfere
  {
    const std::vector<std::vector<ux_len>> succs{{}};
    const std::vector<std::pair<ux_len, ux_len>> block_sites{{0, 2}};
    const std::vector<std::vector<ux_len>> args_of_site{{}, {0, 1}};
    const std::vector<ux_len> def_of_site{0, 2};
    const std::vector<char> skip{0, 0};
    const auto liv = calculate_block_liveness<ux_ver{}>(
        succs, block_sites, args_of_site, def_of_site, skip, 3, 8);
    const std::vector<ux_len> entry_defs{};
    const auto adj = calculate_interference_rows<ux_ver{}>(
        block_sites, args_of_site, def_of_site, skip, liv, 3, 0, entry_defs);
    ux_check(liv.live_in[0] == std::vector<char>{0, 1, 0},
             "liveness.hpp calculate_block_liveness (interference setup): "
             "live_in entry {v1} hand value");
    ux_check(ux_row(adj, 0) == std::vector<ux_len>{1} &&
                 ux_row(adj, 1) == std::vector<ux_len>{0} &&
                 ux_row(adj, 2) == std::vector<ux_len>{},
             "liveness.hpp calculate_interference_rows: def-where-live rule "
             "gives rows v0=[v1], v1=[v0], v2=[]");
    ux_check(adj.node_count() == 3,
             "liveness.hpp calculate_interference_rows: BEGIN-only CSR "
             "(node_count == n_vars)");
    ux_check(ux_rows_symmetric_selffree(adj, 3) &&
                 ux_rows_strictly_sorted(adj, 3),
             "liveness.hpp calculate_interference_rows: rows symmetric, "
             "self-loop-free, duplicate-free");
  }
  // hand-built liv + entry defs pairwise (nothing live at all)
  {
    const std::vector<std::pair<ux_len, ux_len>> block_sites{{0, 0}};
    const std::vector<std::vector<ux_len>> args_of_site{};
    const std::vector<ux_len> def_of_site{};
    const std::vector<char> skip{};
    block_liveness_t liv{};
    liv.live_in.assign(1, std::vector<char>(3, 0));
    liv.live_out.assign(1, std::vector<char>(3, 0));
    const auto adj = calculate_interference_rows<ux_ver{}>(
        block_sites, args_of_site, def_of_site, skip, liv, 3, 0,
        std::vector<ux_len>{0, 2});
    ux_check(ux_row(adj, 0) == std::vector<ux_len>{2} &&
                 ux_row(adj, 2) == std::vector<ux_len>{0} &&
                 ux_row(adj, 1) == std::vector<ux_len>{},
             "liveness.hpp calculate_interference_rows: entry defs pairwise "
             "unconditional (0-2 even with nothing live)");
  }
  // entry def vs live-into-entry
  {
    const std::vector<std::pair<ux_len, ux_len>> block_sites{{0, 0}};
    block_liveness_t liv{};
    liv.live_in.assign(1, std::vector<char>{0, 1, 0});
    liv.live_out.assign(1, std::vector<char>(3, 0));
    const auto adj = calculate_interference_rows<ux_ver{}>(
        block_sites, std::vector<std::vector<ux_len>>{}, std::vector<ux_len>{},
        std::vector<char>{}, liv, 3, 0, std::vector<ux_len>{0});
    ux_check(ux_row(adj, 0) == std::vector<ux_len>{1} &&
                 ux_row(adj, 1) == std::vector<ux_len>{0},
             "liveness.hpp calculate_interference_rows: entry def conflicts "
             "with everything live into entry");
  }
  // junk entry defs and out-of-range entry are ignored
  {
    const std::vector<std::pair<ux_len, ux_len>> block_sites{{0, 0}};
    block_liveness_t liv{};
    liv.live_in.assign(1, std::vector<char>(3, 0));
    liv.live_out.assign(1, std::vector<char>(3, 0));
    const auto adj = calculate_interference_rows<ux_ver{}>(
        block_sites, std::vector<std::vector<ux_len>>{}, std::vector<ux_len>{},
        std::vector<char>{}, liv, 3, 0, std::vector<ux_len>{0, 7});
    const auto adj2 = calculate_interference_rows<ux_ver{}>(
        block_sites, std::vector<std::vector<ux_len>>{}, std::vector<ux_len>{},
        std::vector<char>{}, liv, 3, 5, std::vector<ux_len>{0, 2});
    ux_check(adj.edge_count() == 0 && adj2.edge_count() == 0,
             "liveness.hpp calculate_interference_rows: junk entry defs and "
             "entry>=nb ignored (no edges)");
  }
  // degenerate n_vars = 0
  {
    const std::vector<std::pair<ux_len, ux_len>> block_sites{{0, 0}};
    block_liveness_t liv{};
    liv.live_in.assign(1, std::vector<char>{});
    liv.live_out.assign(1, std::vector<char>{});
    const auto adj = calculate_interference_rows<ux_ver{}>(
        block_sites, std::vector<std::vector<ux_len>>{}, std::vector<ux_len>{},
        std::vector<char>{}, liv, 0, 0, std::vector<ux_len>{});
    ux_check(adj.node_count() == 0 && adj.edge_count() == 0,
             "liveness.hpp calculate_interference_rows: n_vars=0 -> empty "
             "rows (degenerate)");
  }
}

/* =====================================================================
 * opt/pressure.hpp
 * ===================================================================*/
inline void ux_oa_pressure() {
  using namespace mjz::graph_ns;
  using namespace mjz::graph_ns::opt_ns;

  // 4 ranges over 6 points: r0[0,3) r1[2,5) r2[4,4)empty r3[1,9)->[1,6)
  {
    const std::vector<ux_len> begins{0, 2, 4, 1};
    const std::vector<ux_len> ends{3, 5, 4, 9};
    const auto profile =
        calculate_pressure_profile<ux_ver{}>(6, 4, begins, ends);
    ux_check(profile == std::vector<ux_len>{1, 2, 3, 2, 2, 1},
             "pressure.hpp calculate_pressure_profile: hand profile "
             "[1,2,3,2,2,1] (empty window + end clamp)");
  }
  // no ranges -> zero profile
  {
    const auto profile = calculate_pressure_profile<ux_ver{}>(
        4, 0, std::vector<ux_len>{}, std::vector<ux_len>{});
    ux_check(profile == std::vector<ux_len>{0, 0, 0, 0},
             "pressure.hpp calculate_pressure_profile: range_count=0 -> "
             "zeros (degenerate)");
  }
  // point_count=0 -> empty
  {
    const auto profile = calculate_pressure_profile<ux_ver{}>(
        0, 1, std::vector<ux_len>{0}, std::vector<ux_len>{2});
    ux_check(profile.empty(),
             "pressure.hpp calculate_pressure_profile: point_count=0 -> "
             "empty (degenerate)");
  }
  // inverted window skipped; clamped end honored
  {
    const auto p1 = calculate_pressure_profile<ux_ver{}>(
        4, 2, std::vector<ux_len>{0, 5}, std::vector<ux_len>{3, 2});
    const auto p2 = calculate_pressure_profile<ux_ver{}>(
        6, 1, std::vector<ux_len>{5}, std::vector<ux_len>{20});
    ux_check(p1 == std::vector<ux_len>{1, 1, 1, 0} &&
                 p2 == std::vector<ux_len>{0, 0, 0, 0, 0, 1},
             "pressure.hpp calculate_pressure_profile: inverted range "
             "skipped, end clamped to point_count");
  }
  // ---- the splitter: 3 ranges, 2 registers
  {
    const std::vector<ux_len> begins{0, 0, 0};
    const std::vector<ux_len> ends{10, 10, 10};
    const auto uses = ux_rows({{5}, {9}, {3}});
    std::vector<std::array<ux_len, 3>> splits{};
    const bool fits = calculate_live_range_splits(
        10, begins, ends, uses, 2,
        [&splits](ux_len r, ux_len c, ux_len s) noexcept {
          splits.push_back({r, c, s});
        });
    const std::vector<std::array<ux_len, 3>> expect{{1, 0, 9},
                                                    {0, 9, ux_len(-1)}};
    ux_check(fits && splits == expect,
             "pressure.hpp calculate_live_range_splits: over-pressure at 0 "
             "cuts r1 (resume 9), reload at 9 dead-tails r0; fits");
  }
  // unhealable: both ranges used at the over-pressure point itself
  {
    const std::vector<ux_len> begins{0, 0};
    const std::vector<ux_len> ends{4, 4};
    const auto uses = ux_rows({{0, 1, 2, 3}, {0, 1, 2, 3}});
    std::vector<std::array<ux_len, 3>> splits{};
    const bool fits = calculate_live_range_splits(
        4, begins, ends, uses, 1,
        [&splits](ux_len r, ux_len c, ux_len s) noexcept {
          splits.push_back({r, c, s});
        });
    ux_check(!fits && splits.empty(),
             "pressure.hpp calculate_live_range_splits: reload-holds-a-"
             "register case -> false, no split emitted");
  }
  // everything fits: no cuts
  {
    const std::vector<ux_len> begins{0, 0, 0};
    const std::vector<ux_len> ends{10, 10, 10};
    const auto uses = ux_rows({{5}, {9}, {3}});
    std::vector<std::array<ux_len, 3>> splits{};
    const bool fits = calculate_live_range_splits(
        10, begins, ends, uses, 3,
        [&splits](ux_len r, ux_len c, ux_len s) noexcept {
          splits.push_back({r, c, s});
        });
    ux_check(fits && splits.empty(),
             "pressure.hpp calculate_live_range_splits: enough registers "
             "-> true with zero splits");
  }
  // degenerate: no ranges / no points
  {
    const std::vector<ux_len> begins{};
    const std::vector<ux_len> ends{};
    const auto uses = ux_rows({});
    bool fired = false;
    const bool fits0 = calculate_live_range_splits(
        5, begins, ends, uses, 1,
        [&fired](ux_len, ux_len, ux_len) noexcept { fired = true; });
    const std::vector<ux_len> b1{0};
    const std::vector<ux_len> e1{2};
    const auto uses1 = ux_rows({{1}});
    const bool fits1 = calculate_live_range_splits(
        0, b1, e1, uses1, 1, [](ux_len, ux_len, ux_len) noexcept {});
    ux_check(fits0 && !fired && fits1,
             "pressure.hpp calculate_live_range_splits: empty range set "
             "and point_count=0 both answer true (degenerate)");
  }
}

/* =====================================================================
 * opt/region.hpp
 * ===================================================================*/
inline void ux_oa_region() {
  using namespace mjz::graph_ns;
  using namespace mjz::graph_ns::opt_ns;

  // 5 blocks; skip block 4; flood from 0 reaches 0,1,2,3
  {
    const std::vector<std::vector<ux_len>> succs{{1, 2}, {3}, {3}, {}, {}};
    const std::vector<ux_len> seeds{0};
    const std::vector<char> skip{0, 0, 0, 0, 1};
    const auto mask = calculate_skip_region(succs, seeds, skip);
    ux_check(mask == std::vector<char>{1, 1, 1, 1, 0},
             "region.hpp calculate_skip_region: after-loop region from "
             "seed 0, skipped block 4 unreachable");
  }
  // the cut: skip block 3 -> block 4 unreachable through it
  {
    const std::vector<std::vector<ux_len>> succs{{1, 2}, {3}, {3}, {4}, {}};
    const std::vector<ux_len> seeds{0};
    const std::vector<char> skip{0, 0, 0, 1, 0};
    const auto mask = calculate_skip_region(succs, seeds, skip);
    ux_check(mask == std::vector<char>{1, 1, 1, 0, 0},
             "region.hpp calculate_skip_region: skip mask is a cut (behind "
             "it unreachable)");
  }
  // seed sitting on a skipped block never floods
  {
    const std::vector<std::vector<ux_len>> succs{{1}, {}};
    const std::vector<ux_len> seeds{0};
    const std::vector<char> skip{1, 0};
    const auto mask = calculate_skip_region(succs, seeds, skip);
    ux_check(mask == std::vector<char>{0, 0},
             "region.hpp calculate_skip_region: skipped seed -> empty mask");
  }
  // junk / none_v successors tolerated
  {
    const std::vector<std::vector<ux_len>> succs{{1, none_v, 99}, {}};
    const std::vector<ux_len> seeds{0};
    const std::vector<char> skip{0, 0};
    const auto mask = calculate_skip_region(succs, seeds, skip);
    ux_check(mask == std::vector<char>{1, 1},
             "region.hpp calculate_skip_region: junk and none_v successors "
             "not stepped into");
  }
  // unreachable-from-seed shapes + empty graph
  {
    const std::vector<std::vector<ux_len>> succs{{1}, {2}, {}};
    const auto mask = calculate_skip_region(succs, std::vector<ux_len>{2},
                                            std::vector<char>{0, 0, 0});
    const auto empty =
        calculate_skip_region(std::vector<std::vector<ux_len>>{},
                              std::vector<ux_len>{0}, std::vector<char>{});
    ux_check(mask == std::vector<char>{0, 0, 1} && empty.empty(),
             "region.hpp calculate_skip_region: lone seed block only + "
             "empty graph (degenerate)");
  }
  // ---- loop member flags
  {
    const auto in_loop =
        calculate_loop_member_flags(5, 1, std::vector<ux_len>{2, 3});
    const auto junk =
        calculate_loop_member_flags(5, 1, std::vector<ux_len>{2, 99, 3});
    ux_check(in_loop == std::vector<char>{0, 1, 1, 1, 0} && junk == in_loop,
             "region.hpp calculate_loop_member_flags: body row + header -> "
             "mask; junk ids skipped");
  }
  {
    const auto self = calculate_loop_member_flags(5, 1, std::vector<ux_len>{});
    const auto oob = calculate_loop_member_flags(3, 7, std::vector<ux_len>{1});
    const auto none_ = calculate_loop_member_flags(0, 0, std::vector<ux_len>{});
    ux_check(self == std::vector<char>{0, 1, 0, 0, 0} &&
                 oob == std::vector<char>{0, 1, 0} && none_.empty(),
             "region.hpp calculate_loop_member_flags: empty body row keeps "
             "the header; out-of-range header and n=0 tolerated");
  }
  // ---- dead node remap
  {
    const auto [remap, count] =
        calculate_dead_node_remap(std::vector<char>{1, 0, 1, 1, 0});
    ux_check(remap == std::vector<ux_len>{0, none_v, 1, 2, none_v} &&
                 count == 3,
             "region.hpp calculate_dead_node_remap: survivors to dense ids "
             "ascending, dead to none_v, count=3");
  }
  {
    const auto [remap, count] =
        calculate_dead_node_remap(std::vector<char>{0, 0, 0});
    const auto [remap2, count2] =
        calculate_dead_node_remap(std::vector<char>{});
    const auto [remap3, count3] =
        calculate_dead_node_remap(std::vector<char>{1, 1, 1, 1});
    ux_check(remap == std::vector<ux_len>{none_v, none_v, none_v} &&
                 count == 0 && remap2.empty() && count2 == 0 &&
                 remap3 == std::vector<ux_len>{0, 1, 2, 3} && count3 == 4,
             "region.hpp calculate_dead_node_remap: all-dead, empty and "
             "all-alive degenerates");
  }
}

/* =====================================================================
 * opt/schedule.hpp
 * ===================================================================*/
inline void ux_oa_schedule() {
  using namespace mjz::graph_ns;
  using namespace mjz::graph_ns::opt_ns;

  // ---- critical path list schedule, deps only (no resources)
  {
    const auto deps = ux_rows({{}, {0}, {0}});
    const std::vector<ux_len> lat{2, 1, 1};
    std::vector<std::pair<ux_len, ux_len>> fired{};
    std::vector<ux_len> unsched{};
    auto ret = calculate_critical_path_list_schedule(
        deps, [&lat](ux_len n) noexcept -> ux_len { return lat[n]; }, ux_len(0),
        [](ux_len, ux_len) noexcept -> ux_len { return 0; },
        [](ux_len) noexcept -> ux_len { return 0; },
        [&fired](ux_len n, ux_len s) noexcept { fired.push_back({n, s}); },
        [&unsched](ux_len n) noexcept { unsched.push_back(n); });
    auto [order, start_of, makespan] = ret;
    ux_check(order == std::vector<ux_len>{0, 1, 2} &&
                 start_of == std::vector<ux_len>{0, 2, 2} && makespan == 3,
             "schedule.hpp calculate_critical_path_list_schedule: order "
             "[0,1,2], starts [0,2,2], makespan 3 (hand trace)");
    ux_check(fired == std::vector<std::pair<ux_len, ux_len>>{{0, 0},
                                                             {1, 2},
                                                             {2, 2}} &&
                 unsched.empty(),
             "schedule.hpp calculate_critical_path_list_schedule: "
             "on_schedule fires in schedule order, no unschedulables");
  }
  // ---- with one resource class of capacity 1
  {
    const auto deps = ux_rows({{}, {0}, {}});
    const std::vector<ux_len> lat{2, 2, 1};
    std::vector<std::pair<ux_len, ux_len>> fired{};
    auto ret = calculate_critical_path_list_schedule(
        deps, [&lat](ux_len n) noexcept -> ux_len { return lat[n]; }, ux_len(1),
        [](ux_len n, ux_len) noexcept -> ux_len { return n == 2 ? 0 : 1; },
        [](ux_len) noexcept -> ux_len { return 1; },
        [&fired](ux_len n, ux_len s) noexcept { fired.push_back({n, s}); },
        [](ux_len) noexcept {});
    auto [order, start_of, makespan] = ret;
    ux_check(order == std::vector<ux_len>{0, 1, 2} &&
                 start_of == std::vector<ux_len>{0, 2, 0} && makespan == 4,
             "schedule.hpp calculate_critical_path_list_schedule: "
             "resource-serialized starts [0,2,0], makespan 4");
    ux_check(fired ==
                 std::vector<std::pair<ux_len, ux_len>>{{0, 0}, {1, 2}, {2, 0}},
             "schedule.hpp calculate_critical_path_list_schedule: the "
             "resource-free node n2 still starts at cycle 0");
  }
  // ---- dependence cycle: nodes 0,1 unschedulable, node 2 clean
  {
    const auto deps = ux_rows({{1}, {0}, {}});
    const std::vector<ux_len> lat{1, 1, 5};
    std::vector<ux_len> unsched{};
    std::vector<std::pair<ux_len, ux_len>> fired{};
    auto ret = calculate_critical_path_list_schedule(
        deps, [&lat](ux_len n) noexcept -> ux_len { return lat[n]; }, ux_len(0),
        [](ux_len, ux_len) noexcept -> ux_len { return 0; },
        [](ux_len) noexcept -> ux_len { return 0; },
        [&fired](ux_len n, ux_len s) noexcept { fired.push_back({n, s}); },
        [&unsched](ux_len n) noexcept { unsched.push_back(n); });
    auto [order, start_of, makespan] = ret;
    ux_check(unsched == std::vector<ux_len>{0, 1} &&
                 order == std::vector<ux_len>{2} &&
                 start_of == std::vector<ux_len>{none_v, none_v, 0} &&
                 makespan == 5 &&
                 fired == std::vector<std::pair<ux_len, ux_len>>{{2, 0}},
             "schedule.hpp calculate_critical_path_list_schedule: cycle "
             "members leave via on_unschedulable ascending, rest scheduled");
  }
  // ---- self edge is unschedulable; empty graph is inert
  {
    const auto deps = ux_rows({{0}});
    std::vector<ux_len> unsched{};
    auto ret = calculate_critical_path_list_schedule(
        deps, [](ux_len) noexcept -> ux_len { return 3; }, ux_len(0),
        [](ux_len, ux_len) noexcept -> ux_len { return 0; },
        [](ux_len) noexcept -> ux_len { return 0; },
        [](ux_len, ux_len) noexcept {},
        [&unsched](ux_len n) noexcept { unsched.push_back(n); });
    auto [order, start_of, makespan] = ret;
    auto ret2 = calculate_critical_path_list_schedule(
        ux_rows({}), [](ux_len) noexcept -> ux_len { return 1; }, ux_len(0),
        [](ux_len, ux_len) noexcept -> ux_len { return 0; },
        [](ux_len) noexcept -> ux_len { return 0; },
        [](ux_len, ux_len) noexcept {}, [](ux_len) noexcept {});
    auto [order2, start_of2, makespan2] = ret2;
    ux_check(unsched == std::vector<ux_len>{0} && order.empty() &&
                 start_of == std::vector<ux_len>{none_v} && makespan == 0 &&
                 order2.empty() && start_of2.empty() && makespan2 == 0,
             "schedule.hpp calculate_critical_path_list_schedule: "
             "self-edge unschedulable + empty graph degenerate");
  }
  // ---- recurrence MII
  {
    // 2-node cycle: edge0 (0->1) lat 1 dist 0; edge1 (1->0) lat 1 dist 1
    const auto deps = ux_rows({{1}, {0}});
    const std::vector<ux_len> lat{1, 1};
    const std::vector<ux_len> dist{0, 1};
    const auto mii = calculate_recurrence_mii(
        deps, [&lat](ux_len e) noexcept -> ux_len { return lat[e]; },
        [&dist](ux_len e) noexcept -> ux_len { return dist[e]; });
    ux_check(mii == 2, "schedule.hpp calculate_recurrence_mii: 2-node cycle "
                       "ceil(2/1)=2 (hand)");
  }
  {
    const auto deps = ux_rows({{0}});
    const auto mii = calculate_recurrence_mii(
        deps, [](ux_len) noexcept -> ux_len { return 3; },
        [](ux_len) noexcept -> ux_len { return 1; });
    ux_check(mii == 3, "schedule.hpp calculate_recurrence_mii: self-loop "
                       "ceil(3/1)=3 (hand)");
  }
  {
    const auto mii = calculate_recurrence_mii(
        ux_rows({{1}, {}}), [](ux_len) noexcept -> ux_len { return 5; },
        [](ux_len) noexcept -> ux_len { return 1; });
    const auto mii0 = calculate_recurrence_mii(
        ux_rows({}), [](ux_len) noexcept -> ux_len { return 5; },
        [](ux_len) noexcept -> ux_len { return 1; });
    ux_check(mii == 0 && mii0 == 0,
             "schedule.hpp calculate_recurrence_mii: DAG and empty graph "
             "answer 0 (degenerate)");
  }
  {
    const auto mii = calculate_recurrence_mii(
        ux_rows({{0}}), [](ux_len) noexcept -> ux_len { return 5; },
        [](ux_len) noexcept -> ux_len { return 0; });
    ux_check(mii == 5,
             "schedule.hpp calculate_recurrence_mii: zero-distance cycle "
             "answers the latency cap (5*1)");
  }
  {
    // cycle A: lat 4+4 dist 1+1 -> ratio 4; cycle B: lat 3 dist 2 -> 1.5
    const auto deps = ux_rows({{1}, {0}, {2}, {}});
    const std::vector<ux_len> lat{4, 4, 3};
    const std::vector<ux_len> dist{1, 1, 2};
    const auto mii = calculate_recurrence_mii(
        deps, [&lat](ux_len e) noexcept -> ux_len { return lat[e]; },
        [&dist](ux_len e) noexcept -> ux_len { return dist[e]; });
    ux_check(mii == 4,
             "schedule.hpp calculate_recurrence_mii: max over two cycles "
             "is cycle A's ratio 4");
  }
  {
    // non-integer ratio 10/3 -> ceil 4
    const auto deps = ux_rows({{1}, {0}});
    const std::vector<ux_len> lat{5, 5};
    const std::vector<ux_len> dist{1, 2};
    const auto mii = calculate_recurrence_mii(
        deps, [&lat](ux_len e) noexcept -> ux_len { return lat[e]; },
        [&dist](ux_len e) noexcept -> ux_len { return dist[e]; });
    ux_check(mii == 4, "schedule.hpp calculate_recurrence_mii: ceil(10/3)=4 "
                       "(fractional ratio)");
  }
}

inline int ux_opt_analysis() {
  ux_oa_base();
  ux_oa_mark();
  ux_oa_liveness();
  ux_oa_pressure();
  ux_oa_region();
  ux_oa_schedule();
  const unsigned long long p = ux_oa_pass();
  const unsigned long long f = ux_oa_fail();
  std::printf("ux_opt_analysis: %llu/%llu checks passed, %llu failed\n", p,
              p + f, f);
  return int(f);
}

#endif // MJZ_TEST_USERS_UX_OPT_ANALYSIS_HPP_
