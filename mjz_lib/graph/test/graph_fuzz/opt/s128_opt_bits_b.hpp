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
SOFTWARE.*/

// s128_opt_bits_b.hpp -- THE OPT BITS B ROUND ( the leftover detail
// kernels of the opt/ small-header batch , the second bits seat ) : 32
// functions off the 19 opt/ headers ( pressure / route / schedule / split
// / ssa_debug / escape / inv / lcssa / linform / mem / shrinkwrap / ai /
// apply / cfg / dse / vn / region / use_lists / structure ) , each driven
// directly against an independent oracle -- the pressure profile vs the
// per-point brute cover scan , the split sweep replayed into its own
// covering profile , the supplier-route worklist vs a chaotic round robin
// relaxation , the need closure vs a plain recursive walk , the list
// schedule vs my own greedy mirror ( brute scc filter + critical path
// priorities + the same pick discipline ) , the recurrence mii vs the
// brute simple-cycle enumeration , the split / splice / apply plans vs
// hand mirrors , the debug remap + the live-range walk vs plain walks
// over the campaign program , the copy closure vs a bfs mirror , the
// first-invariant scan vs a brute ladder with my own dominator oracle ,
// the lcssa layer vs a brute iterated-frontier closure , the linear form
// vs a wrapping-arith collector , the dom-scoped store table vs the
// engine 's own walk discipline re-derived as a recursion ( ONE
// shared table , creation seqs , subtree watermarks -- the drop_at
// clear and the kills PERSIST past the subtree , exactly the
// contract prose : only CREATIONS are scoped ) , the
// shrink wrapping vs the campaign 's own ref_lcm insertion oracle plus my
// own full-sweep fixpoints , the interval driver vs a naive fixpoint
// mirror ( plus the widening containment face ) , the dead-store table
// vs a brute row scan , value numbering vs a by-value scoped-table
// recursion , the use-list builders vs brute bucket walks , the region
// trio vs plain floods / prefix scans , and the structure family ( loop
// form ladder , if diamond , the five-step sese core + post_dominates ,
// the assembly plan ) vs brute ladders , reversed-graph dominator
// oracles and internal-contract checks . degenerate faces ride every
// family -- empty boards , single blocks , junk rows , no-op plans .
//
// THE SEAT-FIXING ROUND 'S TWO MIRROR CORRECTIONS ( both found by the
// five-seat rng-continuity sweep , both documented at the site ) :
//   - s128o-hit : the old path-fold mirror ( a fresh table copy per
//     descent ) modeled PURE per-path visibility -- it resurrected
//     the ancestor entries for the LATER siblings of a join-drop
//     subtree . the engine 's own contract scopes ONLY the creations
//     ( " leaving truncates every entry created inside the subtree " )
//     -- the drop_at clear and the may_kill removals hit the SHARED
//     table and persist past the leave . the mini repro :
//     scripts/s128_mem_mini.cpp . the mirror is now the walk
//     discipline itself ( shared table + creation seqs + subtree
//     watermarks ) -- NOT a lib bug ( the author 's own old engine ,
//     kept verbatim as the s75b oracle , has the same semantics ) .
//   - s128c-born-set : the old check compared the lib 's SITE blocks
//     against every mirror value in the born RANGE -- an INHERITOR of
//     a born route ( a block whose single pred is a born site ) carries
//     a born-range value WITHOUT being a site . the mirror now tracks
//     its own BORN-MINTING set and compares that ( scripts/
//     s128_route_mini.cpp is the pin ) .
#ifndef MJZ_SRC_GRAPH_TEST_graph_fuzz_opt_s128_opt_bits_b_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_fuzz_opt_s128_opt_bits_b_FILE_

#include "../../../opt/ai.hpp"
#include "../../../opt/apply.hpp"
#include "../../../opt/cfg.hpp"
#include "../../../opt/dse.hpp"
#include "../../../opt/escape.hpp"
#include "../../../opt/inv.hpp"
#include "../../../opt/lcssa.hpp"
#include "../../../opt/linform.hpp"
#include "../../../opt/mem.hpp"
#include "../../../opt/pressure.hpp"
#include "../../../opt/region.hpp"
#include "../../../opt/route.hpp"
#include "../../../opt/schedule.hpp"
#include "../../../opt/shrinkwrap.hpp"
#include "../../../opt/split.hpp"
#include "../../../opt/ssa_debug.hpp"
#include "../../../opt/structure.hpp"
#include "../../../opt/use_lists.hpp"
#include "../../../opt/vn.hpp"
#include "../fuzz_common.hpp"
#include "../fuzz_graph_gen.hpp"
#include "../fuzz_oracles.hpp"
#include "../fuzz_state.hpp"

