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

// s127_opt_bits_a.hpp -- the opt small-kernel leftovers round ( the
// leftover detail kernels of the opt/ headers the earlier seats never
// pinned : bits , census , constraints , dependence , divcert , edge ,
// fix , hoist , ipa , lcm , liveness , cse , layoutb , ai -- one or two
// functions per header ) . every worklist function is CALLED DIRECTLY ,
// each against its own plain-c++ mirror : the bits engines vs my
// full-sweep fixpoints , the census tables vs the naive rebuild , the
// region mask + the header order vs their own definitions , the
// constraint solver vs my dense bellman-ford ( the witness 's closed
// walk + negativity ) , the gcd test vs my own arithmetic , the
// distribution segments vs the per-cut span scan , the divcert
// certificate vs my __int128 restatement + the brute dividend window ,
// the edge queries vs the by-definition copies , the fix drivers vs
// counted loops , the hoist plan + rounds vs my ancestry-based walk ,
// the ipa fixpoint vs my round robin , the census vs my grouping , the
// dataflow engine + lcm vs my staged full sweeps , liveness +
// interference vs ascending sweeps + the set-pair twin , the cse memo
// vs my depth-ordered mirror , the frequencies vs my jacobi , the ai
// driver vs its own fixpoint identities + concrete containment .
// degenerate boards ride every arm : the zero board , the single
// element , the empty row , the junk ids .
//
// *** THE WIDENING BUG THE CAMPAIGN REPORTED -- FIXED THE 46TH (
// the author 's 816664d " fix thoese fuzz fails i fiund in win11 " ,
// the fix shape this banner itself spelled ) : opt/ai.hpp solve_forward 's
// widen step was NOT STICKY -- it replaced entry[b] with the freshly
// recomputed st whenever st differed from the stored value , having
// bumped only the sides that moved BEYOND the stored bounds to
// INT64_MIN / INT64_MAX -- a later round whose recomputed hull fell
// back INSIDE the widened bounds then REPLACED the widened state with
// the finite one ( the interval SHRANK below the widened bound ) , the
// classic widening monotonicity violated . on any cycle of length >= 2
// ( the gauss-seidel sweep reads the previous round 's exits for the
// still-unprocessed blocks ) the cycle blocks OSCILLATED between the
// widened +-INF bounds and the finite values round after round , the
// diff flag never cleared , the driver burned plain_cap + widen_cap
// rounds and answered converged = false -- on perfectly ordinary
// boards . self loops alone converged ( their own exit feeds the very
// next hull ) , so the seat 's always-added preds[1].push_back(1)
// never showed it ; the random pred rows built the longer cycles that
// did . THE FIX ( ai.hpp , the sticky hull ) : W(old, st) =
// [st.lo < old.lo ? INT64_MIN : old.lo , st.hi > old.hi ? INT64_MAX :
// old.hi ] -- a growing side jumps to the infimum , an inside-or-
// shrinking side KEEPS the stored side ( each side moves at most once
// , oscillation impossible , convergence structural ) . the two
// checks below -- "ai-converged" + "ai-converged-narrow" -- now PASS
// on every draw ( the pre-fix seed-2 window fired them 1+1 over 100
// iters , the fixed window 0 ) . the fixpoint-identity + containment
// checks ride the converged gate ( the contract 's own split : the
// give-up tables are " sound TOP " fallback state , not a fixpoint )
// -- every converged draw checks all identities ( widened solutions
// included -- at true convergence the recomputed hull reproduces the
// stored widened bounds ) .
#ifndef MJZ_SRC_GRAPH_TEST_graph_fuzz_opt_s127_opt_bits_a_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_fuzz_opt_s127_opt_bits_a_FILE_

#include "../../../opt/ai.hpp"
#include "../../../opt/bits.hpp"
#include "../../../opt/census.hpp"
#include "../../../opt/constraints.hpp"
#include "../../../opt/cse.hpp"
#include "../../../opt/dependence.hpp"
#include "../../../opt/divcert.hpp"
#include "../../../opt/edge.hpp"
#include "../../../opt/fix.hpp"
#include "../../../opt/hoist.hpp"
#include "../../../opt/ipa.hpp"
#include "../../../opt/layoutb.hpp"
#include "../../../opt/lcm.hpp"
#include "../../../opt/liveness.hpp"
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
using namespace mjz::graph_ns::opt_ns;

