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
// the s68 round : the fourth port batch 's lib-side campaign -- the
// fix driver ( fix.hpp ) , the hoist plan + rounds ( hoist.hpp ) ,
// the apply spine ( apply.hpp ) and the ipa census ( ipa.hpp ) , plus
// the FIRST lib-side rounds for the ssa-destruction callback faces (
// resolve_parallel_copies , calculate_edge_splits ) -- the
// destruct.hpp callbacks the pass drives but the fuzzer never
// pinned . the stream stays appended-only ( the s01 - s67 draws
// unchanged ) .
#ifndef MJZ_SRC_GRAPH_TEST_graph_fuzz_opt_kernels_4_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_fuzz_opt_kernels_4_FILE_

#include "../fuzz_common.hpp"
#include "../fuzz_graph_gen.hpp"

#include "../fuzz_seat_main.hpp"
namespace mjz::graph_ns::test_ns {
namespace graph_fuzz_detail_ns {
namespace fuzz_ns {

// fix.hpp : the bounded-round fixpoint driver . reference : a plain
// loop that counts the same discipline ( the definition , a
// different engine ) + the quiet-first-round edge + the cap edge .
static void s68a_fix(const fuzz_state_t &st) {
  std::printf("  [s68a]\n");
  std::mt19937_64 rng(st.seed * 31 + 71);
  const uintlen_t trials = 1 + uintlen_t(g_div.mod(rng(), 8, st.seed));
  for (uintlen_t t = 0; t < trials; ++t) {
    const uintlen_t noisy = uintlen_t(g_div.mod(rng(), 5, st.seed));
    const uintlen_t cap = 1 + uintlen_t(g_div.mod(rng(), 12, st.seed));
    uintlen_t calls = 0;
    const auto R = mjz::graph_ns::opt_ns::run_fixpoint<pi_version_v>(
        [&](uintlen_t) noexcept {
          ++calls;
          return uintlen_t(calls) <= noisy; // quiet after `noisy`
        },
        cap);
    // the reference : rounds = min(noisy, cap) counted ; sweeps =
    // min(noisy + 1, cap) ran ( the quiet round runs , uncounted ) ,
    // changed = noisy >= 1 && cap >= 1 ( a quiet first round is zero
    // rounds and no change -- the discipline the fold states )
    const uintlen_t want_rounds = std::min(noisy, cap);
    const uintlen_t want_sweeps = std::min(noisy + 1, cap);
    if (R.rounds != want_rounds)
      fail("s68a-fix-rounds", st.seed);
    if (R.sweeps != want_sweeps)
      fail("s68a-fix-sweeps", st.seed);
    if (R.changed_any != (want_rounds != 0))
      fail("s68a-fix-changed", st.seed);
    if (calls != want_sweeps)
      fail("s68a-fix-calls", st.seed);
    g_checks++;
  }
  // the rebuild face : rebuild called before every step ( the k+1
  // visibility discipline ) , the counts must match sweeps
  {
    const uintlen_t cap = 1 + uintlen_t(g_div.mod(rng(), 6, st.seed));
    uintlen_t rebuilds = 0, steps = 0;
    const auto R = mjz::graph_ns::opt_ns::run_fixpoint_rebuild<pi_version_v>(
        [&](uintlen_t) noexcept { ++rebuilds; },
        [&](uintlen_t) noexcept {
          ++steps;
          return steps == 1; // one noisy round , then quiet
        },
        cap);
    if (rebuilds != R.sweeps || steps != R.sweeps)
      fail("s68a-fix-rebuild-order", st.seed);
    g_checks++;
  }
}

// hoist.hpp : the hoist plan + rounds . reference : the inv_ns
// first-site kernel called until empty ( the pass's own discipline ,
// the incremental fixpoint ) -- the plan's batch must equal the
// incremental site set ( invariant monotonicity ) .
static void s68b_hoist(const fuzz_state_t &st) {
  std::printf("  [s68b]\n");
  std::mt19937_64 rng(st.seed * 31 + 72);
  // 2..8 : the header formula rides [1, nb-1] -- the single-block
  // shape has no loop to build ( in_loop[0] is forced 0 ) , and nb==1
  // would push the header write past the row ( the 1-byte OOB the
  // ASAN round caught , seed 3 )
  const uintlen_t nb = 2 + uintlen_t(g_div.mod(rng(), 7, st.seed));
  const uintlen_t nv = 1 + uintlen_t(g_div.mod(rng(), 10, st.seed));
  // the loop : a random member row + header
  const uintlen_t header = 1 + uintlen_t(g_div.mod(rng(), nb - 1, st.seed));
  std::vector<char> in_loop(nb, 0);
  in_loop[0] = 0;
  in_loop[header] = 1;
  std::vector<uintlen_t> loop_row{};
  for (uintlen_t b = header + 1; b < nb; ++b)
    if (g_div.mod(rng(), 2, st.seed)) {
      in_loop[b] = 1;
      loop_row.push_back(b);
    }
  // the dominance intervals : root 0 dominates all ( a tree by
  // construction : dom spans ordered by block index )
  std::vector<uintlen_t> dom_b(nb, 0), dom_e(nb, 0);
  {
    uintlen_t ctr = 1;
    for (uintlen_t b = 0; b < nb; ++b) {
      dom_b[b] = ctr;
      dom_e[b] = ctr + nb;
      ctr += 0; // the flat discipline : every block spans all
    }
  }
  // preheader : block 0 ( dominates everything under the flat
  // discipline ) , unique outside pred by construction
  const uintlen_t pre = 0;
  // the def tables : every var gets a def block ( or none ) , some
  // const ( inside and outside the loop both -- the dup discipline )
  std::vector<uintlen_t> defb(nv, mjz::graph_ns::opt_ns::none_v);
  std::vector<char> const_mask(nv, 0);
  for (uintlen_t v = 0; v < nv; ++v) {
    if (g_div.mod(rng(), 3, st.seed) == 0)
      continue; // param : no def
    defb[v] = uintlen_t(g_div.mod(rng(), nb, st.seed));
    const_mask[v] = char(g_div.mod(rng(), 3, st.seed) == 0);
  }
  // the sites : a pool with per-block rows , operands from the vars
  const uintlen_t n_sites = 1 + uintlen_t(g_div.mod(rng(), 20, st.seed));
  std::vector<std::vector<uintlen_t>> sites_of_block(nb);
  std::vector<std::vector<uintlen_t>> args_of_site(n_sites);
  std::vector<char> eligible(n_sites, 0);
  {
    uintlen_t s = 0;
    for (uintlen_t b = 0; b < nb && s < n_sites; ++b) {
      const uintlen_t cnt = uintlen_t(g_div.mod(rng(), 6, st.seed));
      for (uintlen_t k = 0; k < cnt && s < n_sites; ++k, ++s) {
        sites_of_block[b].push_back(s);
        const uintlen_t arity = uintlen_t(g_div.mod(rng(), 4, st.seed));
        for (uintlen_t a = 0; a < arity; ++a)
          args_of_site[s].push_back(
              uintlen_t(g_div.mod(rng(), nv + 2, st.seed))); // junk too
        eligible[s] = char(g_div.mod(rng(), 3, st.seed) != 0);
      }
    }
    for (; s < n_sites; ++s)
      eligible[s] = char(g_div.mod(rng(), 3, st.seed) != 0);
  }
  // the CSR canon : the block->sites / site->args relations pack once
  // into the lib 's own row shape ( the count-prefix-fill face )
  const auto sites_f = make_basic_forest<pi_version_v>(sites_of_block);
  const auto args_f = make_basic_forest<pi_version_v>(args_of_site);
  const auto plan = mjz::graph_ns::opt_ns::calculate_hoist_plan<pi_version_v>(
      loop_row, header, pre, in_loop, defb, const_mask, dom_b, dom_e, sites_f,
      args_f, eligible);
  // the reference : inv_ns first-site called until it returns none ,
  // with the def tables updated by REMOVING the hoisted site 's defs
  // ( a hoist removes a def from the loop -- the pass's own rescan )
  {
    std::vector<char> elig2 = eligible;
    std::vector<uintlen_t> defb2 = defb;
    std::vector<uintlen_t> found{};
    for (;;) {
      const auto pick =
          mjz::graph_ns::opt_ns::calculate_first_invariant_site<pi_version_v>(
              loop_row, header, pre, in_loop, defb2, const_mask, dom_b, dom_e,
              sites_f, args_f, elig2);
      if (pick.first == mjz::graph_ns::opt_ns::none_v)
        break;
      found.push_back(pick.second);
      elig2[pick.second] = 0; // the site is gone ( hoisted )
      // an operand def inside the loop that ONLY fed this site leaves
      // -- the reference re-checks through its own rescan ; the def
      // table stays ( the simple reference : conservative )
    }
    // the plan's site set must EQUAL the incremental set ( the
    // invariant monotonicity theorem : one round's batch = the
    // incremental closure over the same tables )
    std::vector<uintlen_t> plan_ids{};
    for (const auto &ps : plan.sites)
      plan_ids.push_back(ps.second);
    std::sort(found.begin(), found.end());
    std::sort(plan_ids.begin(), plan_ids.end());
    if (found != plan_ids)
      fail("s68b-hoist-plan-vs-incremental", st.seed);
    g_checks++;
  }
  // the dup discipline : every planned dup is a const operand
  // defined INSIDE the loop ( the dup rows are the CSR rows of the
  // planned sites -- one nodes_index + one edges array )
  const auto dup_rows = plan.dup_args.range();
  for (uintlen_t i = 0; i < plan.sites.size(); ++i) {
    const uintlen_t s = plan.sites[i].second;
    for (const auto &v : dup_rows[i]) {
      if (v == mjz::graph_ns::opt_ns::none_v || v >= nv || !const_mask[v] ||
          !in_loop[defb[v]])
        fail("s68b-hoist-dup-not-inloop-const", st.seed);
    }
    for (const auto &a : args_of_site[s]) {
      const uintlen_t v = uintlen_t(a);
      if (v < nv && const_mask[v] && in_loop[defb[v]]) {
        // every in-loop const operand must be in the dup row
        bool seen = false;
        for (const auto &d : dup_rows[i])
          if (d == v)
            seen = true;
        if (!seen)
          fail("s68b-hoist-dup-missing", st.seed);
      }
    }
    g_checks++;
  }
  // the rounds driver : the tables rebuild flips a def out of the
  // loop ( the client's own update ) -- the rounds must converge
  {
    std::vector<uintlen_t> defb2 = defb;
    std::vector<char> cm2 = const_mask;
    std::vector<char> elig2 = eligible;
    const auto hr = mjz::graph_ns::opt_ns::run_hoist_rounds<pi_version_v>(
        loop_row, header, pre, in_loop, [&]() { return std::pair{defb2, cm2}; },
        [&](const mjz::graph_ns::opt_ns::hoist_plan_t &Pp) {
          // the apply : every planned site's defs leave the loop ( a
          // hoist moves the def to the preheader -- OUTSIDE ) , and
          // every DUP const moves too ( the plan duplicates the
          // in-loop const into the preheader -- the hoisted site
          // reads the copy , and the loop 's own read keeps the
          // original ; moving the def to the preheader models the
          // copy 's visibility for the NEXT round 's invariance )
          for (const auto &ps : Pp.sites) {
            const uintlen_t s = ps.second;
            for (const auto &a : args_f.range()[s]) {
              const uintlen_t v = uintlen_t(a);
              if (v < nv && in_loop[defb2[v]])
                defb2[v] = pre; // moved to the preheader
            }
            if (s < elig2.size())
              elig2[s] = 0; // the site left the loop
          }
          const auto dup_rows2 = Pp.dup_args.range();
          for (uintlen_t di = 0; di < Pp.sites.size(); ++di)
            for (const auto &v : dup_rows2[di])
              if (v < nv)
                defb2[v] = pre; // the preheader copy is the reader 's def
        },
        10, dom_b, dom_e, sites_f, args_f, elig2);
    // converged : rounds <= 10 ; a second call with the converged
    // tables must be quiet ( zero rounds -- the fixpoint held )
    const auto hr2 = mjz::graph_ns::opt_ns::run_hoist_rounds<pi_version_v>(
        loop_row, header, pre, in_loop, [&]() { return std::pair{defb2, cm2}; },
        [&](const mjz::graph_ns::opt_ns::hoist_plan_t &) {}, 10, dom_b, dom_e,
        sites_f, args_f, elig2);
    if (hr2.rounds != 0)
      fail("s68b-hoist-not-converged", st.seed);
    if (hr.rounds > 10)
      fail("s68b-hoist-cap", st.seed);
    g_checks++;
  }
}

// apply.hpp : the clone map + rekeys + reflow . reference : the
// bijection discipline ( injective , disjoint , every mapped block
// fresh ) , the rekeys exactly the boundary edges , the tail span .
static void s68c_apply(const fuzz_state_t &st) {
  std::printf("  [s68c]\n");
  std::mt19937_64 rng(st.seed * 31 + 73);
  const uintlen_t nb = 1 + uintlen_t(g_div.mod(rng(), 9, st.seed));
  // the rows : junk + self-loops tolerated
  std::vector<std::vector<uintlen_t>> succs(nb);
  for (uintlen_t b = 0; b < nb; ++b) {
    const uintlen_t deg = uintlen_t(g_div.mod(rng(), 4, st.seed));
    for (uintlen_t k = 0; k < deg; ++k)
      succs[b].push_back(uintlen_t(g_div.mod(rng(), nb + 2, st.seed)));
    if (g_div.mod(rng(), 5, st.seed) == 0)
      succs[b].push_back(b);
  }
  // the clone map : a random subset clones ( base + position )
  std::vector<char> in_mask(nb, 0);
  for (uintlen_t b = 0; b < nb; ++b)
    in_mask[b] = char(g_div.mod(rng(), 3, st.seed) == 0);
  std::vector<uintlen_t> clone_of(nb, mjz::graph_ns::opt_ns::none_v);
  {
    uintlen_t pos = 0;
    for (uintlen_t b = 0; b < nb; ++b)
      if (in_mask[b])
        clone_of[b] = nb + pos++;
  }
  // the site rows : random non-decreasing spans
  std::vector<uintlen_t> rowb(nb, 0), rowe(nb, 0);
  {
    uintlen_t cur = 0;
    for (uintlen_t b = 0; b < nb; ++b) {
      const uintlen_t len = uintlen_t(g_div.mod(rng(), 6, st.seed));
      rowb[b] = cur;
      cur += len;
      rowe[b] = cur;
    }
  }
  const uintlen_t extra = uintlen_t(g_div.mod(rng(), 8, st.seed));
  const auto P = mjz::graph_ns::opt_ns::calculate_apply_plan<pi_version_v>(
      in_mask, clone_of, nb, succs, rowb, rowe, extra);
  // the bijection : injective , disjoint from the live ids
  {
    std::vector<uintlen_t> seen{};
    uintlen_t mapped = 0;
    for (uintlen_t b = 0; b < nb; ++b) {
      const uintlen_t c = P.clone_of[b];
      if (!in_mask[b]) {
        if (c != mjz::graph_ns::opt_ns::none_v)
          fail("s68c-clone-outside", st.seed);
        continue;
      }
      ++mapped;
      if (c < nb)
        fail("s68c-clone-live", st.seed);
      if (std::find(seen.begin(), seen.end(), c) != seen.end())
        fail("s68c-clone-twice", st.seed);
      seen.push_back(c);
    }
    if (P.fresh_count != mapped)
      fail("s68c-fresh-count", st.seed);
    g_checks++;
  }
  // the rekeys : EXACTLY the edges into the cloned region
  {
    std::vector<std::array<uintlen_t, 3>> want{};
    for (uintlen_t b = 0; b < nb; ++b)
      for (uintlen_t slot = 0; slot < succs[b].size(); ++slot) {
        const uintlen_t t = succs[b][slot];
        if (t < nb && clone_of[t] != mjz::graph_ns::opt_ns::none_v)
          want.push_back({b, slot, clone_of[t]});
      }
    if (P.rekeys != want)
      fail("s68c-rekeys", st.seed);
    g_checks++;
  }
  // the reflow : the live rows keep their coordinates ( the append
  // discipline : nothing inserts before them ) , the tail carries
  // the extra
  for (uintlen_t b = 0; b < nb; ++b)
    if (P.row_of[b].first != rowb[b] || P.row_of[b].second != rowe[b])
      fail("s68c-row-of", st.seed);
  uintlen_t maxend = 0;
  for (uintlen_t b = 0; b < nb; ++b)
    maxend = std::max(maxend, rowe[b]);
  if (P.tail != maxend + extra)
    fail("s68c-tail", st.seed);
  g_checks++;
  // the row shifts : the identity below the edit , the delta above
  {
    std::vector<std::pair<uintlen_t, uintlen_t>> rows{};
    for (uintlen_t b = 0; b < nb; ++b)
      rows.push_back({rowb[b], rowe[b]});
    const uintlen_t at = uintlen_t(g_div.mod(rng(), maxend + 1, st.seed));
    const uintlen_t removed = uintlen_t(g_div.mod(rng(), 4, st.seed));
    const uintlen_t added = removed + uintlen_t(g_div.mod(rng(), 5, st.seed));
    const auto shifted =
        mjz::graph_ns::opt_ns::calculate_row_shifts(rows, at, removed, added);
    for (uintlen_t i = 0; i < rows.size(); ++i) {
      const uintlen_t delta = added - removed;
      if (rows[i].first < at) {
        if (shifted[i].first != rows[i].first ||
            shifted[i].second != rows[i].second)
          fail("s68c-shift-below", st.seed);
      } else {
        if (shifted[i].first != rows[i].first + delta ||
            shifted[i].second != rows[i].second + delta)
          fail("s68c-shift-above", st.seed);
      }
    }
    g_checks++;
  }
}

// ipa.hpp : the census . reference : the plain grouping ( the
// definition ) + the deterministic order discipline .
static void s68d_census(const fuzz_state_t &st) {
  std::printf("  [s68d]\n");
  std::mt19937_64 rng(st.seed * 31 + 74);
  const uintlen_t n_callers = 1 + uintlen_t(g_div.mod(rng(), 5, st.seed));
  const uintlen_t n_callees = 1 + uintlen_t(g_div.mod(rng(), 5, st.seed));
  // the site rows : (caller, site, callee) , junk callees too
  std::vector<std::array<uintlen_t, 3>> rows{};
  uintlen_t site_ctr = 0;
  for (uintlen_t f = 0; f < n_callers; ++f) {
    const uintlen_t cnt = uintlen_t(g_div.mod(rng(), 5, st.seed));
    for (uintlen_t k = 0; k < cnt; ++k) {
      rows.push_back(std::array<uintlen_t, 3>{
          f, site_ctr++, uintlen_t(g_div.mod(rng(), n_callees + 2, st.seed))});
    }
  }
  const auto C =
      mjz::graph_ns::opt_ns::calculate_call_site_census<pi_version_v>(
          rows, n_callees);
  // the reference : the same sweep , grouped by callee
  {
    std::vector<std::vector<uintlen_t>> ref_sites(n_callees,
                                                  std::vector<uintlen_t>{});
    for (uintlen_t i = 0; i < rows.size(); ++i)
      if (rows[i][2] < n_callees)
        ref_sites[rows[i][2]].push_back(i);
    if (C.sites.size() != rows.size())
      fail("s68d-census-size", st.seed);
    auto census_rows = C.sites_of.range();
    for (uintlen_t g = 0; g < n_callees; ++g) {
      std::vector<uintlen_t> got_sites(census_rows[g].begin(),
                                       census_rows[g].end());
      if (got_sites != ref_sites[g])
        fail("s68d-census-grouping", st.seed);
    }
    // the callers : distinct , ascending ( the census order itself )
    auto caller_rows = C.callers_of.range();
    for (uintlen_t g = 0; g < n_callees; ++g) {
      std::vector<uintlen_t> want{};
      for (const auto &i : ref_sites[g]) {
        const uintlen_t caller = rows[i][0];
        if (want.empty() || want.back() != caller)
          want.push_back(caller);
      }
      std::vector<uintlen_t> got_callers(caller_rows[g].begin(),
                                         caller_rows[g].end());
      if (got_callers != want)
        fail("s68d-census-callers", st.seed);
    }
    // the site list preserves the row order
    for (uintlen_t i = 0; i < rows.size(); ++i)
      if (C.sites[i][0] != rows[i][0] || C.sites[i][1] != rows[i][1] ||
          C.sites[i][2] != rows[i][2])
        fail("s68d-census-order", st.seed);
    g_checks++;
  }
}

// the ssa-destruction callback faces , pinned for the first time :
// resolve_parallel_copies ( the lost-copy/swap-cycle resolver ) and
// calculate_edge_splits ( the critical-edge plan ) . references :
// the plain definitions -- a sequential replay that saves sources
// BEFORE emitting ( the naive-clobber contrast ) , and the
// two-succ-into-phi rule .
static void s68e_destruct_faces(const fuzz_state_t &st) {
  std::printf("  [s68e]\n");
  std::printf("  [s68e]\n");
  std::mt19937_64 rng(st.seed * 31 + 75);
  // ---- resolve_parallel_copies --------------------------------------
  {
    const uintlen_t n_pairs = uintlen_t(g_div.mod(rng(), 24, st.seed));
    std::vector<std::pair<uintlen_t, uintlen_t>> pcs{};
    // the pair generator : DSTS ARE UNIQUE ( the SSA contract --
    // the resolver's own debug assert : " assignments to an SSA var
    // must not exceed 1 " ; a duplicate dst is a malformed input the
    // resolver's spec refuses ) ; sources are free ( any id , none ,
    // self -- the undef face rides the none location )
    {
      std::vector<char> taken(16, 0);
      uintlen_t free_dsts = 12;
      for (uintlen_t i = 0; i < n_pairs; ++i) {
        uintlen_t d = uintlen_t(g_div.mod(rng(), 12, st.seed));
        uintlen_t tries = 0;
        while (d < taken.size() && taken[d] && tries < 12) {
          d = (d + 1) % 12; // the next free dst ( a bijection )
          ++tries;
        }
        if (d >= taken.size() || taken[d] || free_dsts == 0)
          break; // all 12 dst slots used : SSA-saturated , stop
        taken[d] = 1;
        --free_dsts;
        uintlen_t s = uintlen_t(g_div.mod(rng(), 13, st.seed));
        if (g_div.mod(rng(), 8, st.seed) == 0)
          s = mjz::graph_ns::opt_ns::none_v; // an undef arg
        if (g_div.mod(rng(), 6, st.seed) == 0)
          s = d; // a self copy
        pcs.push_back({d, s});
      }
    }
    const uintlen_t undef_loc = uintlen_t(-1);
    // the emission : a plain move log ( dst , src , is_zero )
    std::vector<std::array<uintlen_t, 3>> emitted{};
    uintlen_t temps = 0;
    std::vector<uintlen_t> temp_cycle_first{};
    std::vector<uintlen_t> elision_slots{};
    const auto n_out = ::mjz::graph_ns::resolve_parallel_copies<pi_version_v>(
        uintlen_t(pcs.size()), // the SURVIVING pairs ( saturation may
                               // stop the generator early : pcs is the
                               // truth , n_pairs is only the budget )
        [&](uintlen_t i) noexcept { return pcs[i].first; },
        [&](uintlen_t i) noexcept {
          return pcs[i].second == mjz::graph_ns::opt_ns::none_v ? undef_loc
                                                                : pcs[i].second;
        },
        [&](auto &&cycle_locations) noexcept {
          ++temps;
          temp_cycle_first.push_back(
              *cycle_locations.begin()); // the first location
          return 1000 + temps;           // the fresh temp ids
        },
        [&](edge_id_t<pi_version_v> arc, uintlen_t) noexcept {
          const uintlen_t dst = arc.to;
          const uintlen_t src = arc.from;
          const uintlen_t pair = arc.index;
          if (pair == uintlen_t(-1)) { // the cycle-break save
            emitted.push_back({dst, src, 0});
            return;
          }
          if (src == undef_loc) { // the undef materializes 0
            emitted.push_back({dst, 0, 1});
            return;
          }
          emitted.push_back({dst, src, 0});
        },
        [&](auto &&cycle_locations) noexcept {
          // the -1 tell : derive the elision slot ( the escape pair 's
          // dst -- reads the head , writes outside the cycle )
          std::vector<uintlen_t> members{};
          for (uintlen_t v : cycle_locations)
            members.push_back(v);
          for (const auto &pc : pcs) {
            if (pc.second == mjz::graph_ns::opt_ns::none_v ||
                pc.second != members[size_t(0)])
              continue;
            bool dst_member = false;
            for (uintlen_t m : members)
              dst_member = dst_member || pc.first == m;
            if (!dst_member)
              elision_slots.push_back(pc.first);
          }
        });
    // the reference : the machine replay . every slot starts
    // holding its own id ( slot i == i -- the identity mapping the
    // emitted moves write over ) , the emitted log replays in order
    // ( a temp write dst >= 1000 lands in the temp table , a read
    // src >= 1000 carries the SAVED value -- the cycle-break
    // save/read discipline ) . after the replay every dst slot of a
    // defined-source pair must hold its ORIGINAL source ( the
    // parallel semantics ) , the undef pairs' dsts are the client's
    // own zeros ( skipped -- the resolver hands them over as the
    // undef location , the pass materializes them ) .
    {
      std::vector<uintlen_t> slot(2048, undef_loc);
      for (uintlen_t i = 0; i < 2048; ++i)
        if (i < 1024)
          slot[i] = i; // slot i holds i ( the identity start )
      const auto is_elision_slot = [&](uintlen_t loc) noexcept {
        for (uintlen_t el : elision_slots)
          if (el == loc)
            return true;
        return false;
      };
      for (const auto &e : emitted) {
        const uintlen_t dst = e[0], src = e[1];
        if (src == undef_loc)
          continue; // the undef pair : the client's own zero
        if (e[2]) {
          slot[dst] = 0; // the zero row : the literal ( not a read )
          continue;
        }
        if (src >= 1000 || is_elision_slot(src))
          slot[dst] = slot[src]; // a saved-value read : the temp or the
                                 // elision slot ( the escape pair 's dst )
        else
          slot[dst] = src; // a plain move : the literal source id
      }
      // the parallel semantics : dst <- its ORIGINAL source ( self
      // copies included -- slot d == d holds from the identity )
      for (const auto &p : pcs) {
        if (p.second == mjz::graph_ns::opt_ns::none_v)
          continue; // the undef pair : the client's zero , not ours
        const uintlen_t d = p.first;
        if (slot[d] != p.second)
          fail("s68e-resolve-value", st.seed);
      }
      // the temps : the save-before-read discipline ( a saved
      // source FANS OUT -- one write , any number of reads -- so the
      // invariant is ORDER : every temp read is preceded by its
      // write , never the reverse ; a read-before-write would be the
      // lost-copy bug the resolver exists to kill )
      {
        std::vector<char> written(2048, 0);
        for (const auto &e : emitted) {
          const uintlen_t dst = e[0], src = e[1];
          if (dst >= 1000 && dst < written.size())
            written[dst] = 1; // the save
          if (src >= 1000) {
            if (src >= written.size() || !written[src])
              fail("s68e-resolve-temp-liveness", st.seed);
          }
        }
      }
      g_checks++;
    }
    (void)n_out;
  }
  // ---- calculate_edge_splits -----------------------------------------
  {
    const uintlen_t nb = 1 + uintlen_t(g_div.mod(rng(), 9, st.seed));
    // the rows : slot discipline respected ( slot 1 implies slot 0 )
    std::vector<std::vector<uintlen_t>> rows(nb);
    for (uintlen_t b = 0; b < nb; ++b) {
      const uintlen_t kind = uintlen_t(g_div.mod(rng(), 4, st.seed));
      if (kind == 0)
        continue; // a dead block : no succs
      rows[b].push_back(uintlen_t(g_div.mod(rng(), nb + 1, st.seed)));
      if (kind >= 2)
        rows[b].push_back(
            uintlen_t(g_div.mod(rng(), nb + 1, st.seed))); // junk too
    }
    std::vector<char> has_phi(nb, 0);
    for (uintlen_t b = 0; b < nb; ++b)
      has_phi[b] = char(g_div.mod(rng(), 2, st.seed));
    const auto forest = ::mjz::graph_ns::make_basic_forest<pi_version_v>(rows);
    // the recorded streams : the split face ( with fresh ids ) and
    // the plain face ( the pass's own two streams )
    std::vector<std::array<uintlen_t, 4>> splits{};
    std::vector<std::array<uintlen_t, 3>> plains{};
    const auto n_new = ::mjz::graph_ns::calculate_edge_splits<pi_version_v>(
        forest, has_phi,
        [&](::mjz::graph_ns::edge_id_t<pi_version_v> edge_id,
            uintlen_t fresh) noexcept {
          splits.push_back({edge_id.from, edge_id.to, edge_id.index, fresh});
        },
        [&](::mjz::graph_ns::edge_id_t<pi_version_v> edge_id) noexcept {
          plains.push_back({edge_id.from, edge_id.to, edge_id.index});
        });
    // the reference : the two-succ-into-phi rule by the definition
    {
      uintlen_t fresh_ctr = nb;
      std::vector<std::array<uintlen_t, 4>> want_splits{};
      std::vector<std::array<uintlen_t, 3>> want_plains{};
      // the edge ids are GLOBAL row-major ( the forest's own
      // numbering : block b 's slot s is edge sum ( rows [0..b) ) + s )
      std::vector<uintlen_t> row_start(nb + 1, 0);
      for (uintlen_t b = 0; b < nb; ++b)
        row_start[b + 1] = row_start[b] + uintlen_t(rows[b].size());
      for (uintlen_t b = 0; b < nb; ++b) {
        // the multi-valid rule by the definition : two DISTINCT
        // non-none targets ( junk >= nb is a VALID target -- the
        // none-hole rule only skips the none id ; equal arms are NOT
        // multi ) -- has_many_valid_indices itself
        const bool multi = [&]() noexcept {
          uintlen_t prev = uintlen_t(-1);
          for (uintlen_t i : rows[b]) {
            if (i == uintlen_t(-1))
              continue;
            const uintlen_t j = std::exchange(prev, i);
            if (j == uintlen_t(-1))
              continue;
            if (i == j)
              continue;
            return true;
          }
          return false;
        }();
        for (uintlen_t slot = 0; slot < rows[b].size(); ++slot) {
          const uintlen_t t = rows[b][slot];
          const uintlen_t ei = row_start[b] + slot; // the global id
          const bool needs = multi && t < nb && has_phi[t];
          if (needs)
            want_splits.push_back({b, t, ei, fresh_ctr++});
          else
            want_plains.push_back({b, t, ei});
        }
      }
      if (splits != want_splits || plains != want_plains)
        fail("s68e-splits-stream", st.seed);
      if (n_new != fresh_ctr)
        fail("s68e-splits-count", st.seed);
      g_checks++;
    }
  }
}

// the round driver
static void s68_opt_kernels_4(fuzz_state_t &st) {
  s68a_fix(st);
  s68b_hoist(st);
  s68c_apply(st);
  s68d_census(st);
  s68e_destruct_faces(st);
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
inline int run_test_graph_fuzz_opt_s68_opt_kernels_4(int argc, char **argv) {
  namespace fn = graph_fuzz_detail_ns::fuzz_ns;
  return graph_fuzz_detail_ns::run_fuzz_seat_main(
      argc, argv, "s68_opt_kernels_4",
      [](fn::fuzz_state_t &st) { fn::s68_opt_kernels_4(st); });
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_GRAPH_TEST_graph_fuzz_opt_kernels_4_FILE_
