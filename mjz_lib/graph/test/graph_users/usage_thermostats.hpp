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
#ifndef MJZ_GRAPH_USERS_USAGE_THERMOSTATS_FILE_
#define MJZ_GRAPH_USERS_USAGE_THERMOSTATS_FILE_

/* UX-study file ( task "thermostats" ) : the smart-home heating audit with
   mjz::graph_ns::opt_ns 's interval abstract-interpretation family (
   ai.hpp 's solve_forward driver over interval.hpp 's iv_t lattice ) ,
   written by a FIRST-TIME user of the library ( no session context , only
   QUICKSTART.md + ALGO.md + the headers ) . Plain user code on purpose --
   no macros , no main() .

   THE HOUSE ( all expectations hand-derived FIRST , below , before any
   library call was run -- the pins quote these derivations ) :
     b0  WEATHER     the entry block : every room starts at the forecast
                     interval [10,26] degC ( no concrete input ) .
     b1  LIVING      the program ( on t_living ) : clamp[18,24] ( the
                     comfort cut-off ) , +2 ( the fireplace boost ) ,
                     clamp[19,23] ( the evening cut-off ) .
     b2  BEDROOM     the program ( on t_bed ) : clamp[16,22] ( the night
                     window ) , -1 ( the night setback ) , clamp[16,21] .
     b3  KITCHEN     the program ( on t_kitchen ) : clamp[17,27] ( the
                     pre-heat window ) , *2 ( the oven blast ) ,
                     clamp[20,30] ( the extractor valve ) .
     b4  MANIFOLD    the corridor's intake : mixes the two room ducts ,
                     t_corridor = ( t_living + t_bed ) / 2 .
     b5  JUNCTION    the audit's reading point behind the crawl space :
                     every transit costs -4 deg .
   Duct facts ( the edge policy , refine_edge ) : each duct carries ONLY
   its source room's own temperature -- the other rooms' values are dead
   on that duct ( iv_t{0,0,true} = the lattice's BOTTOM = " no value " )
   . The stuck economizer damper adds the self edge b5->b5 : the corridor
   's own exhaust re-enters through the uninsulated crawl space , -4 per
   pass . The rooms are IDENTICAL in both audits -- only the pred rows
   ( the stuck damper ) and the patience differ .

   HAND DERIVATION , audit 1 ( damper CLOSED -- the straight chain ) :
     ambient [10,26]
     living   : [10,26] -clamp[18,24]-> [18,24] -+2-> [20,26]
                -clamp[19,23]-> [20,23]
     bedroom  : [10,26] -clamp[16,22]-> [16,22] ---1-> [15,21]
                -clamp[16,21]-> [16,21]
     kitchen  : [10,26] -clamp[17,27]-> [17,27] -*2-> [34,54]
                -clamp[20,30]-> [30,30]   ( a POINT : every concrete value
                is >= 34 > 30 , the valve pins it at exactly 30 )
     manifold : ([20,23] + [16,21]) / 2 = [36,44]/2 = [18,22]  ( even
                sums , the halves are exact )
     junction : [18,22] --4-> [14,18]   ( one crawl-space transit )
     and the kitchen's value at the manifold is BOTTOM ( the extractor
     vents outside : no arrival on any duct ) -- BOTTOM , not top .

   HAND DERIVATION , audit 2 ( damper STUCK OPEN -- the feedback loop ) :
     the plain recurrence at the junction is  E' = hull( [18,22] , E-4 ) :
        E0=[18,22]  E1=[14,22]  E2=[10,22]  E3=[6,22]  E4=[2,22] ...
     the lo walks 18,14,10,6,2 ( -4 a round , NO fixpoint -- exhausting
     int64 would take ~2.3e18 rounds ) : this is where it diverges
     without widening . The hi stays pinned at 22 ( the -4 only lowers
     values , never the hull 's max ) .
     WITH widen_at on the loop header b5 : after 3 plain rounds the
     entry is [10,22] ; the widening step sees st.lo=6 < old.lo=10 and
     sends lo to INT64_MIN -- the iv_t{INT64_MIN,INT64_MAX,false} TOP
     sentinel 's lo ( the header 's convention : TOP is the default iv_t
     with bot FALSE ; BOTTOM is {0,0,true} ) . hi does NOT grow
     ( 22 == 22 ) so it stays EXACT . Predicted widened fixpoint :
        entry[b5] t_corridor = { INT64_MIN , 22 } ,  exit = { INT64_MIN , 18 }
     and the narrowed bounds ( 2 narrowing rounds ) : UNCHANGED -- a
     genuinely divergent side has no finite bound to recover , and
     iv_narrow only tightens soundly . The give-up face ( no widening
     points , patience 3+0 ) must stop with converged==false holding my
     manual E2 = [10,22] . The four rooms' own bounds are IDENTICAL to
     audit 1 : the loop touches only the corridor variable .

   First-timer trail notes ( kept where they were hit ) :
     * neither "ai_ns" nor "iv_ns" exists as a C++ namespace . The
       banners speak of them ( interval.hpp : " iv_ns: the interval
       lattice ... the ai_ns DRIVER lives in ai.hpp " ) and the task
       brief itself said iv_t lives in mjz::graph_ns::opt_ns::iv_ns ,
       but everything is FLAT in mjz::graph_ns::opt_ns . I alias that
       one namespace under the banner 's own name below .
     * the driver holds the callback as const CB& -- the four methods
       must be CONST . My deliberate probe of a non-const callback :
         error: passing 'const bad_cb_t' as 'this' argument discards
         qualifiers [-fpermissive]   ( at  cb.refine_edge(p,b,edge) )
     * the noexcept rule is DOC-ONLY in this family : solve_forward
       carries no requires-clause on CB ( unlike the search family ) ,
       and a const-but-not-noexcept callback COMPILES AND RUNS ( probed
       ) -- it would just terminate if it ever threw , inside the
       noexcept driver . Marked noexcept on the doc 's word .
     * the result members are entry ( no underscore ) and exit_ (
       trailing underscore ) -- the naming slip the catalog admits to .
     * widen_at needs .size() + operator[] ( std::vector<char> works )
       and the callback row is std::vector<iv_t> -- none of this is
       spelled in any signature anywhere ; it is inferred from the
       driver 's call sites .
*/

