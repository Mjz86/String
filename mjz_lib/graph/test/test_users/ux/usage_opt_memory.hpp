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
/* UX usage driver for the opt "memory" family (Task 2-c).
 * A first-time user wrote this from the headers alone:
 *   mjz_lib/graph/opt/{alias,mem,escape,cse,dse,use_lists}.hpp
 * plus the faces their include chains pull in and openly expose
 * (opt/base.hpp, opt/fix.hpp, graph/csr.hpp).
 * Every check is hand-computed; PASS/FAIL printed per check. */
#ifndef MJZ_UX_USAGE_OPT_MEMORY_FILE_
#define MJZ_UX_USAGE_OPT_MEMORY_FILE_

#include "../../../opt/alias.hpp"
#include "../../../opt/cse.hpp"
#include "../../../opt/dse.hpp"
#include "../../../opt/escape.hpp"
#include "../../../opt/mem.hpp"
#include "../../../opt/use_lists.hpp"
/* directly-used chain-pulled faces:
 *   opt/base.hpp  (for_each_dom_scoped_block, none_v)
 *   opt/fix.hpp   (run_fixpoint, run_fixpoint_rebuild, fix_result_t)
 *   graph/csr.hpp (basic_forest_t, make_basic_forest, edge_id_t)  */
#include "../../../csr.hpp"
#include "../../../opt/base.hpp"
#include "../../../opt/fix.hpp"
#include "../../../ssa_phi_info.hpp"

namespace uxom {
using mjz::uintlen_t;
using mjz::version_t;
using mjz::graph_ns::basic_forest_t;
using mjz::graph_ns::edge_id_t;
using mjz::graph_ns::make_basic_forest;
namespace on = mjz::graph_ns::opt_ns;

inline constexpr version_t V{};

using rows_t = std::vector<std::vector<uintlen_t>>;
} // namespace uxom