#include "../fuzz_seat_main.hpp"
namespace mjz::graph_ns::test_ns {
namespace graph_fuzz_detail_ns {
namespace fuzz_ns {

using namespace pi_ns;
using namespace mjz::graph_ns;
using namespace mjz::graph_ns::opt_ns; // the iv_t / iv_join faces ( self -
                                       // contained : the s127 leak is not
                                       // relied on )

static void s128_opt_bits_b(fuzz_state_t &st) {
  MJZ_MAYBE_UNUSED auto &rng = st.rng;
  MJZ_MAYBE_UNUSED const uint64_t seed = st.seed;
  MJZ_MAYBE_UNUSED auto &c = st.c;
  MJZ_MAYBE_UNUSED auto &f = st.c.func;
  MJZ_MAYBE_UNUSED const uintlen_t n = st.n;
  std::printf("  [s128]\n");

  // the shared drawers : junk-carrying raw rows + the clean twin
  const auto draw_raw = [&](uintlen_t nn, uintlen_t arity_cap,
                            uintlen_t junk_in_10) {
    std::vector<std::vector<uintlen_t>> rows(nn);
    for (uintlen_t b = 0; b < nn; ++b) {
      const uintlen_t arity = uintlen_t(g_div.mod(rng(), arity_cap + 1, seed));
      for (uintlen_t k = 0; k < arity; ++k) {
        const uintlen_t r = uintlen_t(g_div.mod(rng(), 10, seed));
        if (r < 10 - junk_in_10)
          rows[size_t(b)].push_back(uintlen_t(g_div.mod(rng(), nn, seed)));
        else
          rows[size_t(b)].push_back(r & 1 ? uintlen_t(-1) : nn + 3);
      }
    }
    return rows;
  };
  const auto clean_of = [](const std::vector<std::vector<uintlen_t>> &raw) {
    std::vector<std::vector<uintlen_t>> out(raw.size());
    for (uintlen_t u = 0; u < raw.size(); ++u)
      for (uintlen_t v : raw[size_t(u)])
        if (v < raw.size())
          out[size_t(u)].push_back(v);
    return out;
  };

  // ( s128a ) pressure.hpp : calculate_pressure_profile -- the difference
  // array engine vs the per point brute cover scan .
  {
    const uintlen_t pc = uintlen_t(g_div.mod(rng(), 15, seed));
    const uintlen_t rc = uintlen_t(g_div.mod(rng(), 11, seed));
    std::vector<uintlen_t> begins(rc), ends(rc);
    for (uintlen_t i = 0; i < rc; ++i) {
      begins[size_t(i)] = uintlen_t(g_div.mod(rng(), pc + 3, seed));
      ends[size_t(i)] = uintlen_t(g_div.mod(rng(), pc + 3, seed));
    }
    const auto prof =
        opt_ns::calculate_pressure_profile<pi_version_v>(pc, rc, begins, ends);
    if (prof.size() != pc)
      fail("s128a-profile-size", seed);
    for (uintlen_t p = 0; p < pc; ++p) {
      uintlen_t want{};
      for (uintlen_t i = 0; i < rc; ++i) {
        const uintlen_t b = begins[size_t(i)];
        const uintlen_t e = std::min<uintlen_t>(ends[size_t(i)], pc);
        if (b < e && b <= p && p < e)
          want++;
      }
      if (prof[size_t(p)] != want)
        fail("s128a-profile-count", seed);
    }
    // the degenerate faces : no points , no ranges , one full range
    if (opt_ns::calculate_pressure_profile<pi_version_v>(pc, rc, begins, ends)
            .size() != pc)
      fail("s128a-size-echo", seed);
    {
      const auto zero =
          opt_ns::calculate_pressure_profile<pi_version_v>(pc, 0, begins, ends);
      if (zero.size() != pc)
        fail("s128a-no-ranges-size", seed);
      for (uintlen_t p = 0; p < pc; ++p)
        if (zero[size_t(p)])
          fail("s128a-no-ranges", seed);
    }
    {
      const std::vector<uintlen_t> one_b{0}, one_e{pc};
      const auto full =
          opt_ns::calculate_pressure_profile<pi_version_v>(pc, 1, one_b, one_e);
      for (uintlen_t p = 0; p < pc; ++p)
        if (full[size_t(p)] != (pc ? 1u : 0u))
          fail("s128a-full-range", seed);
    }
    g_checks += 3;
  }

  // ( s128b ) pressure.hpp : calculate_live_range_splits -- the sweep
  // engine 's cut plan replayed into a covering profile ( the emitted
  // plan is exactly the one the profile holds ) .
  {
    const uintlen_t pc = uintlen_t(4 + g_div.mod(rng(), 9, seed));
    const uintlen_t rc = uintlen_t(1 + g_div.mod(rng(), 6, seed));
    std::vector<uintlen_t> begins(rc), ends(rc);
    std::vector<std::vector<uintlen_t>> uses(rc);
    for (uintlen_t r = 0; r < rc; ++r) {
      begins[size_t(r)] = uintlen_t(g_div.mod(rng(), pc + 2, seed));
      ends[size_t(r)] = uintlen_t(g_div.mod(rng(), pc + 2, seed));
      const uintlen_t k = uintlen_t(g_div.mod(rng(), 5, seed));
      for (uintlen_t j = 0; j < k; ++j)
        uses[size_t(r)].push_back(uintlen_t(g_div.mod(rng(), pc, seed)));
    }
    const uintlen_t regs = uintlen_t(g_div.mod(rng(), 4, seed));
    std::vector<std::array<uintlen_t, 3>> cuts{};
    const bool ok = opt_ns::calculate_live_range_splits<pi_version_v>(
        pc, begins, ends, make_basic_forest<pi_version_v>(uses), regs,
        [&](uintlen_t r, uintlen_t cut, uintlen_t resume) noexcept {
          cuts.push_back({r, cut, resume});
        });
    // the replay : every cut into the resident windows
    std::vector<uintlen_t> rb(begins), re(ends);
    for (uintlen_t r = 0; r < rc; ++r)
      re[size_t(r)] = std::min<uintlen_t>(re[size_t(r)], pc);
    for (const auto &cut : cuts) {
      const uintlen_t r = cut[0];
      if (cut[2] == uintlen_t(-1))
        re[size_t(r)] = cut[1]; // the dead tail
      else
        rb[size_t(r)] = cut[2]; // the split 's re entry
    }
    // the cut invariants : the resume is a use of the victim , the
    // windows stay inside the originals
    for (const auto &cut : cuts) {
      const uintlen_t r = cut[0];
      bool is_use = false;
      for (uintlen_t u : uses[size_t(r)])
        is_use |= (u == cut[2]);
      if (cut[2] != uintlen_t(-1) && !is_use)
        fail("s128b-resume-not-a-use", seed);
      if (rb[size_t(r)] < begins[size_t(r)] ||
          re[size_t(r)] > std::min<uintlen_t>(ends[size_t(r)], pc))
        fail("s128b-window-drift", seed);
    }
    // the coverage claim : the healed profile fits , the unhealable
    // draw still shows an over-pressure point
    uintlen_t worst{};
    for (uintlen_t p = 0; p < pc; ++p) {
      uintlen_t cnt{};
      for (uintlen_t r = 0; r < rc; ++r)
        if (rb[size_t(r)] <= p && p < re[size_t(r)])
          cnt++;
      worst = std::max(worst, cnt);
      if (ok && cnt > regs)
        fail("s128b-unhealed-true", seed);
    }
    if (!ok && worst <= regs)
      fail("s128b-unsplitable-false", seed);
    // degenerate : registers beyond the point space -> true , no cuts
    {
      const bool wide = opt_ns::calculate_live_range_splits<pi_version_v>(
          pc, begins, ends, make_basic_forest<pi_version_v>(uses), pc + 2,
          [&](uintlen_t, uintlen_t, uintlen_t) noexcept {});
      if (!wide)
        fail("s128b-wide-false", seed);
    }
    g_checks += 2;
  }

  // ( s128c ) route.hpp : calculate_supplier_routes -- the worklist
  // fixpoint vs a chaotic round robin relaxation ( the same rules , a
  // different engine ) + the born site contracts .
  {
    const uintlen_t nb = uintlen_t(g_div.mod(rng(), 10, seed));
    std::vector<std::vector<uintlen_t>> preds(nb);
    std::vector<char> dead(nb, 0), dom0(nb, 0), dom1(nb, 0);
    for (uintlen_t b = 0; b < nb; ++b) {
      const uintlen_t arity = uintlen_t(g_div.mod(rng(), 4, seed));
      for (uintlen_t k = 0; k < arity; ++k)
        preds[size_t(b)].push_back(
            uintlen_t(g_div.mod(rng(), nb + 2, seed))); // junk preds ride
      dead[size_t(b)] = char(g_div.mod(rng(), 6, seed) == 0);
      dom0[size_t(b)] = char(g_div.mod(rng(), 3, seed) == 0);
      dom1[size_t(b)] = char(g_div.mod(rng(), 3, seed) == 0);
    }
    const uintlen_t max_arity = uintlen_t(1 + g_div.mod(rng(), 3, seed));
    const auto plan = opt_ns::calculate_supplier_routes<pi_version_v>(
        preds, dead, dom0, dom1, max_arity);
    if (plan.route.size() != nb)
      fail("s128c-route-size", seed);
    // the relaxation mirror
    const uintlen_t PEND = uintlen_t(-2), NONE = uintlen_t(-1),
                    BORN = uintlen_t(1) << 30;
    std::vector<uintlen_t> mir(nb, PEND);
    std::vector<char> mir_site(nb, 0); // the BORN-MINTING set ( the
    // mirror 's own site creations -- an INHERITED born route is NOT
    // a site : the seat 's old born-set check conflated the two )
    for (uintlen_t b = 0; b < nb; ++b) {
      if (dead[size_t(b)]) {
        mir[size_t(b)] = NONE;
        continue;
      }
      if (dom0[size_t(b)] && !dom1[size_t(b)])
        mir[size_t(b)] = 0;
      else if (dom1[size_t(b)] && !dom0[size_t(b)])
        mir[size_t(b)] = 1;
    }
    for (bool grew = true; grew;) {
      grew = false;
      for (uintlen_t b = 0; b < nb; ++b) {
        if (mir[size_t(b)] != PEND)
          continue;
        bool any_pending = false, any_dead = false;
        for (const uintlen_t p : preds[size_t(b)]) {
          if (p >= nb || mir[size_t(p)] == NONE)
            any_dead = true;
          else if (mir[size_t(p)] == PEND)
            any_pending = true;
        }
        if (any_pending)
          continue;
        const auto &ps = preds[size_t(b)];
        if (ps.empty() || any_dead || ps.size() > max_arity) {
          mir[size_t(b)] = NONE;
        } else {
          bool all_same = true;
          for (uintlen_t k = 1; k < ps.size(); ++k)
            all_same &= mir[size_t(ps[0])] == mir[size_t(ps[k])];
          if (ps.size() == 1 || all_same) {
            mir[size_t(b)] = mir[size_t(ps[0])]; // the inherited route
          } else { // the phi is BORN HERE -- the minting block
            mir[size_t(b)] = BORN + b;
            mir_site[size_t(b)] = 1;
          }
        }
        grew = true;
      }
    }
    for (uintlen_t b = 0; b < nb; ++b) {
      if (mir[size_t(b)] == PEND)
        mir[size_t(b)] = NONE;
      const uintlen_t got = plan.route[size_t(b)];
      const bool want_born =
          mir[size_t(b)] >= BORN && mir[size_t(b)] < BORN + nb;
      const bool got_born = got >= 2 && got != NONE;
      if (want_born != got_born)
        fail("s128c-route-class", seed);
      if (!want_born && got != mir[size_t(b)])
        fail("s128c-route-value", seed);
      g_checks++;
    }
    // the born contracts : unique in-range site blocks , the site id
    // echo , the snapshot is the preds ' final routes , the arity bound
    std::vector<char> born(nb, 0);
    const auto srows = plan.site_proutes.range();
    for (uintlen_t k = 0; k < plan.site_block.size(); ++k) {
      const uintlen_t b = plan.site_block[size_t(k)];
      if (b >= nb || born[size_t(b)] || plan.route[size_t(b)] != 2 + k)
        fail("s128c-site-id", seed);
      born[size_t(b)] = 1;
      if (preds[size_t(b)].size() > max_arity ||
          preds[size_t(b)].size() !=
              uintlen_t(std::ranges::size(srows[size_t(k)])))
        fail("s128c-site-arity", seed);
      uintlen_t i = 0;
      bool any_diff = false;
      const uintlen_t first_pr =
          uintlen_t(std::ranges::size(srows[size_t(k)])
                        ? *std::ranges::begin(srows[size_t(k)])
                        : NONE);
      for (const uintlen_t pr : srows[size_t(k)]) {
        any_diff |= uintlen_t(pr) != first_pr;
        if (i >= preds[size_t(b)].size() || preds[size_t(b)][i] >= nb ||
            plan.route[size_t(preds[size_t(b)][i])] != uintlen_t(pr))
          fail("s128c-snapshot", seed);
        ++i;
      }
      if (!any_diff)
        fail("s128c-trivial-birth", seed);
    }
    // the born SET : the lib 's site blocks == the mirror 's BORN-
    // MINTING set ( an INHERITED born route keeps the class but is
    // NOT a site -- the old check compared the minting semantics
    // against every born-RANGE value and tripped on the inheritors )
    for (uintlen_t b = 0; b < nb; ++b)
      if (bool(born[size_t(b)]) != bool(mir_site[size_t(b)]))
        fail("s128c-born-set", seed);
    g_checks++;
    // degenerate : the empty board and the lonely pred-free block
    {
      const auto empty = opt_ns::calculate_supplier_routes<pi_version_v>(
          std::vector<std::vector<uintlen_t>>{}, std::vector<char>{},
          std::vector<char>{}, std::vector<char>{}, 2);
      if (!empty.route.empty() || !empty.site_block.empty())
        fail("s128c-empty-board", seed);
      const std::vector<std::vector<uintlen_t>> lone{{}};
      const auto single = opt_ns::calculate_supplier_routes<pi_version_v>(
          lone, std::vector<char>{}, std::vector<char>{}, std::vector<char>{},
          2);
      if (single.route.size() != 1 || single.route[0] != NONE)
        fail("s128c-lonely", seed);
    }
    g_checks++;
  }

  // ( s128d ) route.hpp : calculate_route_needs -- the closure walk vs a
  // plain stack mirror over the same plan .
  {
    const uintlen_t n_sites = uintlen_t(g_div.mod(rng(), 5, seed));
    const uintlen_t n_vals = uintlen_t(1 + g_div.mod(rng(), 4, seed));
    std::vector<std::vector<uintlen_t>> site_preds(n_sites);
    for (uintlen_t k = 0; k < n_sites; ++k) {
      const uintlen_t arity = uintlen_t(2 + g_div.mod(rng(), 3, seed));
      for (uintlen_t j = 0; j < arity; ++j)
        site_preds[size_t(k)].push_back(
            uintlen_t(g_div.mod(rng(), 2 + k, seed)));
      if (g_div.mod(rng(), 5, seed) == 0) // junk routes ride the rows
        site_preds[size_t(k)].push_back(2 + n_sites +
                                        uintlen_t(g_div.mod(rng(), 3, seed)));
    }
    opt_ns::route_plan_t<pi_version_v> plan{};
    plan.route.assign(2 + n_sites, uintlen_t(-1));
    for (uintlen_t k = 0; k < n_sites; ++k) {
      plan.site_block.push_back(k);
      plan.site_proutes.nodes_index.push_back(
          uintlen_t(plan.site_proutes.edges.size()));
      for (const uintlen_t p : site_preds[size_t(k)])
        plan.site_proutes.edges.push_back(p);
    }
    std::vector<std::pair<uintlen_t, uintlen_t>> reads{};
    const uintlen_t n_reads = uintlen_t(g_div.mod(rng(), 9, seed));
    for (uintlen_t i = 0; i < n_reads; ++i)
      reads.emplace_back(
          uintlen_t(g_div.mod(rng(), 2 + n_sites + 2, seed)), // junk rides
          uintlen_t(g_div.mod(rng(), n_vals, seed)));
    std::vector<std::vector<char>> need{};
    traversal_result_t<pi_version_v> bvals{};
    opt_ns::calculate_route_needs<pi_version_v>(2, n_vals, plan, reads, need,
                                                bvals);
    // the mirror : the same walk , spelled as a plain stack loop
    std::vector<std::vector<char>> rneed(2, std::vector<char>(n_vals, 0));
    std::vector<std::vector<uintlen_t>> rbvals(n_sites);
    const auto prows = plan.site_proutes.range();
    for (const auto &rr : reads) {
      const uintlen_t r = rr.first, di = rr.second;
      std::vector<uintlen_t> stack{r};
      while (!stack.empty()) {
        const uintlen_t x = stack.back();
        stack.pop_back();
        if (x < 2) {
          rneed[size_t(x)][size_t(di)] = 1;
          continue;
        }
        const uintlen_t k = x - 2;
        if (k >= n_sites)
          continue;
        bool have = false;
        for (const uintlen_t v : rbvals[size_t(k)])
          have |= (v == di);
        if (!have)
          rbvals[size_t(k)].push_back(di);
        for (const uintlen_t pr : prows[size_t(k)])
          stack.push_back(pr);
      }
    }
    for (uintlen_t s = 0; s < 2; ++s)
      for (uintlen_t v = 0; v < n_vals; ++v)
        if (bool(need[size_t(s)][size_t(v)]) !=
            bool(rneed[size_t(s)][size_t(v)]))
          fail("s128d-need", seed);
    const auto brows = bvals.range();
    for (uintlen_t k = 0; k < n_sites; ++k) {
      if (std::ranges::size(brows[size_t(k)]) != rbvals[size_t(k)].size())
        fail("s128d-bvals-size", seed);
      uintlen_t i = 0;
      for (const uintlen_t bv : brows[size_t(k)]) {
        if (i >= rbvals[size_t(k)].size() || bv != rbvals[size_t(k)][i])
          fail("s128d-bvals-order", seed);
        ++i;
      }
    }
    // degenerate : no reads at all -> the all-zero need table
    {
      std::vector<std::vector<char>> need2{};
      traversal_result_t<pi_version_v> bvals2{};
      opt_ns::calculate_route_needs<pi_version_v>(
          2, n_vals, plan, std::vector<std::pair<uintlen_t, uintlen_t>>{},
          need2, bvals2);
      for (uintlen_t s = 0; s < 2; ++s)
        for (uintlen_t v = 0; v < n_vals; ++v)
          if (need2[size_t(s)][size_t(v)])
            fail("s128d-no-reads", seed);
    }
    g_checks += 2;
  }

  // ( s128e ) schedule.hpp : calculate_critical_path_list_schedule -- the
  // greedy list schedule vs my own mirror ( brute scc filter , critical
  // path priorities , the same greedy pick discipline ) .
  {
    const uintlen_t sn = uintlen_t(2 + g_div.mod(rng(), 6, seed));
    std::vector<std::vector<uintlen_t>> deps(sn);
    for (uintlen_t b = 0; b < sn; ++b) {
      const uintlen_t k = uintlen_t(g_div.mod(rng(), 4, seed));
      for (uintlen_t j = 0; j < k; ++j)
        deps[size_t(b)].push_back(uintlen_t(g_div.mod(rng(), sn, seed)));
    }
    std::vector<uintlen_t> lat(sn);
    for (auto &l : lat)
      l = uintlen_t(1 + g_div.mod(rng(), 5, seed));
    const uintlen_t rc = uintlen_t(g_div.mod(rng(), 3, seed));
    std::vector<uintlen_t> cap(rc);
    for (auto &x : cap)
      x = uintlen_t(g_div.mod(rng(), 4, seed));
    std::vector<std::vector<uintlen_t>> use(sn, std::vector<uintlen_t>(rc));
    for (uintlen_t b = 0; b < sn; ++b)
      for (uintlen_t r = 0; r < rc; ++r)
        use[size_t(b)][size_t(r)] =
            uintlen_t(g_div.mod(rng(), cap[size_t(r)] + 1, seed));
    std::vector<std::pair<uintlen_t, uintlen_t>> fired{};
    std::vector<uintlen_t> unsched{};
    auto [order, start_of, makespan] =
        opt_ns::calculate_critical_path_list_schedule<pi_version_v>(
            make_basic_forest<pi_version_v>(deps),
            [&](uintlen_t b) noexcept -> uintlen_t { return lat[size_t(b)]; },
            rc,
            [&](uintlen_t b, uintlen_t r) noexcept -> uintlen_t {
              return use[size_t(b)][size_t(r)];
            },
            [&](uintlen_t r) noexcept -> uintlen_t { return cap[size_t(r)]; },
            [&](uintlen_t b, uintlen_t s) noexcept { fired.push_back({b, s}); },
            [&](uintlen_t b) noexcept { unsched.push_back(b); });
    // the brute scc / self-edge filter ( my own engine )
    std::vector<std::vector<uint8_t>> reach(sn, std::vector<uint8_t>(sn, 0));
    for (uintlen_t s2 = 0; s2 < sn; ++s2) {
      reach[size_t(s2)][size_t(s2)] = 1;
      std::vector<uintlen_t> stk{s2};
      while (!stk.empty()) {
        const uintlen_t u = stk.back();
        stk.pop_back();
        for (uintlen_t v : deps[size_t(u)])
          if (!reach[size_t(s2)][size_t(v)]) {
            reach[size_t(s2)][size_t(v)] = 1;
            stk.push_back(v);
          }
      }
    }
    std::vector<uint8_t> sched(sn, 1);
    for (uintlen_t u = 0; u < sn; ++u) {
      for (uintlen_t v = 0; v < sn; ++v)
        if (v != u && reach[size_t(u)][size_t(v)] &&
            reach[size_t(v)][size_t(u)]) {
          sched[size_t(u)] = 0;
          break;
        }
      for (uintlen_t v : deps[size_t(u)])
        if (v == u) {
          sched[size_t(u)] = 0;
          break;
        }
    }
    // the critical path priorities ( longest latency path to a leaf )
    std::vector<uintlen_t> prio(sn, 0);
    for (uintlen_t it = 0; it <= sn; ++it) {
      std::vector<uintlen_t> np(sn, 0);
      for (uintlen_t v = 0; v < sn; ++v) {
        if (!sched[size_t(v)])
          continue;
        uintlen_t below{};
        for (uintlen_t w = 0; w < sn; ++w)
          if (sched[size_t(w)])
            for (uintlen_t d : deps[size_t(w)])
              if (d == v)
                below = std::max(below, prio[size_t(w)]);
        np[size_t(v)] = below + lat[size_t(v)];
      }
      if (np == prio)
        break;
      prio = np;
    }
    // the greedy mirror : ready set keyed ( priority desc , id asc )
    std::vector<uintlen_t> remaining(sn, 0);
    for (uintlen_t v = 0; v < sn; ++v)
      if (sched[size_t(v)])
        for (uintlen_t d : deps[size_t(v)])
          if (sched[size_t(d)])
            remaining[size_t(v)]++;
    std::vector<uintlen_t> mstart(sn, uintlen_t(-1)), morder{}, mfire{};
    uintlen_t mmakespan{};
    std::vector<uintlen_t> unit_row(rc + 1, 0);
    for (uintlen_t r = 0; r < rc; ++r)
      unit_row[size_t(r) + 1] = unit_row[size_t(r)] + cap[size_t(r)];
    std::vector<uintlen_t> unit_free(unit_row[size_t(rc)], 0);
    const auto cmp = [&](uintlen_t a, uintlen_t b) noexcept {
      if (prio[size_t(a)] != prio[size_t(b)])
        return prio[size_t(a)] > prio[size_t(b)];
      return a < b;
    };
    std::set<uintlen_t, decltype(cmp)> ready(cmp);
    for (uintlen_t v = 0; v < sn; ++v)
      if (sched[size_t(v)] && !remaining[size_t(v)])
        ready.insert(v);
    while (!ready.empty()) {
      const uintlen_t node = *ready.begin();
      ready.erase(ready.begin());
      uintlen_t start{};
      for (uintlen_t d : deps[size_t(node)])
        if (sched[size_t(d)] && mstart[size_t(d)] != uintlen_t(-1))
          start = std::max(start, mstart[size_t(d)] + lat[size_t(d)]);
      for (uintlen_t r = 0; r < rc; ++r) {
        const uintlen_t u = use[size_t(node)][size_t(r)];
        if (!u)
          continue;
        std::vector<uintlen_t> ft(
            unit_free.begin() + intlen_t(unit_row[size_t(r)]),
            unit_free.begin() + intlen_t(unit_row[size_t(r) + 1]));
        std::sort(ft.begin(), ft.end());
        start = std::max(start, ft[size_t(u - 1)]); // the k-th smallest
      }
      for (uintlen_t r = 0; r < rc; ++r) {
        const uintlen_t u = use[size_t(node)][size_t(r)];
        if (!u)
          continue;
        uintlen_t taken{};
        for (uintlen_t i2 = unit_row[size_t(r)]; i2 < unit_row[size_t(r) + 1];
             ++i2) {
          if (taken == u)
            break;
          if (unit_free[size_t(i2)] <= start) {
            unit_free[size_t(i2)] = start + lat[size_t(node)];
            taken++;
          }
        }
      }
      mstart[size_t(node)] = start;
      morder.push_back(node);
      mfire.push_back(start);
      mmakespan = std::max(mmakespan, start + lat[size_t(node)]);
      for (uintlen_t w = 0; w < sn; ++w)
        if (sched[size_t(w)])
          for (uintlen_t d : deps[size_t(w)])
            if (d == node && !--remaining[size_t(w)])
              ready.insert(w);
    }
    // the unschedulable census ( ascending on both sides )
    std::vector<uintlen_t> want_un{};
    for (uintlen_t v = 0; v < sn; ++v)
      if (!sched[size_t(v)])
        want_un.push_back(v);
    if (order != morder || unsched != want_un)
      fail("s128e-order", seed);
    if (makespan != mmakespan)
      fail("s128e-makespan", seed);
    for (uintlen_t v = 0; v < sn; ++v)
      if (start_of[size_t(v)] != mstart[size_t(v)])
        fail("s128e-start", seed);
    if (fired.size() != mfire.size())
      fail("s128e-fire-count", seed);
    for (uintlen_t i = 0; i < fired.size() && i < mfire.size(); ++i)
      if (fired[size_t(i)].first != morder[size_t(i)] ||
          fired[size_t(i)].second != mfire[size_t(i)])
        fail("s128e-fire", seed);
    g_checks += 3;
    // degenerate : the empty board
    {
      std::vector<std::pair<uintlen_t, uintlen_t>> f0{};
      std::vector<uintlen_t> u0{};
      auto [o0, s0, m0] =
          opt_ns::calculate_critical_path_list_schedule<pi_version_v>(
              make_basic_forest<pi_version_v>(
                  std::vector<std::vector<uintlen_t>>{}),
              [](uintlen_t) noexcept -> uintlen_t { return 1; }, 0,
              [](uintlen_t, uintlen_t) noexcept -> uintlen_t { return 0; },
              [](uintlen_t) noexcept -> uintlen_t { return 0; },
              [&](uintlen_t, uintlen_t) noexcept { f0.push_back({0, 0}); },
              [&](uintlen_t) noexcept { u0.push_back(0); });
      if (!o0.empty() || !s0.empty() || m0 != 0 || !f0.empty() || !u0.empty())
        fail("s128e-empty-board", seed);
      g_checks++;
    }
  }

  // ( s128f ) schedule.hpp : calculate_recurrence_mii -- karp / dinkelbach
  // vs the brute simple-cycle enumeration ( every cycle once , from its
  // least node ) .
  {
    const uintlen_t sn = uintlen_t(1 + g_div.mod(rng(), 6, seed));
    std::vector<std::vector<uintlen_t>> deps(sn);
    for (uintlen_t b = 0; b < sn; ++b) {
      const uintlen_t k = uintlen_t(g_div.mod(rng(), 3, seed));
      for (uintlen_t j = 0; j < k; ++j)
        deps[size_t(b)].push_back(uintlen_t(g_div.mod(rng(), sn, seed)));
    }
    const auto forest = make_basic_forest<pi_version_v>(deps);
    const uintlen_t edges = forest.edge_count();
    std::vector<uintlen_t> elat(edges), edist(edges);
    uintlen_t max_lat{};
    for (uintlen_t e = 0; e < edges; ++e) {
      elat[size_t(e)] = uintlen_t(g_div.mod(rng(), 5, seed));
      edist[size_t(e)] = uintlen_t(g_div.mod(rng(), 4, seed));
      max_lat = std::max(max_lat, elat[size_t(e)]);
    }
    const uintlen_t got = opt_ns::calculate_recurrence_mii<pi_version_v>(
        forest,
        [&](uintlen_t e) noexcept -> uintlen_t { return elat[size_t(e)]; },
        [&](uintlen_t e) noexcept -> uintlen_t { return edist[size_t(e)]; });
    // the brute : every simple cycle once
    bool unbounded{};
    uintlen_t best{};
    const auto rows = forest.range();
    const auto idx_rows = forest.index_range();
    for (uintlen_t s = 0; s < sn; ++s) {
      std::vector<uint8_t> on_path(sn, 0);
      on_path[size_t(s)] = 1;
      uintlen_t minnode = s;
      std::function<void(uintlen_t, uintlen_t, uintlen_t)> dfs =
          [&](uintlen_t u, uintlen_t lsum, uintlen_t dsum) {
            for (uintlen_t k = 0; k < rows[size_t(u)].size(); ++k) {
              const uintlen_t v = rows[size_t(u)][intlen_t(k)];
              if (v >= sn)
                continue;
              const uintlen_t nl =
                  lsum + elat[size_t(idx_rows[size_t(u)][size_t(k)])];
              const uintlen_t nd =
                  dsum + edist[size_t(idx_rows[size_t(u)][size_t(k)])];
              if (v == s) {
                if (minnode == s) { // the cycle 's own least node
                  if (nd == 0 && nl > 0)
                    unbounded = true;
                  else if (!(nd == 0 && nl == 0))
                    best = std::max(best, (nl + nd - 1) / nd);
                }
                continue;
              }
              if (on_path[size_t(v)])
                continue;
              on_path[size_t(v)] = 1;
              const uintlen_t saved = minnode;
              minnode = std::min(minnode, v);
              dfs(v, nl, nd);
              minnode = saved;
              on_path[size_t(v)] = 0;
            }
          };
      dfs(s, 0, 0);
    }
    const uintlen_t want = unbounded ? max_lat * sn : best;
    if (got != want)
      fail("s128f-mii", seed);
    // degenerate : the empty graph answers 0
    {
      const uintlen_t zero = opt_ns::calculate_recurrence_mii<pi_version_v>(
          make_basic_forest<pi_version_v>(
              std::vector<std::vector<uintlen_t>>{}),
          [](uintlen_t) noexcept -> uintlen_t { return 0; },
          [](uintlen_t) noexcept -> uintlen_t { return 0; });
      if (zero != 0)
        fail("s128f-empty", seed);
    }
    g_checks += 2;
  }

  // ( s128g ) split.hpp : calculate_split_plan -- the false-path flood +
  // the region-def mask + the clone bijection vs the brute mirrors .
  {
    const uintlen_t sn = uintlen_t(2 + g_div.mod(rng(), 7, seed));
    const auto raw = draw_raw(sn, 3, 2);
    std::vector<char> in_mask(sn, 0);
    for (uintlen_t b = 0; b < sn; ++b)
      in_mask[size_t(b)] = char(g_div.mod(rng(), 3, seed) == 0);
    const uintlen_t seed_x = uintlen_t(g_div.mod(rng(), sn + 2, seed));
    const uintlen_t n_ids = uintlen_t(g_div.mod(rng(), 6, seed));
    std::vector<uintlen_t> def_of(n_ids, uintlen_t(-1));
    for (uintlen_t v = 0; v < n_ids; ++v)
      if (g_div.mod(rng(), 3, seed))
        def_of[size_t(v)] =
            uintlen_t(g_div.mod(rng(), sn + 2, seed)); // junk defs too
    const auto P = opt_ns::calculate_split_plan<pi_version_v>(
        raw, in_mask, seed_x, def_of, n_ids);
    const auto flood = [&](const std::vector<char> &mask) {
      std::vector<char> fm(sn, 0);
      if (seed_x >= sn || mask[size_t(seed_x)])
        return fm;
      std::vector<uintlen_t> stk{seed_x};
      fm[size_t(seed_x)] = 1;
      while (!stk.empty()) {
        const uintlen_t u = stk.back();
        stk.pop_back();
        for (uintlen_t t : raw[size_t(u)]) {
          if (t >= sn || mask[size_t(t)])
            continue;
          if (fm[size_t(t)])
            continue;
          fm[size_t(t)] = 1;
          stk.push_back(t);
        }
      }
      return fm;
    };
    const std::vector<char> fmask = flood(in_mask);
    if (P.f_region.size() != sn || P.region_def.size() != n_ids ||
        P.clone_of.size() != sn || P.clone_base != sn)
      fail("s128g-shape", seed);
    for (uintlen_t b = 0; b < sn; ++b)
      if (bool(P.f_region[size_t(b)]) != bool(fmask[size_t(b)]))
        fail("s128g-f-region", seed);
    for (uintlen_t v = 0; v < n_ids; ++v) {
      const uintlen_t d = def_of[size_t(v)];
      const bool want = d != uintlen_t(-1) && d < sn && d < in_mask.size() &&
                        in_mask[size_t(d)];
      if (bool(P.region_def[size_t(v)]) != want)
        fail("s128g-region-def", seed);
    }
    {
      uintlen_t pos = 0;
      for (uintlen_t b = 0; b < sn; ++b) {
        const uintlen_t want = (b < in_mask.size() && in_mask[size_t(b)])
                                   ? sn + pos++
                                   : uintlen_t(-1);
        if (P.clone_of[size_t(b)] != want)
          fail("s128g-clone-of", seed);
      }
    }
    // degenerate : the empty region -> the plain reach from X
    {
      const std::vector<char> no_mask(sn, 0);
      const auto P2 = opt_ns::calculate_split_plan<pi_version_v>(
          raw, no_mask, seed_x, def_of, n_ids);
      const std::vector<char> plain = flood(no_mask);
      for (uintlen_t b = 0; b < sn; ++b)
        if (bool(P2.f_region[size_t(b)]) != bool(plain[size_t(b)]))
          fail("s128g-no-region", seed);
      for (uintlen_t b = 0; b < sn; ++b)
        if (P2.clone_of[size_t(b)] != uintlen_t(-1))
          fail("s128g-no-clone", seed);
    }
    g_checks += 2;

    // ( s128h ) split.hpp : check_split_uses -- the outside-use safety
    // scan vs the brute classification ( rides this same plan ) .
    {
      const uintlen_t n_sites = uintlen_t(g_div.mod(rng(), 9, seed));
      const uintlen_t nv = uintlen_t(P.region_def.size());
      std::vector<std::vector<uintlen_t>> uses(n_sites);
      std::vector<uintlen_t> site_block(n_sites, uintlen_t(-1));
      std::vector<char> hphi(nv, 0);
      for (uintlen_t s = 0; s < n_sites; ++s) {
        const uintlen_t arity = uintlen_t(g_div.mod(rng(), 4, seed));
        for (uintlen_t j = 0; j < arity; ++j)
          uses[size_t(s)].push_back(
              uintlen_t(g_div.mod(rng(), nv + 2, seed))); // junk ids ride
        site_block[size_t(s)] =
            uintlen_t(g_div.mod(rng(), uintlen_t(in_mask.size()) + 2, seed));
        if (nv)
          hphi[size_t(g_div.mod(rng(), nv, seed))] = 1;
      }
      std::vector<char> merge{};
      std::vector<uintlen_t> bail{};
      const bool ok = opt_ns::check_split_uses<pi_version_v>(
          merge, bail, uses, site_block, in_mask, P,
          [&](uintlen_t v) noexcept { return !!hphi[size_t(v)]; });
      std::vector<char> wmerge(nv, 0);
      std::vector<uintlen_t> wbail{};
      bool wok = true;
      for (uintlen_t s = 0; s < n_sites; ++s) {
        const uintlen_t b =
            s < site_block.size() ? site_block[size_t(s)] : uintlen_t(-1);
        if (b == uintlen_t(-1) || b >= in_mask.size() || in_mask[size_t(b)])
          continue;
        const bool in_f = b < P.f_region.size() && P.f_region[size_t(b)];
        for (uintlen_t u : uses[size_t(s)]) {
          if (u >= nv || !P.region_def[size_t(u)])
            continue;
          if (!in_f)
            continue; // through-only : the remap discipline
          if (hphi[size_t(u)])
            wmerge[size_t(u)] = 1;
          else {
            wbail.push_back(u);
            wok = false;
          }
        }
      }
      if (ok != wok)
        fail("s128h-ok", seed);
      if (merge.size() != nv)
        fail("s128h-merge-size", seed);
      for (uintlen_t v = 0; v < nv; ++v)
        if (bool(merge[size_t(v)]) != bool(wmerge[size_t(v)]))
          fail("s128h-merge", seed);
      if (bail != wbail)
        fail("s128h-bail", seed);
      g_checks += 3;
    }
  }

  // ( s128i ) ssa_debug.hpp : remap_debug_source_refs -- the row walk vs
  // the trivial mirror ( the rows are caller defined , the pass-through
  // is the contract ) .
  {
    const uintlen_t n_src = uintlen_t(g_div.mod(rng(), 10, seed));
    std::vector<uintlen_t> new_of_old(n_src);
    for (auto &x : new_of_old)
      x = uintlen_t(g_div.mod(rng(), 5, seed) == 0
                        ? uintlen_t(-1)
                        : g_div.mod(rng(), n_src + 2, seed));
    const uintlen_t n_refs = n_src ? uintlen_t(g_div.mod(rng(), 12, seed)) : 0;
    std::vector<uintlen_t> refs(n_refs);
    for (auto &r : refs)
      r = uintlen_t(g_div.mod(rng(), n_src, seed));
    std::vector<std::array<uintlen_t, 3>> mapped{};
    std::vector<std::array<uintlen_t, 2>> deleted{};
    const uintlen_t dang = opt_ns::remap_debug_source_refs<pi_version_v>(
        refs, new_of_old,
        [&](uintlen_t row, uintlen_t old_s, uintlen_t new_s) noexcept {
          mapped.push_back({row, old_s, new_s});
        },
        [&](uintlen_t row, uintlen_t old_s) noexcept {
          deleted.push_back({row, old_s});
        });
    std::vector<std::array<uintlen_t, 3>> wmapped{};
    std::vector<std::array<uintlen_t, 2>> wdeleted{};
    for (uintlen_t row = 0; row < refs.size(); ++row) {
      const uintlen_t nw = new_of_old[size_t(refs[size_t(row)])];
      if (nw == uintlen_t(-1))
        wdeleted.push_back({row, refs[size_t(row)]});
      else
        wmapped.push_back({row, refs[size_t(row)], nw});
    }
    if (dang != wdeleted.size())
      fail("s128i-dangling", seed);
    if (mapped != wmapped || deleted != wdeleted)
      fail("s128i-rows", seed);
    // degenerate : the empty ref row answers 0
    {
      std::vector<std::array<uintlen_t, 3>> m2{};
      std::vector<std::array<uintlen_t, 2>> d2{};
      const uintlen_t z = opt_ns::remap_debug_source_refs<pi_version_v>(
          std::vector<uintlen_t>{}, new_of_old,
          [&](uintlen_t r, uintlen_t o, uintlen_t s) noexcept {
            m2.push_back({r, o, s});
          },
          [&](uintlen_t r, uintlen_t o) noexcept { d2.push_back({r, o}); });
      if (z != 0 || !m2.empty() || !d2.empty())
        fail("s128i-empty", seed);
    }
    g_checks += 2;
  }

  // ( s128j ) ssa_debug.hpp : for_each_source_live_range -- the linear
  // reflow ranges vs a plain first/last mirror over the campaign program
  // ( my own rename oracle instance , my own reflow positions ) .
  {
    const auto &ff = st.c.func;
    const uintlen_t nn = ff.node_count;
    ref_dominators_t myref(c.raw_succs, c.entries);
    ref_rename_t myrr{};
    myrr.run(ff, myref);
    uintlen_t total = 0;
    for (uintlen_t b = 0; b < nn; ++b)
      total += uintlen_t(ff.events[size_t(b)].size());
    std::vector<uintlen_t> reflow((size_t)(nn) + 1 + total, 0);
    {
      uintlen_t at = 0, ge = 0;
      for (uintlen_t b = 0; b < nn; ++b) {
        reflow[size_t(b)] = at;
        at += 1 + uintlen_t(ff.events[size_t(b)].size());
        for (uintlen_t e = 0; e < ff.events[size_t(b)].size(); ++e)
          reflow[size_t(nn) + 1 + ge++] = reflow[size_t(b)] + 1 + e;
      }
      reflow[size_t(nn)] = at;
    }
    std::vector<std::array<uintlen_t, 3>> ranges{};
    const uintlen_t cnt = opt_ns::for_each_source_live_range<pi_version_v>(
        ff.succs_f, ff.preds_f, ff.succ_to_pred, ff.phis_f, ff.events,
        ff.source_count, reflow,
        [&](uintlen_t b, uintlen_t e) noexcept -> uintlen_t {
          const auto it = myrr.read_reach.find({b, e});
          return it == myrr.read_reach.end() ? uintlen_t(-1) : it->second;
        },
        [&](uintlen_t b, uintlen_t e) noexcept -> uintlen_t {
          return ff.events[size_t(b)][size_t(e)].writes
                     ? ff.events[size_t(b)][size_t(e)].source
                     : uintlen_t(-1);
        },
        [&](uintlen_t phi,
            bi_edge_id_t<pi_version_v> edge) noexcept -> uintlen_t {
          const auto it = myrr.phi_operand.find({phi, edge.pred_index});
          return it == myrr.phi_operand.end() ? uintlen_t(-1) : it->second;
        },
        [&](uintlen_t s, uintlen_t beg, uintlen_t span) noexcept {
          ranges.push_back({s, beg, span});
        });
    // the mirror : first / last per source over the same tables
    const uintlen_t src_total = ff.source_count + ff.phis_f.edge_count();
    std::vector<uintlen_t> first(src_total, uintlen_t(-1)), last(src_total, 0);
    auto def = [&](uintlen_t s, uintlen_t pos) noexcept {
      if (s == uintlen_t(-1))
        return;
      if (first[size_t(s)] == uintlen_t(-1) || pos < first[size_t(s)])
        first[size_t(s)] = pos;
    };
    auto use = [&](uintlen_t s, uintlen_t pos) noexcept {
      if (s == uintlen_t(-1))
        return;
      if (pos > last[size_t(s)])
        last[size_t(s)] = pos;
    };
    {
      uintlen_t ge = 0;
      for (uintlen_t b = 0; b < nn; ++b)
        for (uintlen_t e = 0; e < ff.events[size_t(b)].size(); ++e) {
          const uintlen_t pos = reflow[size_t(nn) + 1 + ge++];
          def(ff.events[size_t(b)][size_t(e)].writes
                  ? ff.events[size_t(b)][size_t(e)].source
                  : uintlen_t(-1),
              pos);
          const auto it = myrr.read_reach.find({b, e});
          use(it == myrr.read_reach.end() ? uintlen_t(-1) : it->second, pos);
        }
    }
    for (uintlen_t b = 0; b < nn; ++b)
      for (uintlen_t phi : ff.phis_f.index_range()[b]) {
        def(ff.source_count + phi, reflow[size_t(b)]);
        for (const auto arc : ff.preds_f.edge_range()[b]) {
          const auto it = myrr.phi_operand.find({phi, arc.index});
          use(it == myrr.phi_operand.end() ? uintlen_t(-1) : it->second,
              reflow[size_t(arc.to) + 1]);
        }
      }
    std::vector<std::array<uintlen_t, 3>> want{};
    for (uintlen_t s = 0; s < src_total; ++s) {
      if (first[size_t(s)] == uintlen_t(-1))
        continue; // never defined : no range
      const uintlen_t span = first[size_t(s)] > last[size_t(s)]
                                 ? 1
                                 : last[size_t(s)] - first[size_t(s)] + 1;
      want.push_back({s, first[size_t(s)], span});
    }
    if (cnt != want.size())
      fail("s128j-count", seed);
    if (ranges != want)
      fail("s128j-ranges", seed);
    g_checks += 2;
  }

  // ( s128k ) escape.hpp : calculate_copy_closure -- the BFS face vs a
  // plain queue mirror ( the old rescan fixpoint 's set , a different
  // engine ) .
  {
    const uintlen_t n_vars = uintlen_t(1 + g_div.mod(rng(), 12, seed));
    const uintlen_t n_copies = uintlen_t(g_div.mod(rng(), 20, seed));
    std::vector<uintlen_t> src(n_copies), dst(n_copies);
    for (uintlen_t i = 0; i < n_copies; ++i) {
      src[size_t(i)] = uintlen_t(g_div.mod(rng(), n_vars + 3, seed));
      dst[size_t(i)] = uintlen_t(g_div.mod(rng(), n_vars + 3, seed));
    }
    const uintlen_t n_seeds = uintlen_t(g_div.mod(rng(), 6, seed));
    std::vector<uintlen_t> seeds(n_seeds);
    for (uintlen_t k = 0; k < n_seeds; ++k) {
      seeds[size_t(k)] = uintlen_t(g_div.mod(rng(), n_vars + 2, seed));
      if (k && g_div.mod(rng(), 4, seed) == 0)
        seeds[size_t(k)] = seeds[0]; // a duplicate seed enters once
    }
    const auto got =
        opt_ns::calculate_copy_closure<pi_version_v>(src, dst, seeds, n_vars);
    // the mirror : a plain queue over the in-range copy edges
    std::vector<char> want(n_vars, 0);
    for (const uintlen_t s : seeds)
      if (s < n_vars)
        want[size_t(s)] = 1;
    {
      std::vector<uintlen_t> queue{};
      for (const uintlen_t s : seeds)
        if (s < n_vars)
          queue.push_back(s);
      while (!queue.empty()) {
        const uintlen_t v = queue.back();
        queue.pop_back();
        for (uintlen_t i = 0; i < n_copies; ++i)
          if (src[size_t(i)] == v && dst[size_t(i)] < n_vars &&
              !want[size_t(dst[size_t(i)])]) {
            want[size_t(dst[size_t(i)])] = 1;
            queue.push_back(dst[size_t(i)]);
          }
      }
    }
    if (got.size() != n_vars)
      fail("s128k-size", seed);
    for (uintlen_t v = 0; v < n_vars; ++v)
      if (bool(got[size_t(v)]) != bool(want[size_t(v)]))
        fail("s128k-member", seed);
    // degenerate : no seeds at all , the chain worst case
    {
      const auto none_g = opt_ns::calculate_copy_closure<pi_version_v>(
          src, dst, std::vector<uintlen_t>{}, n_vars);
      for (uintlen_t v = 0; v < n_vars; ++v)
        if (none_g[size_t(v)])
          fail("s128k-no-seeds", seed);
      const uintlen_t chain_len = uintlen_t(2 + g_div.mod(rng(), 10, seed));
      std::vector<uintlen_t> csrc(chain_len), cdst(chain_len);
      for (uintlen_t i = 0; i < chain_len; ++i) {
        csrc[size_t(i)] = i;
        cdst[size_t(i)] = i + 1;
      }
      const auto chain = opt_ns::calculate_copy_closure<pi_version_v>(
          csrc, cdst, std::vector<uintlen_t>{0}, chain_len + 1);
      for (uintlen_t v = 0; v <= chain_len; ++v)
        if (!chain[size_t(v)])
          fail("s128k-chain", seed);
    }
    g_checks += 2;
  }

  // ( s128l ) inv.hpp : calculate_first_invariant_site -- the scan
  // discipline ( header first , then the row ) vs a brute ladder with my
  // own dominator oracle and my own interval build .
  {
    const uintlen_t sn = uintlen_t(2 + g_div.mod(rng(), 7, seed));
    const auto raw = draw_raw(sn, 3, 2);
    const auto clean = clean_of(raw);
    const ref_dominators_t dom_ref(clean, std::vector<uintlen_t>{0});
    std::vector<std::vector<uintlen_t>> children(sn);
    for (uintlen_t b = 0; b < sn; ++b) {
      const uintlen_t d = dom_ref.idom[size_t(b)];
      if (d != uintlen_t(-1) && d != dom_ref.root && d != b)
        children[size_t(d)].push_back(b);
    }
    std::vector<uintlen_t> dom_begin(sn, 0), dom_end(sn, 0);
    {
      uintlen_t tick = 0;
      std::function<void(uintlen_t)> walk = [&](uintlen_t b) {
        const uintlen_t enter = ++tick;
        uintlen_t deepest = enter;
        for (const uintlen_t ch : children[size_t(b)]) {
          walk(ch);
          deepest = std::max(deepest, dom_end[size_t(ch)]);
        }
        dom_begin[size_t(b)] = enter;
        dom_end[size_t(b)] = deepest;
      };
      for (uintlen_t b = 0; b < sn; ++b)
        if (dom_ref.idom[size_t(b)] == dom_ref.root ||
            dom_ref.idom[size_t(b)] == b)
          walk(b);
    }
    // the loop shape : header first , junk members ride
    std::vector<uintlen_t> loop_row{uintlen_t(g_div.mod(rng(), sn, seed))};
    {
      const uintlen_t extra = uintlen_t(g_div.mod(rng(), 5, seed));
      for (uintlen_t k = 0; k < extra; ++k)
        loop_row.push_back(uintlen_t(g_div.mod(rng(), sn + 2, seed)));
    }
    const uintlen_t header = loop_row[0];
    const uintlen_t preheader = uintlen_t(g_div.mod(rng(), sn, seed));
    std::vector<char> in_loop(sn, 0);
    for (const uintlen_t m : loop_row)
      if (m < sn)
        in_loop[size_t(m)] = 1;
    const uintlen_t n_vars = uintlen_t(g_div.mod(rng(), 6, seed));
    std::vector<uintlen_t> def_block(n_vars, uintlen_t(-1));
    std::vector<char> const_mask(n_vars, 0);
    for (uintlen_t v = 0; v < n_vars; ++v) {
      if (g_div.mod(rng(), 3, seed)) {
        // in-range def blocks only ( the row read guards the rest )
        uintlen_t d = 0;
        while (true) {
          d = uintlen_t(g_div.mod(rng(), sn, seed));
          if (dom_ref.idom[size_t(d)] != uintlen_t(-1))
            break;
        }
        def_block[size_t(v)] = d;
      }
      const_mask[size_t(v)] = char(g_div.mod(rng(), 3, seed) == 0);
    }
    const uintlen_t n_sites = uintlen_t(g_div.mod(rng(), 12, seed));
    std::vector<std::vector<uintlen_t>> sites_of(sn), args_of(n_sites);
    std::vector<char> eligible(n_sites, 1);
    for (uintlen_t s = 0; s < n_sites; ++s)
      eligible[size_t(s)] = char(g_div.mod(rng(), 4, seed) != 0);
    {
      uintlen_t next_site = 0;
      for (uintlen_t b = 0; b < sn && next_site < n_sites; ++b) {
        const uintlen_t cnt = uintlen_t(g_div.mod(rng(), 4, seed));
        for (uintlen_t k = 0; k < cnt && next_site < n_sites; ++k) {
          sites_of[size_t(b)].push_back(next_site);
          const uintlen_t arity = uintlen_t(g_div.mod(rng(), 4, seed));
          for (uintlen_t j = 0; j < arity; ++j)
            args_of[size_t(next_site)].push_back(
                uintlen_t(g_div.mod(rng(), n_vars + 2, seed)));
          next_site++;
        }
      }
    }
    const auto got = opt_ns::calculate_first_invariant_site<pi_version_v>(
        loop_row, header, preheader, in_loop, def_block, const_mask, dom_begin,
        dom_end, make_basic_forest<pi_version_v>(sites_of),
        make_basic_forest<pi_version_v>(args_of), eligible);
    // the brute ladder
    const auto dom_of = [&](uintlen_t d, uintlen_t s) noexcept {
      return d < sn && s < sn && dom_begin[size_t(d)] != 0 &&
             dom_begin[size_t(s)] != 0 &&
             dom_begin[size_t(d)] <= dom_begin[size_t(s)] &&
             dom_end[size_t(d)] >= dom_end[size_t(s)];
    };
    const auto invariant = [&](uintlen_t v) noexcept {
      if (v == uintlen_t(-1))
        return true;
      if (v >= n_vars)
        return false;
      const uintlen_t d = def_block[size_t(v)];
      if (d == uintlen_t(-1))
        return false;
      if (const_mask[size_t(v)])
        return true;
      if (in_loop[size_t(d)])
        return false;
      return dom_of(d, preheader);
    };
    // the brute ladder ( the row a parameter : the empty-row face answers
    // the HEADER scan alone -- bi == 0 IS the header , the member row only
    // rides after , the lib 's own documented scan discipline verbatim )
    const auto ladder = [&](const std::vector<uintlen_t> &row) noexcept {
      uintlen_t want_b = uintlen_t(-1), want_s = uintlen_t(-1);
      // the forest must OUTLIVE its range view ( range ( ) holds the
      // forest 's this -- a temporary here would dangle under the seat 's
      // own feet )
      const auto sites_forest = make_basic_forest<pi_version_v>(sites_of);
      const auto site_rows = sites_forest.range();
      for (uintlen_t bi = 0; bi <= row.size() && want_b == uintlen_t(-1);
           ++bi) {
        const uintlen_t B = (bi == 0) ? header : row[size_t(bi - 1)];
        if (B >= sn)
          continue;
        for (const uintlen_t ss : site_rows[size_t(B)]) {
          if (ss >= n_sites || !eligible[size_t(ss)])
            continue;
          bool ok2 = true;
          for (const uintlen_t vv : args_of[size_t(ss)])
            ok2 &= invariant(vv);
          if (ok2) {
            want_b = B;
            want_s = ss;
            break;
          }
        }
      }
      return std::pair<uintlen_t, uintlen_t>{want_b, want_s};
    };
    const auto want = ladder(loop_row);
    if (got.first != want.first || got.second != want.second)
      fail("s128l-site", seed);
    // degenerate : the empty row rides the SAME discipline -- the header
    // scan alone ( bi == 0 ) , never the literal none ; my own ladder the
    // oracle ( the old none-expectation misread the lib 's contract )
    {
      const auto none_g = opt_ns::calculate_first_invariant_site<pi_version_v>(
          std::vector<uintlen_t>{}, header, preheader, in_loop, def_block,
          const_mask, dom_begin, dom_end,
          make_basic_forest<pi_version_v>(sites_of),
          make_basic_forest<pi_version_v>(args_of), eligible);
      const auto want_e = ladder(std::vector<uintlen_t>{});
      if (none_g.first != want_e.first || none_g.second != want_e.second)
        fail("s128l-empty-row", seed);
    }
    g_checks += 2;
  }

  // ( s128m ) lcssa.hpp : calculate_loop_exit_phi_blocks -- the exit
  // layer vs a brute iterated-frontier closure ( my own DF rows , my own
  // dominator oracle ) .
  {
    const uintlen_t sn = uintlen_t(2 + g_div.mod(rng(), 7, seed));
    const auto raw = draw_raw(sn, 3, 2);
    const auto clean = clean_of(raw);
    const ref_dominators_t dom_ref(clean, std::vector<uintlen_t>{0});
    // my brute DF rows : y in DF(x) iff x dominates a pred of y and x
    // does not strictly dominate y
    std::vector<std::vector<uintlen_t>> df(sn);
    std::vector<std::vector<uintlen_t>> preds_clean(sn);
    for (uintlen_t u = 0; u < sn; ++u)
      for (uintlen_t v : clean[size_t(u)])
        preds_clean[size_t(v)].push_back(u);
    for (uintlen_t x = 0; x < sn; ++x) {
      std::vector<uintlen_t> row{};
      for (uintlen_t y = 0; y < sn; ++y) {
        bool hit = false;
        for (const uintlen_t p : preds_clean[size_t(y)])
          if (dom_ref.dominates(x, p) && !(x != y && dom_ref.dominates(x, y)))
            hit = true;
        if (hit)
          row.push_back(y);
      }
      df[size_t(x)] = row;
    }
    std::vector<char> in_loop(sn, 0);
    for (uintlen_t b = 0; b < sn; ++b)
      in_loop[size_t(b)] = char(g_div.mod(rng(), 3, seed) == 0);
    const auto succ_forest = make_basic_forest<pi_version_v>(clean);
    const auto preds_forest = succ_forest.make_inv(sn);
    const auto got = opt_ns::calculate_loop_exit_phi_blocks<pi_version_v>(
        make_basic_forest<pi_version_v>(df), preds_forest,
        [&](uintlen_t b) noexcept { return !!in_loop[size_t(b)]; });
    // the mirror : exits + the >=1-step frontier closure + the merge
    std::vector<uintlen_t> exits{};
    for (uintlen_t b = 0; b < sn; ++b) {
      if (in_loop[size_t(b)])
        continue;
      for (const uintlen_t p : preds_clean[size_t(b)])
        if (in_loop[size_t(p)]) {
          exits.push_back(b);
          break;
        }
    }
    std::vector<uint8_t> reach(sn, 0), seen_seed(sn, 0);
    std::vector<uintlen_t> queue{};
    for (const uintlen_t e : exits) {
      if (!seen_seed[size_t(e)]) {
        seen_seed[size_t(e)] = 1;
        queue.push_back(e);
      }
    }
    while (!queue.empty()) {
      const uintlen_t x = queue.back();
      queue.pop_back();
      for (const uintlen_t y : df[size_t(x)]) {
        if (!reach[size_t(y)])
          reach[size_t(y)] = 1; // >=1 df step : included
        if (!seen_seed[size_t(y)]) {
          seen_seed[size_t(y)] = 1;
          queue.push_back(y);
        }
      }
    }
    std::vector<uintlen_t> outside{};
    for (uintlen_t b = 0; b < sn; ++b)
      if (reach[size_t(b)] && !in_loop[size_t(b)])
        outside.push_back(b);
    std::vector<uintlen_t> want(exits);
    want.insert(want.end(), outside.begin(), outside.end());
    std::sort(want.begin(), want.end());
    want.erase(std::unique(want.begin(), want.end()), want.end());
    if (got != want)
      fail("s128m-exit-phi-blocks", seed);
    // degenerate : the full-loop board has no exits
    {
      const auto none_g = opt_ns::calculate_loop_exit_phi_blocks<pi_version_v>(
          make_basic_forest<pi_version_v>(df), preds_forest,
          [](uintlen_t) noexcept { return true; });
      if (!none_g.empty())
        fail("s128m-full-board", seed);
    }
    g_checks += 2;
  }

  // ( s128n ) linform.hpp : lin_expand -- the callback walk vs a plain
  // iterative collector ( wrapping arithmetic , sorted merged terms ) .
  {
    const uintlen_t n_ids = uintlen_t(3 + g_div.mod(rng(), 6, seed));
    std::vector<uint8_t> is_const(n_ids, 0);
    std::vector<int64_t> cval(n_ids, 0);
    std::vector<uint8_t> holds(n_ids, 0);
    std::vector<uintlen_t> lhs(n_ids, 0), rhs(n_ids, 0);
    std::vector<uint8_t> neg(n_ids, 0);
    for (uintlen_t v = 0; v < n_ids; ++v) {
      is_const[size_t(v)] = uint8_t(g_div.mod(rng(), 4, seed) == 0);
      if (is_const[size_t(v)])
        cval[size_t(v)] = int64_t(g_div.mod(rng(), 17, seed)) - 8;
      else if (v) { // an ACYCLIC absorb chain ( the walk recurses )
        holds[size_t(v)] = uint8_t(g_div.mod(rng(), 3, seed) == 0);
        if (holds[size_t(v)]) {
          lhs[size_t(v)] = uintlen_t(g_div.mod(rng(), v, seed));
          rhs[size_t(v)] = uintlen_t(g_div.mod(rng(), v, seed));
          neg[size_t(v)] = uint8_t(g_div.mod(rng(), 2, seed));
        }
      }
    }
    const auto const_fn = [&](uintlen_t v) noexcept {
      if (v >= n_ids)
        return std::pair<bool, int64_t>(false, 0); // junk : not a const
      return std::pair<bool, int64_t>(!!is_const[size_t(v)], cval[size_t(v)]);
    };
    const auto absorb_fn = [&](uintlen_t v) noexcept {
      opt_ns::lin_absorb_t ab{}; // junk : holds nothing ( a leaf )
      if (v >= n_ids)
        return ab;
      ab.holds = !!holds[size_t(v)];
      ab.lhs = lhs[size_t(v)];
      ab.rhs = rhs[size_t(v)];
      ab.neg_rhs = !!neg[size_t(v)];
      return ab;
    };
    opt_ns::lin_form_t L{};
    int64_t k = int64_t(g_div.mod(rng(), 5, seed)) - 2; // -2..2
    uintlen_t root = uintlen_t(g_div.mod(rng(), n_ids + 1, seed));
    if (g_div.mod(rng(), 6, seed) == 0)
      root = uintlen_t(-1); // the junk root face
    opt_ns::lin_expand<pi_version_v>(L, k, root, const_fn, absorb_fn);
    // the mirror : the same walk , a worklist instead of the recursion
    std::vector<std::pair<uintlen_t, int64_t>> terms{};
    int64_t mc{};
    std::vector<std::pair<uintlen_t, int64_t>> work{{root, k}};
    while (!work.empty()) {
      const auto [v, kk] = work.back();
      work.pop_back();
      if (v == uintlen_t(-1) || kk == 0)
        continue;
      if (v < n_ids && is_const[size_t(v)]) {
        mc = int64_t(uint64_t(mc) + uint64_t(kk) * uint64_t(cval[size_t(v)]));
        continue;
      }
      if (v < n_ids && holds[size_t(v)]) {
        work.push_back({lhs[size_t(v)], kk});
        work.push_back({rhs[size_t(v)], neg[size_t(v)] ? int64_t(-kk) : kk});
        continue;
      }
      // the leaf : merge same-id terms , drop zero coefficients
      bool merged = false;
      for (uintlen_t i = 0; i < terms.size(); ++i)
        if (terms[size_t(i)].first == v) {
          terms[size_t(i)].second =
              int64_t(uint64_t(terms[size_t(i)].second) + uint64_t(kk));
          if (terms[size_t(i)].second == 0)
            terms.erase(terms.begin() + std::ptrdiff_t(i));
          merged = true;
          break;
        }
      if (!merged) {
        uintlen_t i = 0;
        while (i < terms.size() && terms[size_t(i)].first < v)
          ++i;
        terms.insert(terms.begin() + std::ptrdiff_t(i), {v, kk});
      }
    }
    if (L.c != mc || L.t.size() != terms.size())
      fail("s128n-form", seed);
    for (uintlen_t i = 0; i < terms.size() && i < L.t.size(); ++i)
      if (L.t[size_t(i)].first != terms[size_t(i)].first ||
          L.t[size_t(i)].second != terms[size_t(i)].second)
        fail("s128n-terms", seed);
    // the canonical invariants : sorted by id , no zero coefficients
    for (uintlen_t i = 0; i + 1 < L.t.size(); ++i)
      if (L.t[size_t(i)].first >= L.t[size_t(i + 1)].first)
        fail("s128n-sorted", seed);
    for (const auto &t : L.t)
      if (t.second == 0)
        fail("s128n-zero-coeff", seed);
    g_checks += 3;
  }

  // ( s128o ) mem.hpp : run_dom_scoped_table -- the watermark engine vs a
  // path-fold mirror ( a fresh table fold per descent , no scope
  // restore ) , identical hits in visit order .
  {
    const uintlen_t nb = uintlen_t(1 + g_div.mod(rng(), 7, seed));
    std::vector<std::vector<uintlen_t>> children(nb);
    for (uintlen_t b = 1; b < nb; ++b)
      children[size_t(uintlen_t(g_div.mod(rng(), b, seed)))].push_back(b);
    for (uintlen_t b = 0; b < nb; ++b)
      if (g_div.mod(rng(), 5, seed) == 0)
        children[size_t(b)].push_back(nb + 2); // a junk child , skipped
    const auto dom_tree = make_basic_forest<pi_version_v>(children);
    std::vector<std::vector<opt_ns::mem_event_t>> events(nb);
    for (uintlen_t b = 0; b < nb; ++b) {
      const uintlen_t cnt = uintlen_t(g_div.mod(rng(), 6, seed));
      for (uintlen_t i = 0; i < cnt; ++i) {
        opt_ns::mem_event_t ev{};
        ev.kind =
            uintlen_t(g_div.mod(rng(), 10, seed) < 4
                          ? opt_ns::mem_store_v
                          : (g_div.mod(rng(), 2, seed) ? opt_ns::mem_load_v
                                                       : opt_ns::mem_clear_v));
        ev.group = uintlen_t(g_div.mod(rng(), 3, seed));
        ev.key_tag = uintlen_t(g_div.mod(rng(), 2, seed));
        ev.key_a = uintlen_t(g_div.mod(rng(), 6, seed));
        ev.key_b = uintlen_t(g_div.mod(rng(), 6, seed));
        ev.val = uintlen_t(g_div.mod(rng(), 8, seed));
        if (ev.kind == opt_ns::mem_store_v && g_div.mod(rng(), 5, seed) == 0)
          ev.val = uintlen_t(-1); // the kill-only store face
        events[size_t(b)].push_back(ev);
      }
    }
    std::vector<char> drop_at(nb, 0);
    for (uintlen_t b = 0; b < nb; ++b)
      drop_at[size_t(b)] = char(g_div.mod(rng(), 4, seed) == 0);
    const auto may_kill = [](uintlen_t g, uintlen_t tag, uintlen_t, uintlen_t,
                             const opt_ns::mem_event_t &ev) noexcept {
      return g == ev.group && tag == ev.key_tag;
    };
    const auto got = opt_ns::run_dom_scoped_table<pi_version_v>(
        dom_tree, drop_at, events, may_kill);
    // the mirror : the lib 's own walk DISCIPLINE re-derived as a
    // recursion -- ONE SHARED table , every push stamped with a
    // creation sequence number , every descent capturing the seq at
    // entry ( the subtree watermark ) and truncating the subtree 's
    // CREATIONS on the way out . the contract prose pins the split
    // exactly : " entering a child watermarks the creation sequence ,
    // leaving truncates every entry created inside the subtree " --
    // so ONLY creations are scoped : the drop_at clear and the
    // may_kill removals hit the SHARED table and persist past the
    // subtree leave ( the old path-fold mirror -- a fresh copy per
    // descent -- modeled pure per-path state , resurrecting ancestor
    // entries for the LATER siblings of a join-drop subtree :
    // not the engine 's semantics ) . the mini repro :
    // scripts/s128_mem_mini.cpp ( root stores , first child drops ,
    // second child loads -- the lib answers a miss , the path fold a
    // hit ) .
    struct ent_t {
      uintlen_t group{}, key_tag{}, key_a{}, key_b{}, val{};
      bool from_store{};
      uintlen_t seq{};
    };
    std::vector<opt_ns::mem_hit_t> want{};
    std::vector<ent_t> tab{};
    uintlen_t seq_ctr = 0;
    const auto push_ev = [&](const opt_ns::mem_event_t &ev,
                             bool from_store) noexcept {
      tab.push_back({ev.group, ev.key_tag, ev.key_a, ev.key_b, ev.val,
                     from_store, ++seq_ctr});
    };
    const auto lookup =
        [&](const opt_ns::mem_event_t &ev) noexcept -> opt_ns::mem_hit_t {
      opt_ns::mem_hit_t h{};
      for (const ent_t &e : tab)
        if (e.group == ev.group && e.key_tag == ev.key_tag &&
            (ev.key_tag ? e.key_b == ev.key_b : e.key_a == ev.key_a)) {
          h = {.found = true, .val = e.val, .from_store = e.from_store};
          break;
        }
      return h;
    };
    const auto kill = [&](const opt_ns::mem_event_t &ev) noexcept {
      size_t w = 0;
      for (size_t r = 0; r < tab.size(); ++r)
        if (!may_kill(tab[r].group, tab[r].key_tag, tab[r].key_a, tab[r].key_b,
                      ev))
          tab[w++] = tab[r];
      tab.resize(w);
    };
    std::function<void(uintlen_t)> visit = [&](uintlen_t b) {
      const uintlen_t mark = seq_ctr; // the subtree watermark at entry
      if (b < drop_at.size() && drop_at[size_t(b)])
        tab.clear(); // the join drop -- SHARED , it persists past the
                     // subtree ( only creations are scoped )
      for (const opt_ns::mem_event_t &ev : events[size_t(b)]) {
        if (ev.kind == opt_ns::mem_store_v) {
          kill(ev);
          if (ev.val != uintlen_t(-1))
            push_ev(ev, true);
        } else if (ev.kind == opt_ns::mem_load_v) {
          want.push_back(lookup(ev));
          push_ev(ev, false);
        } else {
          tab.clear(); // the model lost track -- shared too
        }
      }
      for (const uintlen_t ch : children[size_t(b)])
        if (ch < nb)
          visit(ch);
      // leaving : the subtree 's CREATIONS die , the rest stays
      size_t w = 0;
      for (size_t r = 0; r < tab.size(); ++r)
        if (tab[r].seq <= mark)
          tab[w++] = tab[r];
      tab.resize(w);
    };
    visit(0);
    if (got.size() != want.size())
      fail("s128o-hit-count", seed);
    for (uintlen_t i = 0; i < got.size() && i < want.size(); ++i)
      if (got[size_t(i)].found != want[size_t(i)].found ||
          got[size_t(i)].val != want[size_t(i)].val ||
          got[size_t(i)].from_store != want[size_t(i)].from_store)
        fail("s128o-hit", seed);
    // degenerate : the single-block board ( the path is the block )
    {
      const std::vector<std::vector<opt_ns::mem_event_t>> one_row{
          {opt_ns::mem_event_t{opt_ns::mem_store_v, 0, 0, 1, 2, 7},
           opt_ns::mem_event_t{opt_ns::mem_load_v, 0, 0, 1, 2, 5}}};
      const auto hits1 = opt_ns::run_dom_scoped_table<pi_version_v>(
          make_basic_forest<pi_version_v>(
              std::vector<std::vector<uintlen_t>>{{}}),
          std::vector<char>{0}, one_row,
          [](uintlen_t, uintlen_t, uintlen_t, uintlen_t,
             const opt_ns::mem_event_t &) noexcept { return true; });
      if (hits1.size() != 1 || !hits1[0].found || hits1[0].val != 7 ||
          !hits1[0].from_store)
        fail("s128o-single", seed);
    }
    g_checks += 2;
  }

  // ( s128p ) shrinkwrap.hpp : calculate_shrink_wrapping -- the placements
  // vs the campaign 's own ref_lcm insertion oracle ( the save set ) plus
  // my own full-sweep fixpoints ( the restores ) , then the path soundness
  // walk over the emitted rows .
  {
    const uintlen_t sn = uintlen_t(2 + g_div.mod(rng(), 7, seed));
    const auto clean = clean_of(draw_raw(sn, 3, 0));
    const uintlen_t rc = uintlen_t(1 + g_div.mod(rng(), 3, seed));
    std::vector<std::vector<uint8_t>> used(sn, std::vector<uint8_t>(rc, 0)),
        clobber(sn, std::vector<uint8_t>(rc, 0));
    for (uintlen_t b = 0; b < sn; ++b)
      for (uintlen_t r = 0; r < rc; ++r) {
        used[size_t(b)][size_t(r)] = uint8_t(g_div.mod(rng(), 100, seed) < 35);
        clobber[size_t(b)][size_t(r)] =
            uint8_t(g_div.mod(rng(), 100, seed) < 15);
      }
    const std::vector<uintlen_t> entries{0};
    fuzz_graph_t lg{};
    lg.n = sn;
    lg.succs = clean;
    lg.entries = entries;
    lg.succs_f = make_basic_forest<pi_version_v>(clean);
    lg.preds_f = lg.succs_f.make_inv(sn);
    std::vector<std::pair<uintlen_t, uintlen_t>> saves{};
    std::vector<std::array<uintlen_t, 3>> restores{};
    const auto counts = opt_ns::calculate_shrink_wrapping<pi_version_v>(
        lg.succs_f, lg.preds_f, entries, rc,
        [&](uintlen_t b, uintlen_t r) noexcept {
          return !!used[size_t(b)][size_t(r)];
        },
        [&](uintlen_t b, uintlen_t r) noexcept {
          return !!clobber[size_t(b)][size_t(r)];
        },
        [&](uintlen_t b, uintlen_t r) noexcept { saves.push_back({b, r}); },
        [&](uintlen_t b, uintlen_t r, bool at_entry) noexcept {
          restores.push_back({b, r, at_entry ? 1u : 0u});
        });
    // the save mirror : the lcm insertion oracle + the uncovered uses
    // ( the lib 's transparency face is !clobber -- the hold passes
    // through the blocks that do not destroy it )
    std::vector<std::vector<uint8_t>> pass(sn, std::vector<uint8_t>(rc, 0));
    for (uintlen_t b = 0; b < sn; ++b)
      for (uintlen_t r = 0; r < rc; ++r)
        pass[size_t(b)][size_t(r)] =
            uint8_t(clobber[size_t(b)][size_t(r)] ? 0 : 1);
    std::set<std::pair<uintlen_t, uintlen_t>> ins{}, del{};
    ref_lcm(lg, used, pass, rc, ins, del);
    std::set<std::pair<uintlen_t, uintlen_t>> save_mir = ins;
    for (uintlen_t b = 0; b < sn; ++b)
      for (uintlen_t r = 0; r < rc; ++r)
        if (used[size_t(b)][size_t(r)] && !del.count({b, r}) &&
            !ins.count({b, r}))
          save_mir.insert({b, r});
    std::set<std::pair<uintlen_t, uintlen_t>> save_got(saves.begin(),
                                                       saves.end());
    if (save_got != save_mir)
      fail("s128p-save-set", seed);
    if (counts.first != save_mir.size())
      fail("s128p-save-count", seed);
    // my own full-sweep fixpoints : need / need_in ( backward )
    std::vector<std::vector<uint8_t>> need(sn, std::vector<uint8_t>(rc, 0)),
        need_in(sn, std::vector<uint8_t>(rc, 0));
    for (bool changed = true; changed;) {
      changed = false;
      for (uintlen_t b = sn; b-- > 0;)
        for (uintlen_t r = 0; r < rc; ++r) {
          const uint8_t clob = clobber[size_t(b)][size_t(r)] ? 1 : 0;
          uint8_t below = 0;
          for (const uintlen_t s2 : clean[size_t(b)])
            below |= need_in[size_t(s2)][size_t(r)];
          const uint8_t nneed = uint8_t(below & (1 - clob));
          const uint8_t nnin = uint8_t((used[size_t(b)][size_t(r)] ? 1 : 0) |
                                       (nneed & (1 - clob)));
          if (need[size_t(b)][size_t(r)] != nneed ||
              need_in[size_t(b)][size_t(r)] != nnin) {
            need[size_t(b)][size_t(r)] = nneed;
            need_in[size_t(b)][size_t(r)] = nnin;
            changed = true;
          }
        }
    }
    // may_in / may_out ( forward , my own sweeps )
    std::vector<std::vector<uintlen_t>> preds_clean(sn);
    for (uintlen_t u = 0; u < sn; ++u)
      for (const uintlen_t v : clean[size_t(u)])
        preds_clean[size_t(v)].push_back(u);
    std::vector<std::vector<uint8_t>> may_in(sn, std::vector<uint8_t>(rc, 0)),
        may_out(sn, std::vector<uint8_t>(rc, 0)),
        erest(sn, std::vector<uint8_t>(rc, 0)),
        xrest(sn, std::vector<uint8_t>(rc, 0));
    for (bool changed = true; changed;) {
      changed = false;
      for (uintlen_t b = 0; b < sn; ++b)
        for (uintlen_t r = 0; r < rc; ++r) {
          const uint8_t clob = clobber[size_t(b)][size_t(r)] ? 1 : 0;
          uint8_t join = 0;
          if (!preds_clean[size_t(b)].empty())
            for (const uintlen_t p : preds_clean[size_t(b)])
              join |= may_out[size_t(p)][size_t(r)];
          const uint8_t save_bit =
              save_mir.count({b, r}) ? 1 : 0; // no forced entry zero
          const uint8_t held =
              uint8_t((join & need_in[size_t(b)][size_t(r)]) | save_bit);
          const uint8_t nentry =
              uint8_t(join & (1 - need_in[size_t(b)][size_t(r)]));
          const uint8_t nexit =
              uint8_t(held & (1 - need[size_t(b)][size_t(r)]));
          const uint8_t nout =
              uint8_t(held & need[size_t(b)][size_t(r)] & (1 - clob));
          if (may_in[size_t(b)][size_t(r)] != join ||
              may_out[size_t(b)][size_t(r)] != nout ||
              erest[size_t(b)][size_t(r)] != nentry ||
              xrest[size_t(b)][size_t(r)] != nexit) {
            may_in[size_t(b)][size_t(r)] = join;
            may_out[size_t(b)][size_t(r)] = nout;
            erest[size_t(b)][size_t(r)] = nentry;
            xrest[size_t(b)][size_t(r)] = nexit;
            changed = true;
          }
        }
    }
    std::vector<std::array<uintlen_t, 3>> want_restores{};
    // the lib 's emission discipline : per block , ALL entry restores
    // ascending resource first , then ALL exit restores ascending
    for (uintlen_t b = 0; b < sn; ++b) {
      for (uintlen_t r = 0; r < rc; ++r)
        if (erest[size_t(b)][size_t(r)])
          want_restores.push_back({b, r, 1});
      for (uintlen_t r = 0; r < rc; ++r)
        if (xrest[size_t(b)][size_t(r)])
          want_restores.push_back({b, r, 0});
    }
    if (restores != want_restores)
      fail("s128p-restore-rows", seed);
    if (counts.second != want_restores.size())
      fail("s128p-restore-count", seed);
    // the path soundness walk : every use held , every clobber unheld ,
    // no leak at the exits
    {
      std::set<std::pair<uintlen_t, uintlen_t>> sv(saves.begin(), saves.end());
      std::set<std::pair<uintlen_t, uintlen_t>> ex_r{}, en_r{};
      for (const auto &t : restores)
        (t[2] ? en_r : ex_r).insert({t[0], t[1]});
      for (uintlen_t walk = 0; walk < 4; ++walk) {
        std::vector<uint8_t> held(rc, 0);
        uintlen_t cur = 0;
        for (uintlen_t step = 0; step < 16; ++step) {
          for (uintlen_t r = 0; r < rc; ++r) {
            if (en_r.count({cur, r}))
              held[size_t(r)] = 0; // the guarded pop
            if (sv.count({cur, r}))
              held[size_t(r)] = 1; // the guarded push
            if (used[size_t(cur)][size_t(r)] && !held[size_t(r)])
              fail("s128p-unheld-use", seed);
            if (ex_r.count({cur, r}))
              held[size_t(r)] = 0;
            if (clobber[size_t(cur)][size_t(r)] && held[size_t(r)])
              fail("s128p-clobber-held", seed);
          }
          if (clean[size_t(cur)].empty()) {
            for (uintlen_t r = 0; r < rc; ++r)
              if (held[size_t(r)])
                fail("s128p-leak", seed);
            break;
          }
          cur = clean[size_t(cur)][size_t(
              g_div.mod(rng(), uint64_t(clean[size_t(cur)].size()), seed))];
        }
        g_checks++;
      }
    }
    // degenerate : zero resources -> the empty plan
    {
      const auto z = opt_ns::calculate_shrink_wrapping<pi_version_v>(
          lg.succs_f, lg.preds_f, entries, 0,
          [](uintlen_t, uintlen_t) noexcept { return false; },
          [](uintlen_t, uintlen_t) noexcept { return false; },
          [](uintlen_t, uintlen_t) noexcept {},
          [](uintlen_t, uintlen_t, bool) noexcept {});
      if (z.first || z.second)
        fail("s128p-no-resources", seed);
      g_checks++;
    }
    g_checks += 3;
  }

  // ( s128q ) ai.hpp : solve_forward -- the driver vs a naive fixpoint
  // mirror ( no widening , plenty of patience ) , plus the widening face
  // ( the containment against the same lfp ) and the empty boards .
  {
    const uintlen_t nb = uintlen_t(2 + g_div.mod(rng(), 5, seed));
    const uintlen_t nv = 2;
    std::vector<std::vector<uintlen_t>> preds(nb);
    for (uintlen_t b = 0; b < nb; ++b) {
      const uintlen_t k = uintlen_t(g_div.mod(rng(), 3, seed));
      for (uintlen_t j = 0; j < k; ++j)
        preds[size_t(b)].push_back(
            uintlen_t(g_div.mod(rng(), nb + 2, seed))); // junk preds ride
    }
    std::vector<char> refine(uint64_t(nb) * nb, 0), grow(nb, 0);
    for (auto &x : refine)
      x = char(g_div.mod(rng(), 3, seed) == 0);
    for (auto &x : grow)
      x = char(g_div.mod(rng(), 2, seed) != 0);
    struct s128cb_t {
      uintlen_t nb{};
      const std::vector<char> *refine_{}, *grow_{};
      int64_t c0{}, c1{};
      void entry_top(std::vector<iv_t> &s) const noexcept {
        s[0] = iv_t{c0, c0, false};
        s[1] = iv_t{c1, c1, false};
      }
      void refine_edge(uintlen_t p, uintlen_t b,
                       std::vector<iv_t> &s) const noexcept {
        if (size_t(p) * nb + size_t(b) < refine_->size() &&
            (*refine_)[size_t(p) * nb + size_t(b)])
          s[1] = iv_join(s[1], iv_t{5, 5, false});
      }
      void phi_join(uintlen_t, std::vector<iv_t> &, const iv_t *,
                    uintlen_t) const noexcept {}
      void transfer(uintlen_t b, std::vector<iv_t> &s) const noexcept {
        if (b < grow_->size() && (*grow_)[size_t(b)]) {
          if (s[0].lo > -12)
            s[0].lo -= 1;
          if (s[0].hi < 12)
            s[0].hi += 1;
        }
      }
    };
    const s128cb_t cb{nb, &refine, &grow,
                      int64_t(g_div.mod(rng(), 20, seed)) - 10,
                      int64_t(g_div.mod(rng(), 20, seed)) - 10};
    const std::vector<char> no_widen(nb, 0);
    const auto R1 = opt_ns::solve_forward<pi_version_v>(nb, nv, preds, no_widen,
                                                        0, 64, 64, 0, cb);
    // the naive mirror : iterate the same equations to the fixpoint
    const auto hull = [](const iv_t &a, const iv_t &b) noexcept {
      if (a.bot)
        return b;
      if (b.bot)
        return a;
      return iv_t{a.lo < b.lo ? a.lo : b.lo, a.hi > b.hi ? a.hi : b.hi, false};
    };
    std::vector<iv_t> ment((size_t)(nb)*nv), mexit((size_t)(nb)*nv);
    std::vector<uint8_t> touched(nb, 0);
    for (bool changed = true; changed;) {
      changed = false;
      for (uintlen_t b = 0; b < nb; ++b) {
        std::vector<iv_t> s(nv, iv_t{0, 0, true});
        for (const uintlen_t p : preds[size_t(b)])
          if (p < nb && touched[size_t(p)]) {
            std::vector<iv_t> edge(nv);
            for (uintlen_t v = 0; v < nv; ++v)
              edge[size_t(v)] = mexit[size_t(p) * nv + v];
            if (size_t(p) * nb + size_t(b) < refine.size() &&
                refine[size_t(p) * nb + size_t(b)])
              edge[1] = hull(edge[1], iv_t{5, 5, false});
            for (uintlen_t v = 0; v < nv; ++v)
              s[size_t(v)] = hull(s[size_t(v)], edge[size_t(v)]);
          }
        if (b == 0) { // the entry block : the entry state replaces
          s[0] = iv_t{cb.c0, cb.c0, false};
          s[1] = iv_t{cb.c1, cb.c1, false};
        }
        for (uintlen_t v = 0; v < nv; ++v) {
          const iv_t &old = ment[size_t(b) * nv + v];
          if (old.bot != s[size_t(v)].bot || old.lo != s[size_t(v)].lo ||
              old.hi != s[size_t(v)].hi) {
            ment[size_t(b) * nv + v] = s[size_t(v)];
            changed = true;
          }
        }
        for (uintlen_t v = 0; v < nv; ++v) {
          iv_t t = ment[size_t(b) * nv + v];
          // the transfer the cb states : the grow face touches var 0 ONLY
          if (v == 0 && grow[size_t(b)]) {
            if (t.lo > -12)
              t.lo -= 1;
            if (t.hi < 12)
              t.hi += 1;
          }
          mexit[size_t(b) * nv + v] = t;
        }
        touched[size_t(b)] = 1;
      }
    }
    if (R1.entry.size() != size_t(nb) * nv ||
        R1.exit_.size() != size_t(nb) * nv)
      fail("s128q-shape", seed);
    if (!R1.converged)
      fail("s128q-converged", seed);
    for (uintlen_t b = 0; b < nb; ++b)
      for (uintlen_t v = 0; v < nv; ++v) {
        const iv_t &ge = R1.entry[size_t(b) * nv + v];
        const iv_t &we = ment[size_t(b) * nv + v];
        if (ge.bot != we.bot || ge.lo != we.lo || ge.hi != we.hi) {
          fail("s128q-entry", seed);
        }
        const iv_t &gx = R1.exit_[size_t(b) * nv + v];
        const iv_t &wx = mexit[size_t(b) * nv + v];
        if (gx.bot != wx.bot || gx.lo != wx.lo || gx.hi != wx.hi) {
          fail("s128q-exit", seed);
        }
        g_checks++;
      }
    // the widening face : the widened entry contains the same lfp
    {
      std::vector<char> widen_at(nb, 0);
      for (uintlen_t b = 0; b < nb; ++b)
        widen_at[size_t(b)] = char(g_div.mod(rng(), 2, seed) != 0);
      const auto R2 = opt_ns::solve_forward<pi_version_v>(
          nb, nv, preds, widen_at, 0, 1, 16, 0, cb);
      if (R2.entry.size() != size_t(nb) * nv)
        fail("s128q-widen-shape", seed);
      if (R2.converged)
        for (uintlen_t b = 0; b < nb; ++b)
          for (uintlen_t v = 0; v < nv; ++v) {
            const iv_t &wide = R2.entry[size_t(b) * nv + v];
            const iv_t &lfp = ment[size_t(b) * nv + v];
            if (lfp.bot)
              continue;
            if (wide.bot || wide.lo > lfp.lo || wide.hi < lfp.hi)
              fail("s128q-widen-contains", seed);
          }
      g_checks++;
    }
    // degenerate : the empty boards
    {
      const auto R0 = opt_ns::solve_forward<pi_version_v>(
          0, nv, preds, no_widen, 0, 8, 8, 0, cb);
      if (!R0.entry.empty() || !R0.exit_.empty() || R0.converged)
        fail("s128q-no-blocks", seed);
      const auto Rv = opt_ns::solve_forward<pi_version_v>(
          nb, 0, preds, no_widen, 0, 8, 8, 0, cb);
      if (!Rv.entry.empty() || !Rv.exit_.empty() || Rv.converged)
        fail("s128q-no-vars", seed);
      g_checks++;
    }
  }

  // ( s128r ) apply.hpp : calculate_apply_plan -- the commit spine vs the
  // hand mirror ( the clone bijection , the boundary rekeys , the
  // identity reflow ) + the malformed empty-plan face .
  {
    const uintlen_t sn = uintlen_t(2 + g_div.mod(rng(), 7, seed));
    const auto raw = draw_raw(sn, 3, 2);
    std::vector<char> in_mask(sn, 0);
    for (uintlen_t b = 0; b < sn; ++b)
      in_mask[size_t(b)] = char(g_div.mod(rng(), 3, seed) == 0);
    std::vector<uintlen_t> clone_arg(sn, uintlen_t(-1));
    {
      uintlen_t pos = 0;
      for (uintlen_t b = 0; b < sn; ++b)
        if (in_mask[size_t(b)])
          clone_arg[size_t(b)] = sn + pos++;
    }
    std::vector<uintlen_t> row_begin(sn), row_end(sn);
    {
      uintlen_t at = 0;
      for (uintlen_t b = 0; b < sn; ++b) {
        row_begin[size_t(b)] = at;
        at += uintlen_t(g_div.mod(rng(), 4, seed));
        row_end[size_t(b)] = at;
      }
    }
    const uintlen_t extra = uintlen_t(g_div.mod(rng(), 5, seed));
    const auto P = opt_ns::calculate_apply_plan<pi_version_v>(
        in_mask, clone_arg, sn, raw, row_begin, row_end, extra);
    uintlen_t fresh{};
    for (uintlen_t b = 0; b < sn; ++b)
      fresh += (in_mask[size_t(b)] ? 1 : 0);
    if (P.fresh_count != fresh)
      fail("s128r-fresh", seed);
    if (P.clone_of != clone_arg)
      fail("s128r-clone-of", seed);
    // the rekeys : every boundary edge into the cloned region retargets
    std::vector<std::array<uintlen_t, 3>> want_keys{};
    for (uintlen_t b = 0; b < sn; ++b)
      for (uintlen_t slot = 0; slot < raw[size_t(b)].size(); ++slot) {
        const uintlen_t t = raw[size_t(b)][size_t(slot)];
        if (t >= sn)
          continue; // junk never rekeys
        if (t < clone_arg.size() && clone_arg[size_t(t)] != uintlen_t(-1))
          want_keys.push_back({b, slot, clone_arg[size_t(t)]});
      }
    if (P.rekeys != want_keys)
      fail("s128r-rekeys", seed);
    // the reflow : identity on the live rows , the fresh tail span
    if (P.row_of.size() != sn + fresh)
      fail("s128r-row-size", seed);
    for (uintlen_t b = 0; b < sn; ++b)
      if (P.row_of[size_t(b)].first != row_begin[size_t(b)] ||
          P.row_of[size_t(b)].second != row_end[size_t(b)])
        fail("s128r-row-of", seed);
    {
      uintlen_t tail{};
      for (uintlen_t b = 0; b < sn; ++b)
        tail = std::max(tail, row_end[size_t(b)]);
      if (P.tail != tail + extra)
        fail("s128r-tail", seed);
    }
    // the malformed face : a mask / map mismatch answers the empty plan
    {
      // the mismatch is ALWAYS real : an unmasked block gains a clone ,
      // or ( all masked ) a masked block loses one -- the board can not
      // dodge the face by being fully mapped
      std::vector<uintlen_t> bad = clone_arg;
      bool flipped = false;
      for (uintlen_t b = 0; b < sn; ++b)
        if (!in_mask[size_t(b)]) {
          bad[size_t(b)] = sn; // an unmasked block gets a clone
          flipped = true;
          break;
        }
      if (!flipped)
        for (uintlen_t b = 0; b < sn; ++b)
          if (in_mask[size_t(b)]) {
            bad[size_t(b)] = uintlen_t(-1); // a masked block loses its clone
            flipped = true;
            break;
          }
      const auto P2 = opt_ns::calculate_apply_plan<pi_version_v>(
          in_mask, bad, sn, raw, row_begin, row_end, extra);
      if (!flipped || P2.fresh_count || !P2.rekeys.empty() ||
          !P2.row_of.empty() || P2.tail)
        fail("s128r-malformed", seed);
      if (P2.clone_of != bad)
        fail("s128r-malformed-clone", seed);
    }
    g_checks += 5;
  }

  // ( s128s ) cfg.hpp : calculate_splice_plan -- the matching sweep vs my
  // own mutated-rows mirror ( the rekey-while-you-go discipline ) .
  {
    const uintlen_t sn = uintlen_t(2 + g_div.mod(rng(), 7, seed));
    const auto raw = draw_raw(sn, 3, 2);
    const auto clean = clean_of(raw);
    std::vector<char> has_phi(sn, 0);
    for (uintlen_t b = 0; b < sn; ++b)
      has_phi[size_t(b)] = char(g_div.mod(rng(), 3, seed) == 0);
    const uintlen_t entry = uintlen_t(g_div.mod(rng(), sn, seed));
    const auto succ_forest = make_basic_forest<pi_version_v>(raw);
    const auto preds_forest =
        make_basic_forest<pi_version_v>(clean).make_inv(sn);
    const auto plan = opt_ns::calculate_splice_plan<pi_version_v>(
        succ_forest, preds_forest, entry, has_phi);
    // the mirror : my own mutated pred rows , the same sweep
    std::vector<std::vector<uintlen_t>> mypreds(sn);
    for (uintlen_t u = 0; u < sn; ++u)
      for (const uintlen_t v : clean[size_t(u)])
        mypreds[size_t(v)].push_back(u);
    std::vector<uintlen_t> absorbed(sn, uintlen_t(-1)),
        merges(sn, uintlen_t(-1));
    for (uintlen_t b = 0; b < sn; ++b) {
      if (absorbed[size_t(b)] != uintlen_t(-1) ||
          merges[size_t(b)] != uintlen_t(-1))
        continue;
      // the lib sees the RAW rows ( junk slots ride the row itself ) :
      // the size-1 test and the successor read come off raw , never
      // the clean twin
      if (raw[size_t(b)].size() != 1)
        continue;
      const uintlen_t s = raw[size_t(b)][0];
      if (s == b || s == entry || s >= sn)
        continue;
      if (absorbed[size_t(s)] != uintlen_t(-1) ||
          merges[size_t(s)] != uintlen_t(-1))
        continue;
      if (mypreds[size_t(s)].size() != 1 || mypreds[size_t(s)][0] != b)
        continue;
      if (has_phi[size_t(s)])
        continue;
      absorbed[size_t(s)] = b;
      merges[size_t(b)] = s;
      for (const uintlen_t t : raw[size_t(s)]) {
        if (t >= sn)
          continue;
        for (auto &p : mypreds[size_t(t)])
          if (p == s)
            p = b; // the rekey the later pairs read
      }
    }
    if (plan.absorbed_of != absorbed || plan.merges_of != merges)
      fail("s128s-splice", seed);
    // degenerate : the two-block chain absorbs
    {
      const std::vector<std::vector<uintlen_t>> chain{{1}, {}};
      const auto p2 = opt_ns::calculate_splice_plan<pi_version_v>(
          make_basic_forest<pi_version_v>(chain),
          make_basic_forest<pi_version_v>(chain).make_inv(2), 0,
          std::vector<char>{0, 0});
      if (p2.absorbed_of[1] != 0 || p2.merges_of[0] != 1)
        fail("s128s-chain", seed);
      const auto p3 = opt_ns::calculate_splice_plan<pi_version_v>(
          make_basic_forest<pi_version_v>(chain),
          make_basic_forest<pi_version_v>(chain).make_inv(2), 0,
          std::vector<char>{0, 1}); // the phi veto
      if (p3.absorbed_of[1] != uintlen_t(-1))
        fail("s128s-phi-veto", seed);
    }
    g_checks += 2;
  }

  // ( s128t ) dse.hpp : calculate_dead_stores -- the window table vs a
  // brute per-row scan with a map of remembered stores .
  {
    const uintlen_t rows_n = uintlen_t(1 + g_div.mod(rng(), 5, seed));
    std::vector<std::vector<opt_ns::dse_event_t>> events(rows_n);
    for (uintlen_t r = 0; r < rows_n; ++r) {
      const uintlen_t cnt = uintlen_t(g_div.mod(rng(), 9, seed));
      for (uintlen_t i = 0; i < cnt; ++i) {
        opt_ns::dse_event_t e{};
        const uintlen_t kind = uintlen_t(g_div.mod(rng(), 10, seed));
        e.kind = kind < 4
                     ? opt_ns::dse_store_v
                     : (kind < 7 ? opt_ns::dse_load_v : opt_ns::dse_break_v);
        e.group = uintlen_t(g_div.mod(rng(), 2, seed));
        e.key = uintlen_t(g_div.mod(rng(), 3, seed));
        e.val = uintlen_t(g_div.mod(rng(), 6, seed));
        events[size_t(r)].push_back(e);
      }
    }
    const auto got = opt_ns::calculate_dead_stores<pi_version_v>(events);
    // the brute mirror
    std::vector<opt_ns::dse_dead_t> want{};
    struct ent_t {
      uintlen_t site{}, val{};
      bool read{};
    };
    uintlen_t ord{};
    for (const auto &row : events) {
      std::map<std::pair<uintlen_t, uintlen_t>, ent_t> table{};
      for (const opt_ns::dse_event_t &e : row) {
        const uintlen_t o = ord++;
        if (e.kind == opt_ns::dse_break_v) {
          table.clear();
          continue;
        }
        const auto key = std::pair{e.group, e.key};
        const auto it = table.find(key);
        if (e.kind == opt_ns::dse_load_v) {
          if (it != table.end())
            it->second.read = true;
          continue;
        }
        if (it != table.end()) {
          if (it->second.val == e.val) { // same-value : redundant
            want.push_back({o, opt_ns::dse_same_v});
            continue;
          }
          if (!it->second.read) // overwrite : the remembered dies
            want.push_back({it->second.site, opt_ns::dse_overwrite_v});
          it->second = {o, e.val, false};
        } else {
          table[key] = {o, e.val, false};
        }
      }
    }
    if (got.size() != want.size())
      fail("s128t-count", seed);
    for (uintlen_t i = 0; i < got.size() && i < want.size(); ++i)
      if (got[size_t(i)].site != want[size_t(i)].site ||
          got[size_t(i)].rule != want[size_t(i)].rule)
        fail("s128t-dead", seed);
    // degenerate : the empty program
    {
      const auto z = opt_ns::calculate_dead_stores<pi_version_v>(
          std::vector<std::vector<opt_ns::dse_event_t>>{});
      if (!z.empty())
        fail("s128t-empty", seed);
    }
    g_checks += 2;
  }

  // ( s128u ) vn.hpp : value_number -- the scoped-table kernel vs a
  // by-value table recursion ( a fresh copy per descent , no arena
  // truncation ) , identical ren / keep / hits .
  {
    const uintlen_t nb = uintlen_t(1 + g_div.mod(rng(), 6, seed));
    std::vector<std::vector<uintlen_t>> children(nb);
    for (uintlen_t b = 1; b < nb; ++b)
      children[size_t(uintlen_t(g_div.mod(rng(), b, seed)))].push_back(b);
    if (nb > 1 && g_div.mod(rng(), 5, seed) == 0)
      children[0].push_back(nb + 2); // a junk child , never entered
    const auto dom_tree = make_basic_forest<pi_version_v>(children);
    const uintlen_t n_sites = uintlen_t(g_div.mod(rng(), 12, seed));
    const uintlen_t n_vars = n_sites + 2 + uintlen_t(g_div.mod(rng(), 8, seed));
    std::vector<std::vector<uintlen_t>> sites_of(nb), args_of(n_sites),
        preds_of(n_sites);
    std::vector<opt_ns::vn_site_t<pi_version_v>> site_info(n_sites);
    std::vector<char> const_mask(n_vars, 0);
    std::vector<int64_t> const_val(n_vars, 0);
    for (uintlen_t v = 0; v < n_vars; ++v) {
      const_mask[size_t(v)] = char(g_div.mod(rng(), 3, seed) == 0);
      const_val[size_t(v)] = int64_t(g_div.mod(rng(), 6, seed)) - 3;
    }
    {
      uintlen_t next_site = 0;
      for (uintlen_t b = 0; b < nb && next_site < n_sites; ++b) {
        const uintlen_t cnt = uintlen_t(g_div.mod(rng(), 4, seed));
        for (uintlen_t k = 0; k < cnt && next_site < n_sites; ++k) {
          sites_of[size_t(b)].push_back(next_site);
          auto &info = site_info[size_t(next_site)];
          info.tag = uintlen_t(g_div.mod(rng(), 4, seed)); // skip runs too
          // the unique-dst SSA contract ( the resolve walk is acyclic )
          info.dst = g_div.mod(rng(), 6, seed) == 0
                         ? n_vars + uintlen_t(g_div.mod(rng(), 3, seed))
                         : next_site; // a few junk dsts ride
          info.op = uintlen_t(g_div.mod(rng(), 3, seed));
          info.c = int64_t(g_div.mod(rng(), 5, seed)) - 2;
          info.flags =
              uint8_t(g_div.mod(rng(), 2, seed) * uintlen_t(opt_ns::vn_comm_v));
          const uintlen_t arity = uintlen_t(g_div.mod(rng(), 4, seed));
          for (uintlen_t j = 0; j < arity; ++j) {
            args_of[size_t(next_site)].push_back(
                uintlen_t(g_div.mod(rng(), n_vars + 1, seed)));
            preds_of[size_t(next_site)].push_back(
                uintlen_t(g_div.mod(rng(), nb + 1, seed)));
          }
          next_site++;
        }
        if (g_div.mod(rng(), 3, seed) == 0) // a junk site id in the row
          sites_of[size_t(b)].push_back(n_sites +
                                        uintlen_t(g_div.mod(rng(), 3, seed)));
      }
    }
    const auto got = opt_ns::value_number<pi_version_v>(
        n_vars, dom_tree, sites_of, site_info, args_of, preds_of, const_mask,
        const_val);
    // the mirror : the recursion with by-value tables
    std::vector<uintlen_t> ren(n_vars, uintlen_t(-1));
    std::vector<char> keep(n_sites, 1);
    uintlen_t hits{};
    const auto resolve = [&](uintlen_t v) noexcept {
      while (v != uintlen_t(-1) && v < n_vars &&
             ren[size_t(v)] != uintlen_t(-1))
        v = ren[size_t(v)];
      return v;
    };
    struct ment_t {
      uintlen_t tag{}, op{}, dst{}, home{};
      int64_t c{};
      std::vector<std::pair<uint8_t, uint64_t>> keyed{};
      std::vector<uintlen_t> pargs{}, ppreds{};
    };
    const auto &site_rows_of = sites_of;
    std::function<void(uintlen_t, std::vector<ment_t>)> visit =
        [&](uintlen_t b, std::vector<ment_t> tab) {
          for (const uintlen_t ss : site_rows_of[size_t(b)]) {
            const uintlen_t s = ss;
            if (s >= n_sites)
              continue;
            const auto &info = site_info[size_t(s)];
            if (info.tag == opt_ns::vn_skip_v || info.dst == uintlen_t(-1) ||
                info.dst >= n_vars)
              continue;
            if (info.tag == opt_ns::vn_const_v) {
              bool found = false;
              for (const ment_t &e : tab)
                if (e.tag == opt_ns::vn_const_v && e.c == info.c) {
                  ren[size_t(info.dst)] = e.dst;
                  found = true;
                  break;
                }
              if (found) {
                keep[size_t(s)] = 0;
                hits++;
              } else {
                tab.push_back(ment_t{
                    opt_ns::vn_const_v, 0, info.dst, b, info.c, {}, {}, {}});
              }
              continue;
            }
            if (info.tag == opt_ns::vn_phi_v) {
              const auto &arow = args_of[size_t(s)];
              const auto &prow = preds_of[size_t(s)];
              std::vector<uintlen_t> rargs{};
              for (const uintlen_t a : arow)
                rargs.push_back(resolve(a));
              bool found = false;
              for (const ment_t &e : tab) {
                if (e.tag != opt_ns::vn_phi_v || e.home != b ||
                    e.dst == info.dst)
                  continue;
                bool taint = false;
                for (const uintlen_t a : arow)
                  taint |= (a == e.dst);
                if (!taint)
                  for (const uintlen_t s2 : site_rows_of[size_t(b)]) {
                    if (s2 >= n_sites || s2 == s)
                      continue;
                    if (site_info[size_t(s2)].dst != e.dst)
                      continue;
                    if (s2 < s)
                      for (const uintlen_t a2 : args_of[size_t(s2)])
                        taint |= (a2 == info.dst);
                  }
                if (taint)
                  continue;
                if (e.pargs.size() != rargs.size() ||
                    e.ppreds.size() != prow.size())
                  continue;
                bool eq = true;
                for (uintlen_t k2 = 0; k2 < rargs.size() && eq; ++k2)
                  eq &= e.pargs[size_t(k2)] == rargs[size_t(k2)];
                for (uintlen_t k2 = 0; k2 < prow.size() && eq; ++k2)
                  eq &= e.ppreds[size_t(k2)] == prow[size_t(k2)];
                if (eq) {
                  ren[size_t(info.dst)] = e.dst;
                  found = true;
                  break;
                }
              }
              if (found) {
                keep[size_t(s)] = 0;
                hits++;
              } else {
                ment_t e{};
                e.tag = opt_ns::vn_phi_v;
                e.dst = info.dst;
                e.home = b;
                e.pargs = rargs;
                e.ppreds.assign(prow.begin(), prow.end());
                tab.push_back(e);
              }
              continue;
            }
            // vn_bin_v
            const auto &arow = args_of[size_t(s)];
            std::vector<std::pair<uint8_t, uint64_t>> keyed{};
            for (const uintlen_t a : arow) {
              const uintlen_t r = resolve(a);
              if (r != uintlen_t(-1) && r < n_vars && const_mask[size_t(r)]) {
                keyed.push_back({1, uint64_t(const_val[size_t(r)])});
              } else if (r == uintlen_t(-1)) {
                keyed.push_back({1, 0}); // the absent-operand const-0 key
              } else {
                keyed.push_back({0, uint64_t(r)});
              }
            }
            const auto skey = [](const std::pair<uint8_t, uint64_t> &o) {
              return o.first ? ((uint64_t(1) << 63) ^ o.second) : o.second;
            };
            if ((info.flags & opt_ns::vn_comm_v) && keyed.size() == 2 &&
                skey(keyed[1]) < skey(keyed[0]))
              std::swap(keyed[0], keyed[1]);
            bool found = false;
            for (const ment_t &e : tab) {
              if (e.tag != opt_ns::vn_bin_v || e.op != info.op)
                continue;
              if (e.keyed.size() != keyed.size())
                continue;
              bool eq = true;
              for (uintlen_t k2 = 0; k2 < keyed.size() && eq; ++k2)
                eq &= e.keyed[size_t(k2)].first == keyed[size_t(k2)].first &&
                      e.keyed[size_t(k2)].second == keyed[size_t(k2)].second;
              if (eq) {
                ren[size_t(info.dst)] = e.dst;
                found = true;
                break;
              }
            }
            if (found) {
              keep[size_t(s)] = 0;
              hits++;
            } else {
              tab.push_back(ment_t{
                  opt_ns::vn_bin_v, info.op, info.dst, b, 0, keyed, {}, {}});
            }
          }
          for (const uintlen_t ch : children[size_t(b)])
            if (ch < nb)
              visit(ch, tab);
        };
    visit(0, {});
    if (got.hits != hits)
      fail("s128u-hits", seed);
    if (got.ren.size() != ren.size() || got.keep.size() != keep.size())
      fail("s128u-shape", seed);
    for (uintlen_t v = 0; v < ren.size(); ++v)
      if (got.ren[size_t(v)] != ren[size_t(v)])
        fail("s128u-ren", seed);
    for (uintlen_t s = 0; s < keep.size(); ++s)
      if (bool(got.keep[size_t(s)]) != bool(keep[size_t(s)]))
        fail("s128u-keep", seed);
    g_checks += 3;
  }

  // ( s128v ) use_lists.hpp : the dedup worklist ctor + its FIFO
  // discipline vs a vector-queue mirror ( the re-push face included ) .
  {
    const uintlen_t count = uintlen_t(1 + g_div.mod(rng(), 8, seed));
    opt_ns::dedup_worklist_t<pi_version_v> wl(count);
    std::vector<uintlen_t> mirror{};
    uintlen_t head{};
    std::vector<uint8_t> pend(count, 0);
    for (uintlen_t step = 0; step < 24; ++step) {
      if (wl.has_next() && head < mirror.size() &&
          g_div.mod(rng(), 3, seed) == 0) {
        const uintlen_t want = mirror[head];
        ++head;
        pend[size_t(want)] = 0;
        const uintlen_t got_id = wl.pop_next();
        if (got_id != want)
          fail("s128v-pop", seed);
        // the re-push : the popped id requeues ( the flag cleared first )
        if (g_div.mod(rng(), 4, seed) == 0) {
          const bool w2 = !pend[size_t(want)];
          if (w2) {
            mirror.push_back(want);
            pend[size_t(want)] = 1;
          }
          if (wl.push(want) != w2)
            fail("s128v-repush", seed);
        }
      } else {
        const uintlen_t id = uintlen_t(g_div.mod(rng(), count, seed));
        const bool w2 = !pend[size_t(id)];
        if (w2) {
          mirror.push_back(id);
          pend[size_t(id)] = 1;
        }
        if (wl.push(id) != w2)
          fail("s128v-push", seed);
      }
      if (wl.size() != mirror.size() - head)
        fail("s128v-size", seed);
      if (wl.is_empty() != (mirror.size() == head))
        fail("s128v-empty-flag", seed);
      g_checks++;
    }
    if (wl.max_size() != count)
      fail("s128v-max-size", seed);
    // degenerate : the zero id space
    {
      opt_ns::dedup_worklist_t<pi_version_v> w0(0);
      if (!w0.is_empty() || w0.max_size() != 0)
        fail("s128v-zero-board", seed);
    }
    g_checks += 2;
  }

  // ( s128w ) use_lists.hpp : make_event_use_lists -- the flat builders vs
  // the brute ordinal / block / re-run mirrors .
  {
    const uintlen_t nb = uintlen_t(1 + g_div.mod(rng(), 6, seed));
    std::vector<std::vector<uintlen_t>> events(nb);
    for (uintlen_t b = 0; b < nb; ++b) {
      const uintlen_t cnt = uintlen_t(g_div.mod(rng(), 5, seed));
      for (uintlen_t e = 0; e < cnt; ++e)
        events[size_t(b)].push_back(0);
    }
    std::vector<std::vector<uintlen_t>> phi_rows(nb);
    uintlen_t phi_count{};
    for (uintlen_t b = 0; b < nb; ++b) {
      const uintlen_t cnt = uintlen_t(g_div.mod(rng(), 3, seed));
      for (uintlen_t k = 0; k < cnt; ++k)
        phi_rows[size_t(b)].push_back(phi_count++);
    }
    uintlen_t total{};
    for (uintlen_t b = 0; b < nb; ++b)
      total += uintlen_t(events[size_t(b)].size());
    const uintlen_t total_source = uintlen_t(1 + g_div.mod(rng(), 6, seed));
    // the re-run key : a flat ordinal table ( -1 / junk rides too )
    std::vector<uintlen_t> rr_key(total, 0);
    for (uintlen_t o = 0; o < total; ++o) {
      const uintlen_t kind = uintlen_t(g_div.mod(rng(), 10, seed));
      rr_key[size_t(o)] = kind < 6
                              ? uintlen_t(g_div.mod(rng(), total_source, seed))
                              : (kind < 8 ? uintlen_t(-1) : total_source + 1);
    }
    const auto phis_forest = make_basic_forest<pi_version_v>(phi_rows);
    const auto lists = opt_ns::make_event_use_lists<pi_version_v>(
        phis_forest, events, total_source,
        [&](uintlen_t b, uintlen_t e) noexcept -> uintlen_t {
          uintlen_t o = 0;
          for (uintlen_t bb = 0; bb < b; ++bb)
            o += uintlen_t(events[size_t(bb)].size());
          return rr_key[size_t(o + e)];
        });
    // the brute mirrors
    std::vector<uintlen_t> ebegin(nb + 1, 0);
    {
      uintlen_t at = 0;
      for (uintlen_t b = 0; b < nb; ++b) {
        ebegin[size_t(b)] = at;
        at += uintlen_t(events[size_t(b)].size());
      }
      ebegin[size_t(nb)] = at;
    }
    std::vector<uintlen_t> bord(total, 0);
    std::vector<uintlen_t> bphi(phi_count, uintlen_t(-1));
    {
      uintlen_t o = 0;
      for (uintlen_t b = 0; b < nb; ++b) {
        for (const uintlen_t phi : phi_rows[size_t(b)])
          bphi[size_t(phi)] = b;
        for (uintlen_t e = 0; e < events[size_t(b)].size(); ++e)
          bord[size_t(o++)] = b;
      }
    }
    std::vector<std::vector<uintlen_t>> rrows(total_source);
    for (uintlen_t o = 0; o < total; ++o)
      if (rr_key[size_t(o)] != uintlen_t(-1) &&
          rr_key[size_t(o)] < total_source)
        rrows[size_t(rr_key[size_t(o)])].push_back(o);
    std::vector<uintlen_t> rrow(total_source + 1, 0);
    for (uintlen_t s = 0; s < total_source; ++s)
      rrow[size_t(s) + 1] =
          rrow[size_t(s)] + uintlen_t(rrows[size_t(s)].size());
    std::vector<uintlen_t> rof{};
    for (uintlen_t s = 0; s < total_source; ++s)
      for (const uintlen_t o : rrows[size_t(s)])
        rof.push_back(o);
    // the canonical forest form : the events forest ( nodes_index no
    // sentinel + the identity ordinals + make_source_of_edges IS
    // block_of_ordinal ) , block_of_phi IS the caller 's own phis
    // forest 's make_source_of_edges , the re-run forest ( nodes_index
    // + edges ) .
    {
      std::vector<uintlen_t> want_e_nodes(ebegin.begin(), ebegin.end() - 1);
      std::vector<uintlen_t> want_ordinals(total);
      for (uintlen_t o = 0; o < total; ++o)
        want_ordinals[size_t(o)] = o;
      std::vector<uintlen_t> want_r_nodes(rrow.begin(), rrow.end() - 1);
      if (lists.events_of_block.nodes_index != want_e_nodes ||
          lists.events_of_block.edges != want_ordinals ||
          lists.events_of_block.make_source_of_edges() != bord ||
          phis_forest.make_source_of_edges() != bphi ||
          lists.re_runs_of_source.nodes_index != want_r_nodes ||
          lists.re_runs_of_source.edges != rof)
        fail("s128w-event-lists", seed);
    }
    // degenerate : no events at all
    {
      const auto l0 = opt_ns::make_event_use_lists<pi_version_v>(
          make_basic_forest<pi_version_v>(
              std::vector<std::vector<uintlen_t>>(nb)),
          std::vector<std::vector<uintlen_t>>(nb), total_source,
          [](uintlen_t, uintlen_t) noexcept -> uintlen_t {
            return uintlen_t(-1);
          });
      if (l0.events_of_block.nodes_index != std::vector<uintlen_t>(nb, 0) ||
          l0.events_of_block.edge_count() != 0 ||
          !l0.events_of_block.make_source_of_edges().empty() ||
          l0.re_runs_of_source.edge_count() != 0)
        fail("s128w-no-events", seed);
    }
    g_checks += 2;
  }

  // ( s128x ) use_lists.hpp : make_phi_user_lists -- the flat phi-user
  // rows vs a brute bucket walk over the pred arcs .
  {
    const uintlen_t sn = uintlen_t(1 + g_div.mod(rng(), 6, seed));
    const auto clean = clean_of(draw_raw(sn, 3, 0));
    std::vector<std::vector<uintlen_t>> phi_rows(sn);
    uintlen_t phi_count{};
    for (uintlen_t b = 0; b < sn; ++b) {
      const uintlen_t cnt = uintlen_t(g_div.mod(rng(), 3, seed));
      for (uintlen_t k = 0; k < cnt; ++k)
        phi_rows[size_t(b)].push_back(phi_count++);
    }
    const uintlen_t total_source = uintlen_t(1 + g_div.mod(rng(), 6, seed));
    const auto preds_forest =
        make_basic_forest<pi_version_v>(clean).make_inv(sn);
    const uintlen_t pred_edges = preds_forest.edge_count();
    // the operand table : per ( phi , pred edge id ) , junk rides
    std::vector<std::vector<uintlen_t>> op_of(phi_count);
    for (uintlen_t phi = 0; phi < phi_count; ++phi) {
      op_of[size_t(phi)].assign(size_t(pred_edges), uintlen_t(-1));
      for (uintlen_t e = 0; e < pred_edges; ++e) {
        const uintlen_t kind = uintlen_t(g_div.mod(rng(), 10, seed));
        op_of[size_t(phi)][size_t(e)] =
            kind < 7 ? uintlen_t(g_div.mod(rng(), total_source, seed))
                     : (kind < 9 ? uintlen_t(-1) : total_source + 1);
      }
    }
    // THE GRAPH-LEVEL FACE ( ssa_phi_info.hpp ) : the phi arrives as its
    // edge_id_t -- .index IS the phi id .
    const auto ret = make_phi_user_of_source<pi_version_v>(
        preds_forest, make_basic_forest<pi_version_v>(phi_rows), total_source,
        [&](edge_id_t<pi_version_v> phi,
            edge_id_t<pi_version_v> arc) noexcept -> uintlen_t {
          return phi.index < phi_count && arc.index < pred_edges
                     ? op_of[size_t(phi.index)][size_t(arc.index)]
                     : uintlen_t(-1);
        });
    // the brute mirror : the same threefold walk , bucketed by operand
    std::vector<std::vector<uintlen_t>> bucket(total_source);
    for (uintlen_t b = 0; b < sn; ++b)
      for (const uintlen_t phi : phi_rows[size_t(b)])
        for (const auto arc : preds_forest.edge_range()[b]) {
          const uintlen_t operand = op_of[size_t(phi)][size_t(arc.index)];
          if (operand != uintlen_t(-1) && operand < total_source)
            bucket[size_t(operand)].push_back(phi);
        }
    std::vector<uintlen_t> row(total_source + 1, 0);
    std::vector<uintlen_t> users{};
    for (uintlen_t s = 0; s < total_source; ++s) {
      row[size_t(s) + 1] = row[size_t(s)] + uintlen_t(bucket[size_t(s)].size());
      for (const uintlen_t phi : bucket[size_t(s)])
        users.push_back(phi);
    }
    // the canonical forest form : nodes_index IS the row ( no sentinel )
    // , edges IS the users array .
    {
      std::vector<uintlen_t> want_nodes(row.begin(), row.end() - 1);
      if (ret.nodes_index != want_nodes || ret.edges != users)
        fail("s128x-phi-users", seed);
    }
    g_checks++;
  }

  // ( s128y ) region.hpp : the trio -- the skip flood vs a plain bfs ,
  // the member flags vs the trivial mask , the dead-node remap vs the
  // prefix scan .
  {
    const uintlen_t sn = uintlen_t(2 + g_div.mod(rng(), 7, seed));
    const auto raw = draw_raw(sn, 3, 2);
    std::vector<char> skip(sn, 0);
    for (uintlen_t b = 0; b < sn; ++b)
      skip[size_t(b)] = char(g_div.mod(rng(), 3, seed) == 0);
    std::vector<uintlen_t> seeds{};
    {
      const uintlen_t cnt = uintlen_t(g_div.mod(rng(), 4, seed));
      for (uintlen_t k = 0; k < cnt; ++k) {
        const uintlen_t s = uintlen_t(g_div.mod(rng(), sn + 2, seed));
        if (k && g_div.mod(rng(), 3, seed) == 0 && !seeds.empty())
          seeds.push_back(seeds[0]); // a duplicate seed enters once
        else
          seeds.push_back(s);
      }
    }
    const auto mask =
        opt_ns::calculate_skip_region<pi_version_v>(raw, seeds, skip);
    std::vector<char> want(sn, 0);
    {
      std::vector<uintlen_t> queue{};
      for (const uintlen_t s : seeds)
        if (s < sn && !skip[size_t(s)] && !want[size_t(s)]) {
          want[size_t(s)] = 1;
          queue.push_back(s);
        }
      while (!queue.empty()) {
        const uintlen_t u = queue.back();
        queue.pop_back();
        for (const uintlen_t t : raw[size_t(u)]) {
          if (t >= sn || skip[size_t(t)] || want[size_t(t)])
            continue;
          want[size_t(t)] = 1;
          queue.push_back(t);
        }
      }
    }
    if (mask.size() != sn)
      fail("s128y-skip-size", seed);
    for (uintlen_t b = 0; b < sn; ++b)
      if (bool(mask[size_t(b)]) != bool(want[size_t(b)]))
        fail("s128y-skip", seed);
    // the member flags
    {
      const uintlen_t nb2 = uintlen_t(1 + g_div.mod(rng(), 8, seed));
      const uintlen_t header = uintlen_t(g_div.mod(rng(), nb2 + 2, seed));
      std::vector<uintlen_t> row{};
      {
        const uintlen_t cnt = uintlen_t(g_div.mod(rng(), 6, seed));
        for (uintlen_t k = 0; k < cnt; ++k)
          row.push_back(uintlen_t(g_div.mod(rng(), nb2 + 2, seed)));
      }
      const auto flags =
          opt_ns::calculate_loop_member_flags<pi_version_v>(nb2, header, row);
      if (flags.size() != nb2)
        fail("s128y-flags-size", seed);
      std::vector<char> wflags(nb2, 0);
      if (header < nb2)
        wflags[size_t(header)] = 1;
      for (const uintlen_t m : row)
        if (m < nb2)
          wflags[size_t(m)] = 1;
      for (uintlen_t b = 0; b < nb2; ++b)
        if (bool(flags[size_t(b)]) != bool(wflags[size_t(b)]))
          fail("s128y-flags", seed);
    }
    // the dead-node remap
    {
      const uintlen_t nn = uintlen_t(g_div.mod(rng(), 9, seed));
      std::vector<char> survivors(nn, 0);
      for (uintlen_t v = 0; v < nn; ++v)
        survivors[size_t(v)] = char(g_div.mod(rng(), 2, seed) != 0);
      const auto [remap, live] =
          opt_ns::calculate_dead_node_remap<pi_version_v>(survivors);
      std::vector<uintlen_t> wremap(nn, uintlen_t(-1));
      uintlen_t next{};
      for (uintlen_t v = 0; v < nn; ++v)
        if (survivors[size_t(v)])
          wremap[size_t(v)] = next++;
      if (remap != wremap || live != next)
        fail("s128y-remap", seed);
      // degenerate : the empty universe
      const auto [r0, l0] =
          opt_ns::calculate_dead_node_remap<pi_version_v>(std::vector<char>{});
      if (!r0.empty() || l0)
        fail("s128y-remap-empty", seed);
    }
    g_checks += 4;
  }

  // ( s128z ) structure.hpp : calculate_loop_form -- the ladder vs my own
  // spelling ( the census off the raw rows , the forms in order ) .
  {
    const uintlen_t sn = uintlen_t(2 + g_div.mod(rng(), 6, seed));
    const auto raw = draw_raw(sn, 3, 2);
    const auto forest = make_basic_forest<pi_version_v>(raw);
    const auto rows = forest.range();
    std::vector<uintlen_t> pos(sn, 0);
    {
      std::vector<uintlen_t> perm(sn, 0);
      for (uintlen_t i = 0; i < sn; ++i)
        perm[size_t(i)] = i;
      for (uintlen_t i = sn; i-- > 1;) {
        const uintlen_t j = uintlen_t(g_div.mod(rng(), uint64_t(i + 1), seed));
        std::swap(perm[size_t(i)], perm[size_t(j)]);
      }
      for (uintlen_t i = 0; i < sn; ++i)
        pos[size_t(perm[size_t(i)])] = i;
      if (sn > 2 && g_div.mod(rng(), 3, seed) == 0)
        pos[size_t(uintlen_t(g_div.mod(rng(), uint64_t(sn), seed)))] =
            uintlen_t(-1); // an unplaced member
    }
    std::vector<uintlen_t> loop_row{};
    {
      const uintlen_t extra = uintlen_t(g_div.mod(rng(), 5, seed));
      loop_row.push_back(uintlen_t(g_div.mod(rng(), sn, seed)));
      for (uintlen_t k = 0; k < extra; ++k)
        loop_row.push_back(uintlen_t(g_div.mod(rng(), sn + 2, seed)));
    }
    const auto got =
        opt_ns::calculate_loop_form<pi_version_v>(forest, loop_row, pos);
    // the mirror ladder
    const auto face_of = [&](const auto &row) noexcept {
      struct face_t {
        uintlen_t a0{uintlen_t(-1)}, a1{uintlen_t(-1)}, nv{};
      } fc{};
      for (const uintlen_t slot : row) {
        if (slot >= sn)
          continue; // junk is not an edge
        if (!fc.nv) {
          fc.a0 = slot;
          fc.nv = 1;
          continue;
        }
        if (slot == fc.a0)
          continue; // a parallel arc of the first arm
        fc.a1 = slot;
        fc.nv = 2;
        break;
      }
      return fc;
    };
    struct want_t {
      opt_ns::loop_form_e kind{opt_ns::loop_form_e::none_v};
      uintlen_t nback{}, latch{uintlen_t(-1)}, stay{uintlen_t(-1)},
          exit_arm{uintlen_t(-1)};
    } w{};
    const auto in_loop = [&](uintlen_t x) noexcept {
      for (const uintlen_t m : loop_row)
        if (m == x)
          return true;
      return false;
    };
    const auto pos_of = [&](uintlen_t x) noexcept {
      return x < pos.size() ? pos[size_t(x)] : uintlen_t(-1);
    };
    if (!loop_row.empty()) {
      const uintlen_t h = loop_row[0];
      if (h < sn) {
        for (const uintlen_t m : loop_row) {
          if (m == h || m >= sn)
            continue;
          for (const uintlen_t slot : rows[size_t(m)])
            if (slot < sn && slot == h) {
              w.nback++;
              w.latch = m;
              break;
            }
        }
        const auto face = face_of(rows[size_t(h)]);
        if (w.nback == 1 && face.nv == 2 &&
            (face.a0 == w.latch || face.a1 == w.latch)) {
          const uintlen_t other = face.a0 == w.latch ? face.a1 : face.a0;
          if (other != h && !in_loop(other)) {
            w.kind = opt_ns::loop_form_e::rotated_do_v;
            w.exit_arm = other;
          }
        }
        if (w.kind == opt_ns::loop_form_e::none_v && w.nback == 1 &&
            w.latch < sn) {
          const auto lf = face_of(rows[size_t(w.latch)]);
          if (lf.nv == 2 && (lf.a0 == h || lf.a1 == h)) {
            const uintlen_t other = lf.a0 == h ? lf.a1 : lf.a0;
            const uintlen_t lp = pos_of(w.latch);
            bool last = lp != uintlen_t(-1);
            for (const uintlen_t m : loop_row) {
              if (m == w.latch || m >= sn)
                continue;
              const uintlen_t p = pos_of(m);
              if (p == uintlen_t(-1) || p <= lp)
                continue;
              last = false;
              break;
            }
            if (last && other != h && !in_loop(other)) {
              w.kind = opt_ns::loop_form_e::bottom_tested_do_v;
              w.exit_arm = other;
            }
          }
        }
        if (w.kind == opt_ns::loop_form_e::none_v && face.nv == 2) {
          const bool in0 = in_loop(face.a0), in1 = in_loop(face.a1);
          if (in0 != in1) {
            const uintlen_t stay = in0 ? face.a0 : face.a1;
            const uintlen_t other = in0 ? face.a1 : face.a0;
            const uintlen_t sp = pos_of(stay);
            if (stay != h && other != h && !in_loop(other) &&
                sp != uintlen_t(-1)) {
              bool first = true;
              for (const uintlen_t m : loop_row) {
                if (m == h || m == stay || m >= sn)
                  continue;
                const uintlen_t p = pos_of(m);
                if (p == uintlen_t(-1) || sp <= p)
                  continue;
                first = false;
                break;
              }
              if (first) {
                w.kind = opt_ns::loop_form_e::guarded_v;
                w.stay = stay;
                w.exit_arm = other;
              }
            }
          }
        }
        if (w.kind == opt_ns::loop_form_e::none_v)
          w.kind = opt_ns::loop_form_e::catch_all_for_v;
      }
    }
    if (got.kind != w.kind || got.nback != w.nback || got.latch != w.latch ||
        got.stay != w.stay || got.exit_arm != w.exit_arm)
      fail("s128z-loop-form", seed);
    // degenerate : the empty row and the pinned shapes
    {
      const auto none_g = opt_ns::calculate_loop_form<pi_version_v>(
          forest, std::vector<uintlen_t>{}, pos);
      if (none_g.kind != opt_ns::loop_form_e::none_v)
        fail("s128z-empty-row", seed);
      struct pin_t {
        std::vector<std::vector<uintlen_t>> succs;
        std::vector<uintlen_t> row;
        opt_ns::loop_form_e want;
      };
      std::vector<pin_t> pins{};
      {
        pin_t p{};
        p.succs = {{1, 2}, {0}, {}};
        p.row = {0, 1};
        p.want = opt_ns::loop_form_e::rotated_do_v;
        pins.push_back(p);
        p.succs = {{1}, {2}, {0, 3}, {}};
        p.row = {0, 1, 2};
        p.want = opt_ns::loop_form_e::bottom_tested_do_v;
        pins.push_back(p);
        p.succs = {{1, 3}, {2}, {0}, {}};
        p.row = {0, 1, 2};
        p.want = opt_ns::loop_form_e::guarded_v;
        pins.push_back(p);
        p.succs = {{1, 2}, {0}, {0, 3}, {}};
        p.row = {0, 1, 2};
        p.want = opt_ns::loop_form_e::catch_all_for_v;
        pins.push_back(p);
        p.succs = {{0, 1}, {}, {}};
        p.row = {0};
        p.want = opt_ns::loop_form_e::catch_all_for_v;
        pins.push_back(p);
      }
      for (const pin_t &pin : pins) {
        const uintlen_t pn = uintlen_t(pin.succs.size());
        std::vector<uintlen_t> ppos(pn, 0);
        for (uintlen_t i = 0; i < pn; ++i)
          ppos[size_t(i)] = i;
        const auto pgot = opt_ns::calculate_loop_form<pi_version_v>(
            make_basic_forest<pi_version_v>(pin.succs), pin.row, ppos);
        if (pgot.kind != pin.want)
          fail("s128z-pin", seed);
        g_checks++;
      }
    }
    g_checks++;
  }

  // ( s128aa ) structure.hpp : calculate_if_form -- the diamond ladder
  // vs my own flood spelling ( the arm masks in the bargain ) .
  {
    const uintlen_t sn = uintlen_t(2 + g_div.mod(rng(), 6, seed));
    const auto raw = draw_raw(sn, 3, 2);
    const auto forest = make_basic_forest<pi_version_v>(raw);
    const auto rows = forest.range();
    std::vector<char> barrier(sn, 0);
    for (uintlen_t b = 0; b < sn; ++b)
      barrier[size_t(b)] = char(g_div.mod(rng(), 4, seed) == 0);
    const uintlen_t guard = uintlen_t(g_div.mod(rng(), sn + 1, seed));
    const uintlen_t join = g_div.mod(rng(), 5, seed) == 0
                               ? uintlen_t(-1)
                               : uintlen_t(g_div.mod(rng(), sn, seed));
    std::vector<char> arm0(sn, 0), arm1(sn, 0);
    const auto got = opt_ns::calculate_if_form<pi_version_v>(
        forest, guard, join, barrier, arm0, arm1);
    // the mirror
    const auto face_of = [&](const auto &row) noexcept {
      struct face_t {
        uintlen_t a0{uintlen_t(-1)}, a1{uintlen_t(-1)}, nv{};
      } fc{};
      for (const uintlen_t slot : row) {
        if (slot >= sn)
          continue;
        if (!fc.nv) {
          fc.a0 = slot;
          fc.nv = 1;
          continue;
        }
        if (slot == fc.a0)
          continue;
        fc.a1 = slot;
        fc.nv = 2;
        break;
      }
      return fc;
    };
    const auto in_bar = [&](uintlen_t x) noexcept {
      return x < barrier.size() && barrier[size_t(x)];
    };
    std::vector<char> w0(sn, 0), w1(sn, 0);
    uintlen_t n0{}, n1{};
    opt_ns::if_form_e wkind = opt_ns::if_form_e::none_v;
    bool wt0{}, wt1{}, ws0{}, ws1{};
    const auto flood = [&](std::vector<char> &arm, uintlen_t start) noexcept {
      if (start == join || start >= sn || in_bar(start))
        return uintlen_t(0);
      arm[size_t(start)] = 1;
      std::vector<uintlen_t> stk{start};
      while (!stk.empty()) {
        const uintlen_t x = stk.back();
        stk.pop_back();
        for (const uintlen_t slot : rows[size_t(x)]) {
          if (slot >= sn || slot == join || in_bar(slot) || arm[size_t(slot)])
            continue;
          arm[size_t(slot)] = 1;
          stk.push_back(slot);
        }
      }
      uintlen_t cnt{};
      for (uintlen_t b = 0; b < sn; ++b)
        cnt += uintlen_t(arm[size_t(b)] ? 1 : 0);
      return cnt;
    };
    const auto face = face_of(rows[size_t(guard < sn ? guard : 0)]);
    if (guard < sn) {
      if (face.nv == 2 && join < sn && join != guard) {
        n0 = flood(w0, face.a0);
        n1 = flood(w1, face.a1);
        bool wrap = w0[size_t(guard)] || w1[size_t(guard)];
        bool overlap = false;
        for (uintlen_t b = 0; b < sn; ++b)
          overlap |= (w0[size_t(b)] && w1[size_t(b)]);
        if (!wrap && !overlap && (n0 || n1)) {
          const auto terminal = [&](const std::vector<char> &arm) noexcept {
            for (uintlen_t x = 0; x < sn; ++x) {
              if (!arm[size_t(x)])
                continue;
              for (const uintlen_t slot : rows[size_t(x)])
                if (slot < sn && !arm[size_t(slot)])
                  return false;
            }
            return true;
          };
          const auto single = [&](const std::vector<char> &arm) noexcept {
            uintlen_t cnt{};
            uintlen_t at = uintlen_t(-1);
            for (uintlen_t x = 0; x < sn; ++x)
              if (arm[size_t(x)]) {
                cnt++;
                at = x;
              }
            if (cnt != 1)
              return false;
            for (const uintlen_t slot : rows[size_t(at)])
              if (slot < sn && slot != join)
                return false;
            return true;
          };
          wt0 = n0 ? terminal(w0) : false;
          wt1 = n1 ? terminal(w1) : false;
          ws0 = single(w0);
          ws1 = single(w1);
          if (wt0)
            wkind = opt_ns::if_form_e::terminal_then_v;
          else if (wt1)
            wkind = opt_ns::if_form_e::terminal_else_v;
          else if (n0 && n1)
            wkind = opt_ns::if_form_e::diamond_v;
          else
            wkind = n0 ? opt_ns::if_form_e::then_only_v
                       : opt_ns::if_form_e::else_only_v;
        }
      }
    }
    if (got.kind != wkind || got.n_arm0 != n0 || got.n_arm1 != n1 ||
        got.arm0_terminal != wt0 || got.arm1_terminal != wt1 ||
        got.arm0_single != ws0 || got.arm1_single != ws1 || got.join != join)
      fail("s128aa-if-form", seed);
    if (arm0 != w0 || arm1 != w1)
      fail("s128aa-arm-masks", seed);
    // degenerate : the junk guard answers none with zeroed masks
    {
      std::vector<char> a0(sn, 1), a1(sn, 1);
      const auto g2 = opt_ns::calculate_if_form<pi_version_v>(
          forest, sn + 5, join, barrier, a0, a1);
      if (g2.kind != opt_ns::if_form_e::none_v)
        fail("s128aa-junk-guard", seed);
      for (uintlen_t b = 0; b < sn; ++b)
        if (a0[size_t(b)] || a1[size_t(b)])
          fail("s128aa-zeroed-masks", seed);
    }
    g_checks += 2;
  }

  // ( s128ab ) structure.hpp : calculate_sese_structure +
  // sese_structure_t::post_dominates -- the five-step core vs the brute
  // dominator / post-dominator oracles ( the no-removal draw : the
  // cleaned graph IS the input ) + the internal contracts ( the
  // pinned shapes always answer no removal ) .
  {
    const uintlen_t sn = uintlen_t(2 + g_div.mod(rng(), 6, seed));
    const auto raw = draw_raw(sn, 3, 2);
    const auto clean = clean_of(raw);
    const auto raw_forest = make_basic_forest<pi_version_v>(raw);
    const auto sese =
        opt_ns::calculate_sese_structure<pi_version_v>(raw_forest, 0);
    // the structural contracts ( every draw )
    for (uintlen_t k = 0; k + 1 < sese.removed_edges.size(); ++k)
      if (sese.removed_edges[size_t(k)] >= sese.removed_edges[size_t(k + 1)])
        fail("s128ab-removed-sorted", seed);
    if (sese.removed_edges.size() != sese.removed_is_irreducible.size())
      fail("s128ab-reason-row", seed);
    for (const uintlen_t e : sese.removed_edges)
      if (e >= raw_forest.edge_count())
        fail("s128ab-removed-id", seed);
    for (uintlen_t b = 0; b < sn; ++b)
      if (b < sese.pdom.size() && sese.pdom[size_t(b)] != uintlen_t(-1) &&
          sese.pdom[size_t(b)] < sn &&
          !sese.post_dominates(sese.pdom[size_t(b)], b))
        fail("s128ab-ipdom", seed);
    for (uintlen_t i = 0; i < sese.regions.size(); ++i) {
      const auto &r = sese.regions[size_t(i)];
      const auto members = sese.region_members.range()[i];
      if (uintlen_t(std::ranges::size(members)) != r.n_members)
        fail("s128ab-member-count", seed);
      uintlen_t prev = 0;
      for (const uintlen_t m : members) {
        if (prev && m <= prev)
          fail("s128ab-members-sorted", seed);
        prev = m;
        if (!sese.dominates(r.entry, m) || !sese.post_dominates(r.exit, m))
          fail("s128ab-region-sese", seed);
      }
      if (r.parent != uintlen_t(-1) &&
          sese.regions[size_t(r.parent)].n_members <= r.n_members)
        fail("s128ab-parent-bigger", seed);
      if (i + 1 < sese.regions.size() &&
          sese.regions[size_t(i + 1)].n_members > r.n_members)
        fail("s128ab-stack-order", seed);
    }
    g_checks++;
    // the no-removal draw : the tables answer the input graph 's truth
    const auto no_removal_tables =
        [&](const std::vector<std::vector<uintlen_t>> &rows) {
          const auto s2 = opt_ns::calculate_sese_structure<pi_version_v>(
              make_basic_forest<pi_version_v>(rows), 0);
          return s2.removed_edges.empty();
        };
    std::vector<std::vector<uintlen_t>> shape_a{{1, 2}, {3}, {3}, {}};
    std::vector<std::vector<uintlen_t>> shape_b{{1}, {0, 2}, {}};
    const std::vector<std::vector<uintlen_t>> shapes[2]{shape_a, shape_b};
    for (const auto &shape : shapes) {
      if (!no_removal_tables(shape))
        fail("s128ab-pin-removal", seed);
      const auto s2 = opt_ns::calculate_sese_structure<pi_version_v>(
          make_basic_forest<pi_version_v>(shape), 0);
      const uintlen_t m = uintlen_t(shape.size());
      // the cleaned rows == the input rows
      for (uintlen_t b = 0; b < m; ++b) {
        const auto crow = s2.cleaned.range()[b];
        if (uintlen_t(std::ranges::size(crow)) !=
            uintlen_t(shape[size_t(b)].size()))
          fail("s128ab-cleaned-size", seed);
        uintlen_t i = 0;
        for (const uintlen_t t : crow)
          if (t != shape[size_t(b)][i++])
            fail("s128ab-cleaned-row", seed);
      }
      // my brute dominators / post-dominators
      const ref_dominators_t dom_ref(shape, std::vector<uintlen_t>{0});
      std::vector<std::vector<uintlen_t>> rev(m), preds_clean(m);
      std::vector<uintlen_t> exits{};
      for (uintlen_t u = 0; u < m; ++u) {
        if (shape[size_t(u)].empty())
          exits.push_back(u);
        for (const uintlen_t v : shape[size_t(u)]) {
          rev[size_t(v)].push_back(u);
          preds_clean[size_t(v)].push_back(u);
        }
      }
      const ref_dominators_t post_ref(rev, exits);
      for (uintlen_t a = 0; a < m; ++a)
        for (uintlen_t b = 0; b < m; ++b) {
          if (s2.dominates(a, b) != dom_ref.dominates(a, b))
            fail("s128ab-dominates", seed);
          if (s2.post_dominates(a, b) != post_ref.dominates(a, b))
            fail("s128ab-post-dominates", seed);
          g_checks++;
        }
      for (uintlen_t b = 0; b < m; ++b) {
        const uintlen_t pd = post_ref.idom[size_t(b)];
        const uintlen_t want = pd == uintlen_t(-1)
                                   ? uintlen_t(-1)
                                   : (pd == post_ref.root ? b : pd);
        if (s2.pdom[size_t(b)] != want)
          fail("s128ab-pdom", seed);
      }
    }
    // degenerate : the junk entry answers the empty core
    {
      const auto empty =
          opt_ns::calculate_sese_structure<pi_version_v>(raw_forest, sn + 3);
      if (!empty.removed_edges.empty() || !empty.regions.empty())
        fail("s128ab-junk-entry", seed);
      if (empty.post_dominates(0, 0))
        fail("s128ab-junk-pdom", seed);
    }
    g_checks += 2;
  }

  // ( s128ac ) structure.hpp : calculate_structure_plan -- the assembly
  // driver vs the standalone core ( determinism ) , the layout mirror ,
  // the form-table contracts and the irreducible mask mirror .
  {
    const uintlen_t sn = uintlen_t(2 + g_div.mod(rng(), 6, seed));
    const auto raw = draw_raw(sn, 3, 2);
    const auto raw_forest = make_basic_forest<pi_version_v>(raw);
    std::vector<uintlen_t> layout{};
    {
      std::vector<uintlen_t> perm(sn, 0);
      for (uintlen_t i = 0; i < sn; ++i)
        perm[size_t(i)] = i;
      for (uintlen_t i = sn; i-- > 1;) {
        const uintlen_t j = uintlen_t(g_div.mod(rng(), uint64_t(i + 1), seed));
        std::swap(perm[size_t(i)], perm[size_t(j)]);
      }
      for (uintlen_t i = 0; i < sn; ++i)
        layout.push_back(perm[size_t(i)]);
      if (sn && g_div.mod(rng(), 3, seed) == 0) { // junk + duplicates
        layout.push_back(sn + 2);
        if (!layout.empty())
          layout.push_back(layout[0]);
      }
    }
    const auto plan =
        opt_ns::calculate_structure_plan<pi_version_v>(raw_forest, 0, layout);
    // the determinism : the plan 's own core equals the standalone call
    const auto sese2 =
        opt_ns::calculate_sese_structure<pi_version_v>(raw_forest, 0);
    if (plan.sese.removed_edges != sese2.removed_edges ||
        plan.sese.pdom != sese2.pdom)
      fail("s128ac-determinism", seed);
    // the layout mirror ( first occurrence wins , junk skipped )
    std::vector<uintlen_t> wpos(sn, uintlen_t(-1));
    {
      uintlen_t at = 0;
      for (const uintlen_t slot : layout) {
        if (slot >= sn || wpos[size_t(slot)] != uintlen_t(-1))
          continue;
        wpos[size_t(slot)] = at++;
      }
    }
    if (plan.layout_pos != wpos)
      fail("s128ac-layout-pos", seed);
    // the form-table contracts
    for (uintlen_t b = 0; b < sn; ++b) {
      const bool header = plan.is_header(b);
      if ((plan.loop_form_of[size_t(b)].kind != opt_ns::loop_form_e::none_v) !=
          header)
        fail("s128ac-loop-form-mask", seed);
      if (plan.if_form_of[size_t(b)].kind != opt_ns::if_form_e::none_v) {
        // a two-arm guard only , the join echoes the pdom row
        uintlen_t a0 = uintlen_t(-1), nv{};
        for (const uintlen_t slot : raw[size_t(b)]) {
          if (slot >= sn)
            continue;
          if (!nv) {
            a0 = slot;
            nv = 1;
            continue;
          }
          if (slot != a0)
            nv = 2;
        }
        if (nv != 2 ||
            plan.if_form_of[size_t(b)].join != plan.sese.pdom[size_t(b)])
          fail("s128ac-if-contract", seed);
      }
    }
    // the irreducible mask mirror : the step-1 endpoints
    std::vector<char> want_irr(sn, 0);
    {
      const auto &rm = plan.sese.removed_edges;
      const auto &why = plan.sese.removed_is_irreducible;
      const auto eids = raw_forest.edge_range();
      for (uintlen_t b = 0; b < sn; ++b)
        for (const auto eid : eids[size_t(b)]) {
          const auto it = std::lower_bound(rm.begin(), rm.end(), eid.index);
          if (it == rm.end() || *it != eid.index)
            continue;
          if (!why[size_t(it - rm.begin())])
            continue; // a step-4 cross edge , not the irreducible face
          want_irr[size_t(b)] = 1;
          if (eid.to < sn)
            want_irr[size_t(eid.to)] = 1;
        }
    }
    if (plan.irreducible != want_irr)
      fail("s128ac-irreducible", seed);
    // degenerate : the empty board
    {
      const auto p0 = opt_ns::calculate_structure_plan<pi_version_v>(
          make_basic_forest<pi_version_v>(
              std::vector<std::vector<uintlen_t>>{}),
          0, std::vector<uintlen_t>{});
      if (!p0.layout_pos.empty() || !p0.loop_form_of.empty() ||
          !p0.if_form_of.empty() || !p0.irreducible.empty() ||
          !p0.sese.regions.empty())
        fail("s128ac-empty-board", seed);
    }
    g_checks += 5;
  }
}

} // namespace fuzz_ns
} // namespace graph_fuzz_detail_ns
} // namespace mjz::graph_ns::test_ns

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : a TU per fuzz
// file , every main = int run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv)
// with _ being / . the cmake wrapper ( the generated tus/<slug>.cpp )
// calls this face ; the driver rides fuzz_seat_main.hpp . the
// monolith graph_fuzz.hpp keeps the byte-identical campaign .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int run_test_graph_fuzz_opt_s128_opt_bits_b(int argc, char **argv) {
  namespace fn = graph_fuzz_detail_ns::fuzz_ns;
  return graph_fuzz_detail_ns::run_fuzz_seat_main(
      argc, argv, "s128_opt_bits_b",
      [](fn::fuzz_state_t &st) { fn::s128_opt_bits_b(st); });
}
} // namespace mjz::graph_ns::test_ns

#endif