#include "../../opt/ai.hpp"       // the driver: solve_forward + edge_state_at
#include "../../opt/interval.hpp" // the interval lattice: iv_t + hull/meet

namespace thermostats_usage {

namespace ai_ns = ::mjz::graph_ns::opt_ns; // trail note: the banners' name
using ai_ns::iv_equal; // my pins use the library's own comparator
using ai_ns::iv_join;  // my oracle uses the library's own hull
using ai_ns::iv_t;
using mjz::uintlen_t;

/* ---- my op semantics ( the client owns the transfer math ) ------------
   Every op is the EXACT image of a monotone concrete op , with SATURATING
   add/mul : a widened bound can sit at INT64_MIN/INT64_MAX and plain
   int64 arithmetic there would be UB , so the ops saturate ( the honest
   client-side price of the sentinel convention ) . The demo 's
   multipliers are positive ; a negative-k client wants the sign-flipping
   twin of t_mul . */
inline int64_t sat_add(int64_t x, int64_t k) noexcept {
  if (k > 0 && x > INT64_MAX - k)
    return INT64_MAX;
  if (k < 0 && x < INT64_MIN - k)
    return INT64_MIN;
  return x + k;
}
inline int64_t sat_mul_pos(int64_t x, int64_t k) noexcept { // k > 0
  if (x > 0 && x > INT64_MAX / k)
    return INT64_MAX;
  if (x < 0 && x < INT64_MIN / k)
    return INT64_MIN;
  return x * k;
}
inline iv_t t_add(iv_t a, int64_t k) noexcept {
  if (a.bot)
    return a;
  return {sat_add(a.lo, k), sat_add(a.hi, k), false};
}
inline iv_t t_mul(iv_t a, int64_t k) noexcept { // k > 0 : monotone
  if (a.bot)
    return a;
  return {sat_mul_pos(a.lo, k), sat_mul_pos(a.hi, k), false};
}
inline iv_t t_clamp(iv_t a, int64_t lo, int64_t hi) noexcept {
  if (a.bot)
    return a;
  // clamp is monotone : the image is [f(lo),f(hi)] -- NOT the naive
  // [max(a.lo,lo),min(a.hi,hi)] , which goes EMPTY when the interval
  // straddles a narrower window ( the oven 's valve pinned a POINT ) .
  const auto f = [](int64_t x, int64_t l, int64_t h) noexcept -> int64_t {
    return x < l ? l : (x > h ? h : x);
  };
  return {f(a.lo, lo, hi), f(a.hi, lo, hi), false};
}
inline iv_t t_mix(iv_t a, iv_t b) noexcept { // the average , floor halves
  if (a.bot || b.bot)
    return iv_t{0, 0, true};
  return {sat_add(a.lo, b.lo) >> 1, sat_add(a.hi, b.hi) >> 1, false};
}

// "[lo,hi]" / "bot" -- the readable form of one lattice cell
inline std::string iv_str(const iv_t &x) {
  if (x.bot)
    return "bot";
  char b[48];
  std::snprintf(b, sizeof b, "[%lld,%lld]", (long long)x.lo, (long long)x.hi);
  return std::string(b);
}
// " [a,b] [c,d] ..." -- one block's row of the nb*nv table
inline std::string row_str(const std::vector<iv_t> &tab, uintlen_t off,
                           uintlen_t n) {
  std::string s;
  for (uintlen_t v = 0; v < n; ++v) {
    s += ' ';
    s += iv_str(tab[(size_t)(off + v)]);
  }
  return s;
}

/* ---- the house's callback set ( ONE policy , both audits ) -------------
   entry_top : the weather -- every room starts at the forecast interval .
   refine_edge : the duct facts ( the kills -- only the source room 's own
   temperature is live on its duct ) . phi_join : the manifold has no
   phis -- the driver 's own hull over the refined pred exits IS the whole
   phi rule for this house . transfer : the four control programs . */
struct duct_cb_t {
  static constexpr int64_t AMB_LO = 10, AMB_HI = 26; // the forecast