inline int ux_opt_memory() {
  using namespace uxom;
  int failed = 0;
  unsigned total = 0;
  auto chk = [&](bool ok, const char *what) {
    ++total;
    if (ok)
      printf("[PASS] check %u: %s\n", total, what);
    else {
      ++failed;
      printf("[FAIL] check %u: %s\n", total, what);
    }
  };

  /* ================= alias.hpp : resolve_single_ids ================= */
  {
    std::vector<on::alias_def_t> defs{
        on::alias_def_t{.var = 4, .kind = on::alias_phi_v, .args = {1, 2}},
        on::alias_def_t{.var = 2, .kind = on::alias_copy_v, .src = 0},
        on::alias_def_t{.var = 1, .kind = on::alias_copy_v, .src = 0},
        on::alias_def_t{.var = 5, .kind = on::alias_phi_v, .args = {0, 3}}};
    std::vector<uintlen_t> single{10, on::none_v, on::none_v,
                                  20, on::none_v, on::none_v};
    on::resolve_single_ids(defs, single, 6, 8);
    chk(single[0] == 10 && single[1] == 10 && single[2] == 10 &&
            single[3] == 20 && single[4] == 10 && single[5] == on::none_v,
        "alias: copies chain + agreeing phi fixpoint [10,10,10,20,10,none]");
    std::vector<uintlen_t> single2{10, on::none_v, on::none_v,
                                   20, on::none_v, on::none_v};
    on::resolve_single_ids(defs, single2, 6, 1);
    chk(single2[1] == 10 && single2[2] == 10 && single2[4] == on::none_v,
        "alias: max_rounds=1 resolves only the copies (patience cap)");
    std::vector<uintlen_t> single3{10, on::none_v, on::none_v,
                                   20, on::none_v, on::none_v};
    on::resolve_single_ids(defs, single3, 6, 0);
    chk(single3[1] == on::none_v && single3[2] == on::none_v,
        "alias: max_rounds=0 makes no progress at all");
  }
  {
    std::vector<on::alias_def_t> no_defs{};
    std::vector<uintlen_t> single{7, on::none_v};
    on::resolve_single_ids(no_defs, single, 2, 8);
    chk(single[0] == 7 && single[1] == on::none_v,
        "alias: empty defs leave the seeded table untouched (degenerate)");
  }
  {
    std::vector<on::alias_def_t> defs{
        on::alias_def_t{.var = 0, .kind = on::alias_phi_v, .args = {}}};
    std::vector<uintlen_t> single{10, on::none_v};
    on::resolve_single_ids(defs, single, 2, 8);
    chk(single[0] == on::none_v,
        "alias: phi with empty args is obscure -> none even over a seed");
  }
  {
    std::vector<on::alias_def_t> defs{
        on::alias_def_t{.var = 9, .kind = on::alias_copy_v, .src = 0},
        on::alias_def_t{.var = 1, .kind = on::alias_copy_v, .src = 99},
        on::alias_def_t{.var = 1, .kind = on::alias_phi_v, .args = {0, 77}}};
    std::vector<uintlen_t> single{10, on::none_v};
    on::resolve_single_ids(defs, single, 2, 8);
    chk(single[0] == 10 && single[1] == on::none_v,
        "alias: junk var / junk src / junk phi-arg rows are skipped");
  }

  /* ================= mem.hpp : run_dom_scoped_table ================= */
  const auto never_kill = [](uintlen_t, uintlen_t, uintlen_t, uintlen_t,
                             on::mem_event_t) noexcept -> bool {
    return false;
  };
  const auto exact_slot_kill = [](uintlen_t g, uintlen_t t, uintlen_t a,
                                  uintlen_t b,
                                  on::mem_event_t ev) noexcept -> bool {
    return g == ev.group && t == ev.key_tag &&
           (ev.key_tag ? b == ev.key_b : a == ev.key_a);
  };
  {
    basic_forest_t<V, std::vector<uintlen_t>> dom =
        make_basic_forest<V>(rows_t{{}});
    std::vector<std::vector<on::mem_event_t>> evs{
        {on::mem_event_t{.kind = on::mem_store_v,
                         .group = 1,
                         .key_tag = 0,
                         .key_a = 7,
                         .val = 100},
         on::mem_event_t{.kind = on::mem_load_v,
                         .group = 1,
                         .key_tag = 0,
                         .key_a = 7,
                         .val = 50},
         on::mem_event_t{.kind = on::mem_load_v,
                         .group = 1,
                         .key_tag = 0,
                         .key_a = 7,
                         .val = 51}}};
    std::vector<char> drop{0};
    auto hits = on::run_dom_scoped_table<V>(dom, drop, evs, never_kill);
    chk(hits.size() == 2 && hits[0].found && hits[0].val == 100 &&
            hits[0].from_store && hits[1].found && hits[1].val == 100 &&
            hits[1].from_store,
        "mem: both loads hit the STORE entry (first-match shadows the load "
        "re-record)");
  }
  {
    basic_forest_t<V, std::vector<uintlen_t>> dom =
        make_basic_forest<V>(rows_t{{}});
    std::vector<std::vector<on::mem_event_t>> evs{
        {on::mem_event_t{.kind = on::mem_store_v,
                         .group = 1,
                         .key_tag = 0,
                         .key_a = 7,
                         .val = 100},
         on::mem_event_t{.kind = on::mem_store_v,
                         .group = 1,
                         .key_tag = 0,
                         .key_a = 7,
                         .val = 200},
         on::mem_event_t{
             .kind = on::mem_load_v, .group = 1, .key_tag = 0, .key_a = 7}}};
    std::vector<char> drop{0};
    auto hits = on::run_dom_scoped_table<V>(dom, drop, evs, exact_slot_kill);
    chk(hits.size() == 1 && hits[0].found && hits[0].val == 200 &&
            hits[0].from_store,
        "mem: may_kill store kills the remembered slot, then re-pushes (val "
        "200)");
  }
  {
    basic_forest_t<V, std::vector<uintlen_t>> dom =
        make_basic_forest<V>(rows_t{{1, 2}, {3}, {}, {}});
    std::vector<std::vector<on::mem_event_t>> evs{
        {on::mem_event_t{.kind = on::mem_store_v,
                         .group = 2,
                         .key_tag = 0,
                         .key_a = 1,
                         .val = 5},
         on::mem_event_t{.kind = on::mem_store_v,
                         .group = 2,
                         .key_tag = 0,
                         .key_a = 2,
                         .val = 6}},
        {on::mem_event_t{.kind = on::mem_store_v,
                         .group = 2,
                         .key_tag = 0,
                         .key_a = 3,
                         .val = 7}},
        {on::mem_event_t{
             .kind = on::mem_load_v, .group = 2, .key_tag = 0, .key_a = 1},
         on::mem_event_t{
             .kind = on::mem_load_v, .group = 2, .key_tag = 0, .key_a = 3}},
        {}};
    std::vector<char> drop{0, 0, 0, 0};
    auto hits = on::run_dom_scoped_table<V>(dom, drop, evs, never_kill);
    chk(hits.size() == 2 && hits[0].found && hits[0].val == 5 &&
            hits[0].from_store && !hits[1].found,
        "mem: store in a dead subtree invisible to the sibling; root's "
        "survives");
  }
  {
    basic_forest_t<V, std::vector<uintlen_t>> dom =
        make_basic_forest<V>(rows_t{{1, 2}, {}, {}, {}});
    std::vector<std::vector<on::mem_event_t>> evs{
        {on::mem_event_t{.kind = on::mem_store_v,
                         .group = 1,
                         .key_tag = 0,
                         .key_a = 4,
                         .val = 42}},
        {on::mem_event_t{
            .kind = on::mem_load_v, .group = 1, .key_tag = 0, .key_a = 4}},
        {on::mem_event_t{
            .kind = on::mem_load_v, .group = 1, .key_tag = 0, .key_a = 4}},
        {}};
    std::vector<char> drop{0, 0, 1, 0};
    auto hits = on::run_dom_scoped_table<V>(dom, drop, evs, never_kill);
    chk(hits.size() == 2 && hits[0].found && hits[0].val == 42 &&
            hits[0].from_store && !hits[1].found,
        "mem: drop_at join block drops the dominator state (sibling load "
        "misses)");
  }
  {
    basic_forest_t<V, std::vector<uintlen_t>> dom =
        make_basic_forest<V>(rows_t{{}});
    std::vector<std::vector<on::mem_event_t>> evs{
        {on::mem_event_t{.kind = on::mem_store_v,
                         .group = 1,
                         .key_tag = 0,
                         .key_a = 4,
                         .val = 42},
         on::mem_event_t{.kind = on::mem_store_v,
                         .group = 1,
                         .key_tag = 0,
                         .key_a = 4,
                         .val = on::none_v},
         on::mem_event_t{
             .kind = on::mem_load_v, .group = 1, .key_tag = 0, .key_a = 4},
         on::mem_event_t{.kind = on::mem_clear_v},
         on::mem_event_t{.kind = on::mem_store_v,
                         .group = 1,
                         .key_tag = 0,
                         .key_a = 4,
                         .val = 55},
         on::mem_event_t{
             .kind = on::mem_load_v, .group = 1, .key_tag = 0, .key_a = 4}}};
    std::vector<char> drop{0};
    auto hits = on::run_dom_scoped_table<V>(dom, drop, evs, exact_slot_kill);
    chk(hits.size() == 2 && !hits[0].found && hits[1].found &&
            hits[1].val == 55 && hits[1].from_store,
        "mem: kill-only store (val=none) empties slot; clear drops all; reload "
        "hits");
  }
  {
    basic_forest_t<V, std::vector<uintlen_t>> dom =
        make_basic_forest<V>(rows_t{{}});
    std::vector<std::vector<on::mem_event_t>> evs{
        {on::mem_event_t{.kind = on::mem_store_v,
                         .group = 1,
                         .key_tag = 1,
                         .key_b = 9,
                         .val = 77},
         on::mem_event_t{.kind = on::mem_load_v,
                         .group = 1,
                         .key_tag = 1,
                         .key_a = 222,
                         .key_b = 9},
         on::mem_event_t{
             .kind = on::mem_load_v, .group = 1, .key_tag = 1, .key_b = 8},
         on::mem_event_t{
             .kind = on::mem_load_v, .group = 1, .key_tag = 0, .key_a = 9}}};
    std::vector<char> drop{0};
    auto hits = on::run_dom_scoped_table<V>(dom, drop, evs, never_kill);
    bool ok = hits.size() == 3 && hits[0].found && hits[0].val == 77 &&
              hits[0].from_store && !hits[1].found && !hits[2].found;
    std::vector<std::vector<on::mem_event_t>> no_events{{}};
    auto quiet = on::run_dom_scoped_table<V>(dom, drop, no_events, never_kill);
    chk(ok && quiet.empty(), "mem: tag!=0 matches on key_b only (key_a "
                             "ignored); empty run is silent");
  }
  {
    basic_forest_t<V, std::vector<uintlen_t>> dom =
        make_basic_forest<V>(rows_t{{}});
    std::vector<std::vector<on::mem_event_t>> evs{
        {on::mem_event_t{.kind = on::mem_store_v,
                         .group = 1,
                         .key_tag = 0,
                         .key_a = 4,
                         .val = 1},
         on::mem_event_t{.kind = on::mem_store_v,
                         .group = 1,
                         .key_tag = 0,
                         .key_a = 4,
                         .val = 2},
         on::mem_event_t{
             .kind = on::mem_load_v, .group = 1, .key_tag = 0, .key_a = 4}}};
    std::vector<char> drop{0};
    auto hits = on::run_dom_scoped_table<V>(dom, drop, evs, never_kill);
    chk(hits.size() == 1 && hits[0].found && hits[0].val == 1 &&
            hits[0].from_store,
        "mem: never-killing model keeps the FIRST store visible (first-match)");
  }

  /* ================= escape.hpp : calculate_copy_closure / scan
   * ================= */
  {
    std::vector<uintlen_t> src{0, 1, 3}, dst{1, 2, 4}, seeds{0};
    auto ali = on::calculate_copy_closure<V>(src, dst, seeds, 6);
    chk(ali.size() == 6 && ali[0] && ali[1] && ali[2] && !ali[3] && !ali[4] &&
            !ali[5],
        "escape: closure follows the copy chain 0->1->2 from seed 0");
  }
  {
    std::vector<uintlen_t> src{}, dst{}, seeds{2, 88};
    auto ali = on::calculate_copy_closure<V>(src, dst, seeds, 6);
    chk(ali.size() == 6 && ali[2] && !ali[0] && !ali[1] && !ali[3] && !ali[4] &&
            !ali[5],
        "escape: lone seed, no copies -> member; junk seed (88) ignored");
  }
  {
    std::vector<uintlen_t> src{0, 9, 5}, dst{1, 4, 99}, seeds{0, 5};
    auto ali = on::calculate_copy_closure<V>(src, dst, seeds, 6);
    chk(ali[0] && ali[1] && !ali[2] && !ali[3] && !ali[4] && ali[5],
        "escape: junk copy endpoints dropped from the closure space");
  }
  {
    std::vector<char> ali{1, 1, 1, 0, 0, 0};
    std::vector<std::vector<uintlen_t>> args{{0, 3}, {2}, {3}};
    std::vector<std::vector<int>> safe{{1, 0}, {}, {0}};
    chk(on::scan_position_escapes(args, safe, ali),
        "escape: member at a flag-less position escapes (missing flag = "
        "unsafe)");
    std::vector<std::vector<uintlen_t>> args2{{0, 3}, {3}};
    std::vector<std::vector<int>> safe2{{1, 0}, {0}};
    chk(!on::scan_position_escapes(args2, safe2, ali),
        "escape: safe handle slot + non-member operand do not escape");
    std::vector<std::vector<uintlen_t>> junk_args{{on::none_v}};
    std::vector<std::vector<int>> junk_safe{{}}; // parallel (empty) flag row
    std::vector<char> ali_one{1};
    chk(!on::scan_position_escapes(junk_args, junk_safe, ali_one),
        "escape: none_v operand is invisible even at an unsafe position");
    std::vector<std::vector<uintlen_t>> no_sites{};
    std::vector<std::vector<int>> no_flags{};
    chk(!on::scan_position_escapes(no_sites, no_flags, ali),
        "escape: no sites at all -> no escape (degenerate)");
  }

  /* ================= cse.hpp : memo hits + fixpoint rounds =================
   */
  {
    basic_forest_t<V, std::vector<uintlen_t>> dom =
        make_basic_forest<V>(rows_t{{1, 2}, {}, {}, {}});
    rows_t sites{{0}, {1, 2}, {3}, {}};
    rows_t kargs{{10, 11}, {10, 11}, {10, 12}, {10, 11}};
    std::vector<on::cse_query_t> queries{
        on::cse_query_t{.key_a = 5, .key_b = 1, .val = 100, .eligible = true},
        on::cse_query_t{.key_a = 5, .key_b = 1, .val = 101, .eligible = true},
        on::cse_query_t{.key_a = 5, .key_b = 1, .val = 102, .eligible = true},
        on::cse_query_t{.key_a = 5, .key_b = 1, .val = 103, .eligible = true}};
    auto hits =
        on::calculate_dominator_scoped_memo_hits<V>(dom, sites, kargs, queries);
    chk(hits.size() == 4 && !hits[0].found && hits[1].found &&
            hits[1].val == 100 && hits[1].site == 0 && !hits[2].found &&
            hits[3].found && hits[3].val == 100 && hits[3].site == 0,
        "cse: same key+args hit the dominating site; different args miss");
  }
  {
    basic_forest_t<V, std::vector<uintlen_t>> dom =
        make_basic_forest<V>(rows_t{{1, 2}, {3}, {}, {}});
    rows_t sites{{0}, {1, 3}, {2, 4}, {}};
    rows_t kargs{{7}, {7}, {7}, {9}, {9}};
    std::vector<on::cse_query_t> queries{
        on::cse_query_t{.key_a = 5, .key_b = 1, .val = 100, .eligible = true},
        on::cse_query_t{.key_a = 5, .key_b = 1, .val = 101, .eligible = true},
        on::cse_query_t{.key_a = 5, .key_b = 1, .val = 102, .eligible = true},
        on::cse_query_t{.key_a = 8, .key_b = 8, .val = 21, .eligible = true},
        on::cse_query_t{.key_a = 8, .key_b = 8, .val = 22, .eligible = true}};
    auto hits =
        on::calculate_dominator_scoped_memo_hits<V>(dom, sites, kargs, queries);
    chk(hits.size() == 5 && !hits[0].found && hits[1].found &&
            hits[1].val == 100 && hits[1].site == 0 && !hits[3].found &&
            hits[2].found && hits[2].val == 100 && !hits[4].found,
        "cse: entry recorded in a dead subtree dies before the sibling sees "
        "it");
  }
  {
    basic_forest_t<V, std::vector<uintlen_t>> dom =
        make_basic_forest<V>(rows_t{{}});
    rows_t sites{{0, 1}};
    rows_t kargs{{7}, {7}};
    std::vector<on::cse_query_t> queries{
        on::cse_query_t{.key_a = 5, .key_b = 5, .val = 1, .eligible = false},
        on::cse_query_t{.key_a = 5, .key_b = 5, .val = 2, .eligible = true}};
    auto hits =
        on::calculate_dominator_scoped_memo_hits<V>(dom, sites, kargs, queries);
    chk(hits.size() == 2 && !hits[0].found && !hits[1].found,
        "cse: ineligible site is transparent (no record, later same-key miss)");
  }
  {
    basic_forest_t<V, std::vector<uintlen_t>> dom =
        make_basic_forest<V>(rows_t{{}});
    rows_t sites{{0, 99}};
    rows_t kargs{{7}};
    std::vector<on::cse_query_t> queries{
        on::cse_query_t{.key_a = 5, .key_b = 5, .val = 1, .eligible = true}};
    auto hits =
        on::calculate_dominator_scoped_memo_hits<V>(dom, sites, kargs, queries);
    chk(hits.size() == 1 && !hits[0].found,
        "cse: junk site id in the block row is skipped without crash");
  }
  {
    uintlen_t ctr = 0;
    auto step = [&](uintlen_t) noexcept { return ++ctr < 3; };
    chk(on::calculate_fixpoint_rounds(step, 8) == 2,
        "cse: fixpoint rounds counts CHANGING rounds (2; quiet round "
        "excluded)");
    uintlen_t ctr2 = 0;
    auto step2 = [&](uintlen_t) noexcept { return ++ctr2 < 1; };
    chk(on::calculate_fixpoint_rounds(step2, 8) == 0,
        "cse: quiet FIRST round answers zero rounds");
    uintlen_t ctr3 = 0;
    auto step3 = [&](uintlen_t) noexcept {
      (void)++ctr3;
      return true;
    };
    chk(on::calculate_fixpoint_rounds(step3, 3) == 3 &&
            on::calculate_fixpoint_rounds(step3, 0) == 0,
        "cse: round cap honored (3 of 3) and zero cap runs nothing");
  }

  /* ================= dse.hpp : calculate_dead_stores ================= */
  {
    std::vector<std::vector<on::dse_event_t>> evs{
        {on::dse_event_t{
             .kind = on::dse_store_v, .group = 1, .key = 5, .val = 10},
         on::dse_event_t{
             .kind = on::dse_store_v, .group = 1, .key = 5, .val = 10},
         on::dse_event_t{
             .kind = on::dse_store_v, .group = 1, .key = 5, .val = 20},
         on::dse_event_t{.kind = on::dse_load_v, .group = 1, .key = 5},
         on::dse_event_t{
             .kind = on::dse_store_v, .group = 1, .key = 5, .val = 20},
         on::dse_event_t{
             .kind = on::dse_store_v, .group = 1, .key = 5, .val = 30},
         on::dse_event_t{
             .kind = on::dse_store_v, .group = 1, .key = 5, .val = 40}}};
    auto dead = on::calculate_dead_stores<V>(evs);
    chk(dead.size() == 4 && dead[0].site == 1 &&
            dead[0].rule == on::dse_same_v && dead[1].site == 0 &&
            dead[1].rule == on::dse_overwrite_v && dead[2].site == 4 &&
            dead[2].rule == on::dse_same_v && dead[3].site == 5 &&
            dead[3].rule == on::dse_overwrite_v,
        "dse: same-value / overwrite rules with a read in between");
  }
  {
    std::vector<std::vector<on::dse_event_t>> evs{
        {on::dse_event_t{
             .kind = on::dse_store_v, .group = 1, .key = 1, .val = 5},
         on::dse_event_t{.kind = on::dse_break_v},
         on::dse_event_t{
             .kind = on::dse_store_v, .group = 1, .key = 1, .val = 5},
         on::dse_event_t{
             .kind = on::dse_store_v, .group = 1, .key = 1, .val = 5}}};
    auto dead = on::calculate_dead_stores<V>(evs);
    chk(dead.size() == 1 && dead[0].site == 3 && dead[0].rule == on::dse_same_v,
        "dse: break event empties the window (post-break store is fresh)");
  }
  {
    std::vector<std::vector<on::dse_event_t>> evs{
        {on::dse_event_t{
             .kind = on::dse_store_v, .group = 2, .key = 7, .val = 1},
         on::dse_event_t{.kind = on::dse_load_v, .group = 2, .key = 7},
         on::dse_event_t{
             .kind = on::dse_store_v, .group = 2, .key = 7, .val = 2}},
        {on::dse_event_t{
             .kind = on::dse_store_v, .group = 2, .key = 7, .val = 1},
         on::dse_event_t{
             .kind = on::dse_store_v, .group = 2, .key = 7, .val = 2}}};
    auto dead = on::calculate_dead_stores<V>(evs);
    chk(dead.size() == 1 && dead[0].site == 3 &&
            dead[0].rule == on::dse_overwrite_v,
        "dse: a read vetoes the overwrite; rows are independent windows");
  }
  {
    std::vector<std::vector<on::dse_event_t>> evs{
        {on::dse_event_t{
             .kind = on::dse_store_v, .group = 1, .key = 5, .val = 9},
         on::dse_event_t{
             .kind = on::dse_store_v, .group = 2, .key = 5, .val = 8},
         on::dse_event_t{
             .kind = on::dse_store_v, .group = 1, .key = 5, .val = 7}}};
    auto dead = on::calculate_dead_stores<V>(evs);
    std::vector<std::vector<on::dse_event_t>> nothing{
        {}, {on::dse_event_t{.kind = on::dse_load_v, .group = 1, .key = 5}}};
    auto dead2 = on::calculate_dead_stores<V>(nothing);
    std::vector<std::vector<on::dse_event_t>> nothinger{};
    auto dead3 = on::calculate_dead_stores<V>(nothinger);
    chk(dead.size() == 1 && dead[0].site == 0 &&
            dead[0].rule == on::dse_overwrite_v && dead2.empty() &&
            dead3.empty(),
        "dse: (group,key) identity exact; empty rows / lone loads are quiet");
  }

  /* ================= use_lists.hpp : dedup_worklist_t ================= */
  {
    on::dedup_worklist_t<V> wl(4);
    bool ok =
        wl.is_empty() && wl.size() == 0 && wl.max_size() == 4 && !wl.has_next();
    ok = ok && wl.push(0) && wl.push(1) && !wl.push(0) && wl.push(2) &&
         wl.size() == 3;
    const uintlen_t first = wl.pop_next();
    ok = ok && first == 0 && wl.size() == 2 && wl.push(0) && wl.size() == 3;
    const uintlen_t a = wl.pop_next(), b = wl.pop_next(), c = wl.pop_next();
    ok = ok && a == 1 && b == 2 && c == 0 && wl.is_empty() && !wl.has_next();
    chk(ok,
        "use_lists: worklist dedup + FIFO + re-push-after-pop + size/max_size");
  }

  /* ============ use_lists.hpp : make_event_use_lists ============ */
  {
    basic_forest_t<V, std::vector<uintlen_t>> phis =
        make_basic_forest<V>(rows_t{{0}, {1, 2}, {}});
    std::vector<std::vector<uintlen_t>> events{{0, 1}, {2}, {}};
    auto rr = [&](uintlen_t blk, uintlen_t e) noexcept -> uintlen_t {
      if (blk == 0 && e == 0)
        return 0;
      if (blk == 0 && e == 1)
        return on::none_v;
      if (blk == 1 && e == 0)
        return 1;
      return on::none_v;
    };
    auto lists = on::make_event_use_lists<V>(phis, events, 3, rr);
    chk(lists.events_of_block.nodes_index ==
                (std::vector<uintlen_t>{0, 2, 3}) &&
            lists.events_of_block.edges == (std::vector<uintlen_t>{0, 1, 2}) &&
            lists.events_of_block.make_source_of_edges() ==
                (std::vector<uintlen_t>{0, 0, 1}) &&
            phis.make_source_of_edges() == (std::vector<uintlen_t>{0, 1, 1}) &&
            lists.re_runs_of_source.nodes_index ==
                (std::vector<uintlen_t>{0, 1, 2}) &&
            lists.re_runs_of_source.edges == (std::vector<uintlen_t>{0, 2}),
        "use_lists: the canonical event forests (events nodes/edges/"
        "source-of + the caller phis source-of + the re-run forest)");
  }
  {
    basic_forest_t<V, std::vector<uintlen_t>> phis =
        make_basic_forest<V>(rows_t{{}, {}});
    std::vector<std::vector<uintlen_t>> events{{}, {}};
    auto rr = [&](uintlen_t, uintlen_t) noexcept -> uintlen_t {
      return on::none_v;
    };
    auto lists = on::make_event_use_lists<V>(phis, events, 0, rr);
    chk(lists.events_of_block.nodes_index == (std::vector<uintlen_t>{0, 0}) &&
            lists.events_of_block.edges.empty() &&
            lists.events_of_block.make_source_of_edges().empty() &&
            lists.re_runs_of_source.nodes_index.empty() &&
            lists.re_runs_of_source.edges.empty(),
        "use_lists: degenerate event lists (no events, no phis, zero sources)");
  }

  /* ============ ssa_phi_info.hpp : make_phi_user_of_source ============ */
  {
    basic_forest_t<V, std::vector<uintlen_t>> preds =
        make_basic_forest<V>(rows_t{{}, {0}, {0, 1}});
    basic_forest_t<V, std::vector<uintlen_t>> phis =
        make_basic_forest<V>(rows_t{{}, {0, 1}, {2}});
    uintlen_t saw_from = 0;
    auto operand = [&](edge_id_t<V> phi,
                       edge_id_t<V> arc) noexcept -> uintlen_t {
      if (arc.from == 2)
        saw_from = 1;
      if (phi.index == 0)
        return 5;
      if (phi.index == 1)
        return 3;
      if (phi.index == 2 && arc.to == 0)
        return 5;
      if (phi.index == 2 && arc.to == 1)
        return 2;
      return on::none_v;
    };
    auto phi_users =
        mjz::graph_ns::make_phi_user_of_source<V>(preds, phis, 6, operand);
    chk(phi_users.nodes_index == (std::vector<uintlen_t>{0, 0, 0, 1, 2, 2}) &&
            phi_users.edges == (std::vector<uintlen_t>{2, 1, 0, 2}) &&
            saw_from == 1,
        "ssa_phi_info: the phi user forest (nodes/edges) and pred-arc "
        "from==block identity");
  }
  {
    basic_forest_t<V, std::vector<uintlen_t>> preds =
        make_basic_forest<V>(rows_t{{}});
    basic_forest_t<V, std::vector<uintlen_t>> phis =
        make_basic_forest<V>(rows_t{{}});
    auto operand = [&](edge_id_t<V>, edge_id_t<V>) noexcept -> uintlen_t {
      return on::none_v;
    };
    auto phi_users =
        mjz::graph_ns::make_phi_user_of_source<V>(preds, phis, 0, operand);
    chk(phi_users.nodes_index.empty() && phi_users.edges.empty(),
        "ssa_phi_info: degenerate phi user lists (lone block, no phis, zero "
        "sources)");
  }

  /* ==== chain-pulled bonus faces: opt/base.hpp + opt/fix.hpp ==== */
  {
    basic_forest_t<V, std::vector<uintlen_t>> dom =
        make_basic_forest<V>(rows_t{{1, 2}, {3}, {}, {}});
    auto view = dom.range();
    uintlen_t ctr = 0;
    std::vector<uintlen_t> enter_seq{}, leave_mark_seq{};
    auto cap = [&]() noexcept -> uintlen_t { return ctr++; };
    auto enter = [&](uintlen_t b) noexcept { enter_seq.push_back(b); };
    auto leave = [&](uintlen_t b, uintlen_t m) noexcept {
      leave_mark_seq.push_back(b * 100 + m);
    };
    on::for_each_dom_scoped_block<V, uintlen_t>(view, cap, enter, leave);
    chk(enter_seq == (std::vector<uintlen_t>{0, 1, 3, 2}) &&
            leave_mark_seq == (std::vector<uintlen_t>{302, 101, 203, 0}),
        "base(chain): dom-scoped walk preorder enter + postorder leave w/ "
        "marks");
  }
  {
    uintlen_t ctr = 0;
    auto step = [&](uintlen_t) noexcept { return ++ctr < 3; };
    auto r = on::run_fixpoint<V>(step, 8);
    uintlen_t ctr2 = 0, rb = 0;
    auto step2 = [&](uintlen_t) noexcept { return ++ctr2 < 1; };
    auto rebuild = [&](uintlen_t) noexcept { ++rb; };
    auto r2 = on::run_fixpoint_rebuild<V>(rebuild, step2, 8);
    auto r3 = on::run_fixpoint_rebuild<V>(rebuild, step2, 0);
    chk(r.rounds == 2 && r.sweeps == 3 && r.changed_any && r2.rounds == 0 &&
            r2.sweeps == 1 && !r2.changed_any && rb == 1 && r3.sweeps == 0,
        "fix(chain): run_fixpoint / rebuild counters (rounds vs sweeps "
        "discipline)");
  }

  printf("ux_opt_memory: %u/%u checks passed, %d failed\n",
         total - unsigned(failed), total, failed);
  return failed;
}

#endif // MJZ_UX_USAGE_OPT_MEMORY_FILE_
