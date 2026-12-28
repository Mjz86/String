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
// usage_opt_cfg.hpp -- first-time-user UX exercise of the six opt-family
// headers: opt/cfg.hpp, opt/inv.hpp, opt/shape.hpp, opt/fix.hpp,
// opt/split.hpp, opt/apply.hpp (plus the include-chain faces they pull in:
// opt/base.hpp, opt/region.hpp).
// A CONTEXTLESS user wrote this from the headers alone: every expectation
// below was hand-computed from the header contracts before running.
#ifndef MJZ_TEST_USERS_UX_usage_opt_cfg_FILE_
#define MJZ_TEST_USERS_UX_usage_opt_cfg_FILE_

// true-relative includes from mjz_lib/test_users/ux/ :
#include "../../../opt/apply.hpp"
#include "../../../opt/cfg.hpp"
#include "../../../opt/fix.hpp"
#include "../../../opt/inv.hpp"
#include "../../../opt/shape.hpp"
#include "../../../opt/split.hpp"

namespace mjz_ux_opt_cfg {
using namespace mjz::graph_ns; // make_basic_forest / basic_forest_t / uintlen_t
                               // / version_t live in the PARENT namespace
using namespace mjz::graph_ns::opt_ns; // none_v + all six headers' faces

struct ux_log_t {
  unsigned passed{}, failed{}, next{};
  void check(bool ok, const char *what) {
    ++next;
    if (ok) {
      ++passed;
      std::printf("[PASS] check %u: %s\n", next, what);
    } else {
      ++failed;
      std::printf("[FAIL] check %u: %s\n", next, what);
    }
  }
};

using rows_t = std::vector<std::vector<uintlen_t>>;
inline auto mk_forest(const rows_t &rows) { return make_basic_forest(rows); }

// ---------------------------------------------------------------------------
// opt/cfg.hpp : calculate_splice_plan + region_uses_escape
// ---------------------------------------------------------------------------
inline void ux_cfg_splice(ux_log_t &L) {
  // 4-block straight chain: 0->1->2->3, entry 0, no phi.
  // 0 absorbs 1 (rekeys 2's pred 1->0), then 2 absorbs 3.
  const rows_t succ_rows = {{1}, {2}, {3}, {}};
  const rows_t pred_rows = {{}, {0}, {1}, {2}};
  const std::vector<char> no_phi = {0, 0, 0, 0};
  const splice_plan_t plan = calculate_splice_plan(
      mk_forest(succ_rows), mk_forest(pred_rows), uintlen_t{0}, no_phi);
  L.check(plan.absorbed_of == std::vector<uintlen_t>{none_v, 0, none_v, 2},
          "cfg::calculate_splice_plan absorbed_of on a straight 4-block chain");
  L.check(plan.merges_of == std::vector<uintlen_t>{1, none_v, 3, none_v},
          "cfg::calculate_splice_plan merges_of on a straight 4-block chain");

  // phi veto: block 1 has a phi -> nobody absorbs IT (as the successor);
  // but block 1 still absorbs ITS single successor 2.
  const rows_t succ2 = {{1}, {2}, {}};
  const rows_t pred2 = {{}, {0}, {1}};
  const splice_plan_t plan2 =
      calculate_splice_plan(mk_forest(succ2), mk_forest(pred2), uintlen_t{0},
                            std::vector<char>{0, 1, 0});
  L.check(plan2.absorbed_of == std::vector<uintlen_t>{none_v, none_v, 1} &&
              plan2.merges_of == std::vector<uintlen_t>{none_v, 2, none_v},
          "cfg::calculate_splice_plan: a phi block is not absorbed, but "
          "still absorbs its own successor");

  // multi-pred veto: node 1 is entered from 0 AND from itself (self loop).
  const rows_t succ3 = {{1}, {1}};
  const rows_t pred3 = {{}, {0, 1}};
  const splice_plan_t plan3 =
      calculate_splice_plan(mk_forest(succ3), mk_forest(pred3), uintlen_t{0},
                            std::vector<char>{0, 0});
  L.check(plan3.merges_of == std::vector<uintlen_t>{none_v, none_v},
          "cfg::calculate_splice_plan multi-pred node is never absorbed");

  // degenerate: empty CFG.
  const splice_plan_t plan4 =
      calculate_splice_plan(mk_forest(rows_t{}), mk_forest(rows_t{}),
                            uintlen_t{0}, std::vector<char>{});
  L.check(plan4.absorbed_of.empty() && plan4.merges_of.empty(),
          "cfg::calculate_splice_plan on an empty CFG yields empty tables");

  // degenerate: lone node, no successors.
  const splice_plan_t plan5 =
      calculate_splice_plan(mk_forest(rows_t{{}}), mk_forest(rows_t{{}}),
                            uintlen_t{0}, std::vector<char>{0});
  L.check(plan5.absorbed_of == std::vector<uintlen_t>{none_v},
          "cfg::calculate_splice_plan on a lone dead node pairs nothing");
}

inline void ux_cfg_region_uses_escape(ux_log_t &L) {
  // vars: v0 defined at site 0, v1 at site 1, v2 undefined.
  const std::vector<uintlen_t> def_site = {0, 1, none_v};
  const rows_t args = {{}, {0}, {1}, {2}}; // per-site operand rows
  L.check(region_uses_escape(def_site, args, uintlen_t{1}, uintlen_t{2}),
          "cfg::region_uses_escape: site 2 (outside [1,2)) reads v1 defined "
          "inside -> escapes");
  L.check(!region_uses_escape(def_site, args, uintlen_t{2}, uintlen_t{3}),
          "cfg::region_uses_escape: no outside read of a [2,3)-local def");
  L.check(!region_uses_escape(def_site, rows_t{}, uintlen_t{0}, uintlen_t{1}),
          "cfg::region_uses_escape: empty site table never escapes");
  L.check(!region_uses_escape(def_site, args, uintlen_t{1}, uintlen_t{1}),
          "cfg::region_uses_escape: empty region (lo == hi) never escapes");
}

// ---------------------------------------------------------------------------
// opt/inv.hpp : find_unique_outside_pred + calculate_first_invariant_site
// ---------------------------------------------------------------------------
inline void ux_inv_pred(ux_log_t &L) {
  const std::vector<uintlen_t> preds = {5, 2, 3};
  const std::vector<char> il = {0, 0, 1, 1, 1, 0};
  const auto r = find_unique_outside_pred(preds, il);
  L.check(r.first == 5 && r.second == 1,
          "inv::find_unique_outside_pred: one outside pred 5 among insiders");

  const std::vector<uintlen_t> preds2 = {4, 9};
  const std::vector<char> il2(10, 0);
  const auto r2 = find_unique_outside_pred(preds2, il2);
  L.check(r2.first == 9 && r2.second == 2,
          "inv::find_unique_outside_pred: two outside preds, the LAST one is "
          "the preheader candidate");

  const auto r3 = find_unique_outside_pred(std::vector<uintlen_t>{1, 2},
                                           std::vector<char>{0, 1, 1});
  L.check(r3.first == none_v && r3.second == 0,
          "inv::find_unique_outside_pred: all preds inside -> none_v");

  const auto r4 = find_unique_outside_pred(std::vector<uintlen_t>{},
                                           std::vector<char>{0, 1, 1});
  L.check(r4.first == none_v && r4.second == 0,
          "inv::find_unique_outside_pred: empty pred row -> none_v");
}

inline void ux_inv_site(ux_log_t &L) {
  // loop = header 1 + members {2,3}; preheader 0; 6 blocks.
  const std::vector<uintlen_t> loop_row = {2, 3};
  const std::vector<char> in_loop = {0, 1, 1, 1, 0, 0};
  // v0@5 dominates preheader (interval [1,11) sup of [1,10)); v1@4 does
  // not; v2@2 is defined inside; v3 is const.
  const std::vector<uintlen_t> def_blk = {5, 4, 2, 1};
  const std::vector<char> const_mask = {0, 0, 0, 1};
  const std::vector<uintlen_t> dom_begin = {1, 3, 4, 5, 8, 1};
  const std::vector<uintlen_t> dom_end = {10, 6, 5, 6, 9, 11};
  const rows_t site_rows = {{}, {0, 1}, {2, 3}, {4, 5}, {}, {}};
  const rows_t arg_rows = {{}, {1}, {0, 3}, {2}, {1}, {}};
  const auto sites = mk_forest(site_rows);
  const auto argsf = mk_forest(arg_rows);

  // s0 (args none) ineligible; s1 uses v1 (not dominating) -> body site 2
  // uses v0+v3 (both invariant) is the first hoistable site.
  const auto r = calculate_first_invariant_site(
      loop_row, uintlen_t{1}, uintlen_t{0}, in_loop, def_blk, const_mask,
      dom_begin, dom_end, sites, argsf, std::vector<char>{0, 1, 1, 1, 1, 1});
  L.check(r.first == 2 && r.second == 2,
          "inv::calculate_first_invariant_site: first hoistable site is "
          "(block 2, site 2); header site 1 fails on v1");

  // header-first discipline: with s0 eligible and arg-free it wins.
  const auto r2 = calculate_first_invariant_site(
      loop_row, uintlen_t{1}, uintlen_t{0}, in_loop, def_blk, const_mask,
      dom_begin, dom_end, sites, argsf, std::vector<char>{1, 1, 1, 1, 1, 1});
  L.check(r2.first == 1 && r2.second == 0,
          "inv::calculate_first_invariant_site scans the HEADER first");

  // none_v operand = "absent" and is invariant.
  const rows_t arg_rows2 = {{}, {none_v}, {0, 3}, {2}, {1}, {}};
  const auto r3 = calculate_first_invariant_site(
      loop_row, uintlen_t{1}, uintlen_t{0}, in_loop, def_blk, const_mask,
      dom_begin, dom_end, mk_forest(site_rows), mk_forest(arg_rows2),
      std::vector<char>{0, 1, 1, 1, 1, 1});
  L.check(r3.first == 1 && r3.second == 1,
          "inv::calculate_first_invariant_site: a none_v operand is absent "
          "(invariant)");

  // nothing eligible.
  const auto r4 = calculate_first_invariant_site(
      loop_row, uintlen_t{1}, uintlen_t{0}, in_loop, def_blk, const_mask,
      dom_begin, dom_end, sites, argsf, std::vector<char>{0, 0, 0, 0, 0, 0});
  L.check(r4.first == none_v && r4.second == none_v,
          "inv::calculate_first_invariant_site: nothing eligible -> "
          "{none_v, none_v}");

  // degenerate: empty member row and an empty header site row.
  const auto r5 = calculate_first_invariant_site(
      std::vector<uintlen_t>{}, uintlen_t{1}, uintlen_t{0}, in_loop, def_blk,
      const_mask, dom_begin, dom_end,
      mk_forest(rows_t(6, std::vector<uintlen_t>{})), mk_forest(rows_t{}),
      std::vector<char>{});
  L.check(r5.first == none_v && r5.second == none_v,
          "inv::calculate_first_invariant_site: lone header, no sites -> "
          "{none_v, none_v}");
}

// ---------------------------------------------------------------------------
// opt/shape.hpp : calculate_header_preds + calculate_loop_shape +
// for_each_exit_edge
// ---------------------------------------------------------------------------
inline void ux_shape_header_preds(ux_log_t &L) {
  const std::vector<uintlen_t> pred_row = {0, 4, 2};
  const std::vector<char> il = {0, 1, 1, 0, 1, 0}; // 4 and 2 inside, 0 out
  const header_preds_t hp = calculate_header_preds(pred_row, il);
  L.check(hp.pre == 0 && hp.latch == 2 && hp.n_in == 2 && hp.n_out == 1,
          "shape::calculate_header_preds: LAST inside pred is the latch, "
          "LAST outside the preheader");

  const header_preds_t he =
      calculate_header_preds(std::vector<uintlen_t>{}, il);
  L.check(he.pre == none_v && he.latch == none_v && he.n_in == 0 &&
              he.n_out == 0,
          "shape::calculate_header_preds: empty pred row");

  const header_preds_t hj =
      calculate_header_preds(std::vector<uintlen_t>{99}, il);
  L.check(hj.pre == 99 && hj.n_out == 1 && hj.n_in == 0,
          "shape::calculate_header_preds: an out-of-range pred counts as an "
          "OUTSIDE pred");
}

inline void ux_shape_loop_shape(ux_log_t &L) {
  const std::vector<uintlen_t> pred_row = {0, 2};
  const std::vector<char> il = {0, 1, 1, 0, 0};

  const loop_shape_t sh =
      calculate_loop_shape(pred_row, il, uintlen_t{1}, uintlen_t{3});
  L.check(sh.ok && sh.pre == 0 && sh.latch == 2 && sh.body == 1 && sh.X == 3,
          "shape::calculate_loop_shape: canonical test-first shape");

  const loop_shape_t sw =
      calculate_loop_shape(pred_row, il, uintlen_t{3}, uintlen_t{1});
  L.check(sw.ok && sw.body == 1 && sw.X == 3,
          "shape::calculate_loop_shape: arms swapped in slot order still "
          "classify body/X");

  const loop_shape_t both =
      calculate_loop_shape(pred_row, il, uintlen_t{1}, uintlen_t{2});
  L.check(!both.ok && both.pre == 0 && both.latch == 2 && both.body == none_v &&
              both.X == none_v,
          "shape::calculate_loop_shape: both arms staying in -> ok=false "
          "(pre/latch retained)");

  const loop_shape_t two = calculate_loop_shape(
      std::vector<uintlen_t>{2, 4}, std::vector<char>{0, 1, 1, 0, 1},
      uintlen_t{1}, uintlen_t{3});
  L.check(!two.ok && two.pre == none_v && two.latch == none_v,
          "shape::calculate_loop_shape: two latches -> nothing set at all");
}

inline void ux_shape_exit_edges(ux_log_t &L) {
  // loop = {1,2}; header 1 branches 2 (body) / 3 (exit); flat edge ids:
  // e0=(0,1) e1=(1,2) e2=(1,3) e3=(2,1) e4=(3,4) e5=(4,5).
  const rows_t succ_rows = {{1}, {2, 3}, {1}, {4}, {5}, {}};
  const std::vector<char> il = {0, 1, 1, 0, 0, 0};
  const auto succs = mk_forest(succ_rows);

  std::vector<uintlen_t> eidx{}, efrom{}, eto{};
  const bool ret = for_each_exit_edge(succs, il, none_v, none_v, none_v,
                                      [&](auto e) noexcept {
                                        eidx.push_back(e.index);
                                        efrom.push_back(e.from);
                                        eto.push_back(e.to);
                                      });
  L.check(ret && eidx == std::vector<uintlen_t>{2} &&
              efrom == std::vector<uintlen_t>{1} &&
              eto == std::vector<uintlen_t>{3},
          "shape::for_each_exit_edge: exactly the (1->3) exit, by its flat "
          "CSR edge id 2");

  std::vector<uintlen_t> skipped{};
  const bool ret2 =
      for_each_exit_edge(succs, il, uintlen_t{2}, none_v, none_v,
                         [&](auto) noexcept { skipped.push_back(1); });
  L.check(ret2 && skipped.empty(),
          "shape::for_each_exit_edge: skip_edge suppresses the primary "
          "exit");

  std::vector<uintlen_t> forbidden{};
  const bool ret3 =
      for_each_exit_edge(succs, il, none_v, uintlen_t{3}, none_v,
                         [&](auto) noexcept { forbidden.push_back(1); });
  L.check(!ret3 && forbidden.size() == 1,
          "shape::for_each_exit_edge: forbidden target emits the edge, "
          "then returns false");

  const rows_t degenerate_rows = {{1}, {3, 3}, {1}, {4}, {5}, {}};
  std::vector<uintlen_t> none_emitted{};
  const bool ret4 =
      for_each_exit_edge(mk_forest(degenerate_rows), il, none_v, none_v, none_v,
                         [&](auto) noexcept { none_emitted.push_back(1); });
  L.check(!ret4 && none_emitted.empty(),
          "shape::for_each_exit_edge: both arms on ONE outside target is "
          "the degeneracy (false, no emission)");
}

// ---------------------------------------------------------------------------
// opt/fix.hpp : run_fixpoint + run_fixpoint_rebuild
// ---------------------------------------------------------------------------
inline void ux_fix(ux_log_t &L) {
  uintlen_t calls{};
  const auto step = [&](uintlen_t r) noexcept {
    ++calls;
    return r < 2; // two changing rounds, then a quiet one
  };
  const fix_result_t R = run_fixpoint(step, uintlen_t{10});
  L.check(R.rounds == 2 && R.sweeps == 3 && R.changed_any && calls == 3,
          "fix::run_fixpoint: 2 changing rounds + 1 quiet sweep that runs "
          "but is not counted");

  const fix_result_t q =
      run_fixpoint([](uintlen_t) noexcept { return false; }, uintlen_t{10});
  L.check(q.rounds == 0 && q.sweeps == 1 && !q.changed_any,
          "fix::run_fixpoint: a quiet FIRST round runs once and reports "
          "zero");

  const fix_result_t c =
      run_fixpoint([](uintlen_t) noexcept { return true; }, uintlen_t{3});
  L.check(c.rounds == 3 && c.sweeps == 3 && c.changed_any,
          "fix::run_fixpoint: the cap is reached with no quiet round");

  const fix_result_t z =
      run_fixpoint([](uintlen_t) noexcept { return true; }, uintlen_t{0});
  L.check(z.rounds == 0 && z.sweeps == 0 && !z.changed_any,
          "fix::run_fixpoint: max_rounds = 0 runs nothing");

  std::vector<char> order{};
  const auto rebuild = [&](uintlen_t) noexcept { order.push_back('r'); };
  const auto step2 = [&](uintlen_t r) noexcept {
    order.push_back('s');
    return r < 1;
  };
  const fix_result_t R2 = run_fixpoint_rebuild(rebuild, step2, uintlen_t{10});
  L.check(R2.rounds == 1 && R2.sweeps == 2 && R2.changed_any,
          "fix::run_fixpoint_rebuild: 1 changing round + the quiet one");

  L.check(order == std::vector<char>{'r', 's', 'r', 's'},
          "fix::run_fixpoint_rebuild: rebuild precedes EVERY step");

  const fix_result_t q2 = run_fixpoint_rebuild(
      rebuild, [](uintlen_t) noexcept { return false; }, uintlen_t{5});
  L.check(q2.rounds == 0 && q2.sweeps == 1,
          "fix::run_fixpoint_rebuild: quiet first round still rebuilds "
          "once");
}

// ---------------------------------------------------------------------------
// opt/split.hpp : calculate_split_plan + classify_split_edge +
// check_split_uses
// ---------------------------------------------------------------------------
inline split_plan_t ux_split_sample() {
  // loop region = {1,2}; header 1 arms 2 (body) / 3 (exit X); X=3.
  const rows_t succ_rows = {{1}, {2, 3}, {1}, {4}, {5}, {}};
  const std::vector<char> in_mask = {0, 1, 1, 0, 0, 0};
  const std::vector<uintlen_t> def_blk = {5, 1, 2, none_v};
  return calculate_split_plan(succ_rows, in_mask, uintlen_t{3}, def_blk,
                              uintlen_t{4});
}

inline void ux_split_plan(ux_log_t &L) {
  const split_plan_t P = ux_split_sample();
  L.check(P.f_region == std::vector<char>{0, 0, 0, 1, 1, 1},
          "split::calculate_split_plan: false region F = {3,4,5} reachable "
          "from X=3 loop-free");
  L.check(P.region_def == std::vector<char>{0, 1, 1, 0},
          "split::calculate_split_plan: ids 1,2 defined inside the region "
          "{1,2}");
  L.check(P.clone_of ==
              std::vector<uintlen_t>{none_v, 6, 7, none_v, none_v, none_v},
          "split::calculate_split_plan: clone bijection = base + position "
          "over the region");
  L.check(P.clone_base == 6,
          "split::calculate_split_plan: the fresh-id base is nb = 6");

  const split_plan_t empty =
      calculate_split_plan(rows_t{}, std::vector<char>{}, uintlen_t{0},
                           std::vector<uintlen_t>{5, 1}, uintlen_t{2});
  L.check(empty.f_region.empty() && empty.clone_of.empty() &&
              empty.region_def == std::vector<char>{0, 0} &&
              empty.clone_base == 0,
          "split::calculate_split_plan: empty CFG degenerate");

  const rows_t succ_rows = {{1}, {2, 3}, {1}, {4}, {5}, {}};
  const std::vector<char> in_mask = {0, 1, 1, 0, 0, 0};
  const split_plan_t seed_in = calculate_split_plan(
      succ_rows, in_mask, uintlen_t{1}, std::vector<uintlen_t>{5, 1, 2, none_v},
      uintlen_t{4});
  L.check(seed_in.f_region == std::vector<char>(6, 0) &&
              seed_in.clone_of[1] == 6,
          "split::calculate_split_plan: seed ON the region -> empty F, "
          "clone still minted");
}

inline void ux_split_classify(ux_log_t &L) {
  const std::vector<char> m = {0, 1, 1, 0};
  L.check(classify_split_edge(m, uintlen_t{1}, uintlen_t{2}) ==
                  split_edge_kind_e::internal_v &&
              classify_split_edge(m, uintlen_t{1}, uintlen_t{3}) ==
                  split_edge_kind_e::break_v &&
              classify_split_edge(m, uintlen_t{3}, uintlen_t{1}) ==
                  split_edge_kind_e::entry_v &&
              classify_split_edge(m, uintlen_t{0}, uintlen_t{3}) ==
                  split_edge_kind_e::outside_v,
          "split::classify_split_edge: the four boundary kinds");
  L.check(classify_split_edge(m, uintlen_t{99}, uintlen_t{1}) ==
                  split_edge_kind_e::entry_v &&
              classify_split_edge(m, uintlen_t{1}, none_v) ==
                  split_edge_kind_e::break_v,
          "split::classify_split_edge: junk endpoints -- out-of-range from "
          "reads entry_v, none_v to reads break_v");
}

inline void ux_split_uses(ux_log_t &L) {
  const split_plan_t P = ux_split_sample();
  const std::vector<char> in_mask = {0, 1, 1, 0, 0, 0};

  // s0 in F reads hphi id1 (merge); s1 in F reads non-hphi id2 (bail);
  // s2 outside F reads id1 (through-only); s3 inside the region (skipped).
  const rows_t uses = {{1}, {2}, {1}, {1}};
  const std::vector<uintlen_t> site_blk = {4, 5, 0, 2};
  const auto hphi = [](uintlen_t v) noexcept { return v == 1; };

  std::vector<char> merge{};
  std::vector<uintlen_t> bail{};
  const bool ok =
      check_split_uses(merge, bail, uses, site_blk, in_mask, P, hphi);
  L.check(!ok && bail == std::vector<uintlen_t>{2},
          "split::check_split_uses: a non-hphi region value read in F -> "
          "bail");
  L.check(merge == std::vector<char>{0, 1, 0, 0},
          "split::check_split_uses: an hphi read in F lands in merge_mask");

  std::vector<char> merge2{};
  std::vector<uintlen_t> bail2{};
  const bool ok2 =
      check_split_uses(merge2, bail2, uses, site_blk, in_mask, P,
                       [](uintlen_t v) noexcept { return v == 1 || v == 2; });
  L.check(ok2 && bail2.empty() && merge2 == std::vector<char>{0, 1, 1, 0},
          "split::check_split_uses: every F-read a header phi -> commit is "
          "sound");

  std::vector<char> merge3{};
  std::vector<uintlen_t> bail3{};
  const bool ok3 = check_split_uses(
      merge3, bail3, rows_t{{1}}, std::vector<uintlen_t>{0}, in_mask, P, hphi);
  L.check(ok3 && merge3 == std::vector<char>{0, 0, 0, 0} && bail3.empty(),
          "split::check_split_uses: a read OUTSIDE F is through-only (no "
          "bail, no merge)");

  std::vector<char> merge4{};
  std::vector<uintlen_t> bail4{};
  const bool ok4 = check_split_uses(
      merge4, bail4, rows_t{{1}}, std::vector<uintlen_t>{2}, in_mask, P, hphi);
  L.check(ok4 && merge4 == std::vector<char>{0, 0, 0, 0} && bail4.empty(),
          "split::check_split_uses: an in-region read is the clone's own "
          "business");
}

// ---------------------------------------------------------------------------
// opt/apply.hpp : calculate_apply_plan + calculate_row_shifts (both faces)
// ---------------------------------------------------------------------------
inline void ux_apply_plan(ux_log_t &L) {
  const std::vector<char> in_mask = {0, 1, 1, 0, 0};
  const std::vector<uintlen_t> clone_arg = {none_v, 5, 6, none_v, none_v};
  const rows_t succ_rows = {{1, 3}, {2}, {1}, {4}, {}};
  const std::vector<uintlen_t> row_begin = {0, 2, 5, 7, 9};
  const std::vector<uintlen_t> row_end = {2, 5, 7, 9, 10};

  const apply_plan_t P =
      calculate_apply_plan(in_mask, clone_arg, uintlen_t{5}, succ_rows,
                           row_begin, row_end, uintlen_t{3});
  L.check(P.fresh_count == 2 &&
              P.clone_of ==
                  std::vector<uintlen_t>{none_v, 5, 6, none_v, none_v},
          "apply::calculate_apply_plan: fresh_count and the clone copy");
  L.check(P.rekeys == std::vector<std::array<uintlen_t, 3>>{{0, 0, 5},
                                                            {1, 0, 6},
                                                            {2, 0, 5}},
          "apply::calculate_apply_plan: rekeys (from, slot, clone) in "
          "row-then-slot order");
  L.check(P.row_of.size() == 7 &&
              P.row_of[0] == std::pair<uintlen_t, uintlen_t>{0, 2} &&
              P.row_of[1] == std::pair<uintlen_t, uintlen_t>{2, 5} &&
              P.row_of[4] == std::pair<uintlen_t, uintlen_t>{9, 10},
          "apply::calculate_apply_plan: live rows keep their coordinates");
  L.check(P.row_of[5] == std::pair<uintlen_t, uintlen_t>{none_v, none_v} &&
              P.row_of[6] == std::pair<uintlen_t, uintlen_t>{none_v, none_v} &&
              P.tail == 13,
          "apply::calculate_apply_plan: fresh rows land in the tail span "
          "(10 + extra 3)");

  // malformed: the clone map does not cover exactly the mask.
  const std::vector<uintlen_t> bad_clone = {none_v, 5, none_v, none_v, none_v};
  const apply_plan_t bad =
      calculate_apply_plan(in_mask, bad_clone, uintlen_t{5}, succ_rows,
                           row_begin, row_end, uintlen_t{3});
  L.check(bad.fresh_count == 0 && bad.rekeys.empty() && bad.row_of.empty() &&
              bad.tail == 0,
          "apply::calculate_apply_plan: mask/clone mismatch -> the empty "
          "plan");
}

inline void ux_apply_row_shifts(ux_log_t &L) {
  const std::vector<std::pair<uintlen_t, uintlen_t>> rows = {
      {0, 2}, {2, 5}, {5, 7}, {7, 9}};

  const auto grown =
      calculate_row_shifts(rows, uintlen_t{5}, uintlen_t{3}, uintlen_t{6});
  L.check(grown ==
              std::vector<std::pair<uintlen_t, uintlen_t>>{
                  {0, 2}, {2, 5}, {8, 10}, {10, 12}},
          "apply::calculate_row_shifts: rows at/above the edit shift by "
          "delta 3 (a row beginning exactly AT the edit shifts)");

  const auto shrunk =
      calculate_row_shifts(rows, uintlen_t{5}, uintlen_t{6}, uintlen_t{2});
  L.check(shrunk == rows,
          "apply::calculate_row_shifts: a shrink is NOT applied (delta "
          "clamped to 0)");

  const auto twin = calculate_row_shifts<version_t{}>(
      rows, uintlen_t{5}, uintlen_t{3}, uintlen_t{6});
  L.check(twin == grown,
          "apply::calculate_row_shifts<version_t{}>: the versioned twin "
          "forwards to the same table");
}

// ---------------------------------------------------------------------------
// include-chain bonus faces the six headers pull in:
// opt/base.hpp::for_each_dom_scoped_block, opt/region.hpp::*
// ---------------------------------------------------------------------------
inline void ux_base_dom_walk(ux_log_t &L) {
  const rows_t dom_rows = {{1, 3}, {2}, {}, {}};
  std::vector<uintlen_t> arena{};
  std::vector<uintlen_t> enter_log{}, leave_log{}, leave_marks{};
  const auto cap = [&]() noexcept { return uintlen_t(arena.size()); };
  const auto on_enter = [&](uintlen_t b) noexcept {
    enter_log.push_back(b);
    arena.push_back(b);
  };
  const auto on_leave = [&](uintlen_t b, uintlen_t marks) noexcept {
    leave_log.push_back(b);
    leave_marks.push_back(marks);
    arena.resize(marks);
  };
  for_each_dom_scoped_block<version_t{}, uintlen_t>(dom_rows, cap, on_enter,
                                                    on_leave);
  L.check(enter_log == std::vector<uintlen_t>{0, 1, 2, 3},
          "base::for_each_dom_scoped_block: dominator preorder visits");
  L.check(leave_log == std::vector<uintlen_t>{2, 1, 3, 0},
          "base::for_each_dom_scoped_block: postorder leaves");
  L.check(leave_marks == std::vector<uintlen_t>{2, 1, 1, 0} && arena.empty(),
          "base::for_each_dom_scoped_block: marks snapshot restores the "
          "arena");

  std::vector<uintlen_t> junk_enter{};
  for_each_dom_scoped_block<version_t{}, uintlen_t>(
      rows_t{{1, 99}, {}, {}, {}}, cap,
      [&](uintlen_t b) noexcept { junk_enter.push_back(b); },
      [](uintlen_t, uintlen_t) noexcept {});
  L.check(junk_enter == std::vector<uintlen_t>{0, 1},
          "base::for_each_dom_scoped_block: a junk child id is skipped, "
          "never entered");

  std::vector<uintlen_t> none_enter{};
  for_each_dom_scoped_block<version_t{}, uintlen_t>(
      rows_t{}, cap, [&](uintlen_t b) noexcept { none_enter.push_back(b); },
      [](uintlen_t, uintlen_t) noexcept {});
  L.check(none_enter.empty(),
          "base::for_each_dom_scoped_block: empty dom rows visit nothing");
}

inline void ux_region_faces(ux_log_t &L) {
  const rows_t succ_rows = {{1}, {2, 3}, {1}, {4}, {5}, {}};
  const std::vector<char> skip = {0, 1, 1, 0, 0, 0};

  const auto f =
      calculate_skip_region(succ_rows, std::vector<uintlen_t>{3}, skip);
  L.check(f == std::vector<char>{0, 0, 0, 1, 1, 1},
          "region::calculate_skip_region: after-loop set from X=3 crossing "
          "no region block");

  const auto f0 = calculate_skip_region(succ_rows, std::vector<uintlen_t>{},
                                        std::vector<char>(6, 0));
  L.check(f0 == std::vector<char>(6, 0),
          "region::calculate_skip_region: no seeds -> empty mask");

  const auto fs =
      calculate_skip_region(succ_rows, std::vector<uintlen_t>{1}, skip);
  L.check(fs == std::vector<char>(6, 0),
          "region::calculate_skip_region: a seed ON a skipped block enters "
          "nothing");

  const auto fr = calculate_skip_region(succ_rows, std::vector<uintlen_t>{0},
                                        std::vector<char>(6, 0));
  L.check(fr == std::vector<char>{1, 1, 1, 1, 1, 1},
          "region::calculate_skip_region: an all-open cut gives the plain "
          "reachable set");

  const auto mem = calculate_loop_member_flags(uintlen_t{5}, uintlen_t{1},
                                               std::vector<uintlen_t>{2, 3, 9});
  L.check(mem == std::vector<char>{0, 1, 1, 1, 0},
          "region::calculate_loop_member_flags: header + members, junk row "
          "ids skipped");

  const auto lone = calculate_loop_member_flags(uintlen_t{5}, uintlen_t{2},
                                                std::vector<uintlen_t>{});
  L.check(lone == std::vector<char>{0, 0, 1, 0, 0},
          "region::calculate_loop_member_flags: a self-loop header with an "
          "empty body row is still a member");

  const auto [remap, cnt] =
      calculate_dead_node_remap(std::vector<char>{1, 0, 1, 1, 0});
  L.check(remap == std::vector<uintlen_t>{0, none_v, 1, 2, none_v} && cnt == 3,
          "region::calculate_dead_node_remap: survivors compacted in "
          "ascending source order");

  const auto [remap0, cnt0] = calculate_dead_node_remap(std::vector<char>{});
  L.check(cnt0 == 0 && remap0.empty(),
          "region::calculate_dead_node_remap: empty universe");
}

// ---------------------------------------------------------------------------
// entry point
// ---------------------------------------------------------------------------
inline int ux_opt_cfg() {
  ux_log_t L{};
  ux_cfg_splice(L);
  ux_cfg_region_uses_escape(L);
  ux_inv_pred(L);
  ux_inv_site(L);
  ux_shape_header_preds(L);
  ux_shape_loop_shape(L);
  ux_shape_exit_edges(L);
  ux_fix(L);
  ux_split_plan(L);
  ux_split_classify(L);
  ux_split_uses(L);
  ux_apply_plan(L);
  ux_apply_row_shifts(L);
  ux_base_dom_walk(L);
  ux_region_faces(L);
  std::printf("ux_opt_cfg: %u/%u checks passed, %u failed\n", L.passed,
              L.passed + L.failed, L.failed);
  return int(L.failed);
}
} // namespace mjz_ux_opt_cfg

#endif // MJZ_TEST_USERS_UX_usage_opt_cfg_FILE_