static void s127_opt_bits_a(fuzz_state_t &st) {
  MJZ_MAYBE_UNUSED auto &rng = st.rng;
  MJZ_MAYBE_UNUSED const uint64_t seed = st.seed;
  MJZ_MAYBE_UNUSED auto &c = st.c;
  MJZ_MAYBE_UNUSED auto &f = st.c.func;
  MJZ_MAYBE_UNUSED const uintlen_t n = st.n;
  MJZ_MAYBE_UNUSED auto &ref = st.ref;
  std::printf("  [s127]\n");

  // ( s127a ) run_known_bits_analysis -- the use-list engine vs my own
  // full-sweep fixpoint ( the same client callbacks , the least
  // fixpoint both must land on ) , the phi meets + the const / add
  // transfers riding the harness program
  {
    using kb64_t = basic_known_bits_t<pi_version_v, 64>;
    using m64_t = uintN_t<pi_version_v, 64>;
    const uintlen_t total = f.source_count + f.phi_count();
    const auto phi_rows = f.phis_f.index_range();
    const auto pred_arcs = f.preds_f.edge_range();
    auto read_src = [&](uintlen_t b, uintlen_t e) noexcept {
      return f.read_reach_of(b, e);
    };
    auto write_src = [&](uintlen_t b, uintlen_t e) noexcept {
      const pi_event_t &ev = f.events[b][e];
      return ev.writes ? uintlen_t(ev.source) : uintlen_t(-1);
    };
    auto phi_src = [&](uintlen_t phi, edge_id_t<pi_version_v> arc) noexcept {
      return f.phi_operand_of(phi, arc.index);
    };
    auto interpret = [&](uintlen_t b, uintlen_t e,
                         kb64_t kb) noexcept -> kb64_t {
      const pi_event_t &ev = f.events[b][e];
      if (ev.op == op_const_v)
        return {m64_t(~ev.k), m64_t(ev.k)};
      if (ev.op == op_copy_v)
        return kb;
      if (ev.op == op_add_v) {
        const uint64_t unknown = ~(kb.zero.nth_word(0) | kb.one.nth_word(0));
        if (!unknown) {
          const uint64_t v = kb.one.nth_word(0) + ev.k;
          return {m64_t(~v), m64_t(v)};
        }
        const uint64_t mask =
            (uint64_t(1) << uint64_t(std::countr_zero(unknown))) - 1;
        const uint64_t low =
            ((kb.one.nth_word(0) & mask) + (ev.k & mask)) & mask;
        return {m64_t(~low & mask), m64_t(low)};
      }
      return {};
    };
    std::vector<kb64_t> lib_known(total, kb64_t{});
    run_known_bits_analysis<pi_version_v>(
        f.preds_f, f.phis_f, f.events, f.source_count, read_src, write_src,
        phi_src, interpret, [&](uintlen_t s, kb64_t kb) noexcept {
          if (s < total)
            lib_known[s] = kb;
        });
    // my mirror : plain full sweeps , blocks / events / phis ascending
    std::vector<kb64_t> val(total, kb64_t{});
    auto grew = [&](kb64_t &to, const kb64_t &next) noexcept {
      const kb64_t merged{to.zero | next.zero, to.one | next.one};
      const bool changed = !(merged.zero == to.zero && merged.one == to.one);
      to = merged;
      return changed;
    };
    for (bool moving = true; moving;) {
      moving = false;
      for (uintlen_t b = 0; b < n; ++b) {
        const uintlen_t ev_count = uintlen_t(f.events[b].size());
        for (uintlen_t e = 0; e < ev_count; ++e) {
          const uintlen_t read = read_src(b, e);
          const kb64_t rb = (read == uintlen_t(-1)) ? kb64_t{} : val[read];
          const uintlen_t written = write_src(b, e);
          if (written == uintlen_t(-1) || written >= total)
            continue;
          if (grew(val[written], interpret(b, e, rb)))
            moving = true;
        }
        for (const uintlen_t phi : phi_rows[b]) {
          kb64_t meet{~m64_t(), ~m64_t()};
          for (const edge_id_t<pi_version_v> arc : pred_arcs[b]) {
            const uintlen_t op = phi_src(phi, arc);
            if (op == uintlen_t(-1)) {
              meet = kb64_t{};
              break;
            }
            if (op >= total)
              continue;
            meet.zero &= val[op].zero;
            meet.one &= val[op].one;
          }
          if (grew(val[f.source_count + phi], meet))
            moving = true;
        }
      }
    }
    for (uintlen_t s = 0; s < total; ++s) {
      if (!(lib_known[s].zero == val[s].zero && lib_known[s].one == val[s].one))
        fail("known-bits-engine", seed);
      // the zero / one knowledge is always disjoint
      if ((lib_known[s].zero.nth_word(0) & lib_known[s].one.nth_word(0)))
        fail("known-bits-conflict", seed);
      g_checks++;
    }
    // the zero-board face : no source report ever fires
    {
      uintlen_t fired = 0;
      const traversal_result_t<pi_version_v> z{};
      const std::vector<std::vector<pi_event_t>> ev0{};
      run_known_bits_analysis<pi_version_v>(
          z, z, ev0, 0,
          [](uintlen_t, uintlen_t) noexcept { return uintlen_t(-1); },
          [](uintlen_t, uintlen_t) noexcept { return uintlen_t(-1); },
          [](uintlen_t, edge_id_t<pi_version_v>) noexcept {
            return uintlen_t(-1);
          },
          [](uintlen_t, uintlen_t, kb64_t) noexcept -> kb64_t {
            return kb64_t{};
          },
          [&](uintlen_t, kb64_t) noexcept { ++fired; });
      if (fired)
        fail("known-bits-zero-board", seed);
      g_checks++;
    }
    // the single-const face : one source , the const 's own bits
    {
      const std::vector<std::vector<uintlen_t>> rows1{std::vector<uintlen_t>{}};
      const auto preds1 = make_basic_forest<pi_version_v>(rows1);
      const auto phis1 = make_basic_forest<pi_version_v>(rows1);
      std::vector<std::vector<pi_event_t>> ev1{
          std::vector<pi_event_t>{pi_event_t{}}};
      ev1[0][0].source = 0;
      ev1[0][0].writes = true;
      ev1[0][0].op = op_const_v;
      ev1[0][0].k = 7;
      kb64_t got{};
      run_known_bits_analysis<pi_version_v>(
          preds1, phis1, ev1, 1,
          [](uintlen_t, uintlen_t) noexcept { return uintlen_t(-1); },
          [](uintlen_t, uintlen_t) noexcept { return uintlen_t(0); },
          [](uintlen_t, edge_id_t<pi_version_v>) noexcept {
            return uintlen_t(-1);
          },
          [&](uintlen_t, uintlen_t, kb64_t) noexcept -> kb64_t {
            return kb64_t{m64_t(~ev1[0][0].k), m64_t(ev1[0][0].k)};
          },
          [&](uintlen_t, kb64_t kb) noexcept { got = kb; });
      if (got.zero.nth_word(0) != ~uint64_t(7) || got.one.nth_word(0) != 7)
        fail("known-bits-single-const", seed);
      g_checks++;
    }
  }

  // ( s127b ) run_demanded_bits_analysis -- the backward twin : the
  // engine vs my own descending full sweeps over the same callbacks ,
  // the observable events ' whole-word root demand + the phi scatter
  {
    using m64_t = uintN_t<pi_version_v, 64>;
    const uintlen_t total = f.source_count + f.phi_count();
    const auto phi_rows = f.phis_f.index_range();
    const auto pred_arcs = f.preds_f.edge_range();
    auto read_src = [&](uintlen_t b, uintlen_t e) noexcept {
      return f.read_reach_of(b, e);
    };
    auto write_src = [&](uintlen_t b, uintlen_t e) noexcept {
      const pi_event_t &ev = f.events[b][e];
      return ev.writes ? uintlen_t(ev.source) : uintlen_t(-1);
    };
    auto phi_src = [&](uintlen_t phi, edge_id_t<pi_version_v> arc) noexcept {
      return f.phi_operand_of(phi, arc.index);
    };
    auto demand_fn = [&](uintlen_t b, uintlen_t e, m64_t dr) noexcept -> m64_t {
      const pi_event_t &ev = f.events[b][e];
      if (!ev.writes)
        return m64_t(~uint64_t(0)); // the observable root : the whole word
      if (ev.op == op_copy_v)
        return dr;
      if (ev.op == op_add_v)
        return m64_t(dr.nth_word(0) | ev.k); // the or-transfer : monotone
      return m64_t{};
    };
    std::vector<m64_t> lib_dem(total, m64_t{});
    run_demanded_bits_analysis<pi_version_v>(
        f.preds_f, f.phis_f, f.events, f.source_count, read_src, write_src,
        phi_src, demand_fn, [&](uintlen_t s, m64_t dm) noexcept {
          if (s < total)
            lib_dem[s] = dm;
        });
    // my mirror : descending sweeps , the phis then the events backward
    std::vector<uint64_t> dem(total, 0);
    for (bool moving = true; moving;) {
      moving = false;
      for (uintlen_t b = n; b-- > 0;) {
        for (const uintlen_t phi : phi_rows[b])
          for (const edge_id_t<pi_version_v> arc : pred_arcs[b]) {
            const uintlen_t op = phi_src(phi, arc);
            if (op == uintlen_t(-1) || op >= total)
              continue;
            if ((dem[op] | dem[f.source_count + phi]) != dem[op]) {
              dem[op] |= dem[f.source_count + phi];
              moving = true;
            }
          }
        const uintlen_t ev_count = uintlen_t(f.events[b].size());
        for (uintlen_t e = ev_count; e-- > 0;) {
          const uintlen_t read = read_src(b, e);
          if (read == uintlen_t(-1))
            continue;
          const uintlen_t written = write_src(b, e);
          const uint64_t rd0 = (written == uintlen_t(-1) || written >= total)
                                   ? uint64_t(0)
                                   : dem[written];
          const uint64_t rd = demand_fn(b, e, m64_t(rd0)).nth_word(0);
          if (read >= total)
            continue;
          if ((dem[read] | rd) != dem[read]) {
            dem[read] |= rd;
            moving = true;
          }
        }
      }
    }
    for (uintlen_t s = 0; s < total; ++s) {
      if (lib_dem[s].nth_word(0) != dem[s])
        fail("demanded-bits-engine", seed);
      g_checks++;
    }
    // the zero-board face
    {
      uintlen_t fired = 0;
      const traversal_result_t<pi_version_v> z{};
      const std::vector<std::vector<pi_event_t>> ev0{};
      run_demanded_bits_analysis<pi_version_v>(
          z, z, ev0, 0,
          [](uintlen_t, uintlen_t) noexcept { return uintlen_t(-1); },
          [](uintlen_t, uintlen_t) noexcept { return uintlen_t(-1); },
          [](uintlen_t, edge_id_t<pi_version_v>) noexcept {
            return uintlen_t(-1);
          },
          [](uintlen_t, uintlen_t, m64_t) noexcept -> m64_t { return m64_t{}; },
          [&](uintlen_t, m64_t) noexcept { ++fired; });
      if (fired)
        fail("demanded-bits-zero-board", seed);
      g_checks++;
    }
    // the single-print face : the read 's root demand is the whole word
    {
      const std::vector<std::vector<uintlen_t>> rows1{std::vector<uintlen_t>{}};
      const auto preds1 = make_basic_forest<pi_version_v>(rows1);
      const auto phis1 = make_basic_forest<pi_version_v>(rows1);
      std::vector<std::vector<pi_event_t>> ev1{
          std::vector<pi_event_t>{pi_event_t{}}};
      ev1[0][0].source = 0;
      ev1[0][0].reads = true;
      ev1[0][0].op = op_print_v;
      m64_t got{};
      run_demanded_bits_analysis<pi_version_v>(
          preds1, phis1, ev1, 1,
          [](uintlen_t, uintlen_t) noexcept { return uintlen_t(0); },
          [](uintlen_t, uintlen_t) noexcept { return uintlen_t(-1); },
          [](uintlen_t, edge_id_t<pi_version_v>) noexcept {
            return uintlen_t(-1);
          },
          [](uintlen_t, uintlen_t, m64_t) noexcept -> m64_t {
            return m64_t(~uint64_t(0));
          },
          [&](uintlen_t, m64_t dm) noexcept { got = dm; });
      if (got.nth_word(0) != ~uint64_t(0))
        fail("demanded-bits-root", seed);
      g_checks++;
    }
  }

  // ( s127c ) calculate_census_tables -- the one-pass last-def-wins
  // census vs my naive front-to-back rebuild ( a different engine over
  // the same stream ) , the none_v gaps + the const discipline
  {
    const uintlen_t trials = 1 + uintlen_t(g_div.mod(rng(), 4, seed));
    for (uintlen_t t = 0; t < trials; ++t) {
      const uintlen_t nb = 1 + uintlen_t(g_div.mod(rng(), 6, seed));
      std::vector<std::pair<uintlen_t, uintlen_t>> block_sites(nb);
      uintlen_t at = 0;
      for (uintlen_t b = 0; b < nb; ++b) {
        const uintlen_t len = uintlen_t(g_div.mod(rng(), 5, seed));
        block_sites[b] = {at, at + len};
        at += len;
      }
      const uintlen_t ns = at;
      const uintlen_t nv = uintlen_t(g_div.mod(rng(), 8, seed)); // 0 rides in
      std::vector<uintlen_t> def_of_site(ns, none_v);
      std::vector<char> const_of_site(ns, 0);
      std::vector<uintlen_t> value_of_site(ns, 0);
      for (uintlen_t i = 0; i < ns; ++i)
        if (g_div.mod(rng(), 3, seed) == 0) {
          def_of_site[i] = uintlen_t(g_div.mod(rng(), uint64_t(nv), seed));
          const_of_site[i] = (g_div.mod(rng(), 4, seed) == 0) ? 1 : 0;
          value_of_site[i] = uintlen_t(g_div.mod(rng(), 99, seed));
        }
      const census_t C = calculate_census_tables<pi_version_v>(
          block_sites, def_of_site, const_of_site, value_of_site, nv);
      std::vector<uintlen_t> r_def_site(nv, none_v), r_def_block(nv, none_v);
      std::vector<char> r_const(nv, 0);
      std::vector<uintlen_t> r_val(nv, 0);
      for (uintlen_t b = 0; b < nb; ++b)
        for (uintlen_t i = block_sites[b].first; i < block_sites[b].second; ++i)
          if (def_of_site[i] < nv) {
            r_def_site[def_of_site[i]] = i;
            r_def_block[def_of_site[i]] = b;
            r_const[def_of_site[i]] = const_of_site[i];
            r_val[def_of_site[i]] = value_of_site[i];
          }
      if (C.def_site != r_def_site || C.def_block != r_def_block ||
          C.const_mask != r_const || C.const_value != r_val)
        fail("census-tables", seed);
      g_checks++;
    }
  }

  // ( s127d ) calculate_defs_in_region_mask -- the mask vs the direct
  // loop over the census ( the definition restated ) , the none_v holes
  // + the short region row
  {
    const uintlen_t trials = 1 + uintlen_t(g_div.mod(rng(), 4, seed));
    for (uintlen_t t = 0; t < trials; ++t) {
      const uintlen_t nb = 1 + uintlen_t(g_div.mod(rng(), 6, seed));
      const uintlen_t nv = 1 + uintlen_t(g_div.mod(rng(), 8, seed));
      census_t C{};
      C.def_block.assign(nv, none_v);
      for (uintlen_t v = 0; v < nv; ++v)
        if (g_div.mod(rng(), 3, seed) != 0)
          C.def_block[v] = uintlen_t(g_div.mod(rng(), uint64_t(nb), seed));
      const uintlen_t region_len =
          uintlen_t(g_div.mod(rng(), uint64_t(nb) + 1, seed)); // 0 rides in
      std::vector<char> in_region(region_len, 0);
      for (uintlen_t b = 0; b < region_len; ++b)
        in_region[b] = char(g_div.mod(rng(), 2, seed) == 0);
      const auto out =
          calculate_defs_in_region_mask<pi_version_v>(C, in_region);
      std::vector<char> want(nv, 0);
      for (uintlen_t v = 0; v < nv; ++v)
        want[v] = (C.def_block[v] != none_v && C.def_block[v] < region_len &&
                   in_region[C.def_block[v]])
                      ? char(1)
                      : char(0);
      if (out != want)
        fail("defs-in-region", seed);
      g_checks++;
    }
  }

  // ( s127e ) calculate_innermost_first_headers -- the innermost-first
  // order vs the spec sort ( deepest first , ids ascend within a
  // depth ) , the short nest row + the no-header face
  {
    const uintlen_t trials = 1 + uintlen_t(g_div.mod(rng(), 4, seed));
    for (uintlen_t t = 0; t < trials; ++t) {
      const uintlen_t hcount = uintlen_t(g_div.mod(rng(), 9, seed)); // 0 in
      const uintlen_t nest_len =
          uintlen_t(g_div.mod(rng(), uint64_t(hcount) + 1, seed)); // short
      std::vector<uintlen_t> inner(hcount), nest(nest_len);
      for (uintlen_t h = 0; h < hcount; ++h) {
        const bool header = h == 0 || g_div.mod(rng(), 3, seed) == 0;
        inner[h] =
            header ? h : uintlen_t(g_div.mod(rng(), uint64_t(h ? h : 1), seed));
      }
      for (uintlen_t h = 0; h < nest_len; ++h)
        nest[h] = uintlen_t(g_div.mod(rng(), 4, seed));
      const auto out =
          calculate_innermost_first_headers<pi_version_v>(inner, nest);
      std::vector<uintlen_t> want{};
      for (uintlen_t h = 0; h < hcount; ++h)
        if (inner[h] == h)
          want.push_back(h);
      const auto depth_of = [&](uintlen_t h) noexcept -> uintlen_t {
        return h < nest_len ? nest[h] : uintlen_t(0);
      };
      std::stable_sort(want.begin(), want.end(),
                       [&](uintlen_t a, uintlen_t b) noexcept {
                         return depth_of(a) > depth_of(b);
                       });
      if (out != want)
        fail("innermost-first", seed);
      g_checks++;
    }
    // the no-header face : inner[0] != 0 , nothing is a header
    {
      const std::vector<uintlen_t> inner2{1, 2, 3};
      const std::vector<uintlen_t> nest2{1, 2, 3};
      if (!calculate_innermost_first_headers<pi_version_v>(inner2, nest2)
               .empty())
        fail("innermost-no-headers", seed);
      g_checks++;
    }
  }

  // ( s127f ) constraint_inf -- the inf sentinel of the signed dist
  // types vs the plain numeric_limits restatement
  {
    if (constraint_inf<pi_version_v, int64_t>() !=
            int64_t(std::numeric_limits<int64_t>::max() / 4) ||
        constraint_inf<pi_version_v, int32_t>() != int32_t(0x1FFFFFFF) ||
        constraint_inf<pi_version_v, int16_t>() != int16_t(0x1FFF) ||
        constraint_inf<pi_version_v, int8_t>() != int8_t(0x1F))
      fail("constraint-inf", seed);
    g_checks++;
  }

  // ( s127g ) calculate_difference_constraint_bounds -- the two-phase
  // solver vs my dense bellman-ford ( the same greatest solution , a
  // different engine ) , the witness 's closed-walk + negativity
  // contract , the degenerate boards
  {
    fuzz_graph_t g = make_fuzz_graph(rng, seed, 2, 8, 3);
    std::vector<int64_t> w(g.succs_f.edge_count());
    for (uintlen_t e = 0; e < g.succs_f.edge_count(); ++e)
      w[e] = int64_t(g_div.mod(rng(), 17, seed)) - 8;
    auto [bounds, witness] =
        calculate_difference_constraint_bounds<pi_version_v, int64_t>(
            g.succs_f, [&](uintlen_t e) noexcept { return w[e]; });
    // my mirror : n+1 dense rounds -- a change in the last round is the
    // negative cycle , else the fixpoint is the greatest solution
    std::vector<int64_t> dist(g.n, 0);
    bool infeasible = false;
    for (uintlen_t round = 0; round <= g.n; ++round) {
      bool changed = false;
      for (uintlen_t u = 0; u < g.n; ++u)
        for (uintlen_t e = uintlen_t(g.succs_f.basic_index_range()[u].i);
             e < uintlen_t(g.succs_f.basic_index_range()[u].i) +
                     g.succs_f.index_range()[u].size();
             ++e) {
          const uintlen_t v = uintlen_t(g.succs_f.edges[e]);
          if (dist[u] + w[e] < dist[v]) {
            dist[v] = dist[u] + w[e];
            changed = true;
          }
        }
      if (round == g.n)
        infeasible = changed;
    }
    if (infeasible != !witness.empty())
      fail("constraints-feasibility", seed);
    if (!infeasible) {
      if (bounds != dist)
        fail("constraints-greatest-solution", seed);
      for (uintlen_t b = 0; b < g.n; ++b)
        if (bounds[b] > 0)
          fail("bounds-positive", seed);
    } else {
      // the witness : a real closed walk , its best-edge sum negative
      int64_t sum = 0;
      for (size_t i = 0; i < witness.size(); ++i) {
        const uintlen_t from = witness[i];
        const uintlen_t to = witness[(i + 1) % witness.size()];
        int64_t best = INT64_MAX;
        for (uintlen_t e = uintlen_t(g.succs_f.basic_index_range()[from].i);
             e < uintlen_t(g.succs_f.basic_index_range()[from].i) +
                     g.succs_f.index_range()[from].size();
             ++e)
          if (uintlen_t(g.succs_f.edges[e]) == to)
            best = std::min(best, w[e]);
        if (best == INT64_MAX) {
          fail("witness-not-an-edge", seed);
          break;
        }
        sum += best;
      }
      if (sum >= 0)
        fail("witness-not-negative", seed);
    }
    g_checks++;
    // the degenerate boards : the empty forest , the single self loop ,
    // the all-zero weights
    {
      const auto z_cb = [](uintlen_t) noexcept { return int64_t(0); };
      const auto b0 =
          calculate_difference_constraint_bounds<pi_version_v, int64_t>(
              traversal_result_t<pi_version_v>{}, z_cb);
      if (!b0.first.empty() || !b0.second.empty())
        fail("constraints-empty-board", seed);
      const std::vector<std::vector<uintlen_t>> rows1{
          std::vector<uintlen_t>{0}};
      const auto one = make_basic_forest<pi_version_v>(rows1);
      std::vector<int64_t> w1(one.edge_count());
      for (auto &x : w1)
        x = int64_t(g_div.mod(rng(), 17, seed)) - 8;
      auto [b1, wtn1] =
          calculate_difference_constraint_bounds<pi_version_v, int64_t>(
              one, [&](uintlen_t e) noexcept { return w1[e]; });
      if (wtn1.empty()) {
        if (b1.size() != 1 || b1[0] != 0)
          fail("constraints-self-loop-clean", seed);
      } else {
        if (wtn1.size() != 1 || w1[0] >= 0 || b1.size() != 1)
          fail("constraints-self-loop-witness", seed);
      }
      const std::vector<std::vector<uintlen_t>> rows2{std::vector<uintlen_t>{1},
                                                      std::vector<uintlen_t>{}};
      const auto two = make_basic_forest<pi_version_v>(rows2);
      std::vector<uintlen_t> wj{};
      const auto b2 =
          calculate_difference_constraint_bounds_checked<pi_version_v, int64_t>(
              two, z_cb, &wj);
      if (b2.size() != 2 || b2[0] || b2[1] || !wj.empty())
        fail("constraints-zero-weights", seed);
      g_checks++;
    }
  }

  // ( s127h ) calculate_difference_constraint_bounds_checked -- the
  // wrapper face : the same bounds + the same witness out of the
  // pointer , the nullptr default the plain face
  {
    fuzz_graph_t g = make_fuzz_graph(rng, seed, 2, 7, 3);
    std::vector<int64_t> wv(g.succs_f.edge_count());
    for (uintlen_t e = 0; e < g.succs_f.edge_count(); ++e)
      wv[e] = int64_t(g_div.mod(rng(), 13, seed)) - 6;
    auto wcb = [&](uintlen_t e) noexcept { return wv[e]; };
    std::vector<uintlen_t> w2{};
    const auto b2 =
        calculate_difference_constraint_bounds_checked<pi_version_v, int64_t>(
            g.succs_f, wcb, &w2);
    const auto b3 =
        calculate_difference_constraint_bounds_checked<pi_version_v, int64_t>(
            g.succs_f, wcb);
    auto [b4, w4] =
        calculate_difference_constraint_bounds<pi_version_v, int64_t>(g.succs_f,
                                                                      wcb);
    if (b2 != b4 || w2 != w4 || b3 != b4)
      fail("constraints-checked-face", seed);
    g_checks++;
  }

  // ( s127i ) gcd_dependence_impossible -- the classic exact test vs
  // my own gcd arithmetic , the box search nailing the depth-1 answers
  {
    for (uintlen_t round = 0; round < 12; ++round) {
      const uintlen_t depth = uintlen_t(1 + g_div.mod(rng(), 2, seed));
      int64_t my_gcd = 0;
      const int64_t ca = int64_t(g_div.mod(rng(), 80, seed)) - 40;
      const int64_t cb = int64_t(g_div.mod(rng(), 80, seed)) - 40;
      std::vector<int64_t> a(depth), b(depth);
      for (uintlen_t d = 0; d < depth; ++d) {
        a[d] = int64_t(g_div.mod(rng(), 9, seed));
        b[d] = int64_t(g_div.mod(rng(), 9, seed));
        my_gcd = std::gcd(my_gcd, a[d] - b[d]);
      }
      const int64_t delta = cb - ca;
      const bool want = (!my_gcd && delta) || (my_gcd && (delta % my_gcd) != 0);
      const bool have = gcd_dependence_impossible<pi_version_v>(a, b, delta);
      if (want != have)
        fail("gcd-dependence", seed);
      if (have && depth == 1) {
        // the impossible answer must have no solution in the box
        for (int64_t i0 = -96; i0 <= 96; ++i0)
          if ((a[0] - b[0]) * i0 == delta)
            fail("gcd-dependence-box", seed);
      }
      g_checks++;
    }
    // the equal-coefficient face : gcd 0 -- impossible only off a
    // nonzero delta
    {
      const std::vector<int64_t> ea{3, 5}, eb{3, 5};
      if (gcd_dependence_impossible<pi_version_v>(ea, eb, 0))
        fail("gcd-equal-zero-delta", seed);
      if (!gcd_dependence_impossible<pi_version_v>(ea, eb, 7))
        fail("gcd-equal-nonzero-delta", seed);
      g_checks += 2;
    }
  }

  // ( s127j ) calculate_dependence_distribution -- the minimal
  // distribution vs my per-cut span scan ( the definition : a new
  // segment exactly where no backward edge spans the cut )
  {
    for (uintlen_t round = 0; round < 4; ++round) {
      const uintlen_t stmt_count =
          uintlen_t(g_div.mod(rng(), 8, seed)); // 0 rides in
      std::vector<std::vector<uintlen_t>> rows(stmt_count);
      for (uintlen_t s = 0; s < stmt_count; ++s)
        for (uintlen_t t = 0; t < stmt_count; ++t)
          if (t != s && g_div.mod(rng(), 100, seed) < 25)
            rows[s].push_back(t);
      const auto depf = make_basic_forest<pi_version_v>(rows);
      const auto seg = calculate_dependence_distribution<pi_version_v>(depf);
      std::vector<uintlen_t> want(stmt_count, 0);
      for (uintlen_t s = 1; s < stmt_count; ++s) {
        bool forbidden = false;
        for (uintlen_t stmt = 0; stmt < stmt_count && !forbidden; ++stmt)
          for (const uintlen_t dep : rows[stmt])
            if (dep > stmt && stmt < s && s <= dep)
              forbidden = true;
        want[s] = want[s - 1] + (forbidden ? 0 : 1);
      }
      if (seg != want)
        fail("dependence-distribution", seed);
      // the segment discipline : contiguous , 0 based , ascending
      for (uintlen_t s = 1; s < stmt_count; ++s)
        if (seg[s] < seg[s - 1] || seg[s] > seg[s - 1] + 1)
          fail("dependence-segment-order", seed);
      g_checks++;
    }
  }

  // ( s127k ) check_exactness -- the certificate vs my own restatement
  // ( the granlund-montgomery inequality over plain __int128 ) and the
  // brute identity floor ( n * m / 2^s ) == n / D over the audited
  // dividend window ( the boundary multiples +-1 included )
  {
    const uintlen_t trials = 1 + uintlen_t(g_div.mod(rng(), 8, seed));
    for (uintlen_t t = 0; t < trials; ++t) {
      const uint64_t D = 2 + g_div.mod(rng(), 61, seed);           // 2..62
      const uint32_t s = uint32_t(64 + g_div.mod(rng(), 8, seed)); // 64..71
      using u128 = mjz::uintN_t<pi_version_v, 128>;
      const u128 two_s = u128(1) << uintlen_t(s);
      const u128 base = (two_s + u128(D - 1)) / u128(D);
      if (base >= (u128(1) << uintlen_t(64)))
        continue;
      const uint64_t m =
          uint64_t(base) - 1 + g_div.mod(rng(), 4, seed); // -1..+2
      const bool cert = check_exactness<pi_version_v>(m, s, D);
      const unsigned __int128 prod =
          (unsigned __int128)m * (unsigned __int128)D;
      const unsigned __int128 ts = ((unsigned __int128)1) << s;
      bool my = prod >= ts;
      if (my) {
        const unsigned __int128 eps = prod - ts;
        const unsigned __int128 Mp = ((((unsigned __int128)1) << 63) + 1) / D;
        my = Mp * eps < (unsigned __int128)m;
      }
      if (cert != my)
        fail("divcert-exactness-def", seed);
      if (cert) {
        for (uint64_t k = 0; k < 64; ++k) {
          const uint64_t nn = k * D;
          for (int64_t d = -1; d <= 1; ++d) {
            if (d < 0 && nn == 0)
              continue;
            const uint64_t x = nn + uint64_t(d);
            const unsigned __int128 q = ((unsigned __int128)x * m) >> s;
            if (q != x / D)
              fail("divcert-brute-window", seed);
          }
        }
      }
      g_checks++;
    }
    // the guards : no certificate over a zero divisor or an
    // overflowing shift
    if (check_exactness<pi_version_v>(1, 128, 3) ||
        check_exactness<pi_version_v>(1, 64, 0))
      fail("divcert-guards", seed);
    g_checks++;
  }

  // ( s127l ) check_candidate -- the gate ( a nonzero m , the mulhi
  // window 64..127 , the certificate ) vs my restatement + the brute ,
  // the rejected shapes
  {
    const uint64_t D = 2 + g_div.mod(rng(), 61, seed);
    const uint32_t s = uint32_t(64 + g_div.mod(rng(), 8, seed));
    const uint64_t m = 1 + g_div.mod(rng(), ~uint64_t(0) - 1, seed);
    const bool got = check_candidate<pi_version_v>(m, s, D);
    bool my = m != 0 && s >= 64 && s <= 127;
    if (my) {
      const unsigned __int128 prod =
          (unsigned __int128)m * (unsigned __int128)D;
      const unsigned __int128 ts = ((unsigned __int128)1) << s;
      my = prod >= ts;
      if (my) {
        const unsigned __int128 eps = prod - ts;
        const unsigned __int128 Mp = ((((unsigned __int128)1) << 63) + 1) / D;
        my = Mp * eps < (unsigned __int128)m;
      }
    }
    if (got != my)
      fail("divcert-candidate-def", seed);
    if (got) { // a valid candidate is exact on the brute window
      for (uint64_t x = 0; x < 512; ++x) {
        const unsigned __int128 q = ((unsigned __int128)x * m) >> s;
        if (q != x / D)
          fail("divcert-candidate-brute", seed);
      }
    }
    // the rejected shapes : m 0 , the shifts outside the window
    if (check_candidate<pi_version_v>(0, 64, D) ||
        check_candidate<pi_version_v>(1, 63, D) ||
        check_candidate<pi_version_v>(1, 128, D) ||
        check_candidate<pi_version_v>(1, 64, 0))
      fail("divcert-candidate-gates", seed);
    g_checks++;
  }

  // ( s127m ) calculate_edge_state -- the copy+refine face vs the
  // by-definition mirror , the aliased face ( out IS the exit row -- no
  // wipe ) , the short exit row 's default boxes , the empty board
  {
    const uintlen_t nv = 1 + uintlen_t(g_div.mod(rng(), 8, seed));
    edge_state_t ex{};
    ex.lo.assign(nv, 0);
    ex.hi.assign(nv, 0);
    ex.bot.assign(nv, 0);
    for (uintlen_t v = 0; v < nv; ++v) {
      const int64_t a = int64_t(g_div.mod(rng(), 41, seed)) - 20;
      ex.lo[v] = a;
      ex.hi[v] = a + int64_t(g_div.mod(rng(), 41, seed));
      ex.bot[v] = char(g_div.mod(rng(), 5, seed) == 0);
    }
    std::vector<uintlen_t> touched{};
    for (uintlen_t v = 0; v < nv; ++v)
      if (g_div.mod(rng(), 2, seed))
        touched.push_back(v);
    auto is_touched = [&](uintlen_t v) noexcept {
      return std::find(touched.begin(), touched.end(), v) != touched.end();
    };
    auto refine = [&](edge_state_t &state) noexcept {
      for (const uintlen_t v : touched)
        if (v < state.lo.size())
          state.lo[v] = (state.lo[v] + state.hi[v]) / 2; // the midpoint meet
    };
    edge_state_t out{};
    calculate_edge_state<pi_version_v>(out, ex, nv, refine);
    for (uintlen_t v = 0; v < nv; ++v) {
      const int64_t want_lo =
          is_touched(v) ? (ex.lo[v] + ex.hi[v]) / 2 : ex.lo[v];
      if (out.lo[v] != want_lo || out.hi[v] != ex.hi[v] ||
          out.bot[v] != ex.bot[v])
        fail("edge-state-copy", seed);
    }
    g_checks++;
    // the aliased face : refine alone on the exit row itself
    edge_state_t aliased = ex;
    calculate_edge_state<pi_version_v>(aliased, aliased, nv, refine);
    if (aliased.lo != out.lo || aliased.hi != out.hi || aliased.bot != out.bot)
      fail("edge-state-aliased", seed);
    g_checks++;
    // the short exit row : the missing ids default to the full boxes
    {
      const uintlen_t half = nv / 2;
      edge_state_t short_ex{};
      short_ex.lo.assign(half, 0);
      short_ex.hi.assign(half, 0);
      short_ex.bot.assign(half, 0);
      for (uintlen_t v = 0; v < half; ++v) {
        short_ex.lo[v] = int64_t(g_div.mod(rng(), 41, seed)) - 20;
        short_ex.hi[v] = short_ex.lo[v] + 3;
      }
      edge_state_t out2{};
      calculate_edge_state<pi_version_v>(out2, short_ex, nv, refine);
      for (uintlen_t v = 0; v < nv; ++v) {
        // the copy-with-defaults THEN the refine on the full nv table --
        // the by-definition mirror ( the refine sees the default boxes
        // too , so a touched out-of-row id 's midpoint is 0 )
        const int64_t el0 = v < half ? short_ex.lo[v] : INT64_MIN;
        const int64_t eh = v < half ? short_ex.hi[v] : INT64_MAX;
        const int64_t want_lo = is_touched(v) ? (el0 + eh) / 2 : el0;
        const int64_t want_hi = eh;
        const char want_bot = v < half ? short_ex.bot[v] : char(0);
        if (out2.lo[v] != want_lo || out2.hi[v] != want_hi ||
            out2.bot[v] != want_bot)
          fail("edge-state-short-row", seed);
      }
      g_checks++;
    }
    // the empty board
    {
      edge_state_t ez{}, outz{};
      calculate_edge_state<pi_version_v>(outz, ez, 0, refine);
      if (!outz.lo.empty() || !outz.hi.empty() || !outz.bot.empty())
        fail("edge-state-empty", seed);
      g_checks++;
    }
  }

  // ( s127n ) calculate_edge_readable -- the readable mask vs the
  // direct rule ( the params + the outside-window defs keep the exit
  // state , the window-local ids the client 's rule ) , the empty
  // window face
  {
    const uintlen_t nv = 1 + uintlen_t(g_div.mod(rng(), 10, seed));
    const uintlen_t window_lo = uintlen_t(g_div.mod(rng(), 16, seed));
    const uintlen_t window_hi =
        window_lo + uintlen_t(g_div.mod(rng(), 16, seed));
    std::vector<uintlen_t> def_site(nv, none_v);
    for (uintlen_t v = 0; v < nv; ++v)
      if (g_div.mod(rng(), 2, seed))
        def_site[v] = uintlen_t(g_div.mod(rng(), 32, seed));
    std::vector<char> extra(nv, 0);
    for (uintlen_t v = 0; v < nv; ++v)
      extra[v] = char(g_div.mod(rng(), 2, seed));
    auto extra_fn = [&](uintlen_t v) noexcept { return extra[v] != 0; };
    const auto mask = calculate_edge_readable<pi_version_v>(
        nv, def_site, window_lo, window_hi, extra_fn);
    for (uintlen_t v = 0; v < nv; ++v) {
      const uintlen_t d = v < def_site.size() ? def_site[v] : none_v;
      const bool outside = d == none_v || d < window_lo || d >= window_hi;
      if (mask[v] != char(outside ? 1 : (extra[v] ? 1 : 0)))
        fail("edge-readable", seed);
    }
    g_checks++;
    // the empty board + the empty window ( lo == hi : everything
    // outside , everything readable )
    const auto maskz = calculate_edge_readable<pi_version_v>(
        0, def_site, window_lo, window_hi, extra_fn);
    if (!maskz.empty())
      fail("edge-readable-empty", seed);
    const auto maskw =
        calculate_edge_readable<pi_version_v>(nv, def_site, 4, 4, extra_fn);
    for (uintlen_t v = 0; v < nv; ++v)
      if (!maskw[v])
        fail("edge-readable-empty-window", seed);
    g_checks += 2;
  }

  // ( s127o ) run_fixpoint -- the bounded-round driver vs the plain
  // counted loop ( the rounds that changed , the quiet round uncounted )
  {
    const uintlen_t trials = 1 + uintlen_t(g_div.mod(rng(), 4, seed));
    for (uintlen_t t = 0; t < trials; ++t) {
      const uintlen_t noisy = uintlen_t(g_div.mod(rng(), 5, seed)); // 0 in
      const uintlen_t cap = uintlen_t(g_div.mod(rng(), 13, seed));  // 0 in
      uintlen_t calls = 0;
      const fix_result_t R = run_fixpoint<pi_version_v>(
          [&](uintlen_t) noexcept {
            ++calls;
            return uintlen_t(calls) <= noisy; // quiet after noisy
          },
          cap);
      const uintlen_t want_rounds = std::min(noisy, cap);
      const uintlen_t want_sweeps = std::min(noisy + 1, cap);
      if (R.rounds != want_rounds || R.sweeps != want_sweeps ||
          R.changed_any != (want_rounds != 0) || calls != want_sweeps)
        fail("fix-driver", seed);
      g_checks++;
    }
  }

  // ( s127p ) run_fixpoint_rebuild -- the two-callback face : the
  // rebuild fires before every step , the counts mirror the sweeps ,
  // the cap-0 face fires nothing
  {
    const uintlen_t noisy = uintlen_t(g_div.mod(rng(), 4, seed));
    const uintlen_t cap = uintlen_t(g_div.mod(rng(), 7, seed));
    uintlen_t rebuilds = 0, steps = 0;
    const fix_result_t R = run_fixpoint_rebuild<pi_version_v>(
        [&](uintlen_t) noexcept { ++rebuilds; },
        [&](uintlen_t) noexcept {
          ++steps;
          return uintlen_t(steps) <= noisy;
        },
        cap);
    const uintlen_t want_sweeps = std::min(noisy + 1, cap);
    if (rebuilds != want_sweeps || steps != want_sweeps ||
        R.sweeps != want_sweeps || R.rounds != std::min(noisy, cap) ||
        R.changed_any != (noisy != 0 && cap != 0))
      fail("fix-rebuild-driver", seed);
    g_checks++;
    // the cap-0 face : neither callback ever fires
    uintlen_t fired = 0;
    run_fixpoint_rebuild<pi_version_v>([&](uintlen_t) noexcept { ++fired; },
                                       [&](uintlen_t) noexcept {
                                         ++fired;
                                         return true;
                                       },
                                       0);
    if (fired)
      fail("fix-rebuild-cap0", seed);
    g_checks++;
  }

  // ( s127q + s127r ) the hoist family -- calculate_hoist_plan vs my
  // hand mirror of the documented walk ( the dominance by ANCESTRY ,
  // not the interval superset -- two independent reads of the same
  // contract ) , then run_hoist_rounds vs my own rounds over the same
  // build / apply rules
  {
    const uintlen_t nb = 2 + uintlen_t(g_div.mod(rng(), 7, seed));
    const uintlen_t nv = 1 + uintlen_t(g_div.mod(rng(), 10, seed));
    const uintlen_t header = 1 + uintlen_t(g_div.mod(rng(), nb - 1, seed));
    std::vector<char> in_loop(nb, 0);
    in_loop[header] = 1;
    std::vector<uintlen_t> loop_row{};
    for (uintlen_t b = header + 1; b < nb; ++b)
      if (g_div.mod(rng(), 2, seed)) {
        in_loop[b] = 1;
        loop_row.push_back(b);
      }
    if (!loop_row.empty() && g_div.mod(rng(), 4, seed) == 0)
      loop_row.push_back(header); // the row may carry the header itself
    // the dominance intervals : a random idom tree , pre-order + the
    // subtree sizes ( the 1-based discipline the superset reads )
    std::vector<uintlen_t> par(nb, none_v);
    for (uintlen_t b = 1; b < nb; ++b)
      par[b] = uintlen_t(g_div.mod(rng(), b, seed));
    std::vector<std::vector<uintlen_t>> kids(nb);
    for (uintlen_t b = 1; b < nb; ++b)
      kids[par[b]].push_back(b);
    std::vector<uintlen_t> sz(nb, 1);
    for (uintlen_t b = nb; b-- > 1;)
      sz[par[b]] += sz[b];
    std::vector<uintlen_t> dom_b(nb, 0), dom_e(nb, 0);
    {
      std::vector<uintlen_t> stk{0};
      uintlen_t ctr = 1;
      while (!stk.empty()) {
        const uintlen_t b = stk.back();
        stk.pop_back();
        dom_b[b] = ctr;
        dom_e[b] = ctr + sz[b] - 1;
        ++ctr;
        for (const uintlen_t k : kids[b])
          stk.push_back(k);
      }
    }
    const uintlen_t pre = 0; // the preheader ( the root )
    auto anc = [&](uintlen_t a, uintlen_t x) noexcept {
      while (x != none_v) {
        if (x == a)
          return true;
        x = par[x];
      }
      return false;
    };
    // the def tables + the sites
    std::vector<uintlen_t> defb(nv, none_v);
    std::vector<char> const_mask(nv, 0);
    for (uintlen_t v = 0; v < nv; ++v) {
      if (g_div.mod(rng(), 3, seed) == 0)
        continue; // the param face
      defb[v] = uintlen_t(g_div.mod(rng(), nb, seed));
      const_mask[v] = char(g_div.mod(rng(), 3, seed) == 0);
    }
    const uintlen_t n_sites = 1 + uintlen_t(g_div.mod(rng(), 20, seed));
    std::vector<std::vector<uintlen_t>> sites_of_block(nb);
    std::vector<std::vector<uintlen_t>> args_of_site(n_sites);
    std::vector<char> eligible(n_sites, 0);
    {
      uintlen_t s = 0;
      for (uintlen_t b = 0; b < nb && s < n_sites; ++b) {
        const uintlen_t cnt = uintlen_t(g_div.mod(rng(), 6, seed));
        for (uintlen_t k = 0; k < cnt && s < n_sites; ++k, ++s) {
          sites_of_block[b].push_back(s);
          const uintlen_t arity = uintlen_t(g_div.mod(rng(), 4, seed));
          for (uintlen_t a = 0; a < arity; ++a)
            args_of_site[s].push_back(
                uintlen_t(g_div.mod(rng(), uint64_t(nv) + 2, seed)));
          eligible[s] = char(g_div.mod(rng(), 3, seed) != 0);
        }
      }
      for (; s < n_sites; ++s)
        eligible[s] = char(g_div.mod(rng(), 3, seed) != 0);
    }
    const auto sites_f = make_basic_forest<pi_version_v>(sites_of_block);
    const auto args_f = make_basic_forest<pi_version_v>(args_of_site);
    // my plan mirror : the documented walk , the invariance by the
    // ancestry ( or the " nothing dominates " face of zero intervals )
    struct my_plan_t {
      std::vector<std::pair<uintlen_t, uintlen_t>> sites{};
      std::vector<std::vector<uintlen_t>> dups{};
    };
    auto my_plan = [&](const std::vector<uintlen_t> &row,
                       const std::vector<uintlen_t> &db,
                       const std::vector<char> &cm, const std::vector<char> &el,
                       const auto &dominates_pre) noexcept -> my_plan_t {
      my_plan_t Q{};
      auto invariant = [&](uintlen_t v) noexcept {
        if (v == none_v)
          return true;
        if (v >= nv)
          return false;
        const uintlen_t d = db[v];
        if (d == none_v)
          return false;
        if (cm[v])
          return true; // a Const 's value is position-independent
        if (d < uintlen_t(in_loop.size()) && in_loop[d])
          return false; // defined inside : not invariant
        return dominates_pre(d);
      };
      const uintlen_t row_len = uintlen_t(row.size());
      for (uintlen_t bi = 0; bi <= row_len; ++bi) {
        const uintlen_t B = (bi == 0) ? header : row[bi - 1];
        if (bi > 0 && B == header)
          continue; // the header row : already scanned at bi == 0
        if (B >= nb)
          continue;
        for (const uintlen_t s : sites_of_block[B]) {
          if (!el[s])
            continue;
          bool ok = true;
          std::vector<uintlen_t> dups{};
          for (const uintlen_t v : args_of_site[s]) {
            ok = ok && invariant(v);
            if (!ok)
              break;
            if (v != none_v && v < nv && cm[v] && db[v] < nb && in_loop[db[v]])
              dups.push_back(v); // the in-loop Const needs the dup
          }
          if (ok) {
            Q.dups.push_back(std::move(dups));
            Q.sites.push_back({B, s});
          }
        }
      }
      return Q;
    };
    auto by_anc = [&](uintlen_t d) noexcept { return anc(d, pre); };
    auto by_none = [](uintlen_t) noexcept { return false; };
    // ( s127q ) the plan differential
    {
      const hoist_plan_t P = calculate_hoist_plan<pi_version_v>(
          loop_row, header, pre, in_loop, defb, const_mask, dom_b, dom_e,
          sites_f, args_f, eligible);
      const my_plan_t Q = my_plan(loop_row, defb, const_mask, eligible, by_anc);
      if (P.sites != Q.sites)
        fail("hoist-plan-sites", seed);
      const auto dup_rows = P.dup_args.range();
      if (uintlen_t(dup_rows.size()) != uintlen_t(Q.dups.size()))
        fail("hoist-plan-dup-count", seed);
      for (uintlen_t i = 0; i < Q.dups.size(); ++i) {
        std::vector<uintlen_t> got(dup_rows[i].begin(), dup_rows[i].end());
        if (got != Q.dups[i])
          fail("hoist-plan-dup-row", seed);
      }
      g_checks++;
      // the zero-interval face : nothing dominates -- only the Const
      // operands stay invariant
      std::vector<uintlen_t> zb(nb, 0), ze(nb, 0);
      const hoist_plan_t Pz = calculate_hoist_plan<pi_version_v>(
          loop_row, header, pre, in_loop, defb, const_mask, zb, ze, sites_f,
          args_f, eligible);
      const my_plan_t Qz =
          my_plan(loop_row, defb, const_mask, eligible, by_none);
      if (Pz.sites != Qz.sites)
        fail("hoist-plan-zero-intervals", seed);
      g_checks++;
      // the header-only face : the row empty , the header 's own sites
      // still plan ( the unswitch enabler )
      const std::vector<uintlen_t> empty_row{};
      const hoist_plan_t Ph = calculate_hoist_plan<pi_version_v>(
          empty_row, header, pre, in_loop, defb, const_mask, dom_b, dom_e,
          sites_f, args_f, eligible);
      const my_plan_t Qh =
          my_plan(empty_row, defb, const_mask, eligible, by_anc);
      if (Ph.sites != Qh.sites)
        fail("hoist-plan-header-only", seed);
      g_checks++;
    }
    // ( s127r ) the rounds differential
    auto apply_plan =
        [&](const std::vector<std::pair<uintlen_t, uintlen_t>> &sites,
            const std::vector<std::vector<uintlen_t>> &dup_rows,
            std::vector<uintlen_t> &db, std::vector<char> &el) noexcept {
          for (const auto &ps : sites) {
            for (const uintlen_t a : args_of_site[ps.second]) {
              const uintlen_t v = uintlen_t(a);
              if (v < nv && db[v] < nb && in_loop[db[v]])
                db[v] = pre; // the def moved to the preheader
            }
            if (ps.second < el.size())
              el[ps.second] = 0; // the site left the loop
          }
          for (uintlen_t i = 0; i < sites.size() && i < dup_rows.size(); ++i)
            for (const uintlen_t v : dup_rows[i])
              if (v < nv)
                db[v] = pre; // the preheader copy is the reader 's def
        };
    std::vector<uintlen_t> defb2 = defb;
    std::vector<char> cm2 = const_mask;
    std::vector<char> elig2 = eligible;
    uintlen_t builds = 0;
    const hoist_result_t hr = run_hoist_rounds<pi_version_v>(
        loop_row, header, pre, in_loop,
        [&]() {
          ++builds;
          return std::pair{defb2, cm2};
        },
        [&](const hoist_plan_t &Pp) {
          std::vector<std::vector<uintlen_t>> rows2(Pp.sites.size());
          const auto dr = Pp.dup_args.range();
          for (uintlen_t i = 0; i < Pp.sites.size(); ++i)
            rows2[i].assign(dr[i].begin(), dr[i].end());
          apply_plan(Pp.sites, rows2, defb2, elig2);
        },
        10, dom_b, dom_e, sites_f, args_f, elig2);
    std::vector<uintlen_t> defb3 = defb;
    std::vector<char> elig3 = eligible;
    uintlen_t my_rounds = 0, my_hoists = 0, my_builds = 0;
    for (uintlen_t r = 0; r < 10; ++r) {
      ++my_builds;
      const my_plan_t Q = my_plan(loop_row, defb3, const_mask, elig3, by_anc);
      if (Q.sites.empty())
        break;
      apply_plan(Q.sites, Q.dups, defb3, elig3);
      ++my_rounds;
      my_hoists += uintlen_t(Q.sites.size());
    }
    if (hr.rounds != my_rounds || hr.hoists != my_hoists || builds != my_builds)
      fail("hoist-rounds", seed);
    g_checks++;
    // the converged tables plan nothing : the quiet second call
    const hoist_result_t hr2 = run_hoist_rounds<pi_version_v>(
        loop_row, header, pre, in_loop, [&]() { return std::pair{defb2, cm2}; },
        [](const hoist_plan_t &) {}, 10, dom_b, dom_e, sites_f, args_f, elig2);
    if (hr2.rounds != 0 || hr2.hoists != 0)
      fail("hoist-rounds-not-quiet", seed);
    g_checks++;
    // the cap-0 face : the driver never builds
    uintlen_t fired0 = 0;
    const hoist_result_t hr0 = run_hoist_rounds<pi_version_v>(
        loop_row, header, pre, in_loop,
        [&]() {
          ++fired0;
          return std::pair{defb, const_mask};
        },
        [](const hoist_plan_t &) {}, 0, dom_b, dom_e, sites_f, args_f,
        eligible);
    if (hr0.rounds || hr0.hoists || fired0)
      fail("hoist-rounds-cap0", seed);
    g_checks++;
  }

  // ( s127s ) calculate_live_params -- the worklist fixpoint vs my own
  // round robin ( the old whole-space rescan engine ) , the junk
  // callees + the never-die rule , the reverse chain flip
  {
    const uintlen_t n_fns = 1 + uintlen_t(g_div.mod(rng(), 8, seed));
    std::vector<uintlen_t> n_params(n_fns);
    for (uintlen_t g = 0; g < n_fns; ++g)
      n_params[g] = uintlen_t(g_div.mod(rng(), 5, seed)); // 0 rides in
    std::vector<char> eligible(n_fns, 0);
    std::vector<std::vector<std::vector<soft_edge_t>>> softs(n_fns);
    std::vector<std::vector<char>> alive_a{}, alive_b{};
    for (uintlen_t g = 0; g < n_fns; ++g) {
      eligible[g] = char(g_div.mod(rng(), 4, seed) != 0);
      alive_a.emplace_back(n_params[g], 0);
      alive_b.emplace_back(n_params[g], 0);
      softs[g].resize(n_params[g]);
      for (uintlen_t p = 0; p < n_params[g]; ++p) {
        alive_a.back()[p] = alive_b.back()[p] =
            char(g_div.mod(rng(), 6, seed) == 0); // the hard roots
        const uintlen_t n_soft = uintlen_t(g_div.mod(rng(), 4, seed));
        for (uintlen_t k = 0; k < n_soft; ++k) {
          const uintlen_t h =
              uintlen_t(g_div.mod(rng(), uint64_t(n_fns) + 2, seed));
          const uintlen_t q = uintlen_t(g_div.mod(rng(), 7, seed));
          softs[g][p].push_back({h, q}); // the junk callee + arg faces
        }
      }
    }
    calculate_live_params<pi_version_v>(eligible, softs, alive_a);
    for (bool ch = true; ch;) {
      ch = false;
      for (uintlen_t g = 0; g < n_fns; ++g) {
        if (!eligible[g])
          continue;
        for (uintlen_t p = 0; p < alive_b[g].size(); ++p) {
          if (alive_b[g][p])
            continue;
          for (const soft_edge_t &s : softs[g][p]) {
            const bool feeds = (s.h >= n_fns || !eligible[s.h]) ||
                               (s.q < alive_b[s.h].size() && alive_b[s.h][s.q]);
            if (feeds) {
              alive_b[g][p] = 1;
              ch = true;
              break;
            }
          }
        }
      }
    }
    for (uintlen_t g = 0; g < n_fns; ++g)
      for (uintlen_t p = 0; p < n_params[g]; ++p)
        if (bool(alive_a[g][p]) != bool(alive_b[g][p]))
          fail("ipa-live-params", seed);
    g_checks++;
    // the reverse chain : the deepest root flips the whole chain
    {
      const uintlen_t chain = 2 + uintlen_t(g_div.mod(rng(), 8, seed));
      std::vector<char> el(chain, 1);
      std::vector<std::vector<std::vector<soft_edge_t>>> so(
          chain,
          std::vector<std::vector<soft_edge_t>>{std::vector<soft_edge_t>{}});
      std::vector<std::vector<char>> av(chain, std::vector<char>{0});
      for (uintlen_t g = 0; g + 1 < chain; ++g)
        so[g][0].push_back({g + 1, 0});
      av[chain - 1][0] = 1; // the deepest callee 's param is a root
      calculate_live_params<pi_version_v>(el, so, av);
      for (uintlen_t g = 0; g < chain; ++g)
        if (!av[g][0])
          fail("ipa-chain-flip", seed);
      g_checks++;
    }
  }

  // ( s127t ) calculate_call_site_census -- the counting-sort census vs
  // my plain grouping + caller dedup , the junk callees excluded , the
  // empty board
  {
    const uintlen_t n_callers = 1 + uintlen_t(g_div.mod(rng(), 5, seed));
    const uintlen_t n_callees = uintlen_t(g_div.mod(rng(), 5, seed)); // 0 in
    std::vector<std::array<uintlen_t, 3>> rows{};
    uintlen_t site_ctr = 0;
    for (uintlen_t fn = 0; fn < n_callers; ++fn) {
      const uintlen_t cnt = uintlen_t(g_div.mod(rng(), 5, seed));
      for (uintlen_t k = 0; k < cnt; ++k)
        rows.push_back(std::array<uintlen_t, 3>{
            fn, site_ctr++,
            uintlen_t(g_div.mod(rng(), uint64_t(n_callees) + 2, seed))});
    }
    const ipa_census_t C =
        calculate_call_site_census<pi_version_v>(rows, n_callees);
    if (C.sites.size() != rows.size())
      fail("ipa-census-size", seed);
    for (uintlen_t i = 0; i < rows.size(); ++i)
      if (C.sites[i][0] != rows[i][0] || C.sites[i][1] != rows[i][1] ||
          C.sites[i][2] != rows[i][2])
        fail("ipa-census-order", seed);
    std::vector<std::vector<uintlen_t>> ref_sites(n_callees);
    for (uintlen_t i = 0; i < rows.size(); ++i)
      if (rows[i][2] < n_callees)
        ref_sites[rows[i][2]].push_back(i);
    const auto site_rows = C.sites_of.range();
    const auto caller_rows = C.callers_of.range();
    for (uintlen_t g = 0; g < n_callees; ++g) {
      std::vector<uintlen_t> got_sites(site_rows[g].begin(),
                                       site_rows[g].end());
      if (got_sites != ref_sites[g])
        fail("ipa-census-grouping", seed);
      std::vector<uintlen_t> want_callers{};
      for (const uintlen_t i : ref_sites[g]) {
        const uintlen_t caller = rows[i][0];
        if (want_callers.empty() || want_callers.back() != caller)
          want_callers.push_back(caller);
      }
      std::vector<uintlen_t> got_callers(caller_rows[g].begin(),
                                         caller_rows[g].end());
      if (got_callers != want_callers)
        fail("ipa-census-callers", seed);
    }
    g_checks++;
    // the empty-board face : no rows at all
    const ipa_census_t Cz = calculate_call_site_census<pi_version_v>(
        std::vector<std::array<uintlen_t, 3>>{}, n_callees);
    if (!Cz.sites.empty() || Cz.sites_of.node_count() != n_callees ||
        Cz.callers_of.node_count() != n_callees)
      fail("ipa-census-empty", seed);
    g_checks++;
  }

  // ( s127u ) run_monotone_block_dataflow -- the worklist engine driven
  // directly : a backward liveness bit system + a forward reach system
  // vs my own full sweeps , the empty forests + the single self-loop
  // board
  {
    fuzz_graph_t g = make_fuzz_graph(rng, seed, 2, 8, 3);
    const auto succ_rows = g.succs_f.range();
    const auto pred_rows = g.preds_f.range();
    std::vector<uint64_t> gens(g.n), kills(g.n);
    for (uintlen_t b = 0; b < g.n; ++b) {
      gens[b] = g_div.mod(rng(), 0x10000, seed);
      kills[b] = g_div.mod(rng(), 0x10000, seed);
    }
    // the backward system
    std::vector<uint64_t> in_(g.n, 0);
    uintlen_t ran = 0;
    run_monotone_block_dataflow<pi_version_v>(
        g.succs_f, g.preds_f, true, [&](uintlen_t b) noexcept {
          ++ran;
          uint64_t out = 0;
          for (const uintlen_t s : succ_rows[b])
            out |= in_[s];
          const uint64_t next = gens[b] | (out & ~kills[b]);
          const bool changed = next != in_[b];
          in_[b] = next;
          return changed;
        });
    std::vector<uint64_t> m_in(g.n, 0);
    for (bool moving = true; moving;) {
      moving = false;
      for (uintlen_t b = 0; b < g.n; ++b) {
        uint64_t out = 0;
        for (const uintlen_t s : succ_rows[b])
          out |= m_in[s];
        const uint64_t next = gens[b] | (out & ~kills[b]);
        if (next != m_in[b]) {
          m_in[b] = next;
          moving = true;
        }
      }
    }
    if (in_ != m_in || ran < g.n)
      fail("dataflow-backward", seed);
    g_checks++;
    // the forward system
    std::vector<uint64_t> base(g.n);
    for (auto &x : base)
      x = g_div.mod(rng(), 0x10000, seed);
    std::vector<uint64_t> out_(g.n, 0);
    ran = 0;
    run_monotone_block_dataflow<pi_version_v>(
        g.succs_f, g.preds_f, false, [&](uintlen_t b) noexcept {
          ++ran;
          uint64_t next = base[b];
          for (const uintlen_t p : pred_rows[b])
            next |= out_[p];
          const bool changed = next != out_[b];
          out_[b] = next;
          return changed;
        });
    std::vector<uint64_t> m_out(g.n, 0);
    for (bool moving = true; moving;) {
      moving = false;
      for (uintlen_t b = 0; b < g.n; ++b) {
        uint64_t next = base[b];
        for (const uintlen_t p : pred_rows[b])
          next |= m_out[p];
        if (next != m_out[b]) {
          m_out[b] = next;
          moving = true;
        }
      }
    }
    if (out_ != m_out || ran < g.n)
      fail("dataflow-forward", seed);
    g_checks++;
    // the empty forests : the callback never fires
    {
      uintlen_t fired = 0;
      const traversal_result_t<pi_version_v> z{};
      run_monotone_block_dataflow<pi_version_v>(z, z, false,
                                                [&](uintlen_t) noexcept {
                                                  ++fired;
                                                  return true;
                                                });
      if (fired)
        fail("dataflow-empty", seed);
      g_checks++;
    }
    // the single self-loop board : one move then quiet
    {
      const std::vector<std::vector<uintlen_t>> rows1{
          std::vector<uintlen_t>{0}};
      const auto s1 = make_basic_forest<pi_version_v>(rows1);
      const auto p1 = s1.make_inv(1);
      uintlen_t hits = 0;
      run_monotone_block_dataflow<pi_version_v>(
          s1, p1, false, [&](uintlen_t) noexcept {
            ++hits;
            return hits == 1; // moves exactly once , then quiet
          });
      if (hits != 2) // the seed run + the one re-queued quiet run
        fail("dataflow-self-loop", seed);
      g_checks++;
    }
  }

  // ( s127v ) calculate_lazy_code_motion -- the worklist engine vs my
  // own staged full-sweep mirror of the same Knoop equations ( the
  // all-ones arena start , the vacuous rows , the tail discipline ) ,
  // the insertion / deletion sets + counts , the coverage walks
  {
    fuzz_graph_t g = make_fuzz_graph(rng, seed, 2, 8, 3);
    const uintlen_t nb = g.n;
    const uintlen_t ec = uintlen_t(1 + g_div.mod(rng(), 40, seed));
    std::vector<std::vector<uint8_t>> antloc(nb), transp(nb);
    for (uintlen_t b = 0; b < nb; ++b) {
      antloc[b].assign(ec, 0);
      transp[b].assign(ec, 0);
      for (uintlen_t e = 0; e < ec; ++e) {
        antloc[b][e] = uint8_t(g_div.mod(rng(), 3, seed) == 0);
        transp[b][e] = uint8_t(g_div.mod(rng(), 3, seed) != 0);
      }
    }
    std::vector<std::pair<uintlen_t, uintlen_t>> fired_ins{}, fired_del{};
    const auto cnt = calculate_lazy_code_motion<pi_version_v>(
        g.succs_f, g.preds_f, g.entries, ec,
        [&](uintlen_t b, uintlen_t e) noexcept { return transp[b][e] != 0; },
        [&](uintlen_t b, uintlen_t e) noexcept { return antloc[b][e] != 0; },
        [&](uintlen_t b, uintlen_t e) noexcept { fired_ins.push_back({b, e}); },
        [&](uintlen_t b, uintlen_t e) noexcept {
          fired_del.push_back({b, e});
        });
    // my mirror : the same equations , plain sweeps , my own staging
    const uint64_t tail = (ec % 64) ? (~uint64_t(0) << (ec % 64)) : uint64_t(0);
    std::vector<uint64_t> m_antloc(nb, 0), m_transp(nb, ~uint64_t(0));
    for (uintlen_t b = 0; b < nb; ++b)
      for (uintlen_t e = 0; e < ec; ++e) {
        if (antloc[b][e])
          m_antloc[b] |= (uint64_t(1) << e);
        if (!transp[b][e])
          m_transp[b] &= ~(uint64_t(1) << e);
      }
    const auto succ_rows = g.succs_f.range();
    const auto pred_rows = g.preds_f.range();
    std::vector<uint8_t> is_entry(nb, 0);
    for (const uintlen_t en : g.entries)
      if (en < nb)
        is_entry[en] = 1;
    std::vector<uint64_t> antin(nb, ~uint64_t(0)), antout(nb, ~uint64_t(0));
    std::vector<uint64_t> avin(nb, ~uint64_t(0)), avout(nb, ~uint64_t(0));
    std::vector<uint64_t> earliest(nb, ~uint64_t(0));
    std::vector<uint64_t> laterin(nb, ~uint64_t(0)), laterout(nb, ~uint64_t(0));
    std::vector<uint64_t> insrow(nb, ~uint64_t(0));
    std::vector<uint64_t> finalin(nb, ~uint64_t(0)), finalout(nb, ~uint64_t(0));
    std::vector<uint64_t> delrow(nb, 0);
    // ( 1 ) the backward anticipation system
    for (bool moving = true; moving;) {
      moving = false;
      for (uintlen_t b = 0; b < nb; ++b) {
        uint64_t out = ~uint64_t(0);
        if (uintlen_t(succ_rows[b].size()))
          for (const uintlen_t s : succ_rows[b])
            out &= antin[s];
        else
          out = uint64_t(0); // the exit rows
        const uint64_t in_ = (m_antloc[b] | (m_transp[b] & out)) & ~tail;
        if (out != antout[b] || in_ != antin[b])
          moving = true;
        antout[b] = out;
        antin[b] = in_;
      }
    }
    // ( 2 ) the forward availability system
    for (bool moving = true; moving;) {
      moving = false;
      for (uintlen_t b = 0; b < nb; ++b) {
        if (is_entry[b]) {
          avin[b] = uint64_t(0);
        } else if (uintlen_t(pred_rows[b].size())) {
          uint64_t meet = ~uint64_t(0);
          for (const uintlen_t p : pred_rows[b])
            meet &= avout[p];
          avin[b] = meet;
        } // else : the vacuous row keeps its value
        const uint64_t o = (avin[b] | m_antloc[b]) & m_transp[b];
        if (o != avout[b])
          moving = true;
        avout[b] = o;
      }
    }
    // ( 3 ) the earliest frontier
    for (uintlen_t b = 0; b < nb; ++b)
      earliest[b] = antin[b] & ~avin[b];
    // ( 4 ) the postponability system
    for (bool moving = true; moving;) {
      moving = false;
      for (uintlen_t b = 0; b < nb; ++b) {
        if (is_entry[b]) {
          laterin[b] = uint64_t(0);
        } else if (uintlen_t(pred_rows[b].size())) {
          uint64_t meet = ~uint64_t(0);
          for (const uintlen_t p : pred_rows[b])
            meet &= earliest[p] | laterout[p];
          laterin[b] = meet;
        }
        const uint64_t o = (laterin[b] & m_transp[b]) | m_antloc[b];
        if (o != laterout[b])
          moving = true;
        laterout[b] = o;
      }
    }
    // ( 5 ) the insertion rows
    for (uintlen_t b = 0; b < nb; ++b)
      insrow[b] = antin[b] & ~laterin[b] & ~m_antloc[b];
    // ( 6 ) the final availability system
    for (bool moving = true; moving;) {
      moving = false;
      for (uintlen_t b = 0; b < nb; ++b) {
        if (is_entry[b]) {
          finalin[b] = uint64_t(0);
        } else if (uintlen_t(pred_rows[b].size())) {
          uint64_t meet = ~uint64_t(0);
          for (const uintlen_t p : pred_rows[b])
            meet &= finalout[p];
          finalin[b] = meet;
        } else {
          finalin[b] = ~uint64_t(0); // the vacuous full row
        }
        finalin[b] |= insrow[b];
        const uint64_t o = (finalin[b] | m_antloc[b]) & m_transp[b];
        if (o != finalout[b])
          moving = true;
        finalout[b] = o;
      }
    }
    // ( 7 ) the deletion rows
    for (uintlen_t b = 0; b < nb; ++b)
      delrow[b] = m_antloc[b] & finalin[b];
    // the plan comparison : the fired pairs + the counts
    std::vector<std::pair<uintlen_t, uintlen_t>> my_ins{}, my_del{};
    for (uintlen_t b = 0; b < nb; ++b)
      for (uintlen_t e = 0; e < ec; ++e) {
        if ((insrow[b] >> e) & 1)
          my_ins.push_back({b, e});
        if ((delrow[b] >> e) & 1)
          my_del.push_back({b, e});
      }
    if (fired_ins != my_ins || fired_del != my_del ||
        cnt.first != uintlen_t(my_ins.size()) ||
        cnt.second != uintlen_t(my_del.size()))
      fail("lcm-engine", seed);
    g_checks++;
    // the coverage walks : every deleted evaluation covered on every
    // walked path
    for (uintlen_t walk = 0; walk < 3; ++walk) {
      std::vector<uint8_t> computed(ec, 0);
      uintlen_t cur = g.entries[g_div.mod(rng(), g.entries.size(), seed)];
      for (uintlen_t step = 0; step < 32; ++step) {
        for (uintlen_t e = 0; e < ec; ++e)
          if ((insrow[cur] >> e) & 1)
            computed[e] = 1;
        for (uintlen_t e = 0; e < ec; ++e)
          if (antloc[cur][e]) {
            if (((delrow[cur] >> e) & 1) && !computed[e])
              fail("lcm-delete-uncovered", seed);
            computed[e] = 1;
          }
        for (uintlen_t e = 0; e < ec; ++e)
          if (!transp[cur][e])
            computed[e] = 0;
        if (g.succs[cur].empty())
          break;
        cur = g.succs[cur][g_div.mod(rng(), g.succs[cur].size(), seed)];
      }
      g_checks++;
    }
    // the degenerate faces : the empty expression space + the empty
    // graph -- the callbacks stay silent
    {
      uintlen_t fired = 0;
      const auto cnt0 = calculate_lazy_code_motion<pi_version_v>(
          g.succs_f, g.preds_f, g.entries, 0,
          [&](uintlen_t, uintlen_t) noexcept { return true; },
          [&](uintlen_t, uintlen_t) noexcept { return true; },
          [&](uintlen_t, uintlen_t) noexcept { ++fired; },
          [&](uintlen_t, uintlen_t) noexcept { ++fired; });
      const traversal_result_t<pi_version_v> z{};
      const auto cntz = calculate_lazy_code_motion<pi_version_v>(
          z, z, g.entries, 4,
          [&](uintlen_t, uintlen_t) noexcept { return true; },
          [&](uintlen_t, uintlen_t) noexcept { return true; },
          [&](uintlen_t, uintlen_t) noexcept { ++fired; },
          [&](uintlen_t, uintlen_t) noexcept { ++fired; });
      if (cnt0.first || cnt0.second || cntz.first || cntz.second || fired)
        fail("lcm-degenerate", seed);
      g_checks++;
    }
  }

  // ( s127w + s127x ) the liveness family -- calculate_block_liveness
  // ( the descending sweep kernel ) vs my ascending-order full sweeps (
  // the fixpoint is order-free ) , then calculate_interference_rows vs
  // my naive set-pair twin + the CSR discipline
  {
    const uintlen_t nb = 2 + uintlen_t(g_div.mod(rng(), 5, seed));
    const uintlen_t nv = uintlen_t(g_div.mod(rng(), 5, seed)); // 0 rides in
    uintlen_t n_sites = 0;
    std::vector<std::pair<uintlen_t, uintlen_t>> block_sites(nb);
    std::vector<std::vector<uintlen_t>> succs_rows(nb);
    for (uintlen_t b = 0; b < nb; ++b) {
      const uintlen_t k = uintlen_t(g_div.mod(rng(), 4, seed));
      for (uintlen_t j = 0; j < k; ++j)
        succs_rows[b].push_back(
            uintlen_t(g_div.mod(rng(), uint64_t(nb) + 2, seed))); // junk ok
      const uintlen_t cnt = 1 + uintlen_t(g_div.mod(rng(), 3, seed));
      block_sites[b] = {n_sites, n_sites + cnt};
      n_sites += cnt;
    }
    std::vector<std::vector<uintlen_t>> args_of_site(n_sites);
    std::vector<uintlen_t> def_of_site(n_sites, none_v);
    std::vector<char> skip_site(n_sites, 0);
    for (uintlen_t i = 0; i < n_sites; ++i) {
      const uintlen_t k = uintlen_t(g_div.mod(rng(), 3, seed));
      for (uintlen_t j = 0; j < k; ++j)
        args_of_site[i].push_back(
            uintlen_t(g_div.mod(rng(), uint64_t(nv) + 2, seed)));
      if (g_div.mod(rng(), 3, seed) == 0)
        def_of_site[i] =
            uintlen_t(g_div.mod(rng(), uint64_t(nv) + 2, seed)); // junk ok
      if (g_div.mod(rng(), 8, seed) == 0)
        skip_site[i] = 1;
    }
    const block_liveness_t liv = calculate_block_liveness<pi_version_v>(
        succs_rows, block_sites, args_of_site, def_of_site, skip_site, nv, 64);
    // the mirror : ascending sweeps to the same fixpoint
    std::vector<std::vector<char>> in(nb, std::vector<char>(nv, 0));
    std::vector<std::vector<char>> out(nb, std::vector<char>(nv, 0));
    for (int round = 0; round < 128; ++round) {
      bool changed = false;
      for (uintlen_t b = 0; b < nb; ++b) {
        std::vector<char> lo(nv, 0);
        for (const uintlen_t s : succs_rows[b]) {
          if (s >= nb)
            continue;
          for (uintlen_t v = 0; v < nv; ++v)
            lo[v] = char(lo[v] | in[s][v]);
        }
        std::vector<char> live = lo;
        for (uintlen_t i = block_sites[b].second; i-- > block_sites[b].first;) {
          if (skip_site[i])
            continue;
          const uintlen_t d = def_of_site[i];
          if (d != none_v && d < nv)
            live[d] = 0;
          for (const uintlen_t vv : args_of_site[i])
            if (vv < nv)
              live[vv] = 1;
        }
        for (uintlen_t v = 0; v < nv; ++v) {
          if (lo[v] != out[b][v]) {
            out[b][v] = lo[v];
            changed = true;
          }
          if (live[v] != in[b][v]) {
            in[b][v] = live[v];
            changed = true;
          }
        }
      }
      if (!changed)
        break;
    }
    if (liv.live_in.size() != nb || liv.live_out.size() != nb)
      fail("liveness-shape", seed);
    for (uintlen_t b = 0; b < nb; ++b)
      for (uintlen_t v = 0; v < nv; ++v)
        if (liv.live_in[b][v] != in[b][v] || liv.live_out[b][v] != out[b][v])
          fail("liveness-engine", seed);
    g_checks++;
    // the zero-patience face : the tables stay all-zero
    const block_liveness_t liv0 = calculate_block_liveness<pi_version_v>(
        succs_rows, block_sites, args_of_site, def_of_site, skip_site, nv, 0);
    for (uintlen_t b = 0; b < nb; ++b)
      for (uintlen_t v = 0; v < nv; ++v)
        if (liv0.live_in[b][v] || liv0.live_out[b][v])
          fail("liveness-cap0", seed);
    g_checks++;
    // ( s127x ) the interference rows : the naive set-pair twin
    std::vector<uintlen_t> entry_defs{};
    {
      const uintlen_t dcount = uintlen_t(g_div.mod(rng(), 4, seed));
      for (uintlen_t k = 0; k < dcount; ++k)
        entry_defs.push_back(
            uintlen_t(g_div.mod(rng(), uint64_t(nv) + 2, seed))); // junk ok
    }
    auto twin = [&](uintlen_t entry_arg) noexcept {
      std::set<std::pair<uintlen_t, uintlen_t>> want{};
      auto edge = [&](uintlen_t a, uintlen_t b) noexcept {
        if (a == b || a >= nv || b >= nv)
          return;
        want.insert({a, b});
        want.insert({b, a});
      };
      if (entry_arg < nb) { // the entry defs : defined before the sites
        std::vector<char> still(liv.live_in[entry_arg]);
        for (const uintlen_t d0 : entry_defs) {
          if (d0 >= nv)
            continue;
          for (uintlen_t u = 0; u < nv; ++u)
            if (still[u] && u != d0)
              edge(d0, u);
          still[d0] = 0;
        }
        // ... and pairwise , always
        for (uintlen_t ai = 0; ai < entry_defs.size(); ++ai)
          for (uintlen_t bi = ai + 1; bi < entry_defs.size(); ++bi)
            edge(uintlen_t(entry_defs[ai]), uintlen_t(entry_defs[bi]));
      }
      for (uintlen_t b = 0; b < nb; ++b) {
        std::vector<char> live = liv.live_out[b];
        for (uintlen_t i = block_sites[b].second; i-- > block_sites[b].first;) {
          if (skip_site[i])
            continue;
          const uintlen_t d = def_of_site[i];
          if (d != none_v && d < nv) {
            for (uintlen_t u = 0; u < nv; ++u)
              if (live[u])
                edge(d, u);
            live[d] = 0;
          }
          for (const uintlen_t vv : args_of_site[i])
            if (vv < nv)
              live[vv] = 1;
        }
      }
      return want;
    };
    const traversal_result_t<pi_version_v> adj =
        calculate_interference_rows<pi_version_v>(block_sites, args_of_site,
                                                  def_of_site, skip_site, liv,
                                                  nv, 0, entry_defs);
    const auto rows = adj.range();
    if (adj.node_count() != nv)
      fail("interference-shape", seed);
    {
      std::set<std::pair<uintlen_t, uintlen_t>> got{};
      for (uintlen_t v = 0; v < nv; ++v) {
        const auto row = rows[v];
        for (uintlen_t k = 0; k + 1 < uintlen_t(row.size()); ++k)
          if (uintlen_t(row[intlen_t(k)]) >= uintlen_t(row[intlen_t(k) + 1]))
            fail("interference-sorted", seed); // ascending + duplicate-free
        for (uintlen_t k = 0; k < uintlen_t(row.size()); ++k)
          got.insert({v, uintlen_t(row[intlen_t(k)])});
      }
      if (got != twin(0))
        fail("interference-twin", seed);
      g_checks++;
    }
    // the junk-entry face : the entry-def section skipped entirely
    const traversal_result_t<pi_version_v> adjj =
        calculate_interference_rows<pi_version_v>(block_sites, args_of_site,
                                                  def_of_site, skip_site, liv,
                                                  nv, nb + 3, entry_defs);
    {
      std::set<std::pair<uintlen_t, uintlen_t>> got{};
      const auto rowsj = adjj.range();
      for (uintlen_t v = 0; v < nv; ++v)
        for (const uintlen_t u : rowsj[v])
          got.insert({v, u});
      if (got != twin(nb + 3))
        fail("interference-junk-entry", seed);
      g_checks++;
    }
  }

  // ( s127y ) calculate_dominator_scoped_memo_hits -- the scoped table
  // vs my depth-ordered mirror ( the visible entries = the dominator
  // path , the first match = the shallowest block -- a per-query scan ,
  // no stack , no scoping ) , the junk site ids + the all-transparent
  // face
  {
    const uintlen_t nb = 1 + uintlen_t(g_div.mod(rng(), 8, seed));
    const uintlen_t n_sites = uintlen_t(g_div.mod(rng(), 16, seed)); // 0 in
    std::vector<uintlen_t> idom(nb, none_v);
    for (uintlen_t b = 1; b < nb; ++b)
      idom[b] = uintlen_t(g_div.mod(rng(), b, seed));
    const auto dom_forest =
        make_dominator_forest_given_dominators<pi_version_v>(idom);
    std::vector<std::vector<uintlen_t>> sites_of_block(nb);
    {
      uintlen_t ord = 0;
      for (uintlen_t b = 0; b < nb && ord < n_sites; ++b) {
        const uintlen_t cnt = uintlen_t(g_div.mod(rng(), 4, seed));
        for (uintlen_t k = 0; k < cnt && ord < n_sites; ++k, ++ord)
          sites_of_block[b].push_back(ord);
      }
      for (; ord < n_sites; ++ord)
        sites_of_block[0].push_back(ord);
      for (uintlen_t b = 0; b < nb; ++b)
        if (g_div.mod(rng(), 5, seed) == 0)
          sites_of_block[b].push_back(n_sites + 7); // the junk site ids
    }
    const uintlen_t n_keys = 1 + uintlen_t(g_div.mod(rng(), 4, seed));
    const uintlen_t n_vals = 1 + uintlen_t(g_div.mod(rng(), 6, seed));
    std::vector<cse_query_t> queries(n_sites);
    std::vector<std::vector<uintlen_t>> key_args_of_site(n_sites);
    for (uintlen_t s = 0; s < n_sites; ++s) {
      queries[s].key_a = uintlen_t(g_div.mod(rng(), n_keys, seed));
      queries[s].key_b = uintlen_t(g_div.mod(rng(), 2, seed));
      queries[s].val = uintlen_t(g_div.mod(rng(), n_vals, seed));
      queries[s].eligible = g_div.mod(rng(), 4, seed) != 0;
      const uintlen_t arity = uintlen_t(g_div.mod(rng(), 3, seed));
      for (uintlen_t k = 0; k < arity; ++k)
        key_args_of_site[s].push_back(uintlen_t(g_div.mod(rng(), 4, seed)));
    }
    const auto hits = calculate_dominator_scoped_memo_hits<pi_version_v>(
        dom_forest, sites_of_block, key_args_of_site, queries);
    // my mirror : the dom depths + the per-query dominator-path scan
    std::vector<uintlen_t> depth(nb, 0);
    for (uintlen_t b = 1; b < nb; ++b)
      depth[b] = depth[idom[b]] + 1;
    auto dominates = [&](uintlen_t d, uintlen_t x) noexcept {
      while (x != none_v) {
        if (x == d)
          return true;
        x = (x == 0) ? none_v : idom[x];
      }
      return false;
    };
    struct ent_t {
      uintlen_t key_a{}, key_b{}, val{}, site{}, block{}, dep{};
      std::vector<uintlen_t> args{};
    };
    std::vector<ent_t> table{};
    std::vector<cse_hit_t> ref_hits(n_sites);
    for (uintlen_t d = 0; d < nb; ++d) // the dom depths ascending
      for (uintlen_t b = 0; b < nb; ++b) {
        if (depth[b] != d)
          continue;
        for (const uintlen_t s : sites_of_block[b]) {
          if (s >= n_sites)
            continue; // the junk ids : not this table 's business
          if (!queries[s].eligible)
            continue; // transparent : the quiet miss
          const ent_t *pick = nullptr;
          for (const ent_t &e : table) {
            if (e.key_a != queries[s].key_a || e.key_b != queries[s].key_b ||
                e.args != key_args_of_site[s])
              continue;
            if (!dominates(e.block, b))
              continue; // out of scope at this query
            if (!pick || e.dep < pick->dep)
              pick = &e; // the first match : the shallowest block
          }
          if (pick) {
            ref_hits[s] = {true, pick->val, pick->site};
          } else {
            ent_t e{};
            e.key_a = queries[s].key_a;
            e.key_b = queries[s].key_b;
            e.val = queries[s].val;
            e.site = s;
            e.block = b;
            e.dep = d;
            e.args = key_args_of_site[s];
            table.push_back(std::move(e));
          }
        }
      }
    for (uintlen_t s = 0; s < n_sites; ++s)
      if (hits[s] != ref_hits[s])
        fail("cse-memo-hits", seed);
    g_checks++;
    // the dominance contract : every hit 's entry block dominates the
    // query site 's block
    std::vector<uintlen_t> site_block(n_sites, none_v);
    for (uintlen_t b = 0; b < nb; ++b)
      for (const uintlen_t s : sites_of_block[b])
        if (s < n_sites)
          site_block[s] = b;
    for (uintlen_t s = 0; s < n_sites; ++s)
      if (hits[s].found && site_block[s] != none_v &&
          (site_block[hits[s].site] == none_v ||
           !dominates(site_block[hits[s].site], site_block[s])))
        fail("cse-memo-dominance", seed);
    g_checks++;
    // the all-transparent face : every site a quiet miss
    {
      std::vector<cse_query_t> q2(n_sites);
      for (auto &q : q2)
        q.eligible = false;
      const auto hits2 = calculate_dominator_scoped_memo_hits<pi_version_v>(
          dom_forest, sites_of_block, key_args_of_site, q2);
      for (const cse_hit_t &h : hits2)
        if (h.found || h.val || h.site)
          fail("cse-all-transparent", seed);
      g_checks++;
    }
  }

  // ( s127z ) calculate_fixpoint_rounds -- the cse spelling of the
  // driver : the rounds that changed something , the quiet round
  // uncounted , the cap respected
  {
    const uintlen_t noisy = uintlen_t(g_div.mod(rng(), 5, seed)); // 0 in
    const uintlen_t cap = uintlen_t(g_div.mod(rng(), 12, seed));  // 0 in
    uintlen_t calls = 0;
    const uintlen_t ran = calculate_fixpoint_rounds<pi_version_v>(
        [&](uintlen_t) noexcept {
          ++calls;
          return uintlen_t(calls) <= noisy;
        },
        cap);
    if (ran != std::min(noisy, cap) || calls != std::min(noisy + 1, cap))
      fail("cse-fixpoint-rounds", seed);
    g_checks++;
  }

  // ( s127aa ) calculate_block_frequencies -- the saturating worklist
  // fixpoint vs my plain jacobi ( the least fixpoint of the same
  // equation , my own __int128 saturating arithmetic ) , the
  // no-entries + the tiny-cap boards
  {
    fuzz_graph_t g = make_fuzz_graph(rng, seed, 2, 9, 3);
    std::vector<uintlen_t> mult(g.succs_f.edge_count());
    for (uintlen_t e = 0; e < g.succs_f.edge_count(); ++e)
      mult[e] = uintlen_t(g_div.mod(rng(), 3, seed)); // 0 rides in
    const uintlen_t entry_weight = 1 + uintlen_t(g_div.mod(rng(), 20, seed));
    const uintlen_t cap = 60 + uintlen_t(g_div.mod(rng(), 200, seed));
    auto mult_cb = [&](edge_id_t<pi_version_v> e) noexcept {
      return mult[e.index];
    };
    auto jacobi = [&](const auto &mcb, uintlen_t ew, uintlen_t c,
                      const std::vector<uintlen_t> &entries) {
      auto sat_add = [&](uintlen_t a, uintlen_t b) noexcept -> uintlen_t {
        const unsigned __int128 s = (unsigned __int128)a + b;
        return uintlen_t(s > c ? c : (uintlen_t)s);
      };
      auto sat_mul = [&](uintlen_t a, uintlen_t b) noexcept -> uintlen_t {
        const unsigned __int128 p = (unsigned __int128)a * b;
        return uintlen_t(p > c ? c : (uintlen_t)p);
      };
      std::vector<uintlen_t> want(g.n, 0);
      for (bool moving = true; moving;) {
        moving = false;
        std::vector<uintlen_t> next(g.n, 0);
        const auto eids = g.succs_f.edge_range();
        for (uintlen_t u = 0; u < g.n; ++u) {
          if (!want[u])
            continue;
          for (const auto eid : eids[u])
            next[eid.to] = sat_add(next[eid.to], sat_mul(want[u], mcb(eid)));
        }
        for (const uintlen_t en : entries)
          if (en < g.n)
            next[en] = sat_add(next[en], ew);
        for (uintlen_t b = 0; b < g.n; ++b)
          if (next[b] != want[b]) {
            want[b] = next[b];
            moving = true;
          }
      }
      return want;
    };
    const auto freq = calculate_block_frequencies<pi_version_v>(
        g.entries, entry_weight, g.succs_f, mult_cb, cap);
    if (freq != jacobi(mult_cb, entry_weight, cap, g.entries))
      fail("block-frequencies", seed);
    g_checks++;
    // the no-entries face : the whole board stays dark
    {
      const std::vector<uintlen_t> no_entries{};
      const auto fz = calculate_block_frequencies<pi_version_v>(
          no_entries, entry_weight, g.succs_f, mult_cb, cap);
      for (const uintlen_t x : fz)
        if (x)
          fail("block-frequencies-no-entries", seed);
      g_checks++;
    }
    // the zero-multiplier + tiny-cap face
    {
      const auto zero_cb = [](edge_id_t<pi_version_v>) noexcept {
        return uintlen_t(0);
      };
      const auto f1 = calculate_block_frequencies<pi_version_v>(
          g.entries, 3, g.succs_f, zero_cb, 1);
      if (f1 != jacobi(zero_cb, 3, 1, g.entries))
        fail("block-frequencies-tiny-cap", seed);
      g_checks++;
    }
  }

  // ( s127ab ) solve_forward -- the widening driver : the narrow-0
  // face verified as an exact fixpoint ( the hull + transfer
  // identities ) , the narrow face verified by concrete execution (
  // every walked value inside its box -- the widen / narrow soundness ) ,
  // the empty boards
  {
    const uintlen_t nb = 2 + uintlen_t(g_div.mod(rng(), 5, seed));
    const uintlen_t nv = 1 + uintlen_t(g_div.mod(rng(), 2, seed));
    const uintlen_t entry = 0;
    std::vector<std::vector<uintlen_t>> preds(nb);
    for (uintlen_t b = 1; b < nb; ++b) {
      const uintlen_t k = 1 + uintlen_t(g_div.mod(rng(), 2, seed));
      for (uintlen_t j = 0; j < k; ++j)
        preds[b].push_back(uintlen_t(g_div.mod(rng(), uint64_t(nb), seed)));
    }
    if (nb > 1)
      preds[1].push_back(1); // the self loop : the widening face
    std::vector<std::vector<uintlen_t>> succs(nb);
    for (uintlen_t b = 0; b < nb; ++b)
      for (const uintlen_t p : preds[b])
        if (p < nb)
          succs[p].push_back(b);
    std::vector<int64_t> delta((size_t)(nb)*size_t(nv), 0);
    for (auto &d : delta)
      d = int64_t(g_div.mod(rng(), 9, seed)) - 4;
    struct ai_cb_t {
      uintlen_t nv{};
      const std::vector<int64_t> *delta{};
      void entry_top(std::vector<iv_t> &st) const noexcept {
        for (uintlen_t v = 0; v < nv; ++v)
          st[v] = iv_t{0, 8, false};
      }
      void refine_edge(uintlen_t, uintlen_t,
                       std::vector<iv_t> &) const noexcept {}
      void phi_join(uintlen_t, std::vector<iv_t> &, const iv_t *,
                    uintlen_t) const noexcept {}
      void transfer(uintlen_t b, std::vector<iv_t> &st) const noexcept {
        for (uintlen_t v = 0; v < nv; ++v)
          if (!st[v].bot) {
            if (st[v].lo != INT64_MIN)
              st[v].lo += (*delta)[size_t(b) * nv + v];
            if (st[v].hi != INT64_MAX)
              st[v].hi += (*delta)[size_t(b) * nv + v];
          }
      }
    } cb{nv, &delta};
    std::vector<char> widen_at(nb, 1); // widen everywhere : convergence
    // the narrow-0 face : the exact fixpoint identities -- checked ONLY
    // when the driver CONVERGED . the contract 's own split : converged
    // == false is the give-up state and " the caller must treat them as
    // sound TOP " -- the give-up tables are mid-oscillation snapshots ,
    // NOT a fixpoint and NOT a promised containment ( pre-fix the
    // non-sticky widening drove ordinary multi-block cycles onto that
    // give-up path -- the sticky hull fixed it , see the banner ) . on
    // a converged run the identities DO hold even when widening fired :
    // the last round 's recomputed hull equals the stored widened
    // state , widened bounds propagate around the cycle and reproduce
    // themselves .
    const ai_result_t<pi_version_v> R = solve_forward<pi_version_v>(
        nb, nv, preds, widen_at, entry, 16, 16, 0, cb);
    if (!R.converged)
      fail("ai-converged", seed); // the sticky hull ( the banner ) rides
    if (R.converged)
      for (uintlen_t b = 0; b < nb; ++b) {
        std::vector<iv_t> st_hull(nv, iv_t{0, 0, true});
        for (const uintlen_t p : preds[b]) {
          std::vector<iv_t> edge(nv);
          for (uintlen_t v = 0; v < nv; ++v)
            edge[v] = R.exit_[size_t(p) * nv + v];
          for (uintlen_t v = 0; v < nv; ++v)
            st_hull[v] = iv_join(st_hull[v], edge[v]);
        }
        if (b == entry)
          cb.entry_top(st_hull); // the entry rule replaces the hull
        for (uintlen_t v = 0; v < nv; ++v)
          if (!iv_equal(st_hull[v], R.entry[size_t(b) * nv + v]))
            fail("ai-fixpoint-entry", seed);
        cb.transfer(b, st_hull);
        for (uintlen_t v = 0; v < nv; ++v)
          if (!iv_equal(st_hull[v], R.exit_[size_t(b) * nv + v]))
            fail("ai-fixpoint-exit", seed);
      }
    g_checks++;
    // the narrow face + the concrete containment oracle -- the walk
    // rides the converged gate too : the give-up tables are not a
    // promised containment ( the contract 's sound TOP fallback ) .
    const ai_result_t<pi_version_v> R2 = solve_forward<pi_version_v>(
        nb, nv, preds, widen_at, entry, 16, 16, 2, cb);
    if (!R2.converged)
      fail("ai-converged-narrow", seed); // the sticky hull ( the banner )
    if (R2.converged)
      for (uintlen_t walk = 0; walk < 4; ++walk) {
        std::vector<int64_t> x(nv, 0);
        for (uintlen_t v = 0; v < nv; ++v)
          x[v] = int64_t(g_div.mod(rng(), 9, seed)); // inside entry_top
        uintlen_t cur = entry;
        for (uintlen_t step = 0; step < 24; ++step) {
          for (uintlen_t v = 0; v < nv; ++v) {
            const iv_t &box = R2.entry[size_t(cur) * nv + v];
            if (box.bot || x[v] < box.lo || x[v] > box.hi)
              fail("ai-sound-entry", seed);
          }
          for (uintlen_t v = 0; v < nv; ++v)
            x[v] += delta[size_t(cur) * nv + v];
          for (uintlen_t v = 0; v < nv; ++v) {
            const iv_t &box = R2.exit_[size_t(cur) * nv + v];
            if (box.bot || x[v] < box.lo || x[v] > box.hi)
              fail("ai-sound-exit", seed);
          }
          if (succs[cur].empty())
            break;
          cur = succs[cur][g_div.mod(rng(), succs[cur].size(), seed)];
        }
        g_checks++;
      }
    // the empty boards
    const ai_result_t<pi_version_v> R0 =
        solve_forward<pi_version_v>(0, nv, preds, widen_at, entry, 4, 4, 0, cb);
    if (!R0.entry.empty() || !R0.exit_.empty() || R0.converged)
      fail("ai-empty-board", seed);
    const ai_result_t<pi_version_v> Rv0 =
        solve_forward<pi_version_v>(nb, 0, preds, widen_at, entry, 4, 4, 0, cb);
    if (!Rv0.entry.empty() || !Rv0.exit_.empty() || Rv0.converged)
      fail("ai-empty-vars", seed);
    g_checks++;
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
inline int run_test_graph_fuzz_opt_s127_opt_bits_a(int argc, char **argv) {
  namespace fn = graph_fuzz_detail_ns::fuzz_ns;
  return graph_fuzz_detail_ns::run_fuzz_seat_main(
      argc, argv, "s127_opt_bits_a",
      [](fn::fuzz_state_t &st) { fn::s127_opt_bits_a(st); });
}
} // namespace mjz::graph_ns::test_ns

#endif