  void entry_top(std::vector<iv_t> &st) const noexcept {
    for (auto &x : st)
      x = iv_t{AMB_LO, AMB_HI, false};
  }
  void refine_edge(uintlen_t p, uintlen_t b,
                   std::vector<iv_t> &st) const noexcept {
    const iv_t bottom{0, 0, true};
    if (p == 1 && b == 4) { // the living duct feeds the manifold
      st[1] = st[2] = st[3] = bottom;
    } else if (p == 2 && b == 4) { // the bedroom duct feeds the manifold
      st[0] = st[2] = st[3] = bottom;
    } else if (p == 5 && b == 5) { // the crawl-space return : corridor air
      st[0] = st[1] = st[2] = bottom;
    } // every other edge carries the full state verbatim ( no fact )
  }
  void phi_join(uintlen_t, std::vector<iv_t> &, const iv_t *,
                uintlen_t) const noexcept {} // no phis in this house
  void transfer(uintlen_t b, std::vector<iv_t> &st) const noexcept {
    switch (b) {
    case 1: // living : comfort clamp , fireplace +2 , evening cut-off
      st[0] = t_clamp(st[0], 18, 24);
      st[0] = t_add(st[0], +2);
      st[0] = t_clamp(st[0], 19, 23);
      break;
    case 2: // bedroom : night clamp , setback -1 , safety clamp
      st[1] = t_clamp(st[1], 16, 22);
      st[1] = t_add(st[1], -1);
      st[1] = t_clamp(st[1], 16, 21);
      break;
    case 3: // kitchen : pre-heat clamp , oven *2 , extractor valve
      st[2] = t_clamp(st[2], 17, 27);
      st[2] = t_mul(st[2], 2);
      st[2] = t_clamp(st[2], 20, 30);
      break;
    case 4: // the manifold : the mix of the two ducts
      st[3] = t_mix(st[0], st[1]);
      break;
    case 5: // the junction : the crawl-space transit costs -4
      st[3] = t_add(st[3], -4);
      break;
    default:
      break; // b0 : the weather itself -- no ops
    }
  }
};

inline int run_thermostats() {
  int failures = 0;
  const auto pin = [&failures](bool ok, const std::string &fact) {
    std::printf("  [%s] %s\n", ok ? "PASS" : "FAIL", fact.c_str());
    if (!ok)
      ++failures;
  };

  const uintlen_t nb = 6, nv = 4; // blocks b0..b5 ; vars t_liv,bed,kit,cor
  const duct_cb_t cb{};
  const std::vector<std::vector<uintlen_t>> preds_chain{
      {}, {0}, {0}, {0}, {1, 2}, {4}}; // damper closed
  const std::vector<std::vector<uintlen_t>> preds_loop{
      {}, {0}, {0}, {0}, {1, 2}, {4, 5}};    // + the self edge b5->b5
  const std::vector<char> widen_none(nb, 0); // no widening points
  const std::vector<char> widen_loop{0, 0, 0, 0, 0, 1}; // b5 = loop header
  const uintlen_t E5 = 5 * nv; // b5's row offset in the flat tables

  std::printf("=== thermostats: the smart-home heating audit (first-time "
              "user of mjz::graph_ns::opt_ns) ===\n");

  /* ---- audit 1 : damper closed -- the straight chain ------------------
     The blocks are in ascending topological order , so one live sweep +
     one quiet sweep must converge with NO widening ( widen_at is empty
     anyway -- nothing to widen in a DAG ) . Pins quote the hand rows in
     the banner above . */
  std::printf("--- audit 1: damper closed -- the straight chain, exact "
              "bounds by hand ---\n");
  const auto R1 =
      ai_ns::solve_forward(nb, nv, preds_chain, widen_none, 0, 8, 4, 0, cb);
  {
    pin(R1.converged,
        "A0 chain build: 6 blocks x 4 vars, solve_forward converged == "
        "true (one live sweep + one quiet sweep, plain rounds only)");
    pin(ai_ns::iv_equal(R1.exit_[1 * nv + 0], iv_t{20, 23, false}),
        "A1 living room == [20,23]: hand clamp[18,24] -> +2 -> "
        "clamp[19,23] on ambient [10,26]");
    pin(ai_ns::iv_equal(R1.exit_[2 * nv + 1], iv_t{16, 21, false}),
        "A2 bedroom == [16,21]: hand clamp[16,22] -> -1 -> clamp[16,21]");
    pin(ai_ns::iv_equal(R1.exit_[3 * nv + 2], iv_t{30, 30, false}),
        "A3 kitchen == [30,30] EXACTLY: hand clamp[17,27] -> *2 -> "
        "clamp[20,30] -- every value lands on 30, the valve pins a point");
    pin(ai_ns::iv_equal(R1.exit_[4 * nv + 3], iv_t{18, 22, false}),
        "A4 the manifold mix == [18,22]: hand ([20,23]+[16,21])/2 = "
        "[36,44]/2, even sums");
    pin(ai_ns::iv_equal(R1.exit_[5 * nv + 3], iv_t{14, 18, false}),
        "A5 reported corridor == [14,18]: the mix one crawl-space transit "
        "later, -4");
    pin(ai_ns::iv_equal(R1.exit_[5 * nv + 0], iv_t{20, 23, false}) &&
            ai_ns::iv_equal(R1.exit_[5 * nv + 1], iv_t{16, 21, false}),
        "A6 the report reads the rooms intact: living [20,23] and bedroom "
        "[16,21] arrive at the junction unchanged");
    pin(R1.exit_[4 * nv + 2].bot && R1.exit_[5 * nv + 2].bot,
        "A7 the kitchen is BOTTOM at the manifold and the junction (bot == "
        "true: the extractor vents outside, no arrival -- not top)");
    std::printf("      audit 1 exit rows:%s%s%s%s%s%s\n",
                row_str(R1.exit_, 0, nv).c_str(),
                row_str(R1.exit_, nv, nv).c_str(),
                row_str(R1.exit_, 2 * nv, nv).c_str(),
                row_str(R1.exit_, 3 * nv, nv).c_str(),
                row_str(R1.exit_, 4 * nv, nv).c_str(),
                row_str(R1.exit_, 5 * nv, nv).c_str());
  }

  /* ---- audit 2 : the damper stuck open -- the feedback loop ------------
     My own divergence oracle FIRST ( the plain recurrence the driver
     runs before widening ) , then the give-up face , then the widened
     fixpoint . */
  std::printf("--- audit 2: economizer damper stuck open -- the feedback "
              "loop ---\n");
  // B0 : MY oracle -- five manual iterations of E' = hull(mix, E-4)
  iv_t E{18, 22, false};
  const iv_t mix{18, 22, false};
  bool walk_ok = true;
  std::string los{"18"};
  for (int k = 1; k <= 4; ++k) {
    E = iv_join(mix, t_add(E, -4));
    walk_ok = walk_ok && iv_equal(E, iv_t{18 - 4 * k, 22, false});
    los += '>';
    los += std::to_string(18 - 4 * k);
  }
  pin(walk_ok, "B0 my manual divergence oracle: the plain recurrence "
               "walks lo " +
                   los +
                   " ( -4 a round , hi pinned at 22 -- "
                   "no fixpoint , this is where it diverges without "
                   "widening )");

  // B1 : the give-up face -- patience 3 plain rounds , NO widening
  // points : converged == false , holding my manual E2
  const auto Rg = ai_ns::solve_forward(nb, nv, preds_loop, std::vector<char>{},
                                       0, 3, 0, 0, cb);
  pin(!Rg.converged,
      "B1 the give-up face: no widening points + patience 3+0 -> "
      "converged == false (the runaway loop honestly reported)");
  pin(ai_ns::iv_equal(Rg.entry[E5 + 3], iv_t{10, 22, false}),
      "B2 the driver's last plain state == my manual E2 [10,22] -- the "
      "library's pre-widening phase walks MY recurrence (witnessed)");

  // B2..B8 : the widened fixpoint ( widen at the loop header b5 )
  const auto R2 =
      ai_ns::solve_forward(nb, nv, preds_loop, widen_loop, 0, 3, 4, 2, cb);
  const iv_t widened{INT64_MIN, 22, false};
  pin(R2.converged,
      "B3 widened run: converged == true (3 plain rounds + the widening "
      "step + 1 quiet sweep)");
  pin(R2.entry[E5 + 3].lo == INT64_MIN && R2.entry[E5 + 3].hi == 22 &&
          !R2.entry[E5 + 3].bot,
      "B4 the widened loop-header entry: lo == INT64_MIN (the TOP "
      "sentinel's lo, bot stays FALSE -- not the {0,0,true} bottom) , hi "
      "== 22 EXACT (the growing side alone is sent to the sentinel)");
  pin(ai_ns::iv_equal(R2.exit_[E5 + 3], iv_t{INT64_MIN, 18, false}),
      "B5 the junction exit == {INT64_MIN,18}: the leak -4 off the "
      "widened bound, saturating at the sentinel");
  pin(ai_ns::iv_equal(R2.exit_[1 * nv + 0], iv_t{20, 23, false}) &&
          ai_ns::iv_equal(R2.exit_[2 * nv + 1], iv_t{16, 21, false}) &&
          ai_ns::iv_equal(R2.exit_[3 * nv + 2], iv_t{30, 30, false}),
      "B6 the four rooms' bounds are UNCHANGED vs audit 1 (living "
      "[20,23], bedroom [16,21], kitchen [30,30]): the loop blows up "
      "only the corridor's own variable");
  pin(ai_ns::iv_equal(R2.entry[E5 + 3], widened) &&
          ai_ns::iv_equal(R2.exit_[E5 + 3], iv_t{INT64_MIN, 18, false}),
      "B7 narrowing (2 rounds) keeps {INT64_MIN,22}: no spurious "
      "tightening -- a genuinely divergent side has no finite bound to "
      "recover, iv_narrow only tightens soundly");
  pin(E.lo >= R2.entry[E5 + 3].lo && E.hi <= R2.entry[E5 + 3].hi,
      "B8 soundness containment: my manual E4 [2,22] ⊆ the widened "
      "entry {INT64_MIN,22} -- every hand-iterated state lies inside "
      "the fixpoint the library reported");
  std::printf("      widened entry[b5]:%s   exit[b5]:%s\n",
              row_str(R2.entry, E5, nv).c_str(),
              row_str(R2.exit_, E5, nv).c_str());

  /* ---- the per-edge query face ( edge_state_at ) ----------------------
     The same callback set the driver ran , reused read-only . */
  std::printf("--- the edge queries ( edge_state_at , the same callback "
              "set ) ---\n");
  {
    const auto duct = ai_ns::edge_state_at(R1, nv, 1, 4, cb);
    pin(ai_ns::iv_equal(duct[0], iv_t{20, 23, false}) && duct[1].bot &&
            duct[2].bot && duct[3].bot,
        "C0 the living duct (1->4) carries ONLY the living temp [20,23], "
        "the other three cells bottom (the kill facts hold on the edge)");
    const auto ret = ai_ns::edge_state_at(R2, nv, 5, 5, cb);
    pin(ret[0].bot && ret[1].bot && ret[2].bot &&
            ai_ns::iv_equal(ret[3], iv_t{INT64_MIN, 18, false}),
        "C1 the crawl-space return duct (5->5) carries ONLY corridor air "
        "{INT64_MIN,18}, the rooms' cells bottom");
    const auto junk = ai_ns::edge_state_at(R1, nv, 999, 4, cb);
    bool all_top = true;
    for (const auto &x : junk)
      all_top = all_top && x.lo == INT64_MIN && x.hi == INT64_MAX && !x.bot;
    pin(all_top,
        "C2 junk pred p=999: edge_state_at answers TOP rows "
        "{INT64_MIN,INT64_MAX} with bot FALSE (the default iv_t -- the "
        "header's sentinel semantics, NOT bottom)");
  }

  std::printf(failures ? "RESULT: %d FACT(S) FAILED\n"
                       : "RESULT: ALL FACTS VERIFIED (0 failures)\n",
              failures);
  return failures;
}

} // namespace thermostats_usage

// the entry must also be visible UNQUALIFIED for a plain TU that just
// includes this header and calls run_thermostats() ( the gate 's shape ) --
// same first-timer discovery as the sibling usage files : the entries
// tuck into namespaces , so a bare call in main() needs the lift .
using thermostats_usage::run_thermostats;

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : int
// run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) with _ being / -- the
// cmake wrapper ( the generated tus/<slug>.cpp ) calls this face over
// this program 's own run entry ( the historical spelling stays ) .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int run_test_graph_users_usage_thermostats(int argc, char **argv) {
  (void)argc;
  (void)argv;
  return run_thermostats();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_GRAPH_USERS_USAGE_THERMOSTATS_FILE_
