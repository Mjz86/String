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
#ifndef MJZ_GRAPH_USERS_USAGE_METROTIMES_FILE_
#define MJZ_GRAPH_USERS_USAGE_METROTIMES_FILE_

/* UX-study file ( task "metrotimes" ) : a single-track metro line 's
   timetable as a system of difference constraints , solved with
   mjz::graph_ns::opt_ns 's constraints family by a FIRST-TIME user of
   the library ( no session context , only QUICKSTART.md + ALGO.md +
   the headers ) . Plain user code on purpose -- no macros , no main() .

   THE SCENARIO . one single-track line , six departure events D0..D5 ,
   times x_i in minutes ; every constraint is x_j - x_i <= c or its
   negation :
     [headway ] x_{k+1} - x_k >= 5 , k = 0..4   the single track must
                clear between successive departures
     [window  ] x5 - x0 <= 40   the procession fits a 40-min window
     [slot1   ] x3 - x0 <= 18   crossing slot
     [slot2   ] x4 - x1 <= 24
     [slot3   ] x5 - x2 <= 30
     [junction] x2 - x0 >= 12   the junction block 's 12-min reset
     [canyon  ] x4 - x2 >= 14   the one-way canyon stretch
     [night   ] x5 - x3 >= 16   the night section before D5

   THE CONVENTION , hand-derived BEFORE any library call ( from the
   header banner ) : an edge u -> v of ( signed ) weight w encodes
   x_v <= x_u + w , so
       x_j - x_i <= c   becomes an edge  i -> j  with weight   c ,
       x_j - x_i >= c   becomes an edge  j -> i  with weight  -c .
   the solver runs against a virtual root x_root = 0 carrying
   x_i <= 0 for every i : the reference 0 is the last moment any
   departure may be scheduled ( the maintenance window ) , times are
   minutes BEFORE it , and the answer is the GREATEST solution -- the
   LATEST timetable ( pointwise-largest : nothing can be later ) .

   THE HAND SOLVE of the 6-event system ( relaxation reasoning on
   paper , no library involved ) -- each x forced by its tightest
   upper chain , latest-first :
       x5 <= 0 ( the root ) and nothing else binds above        -> x5 = 0
       x4 <= x5 - 5   ( headway ; x4 <= x1 + 24 slack )        -> x4 = -5
       x3 <= x5 - 16  ( night   ; slot1 needs x0 >= -34 )      -> x3 = -16
       x2 <= x3 - 5   ( headway ; canyon needs x4 >= -7 )     -> x2 = -21
       x1 <= x2 - 5   ( headway )                             -> x1 = -26
       x0 <= x2 - 12  ( junction ; x0 <= x1 - 5 is slack )    -> x0 = -33
   the four untouched constraints hold with slack ( window 7 ,
   slot1 1 , slot2 3 , slot3 9 ) , so
       x = [ -33 -26 -21 -16 -5 0 ]
   is feasible , and every entry is FORCED from above by a chain ,
   so no feasible timetable can be later anywhere : it IS the
   greatest solution . the headways it induces : 7 5 5 11 5 ( D0 is
   dragged 7 early by the junction edge ) , each >= the 5-min floor .

   THE SECOND SYSTEM , the impossible stretch ( 3 events ) : x1 <= x0 + 4
   ( the crossing slot ) , x2 <= x1 + 4 ( the short hop ) , x2 >= x0 + 12
   ( the long single-track stretch ) . chaining : x0 <= x2 - 12 <=
   ( x1 + 4 ) - 12 = x1 - 8 <= x0 - 4 , i.e. 0 <= -4 : NO timetable
   exists . in graph terms the edges 0->1 ( +4 ) , 1->2 ( +4 ) ,
   2->0 ( -12 ) form a negative cycle , sum -4 : the two short hops
   span 8 minutes but the stretch demands 12 . the failure contract
   ( the banner / the struct docs ) : the witness is the negative
   cycle 's NODE WALK -- entries joined by edges in walk order , the
   last closing back to the first , summed weight < 0 -- and the
   bounds are mid-flight values with no contract at all ( the
   greatest solution does not exist ) . hand-tracing the kernel 's
   own SPFA ( FIFO dedup worklist , members seeded 0 , 1 , 2 ) : the
   4th relaxation of node 0 trips the over-count guard , the parent
   chain 0 <- 2 <- 1 <- 0 closes , and the reversed walk is [ 1 2 0 ]
   with break-time bounds [ -24 -16 -12 ] . a /tmp probe confirmed
   both predictions exactly ( and the 6-event solve above ) .

   First-timer trail notes ( kept where they were hit ) :
     * the QUICKSTART preamble is NOT enough for this family -- though
       it does warn the opt kernels live one namespace deeper (
       mjz::graph_ns::opt_ns ) , so this one was pre-announced .
     * THE TEMPLATE-ARG TRAP , my one real compile failure : dist_t is
       never a parameter of the kernel so it can NOT be deduced and
       must be spelled explicitly -- but the FIRST slot of the
       template parameter list is version_t . the natural first guess
       calculate_difference_constraint_bounds<int64_t>(...) died :
         error: type/value mismatch at argument 1 in template
         parameter list ... expected a constant of type
         'mjz::version_t', got 'int64_t' {aka 'long int'}
       the call must spell BOTH : <version_t{}, int64_t> ( shape found
       in the lib 's own fuzz round s19 ) .
     * the weight callback must be noexcept ( the requires-clause ) :
       dropping it died with
         note: '(& weight_of_edge)->main()::<lambda(mjz::uintlen_t)>
         ((+ edge_index))' is not 'noexcept'
     * uintlen_t is uint64_t : printf needs ( unsigned long long )
       casts or -Wformat fires ( the sibling mailroute hit this ) .
     * the entry point needs the using-lift at the bottom or a plain
       TU 's run_metrotimes() does not see it .
*/

#include "../../opt/constraints.hpp" // the difference-constraint family

namespace metrotimes_usage {

namespace g = ::mjz::graph_ns;
using namespace mjz::graph_ns::opt_ns; // one namespace deeper ( trail note )
using mjz::uintlen_t;                  // the scalars live in parent mjz
using mjz::version_t;

/* ---- my own ground truth : the constraint table + a naive oracle ----
   the table IS the system of record ( edge u->v weight w carries
   x_v <= x_u + w ) ; the CSR rows and the solver 's weight vector are
   DERIVED from it . the oracle is a plain n+1-round Bellman-Ford over
   the table -- MY OWN simple loops , my ground-truth check of MY OWN
   system , NOT a re-implementation of the library 's condensation +
   per-component SPFA engine . the table stays sorted by ( from , to )
   so flat CSR edge ids line up with table order 1:1 ( my discipline ) . */
struct constraint_t {
  uintlen_t from{}, to{}; // edge from -> to
  int64_t weight{};       // carries x_to <= x_from + weight
  const char *name{""};   // the human face of the constraint
};

struct timetable_system_t {
  std::vector<constraint_t> table{};          // sorted by (from,to)
  std::vector<int64_t> weights{};             // flat CSR id == order
  std::vector<std::vector<uintlen_t>> rows{}; // row u = its targets
  g::traversal_result_t<> forest{};           // the CSR itself
};

inline timetable_system_t
make_timetable_system(std::vector<constraint_t> table) {
  timetable_system_t sys{};
  sys.table = std::move(table);
  uintlen_t var_count = 0;
  for (const constraint_t &c : sys.table)
    var_count = std::max(var_count, std::max(c.from, c.to) + 1);
  sys.rows.assign(var_count, {});
  for (const constraint_t &c : sys.table) {
    sys.rows[c.from].push_back(c.to);
    sys.weights.push_back(c.weight);
  }
  sys.forest = g::make_basic_forest(sys.rows);
  return sys;
}

/* the naive oracle : n + 1 full relaxation rounds over MY table , all
   dist seeded 0 ( the virtual root 's x_i <= 0 ) . a change surviving
   the LAST round == a negative cycle ( the classic Bellman-Ford
   infeasibility test ) ; a feasible system converges to the same
   greatest solution the library must return . */
struct oracle_t {
  bool infeasible{};
  std::vector<int64_t> bounds{};
};

inline oracle_t oracle_relax(const std::vector<constraint_t> &table,
                             uintlen_t var_count) {
  std::vector<int64_t> d(var_count, 0);
  bool moved_late = false;
  for (uintlen_t round = 0; round <= var_count; ++round) {
    bool moved = false;
    for (const constraint_t &c : table)
      if (d[c.from] + c.weight < d[c.to]) {
        d[c.to] = d[c.from] + c.weight;
        moved = true;
      }
    if (round == var_count)
      moved_late = moved;
  }
  return {moved_late, std::move(d)};
}

// how many of MY constraints an assignment x violates
inline uintlen_t count_violations(const std::vector<constraint_t> &table,
                                  const std::vector<int64_t> &x) {
  uintlen_t bad = 0;
  for (const constraint_t &c : table)
    if (x[c.to] > x[c.from] + c.weight)
      ++bad;
  return bad;
}

/* is the walk a real closed NEGATIVE walk of my table ? every
   consecutive pair ( and the last -> first closing pair ) must be an
   edge of the table ; the summed weight must land below 0 . */
inline bool is_closed_negative_walk(const std::vector<constraint_t> &table,
                                    const std::vector<uintlen_t> &walk,
                                    int64_t *sum_out = nullptr) {
  if (walk.empty())
    return false;
  int64_t sum = 0;
  const uintlen_t k = uintlen_t(walk.size());
  for (uintlen_t i = 0; i < k; ++i) {
    const uintlen_t a = walk[i], b = walk[(i + 1) % k];
    const constraint_t *step = nullptr;
    for (const constraint_t &c : table)
      if (c.from == a && c.to == b) {
        step = &c;
        break;
      }
    if (!step)
      return false; // ( a , b ) is not an edge : not a walk at all
    sum += step->weight;
  }
  if (sum_out)
    *sum_out = sum;
  return sum < 0;
}

// "[-33 -26 ...]" -- a bounds vector
inline std::string bounds_str(const std::vector<int64_t> &x) {
  std::string s{"["};
  for (size_t i = 0; i < x.size(); ++i) {
    if (i)
      s += ' ';
    s += std::to_string(x[i]);
  }
  return s + "]";
}

inline int run_metrotimes() {
  int failures = 0;
  const auto pin = [&failures](bool ok, const std::string &fact) {
    std::printf("  [%s] %s\n", ok ? "PASS" : "FAIL", fact.c_str());
    if (!ok)
      ++failures;
  };

  std::printf("=== metrotimes: one single-track line, the latest feasible "
              "timetable (first-time user of mjz::graph_ns) ===\n");

  /* ---- system 1 : the evening procession , 6 departures --------------
     ( the full hand derivation lives in the banner above ) ; the table
     below IS the system of record , sorted by ( from , to ) : flat CSR
     edge ids follow table order 1:1 . */
  std::printf("--- system 1: the evening procession, 6 departures, 12 "
              "constraints ---\n");
  std::printf("      constraint table (edge u->v weight w means x_v <= x_u "
              "+ w):\n");
  const timetable_system_t line1 = make_timetable_system({
      {0, 3, 18, "slot1: x3 at most 18 after x0 (crossing slot)"},
      {0, 5, 40, "window: x5 at most 40 after x0 (dispatch window)"},
      {1, 0, -5, "headway: x1 at least 5 after x0"},
      {1, 4, 24, "slot2: x4 at most 24 after x1"},
      {2, 0, -12, "junction: x2 at least 12 after x0 (12-min reset)"},
      {2, 1, -5, "headway: x2 at least 5 after x1"},
      {2, 5, 30, "slot3: x5 at most 30 after x2"},
      {3, 2, -5, "headway: x3 at least 5 after x2"},
      {4, 2, -14, "canyon: x4 at least 14 after x2 (one-way stretch)"},
      {4, 3, -5, "headway: x4 at least 5 after x3"},
      {5, 3, -16, "night: x5 at least 16 after x3"},
      {5, 4, -5, "headway: x5 at least 5 after x4"},
  });
  for (const constraint_t &c : line1.table)
    std::printf("        %2llu -> %llu  %+4lld   %s\n",
                (unsigned long long)c.from, (unsigned long long)c.to,
                (long long)c.weight, c.name);

  const auto [bounds1, witness1] =
      calculate_difference_constraint_bounds<version_t{}, int64_t>(
          line1.forest, [&](uintlen_t e) noexcept { return line1.weights[e]; });

  {
    pin(line1.forest.node_count() == 6 && line1.forest.edge_count() == 12 &&
            line1.forest.is_graph(),
        "M1 build: 6 events, 12 constraints, is_graph()");

    // my own scan : the CSR carries exactly the 12 designed edges
    std::vector<std::pair<uintlen_t, uintlen_t>> built{};
    for (uintlen_t e = 0; e < line1.forest.edge_count(); ++e)
      built.push_back(
          {line1.forest.get_edge_from(e), line1.forest.get_edge_to(e)});
    std::sort(built.begin(), built.end());
    std::vector<std::pair<uintlen_t, uintlen_t>> designed{};
    for (const constraint_t &c : line1.table)
      designed.push_back({c.from, c.to});
    pin(built == designed,
        "M2 hand table holds: the CSR edge set == my 12 designed (from,to) "
        "pairs (own scan via get_edge_from/get_edge_to)");

    pin(witness1.empty(),
        "M3 the witness stays empty: the system is feasible (the checked "
        "face's documented contract: empty witness == feasible)");

    const std::vector<int64_t> hand1{-33, -26, -21, -16, -5, 0};
    pin(bounds1 == hand1,
        "M4 the latest timetable == my hand-solved greatest solution "
        "[-33,-26,-21,-16,-5,0] (banner derivation)");

    pin(count_violations(line1.table, bounds1) == 0,
        "M5 the timetable satisfies all 12 constraints (0 violations, own "
        "scan)");

    bool all_under_root = true;
    for (int64_t b : bounds1)
      all_under_root = all_under_root && b <= 0;
    pin(all_under_root,
        "M6 every bound <= 0: no departure later than the reference (the "
        "virtual root's x_i <= 0)");

    // maximality : every nonzero bound is tight on some in edge ( x5 is
    // tight at the root itself ) -- the fuzz round 's own recipe , run
    // against MY table .
    bool all_tight = true;
    for (uintlen_t v = 0; v < 6; ++v) {
      if (bounds1[v] == 0)
        continue;
      bool tight = false;
      for (const constraint_t &c : line1.table)
        if (c.to == v && bounds1[v] == bounds1[c.from] + c.weight)
          tight = true;
      all_tight = all_tight && tight;
    }
    pin(all_tight && bounds1[5] == 0,
        "M7 greatest solution: every nonzero bound is tight on an in-edge "
        "of my table; D5's 0 is the root's own tight edge");

    std::vector<int64_t> gaps{};
    for (uintlen_t i = 1; i < 6; ++i)
      gaps.push_back(bounds1[i] - bounds1[i - 1]);
    const std::vector<int64_t> hand_gaps{7, 5, 5, 11, 5};
    bool headways = gaps == hand_gaps;
    for (int64_t gp : gaps)
      headways = headways && gp >= 5;
    pin(headways, "M8 induced headways == hand table [7,5,5,11,5], each >= the "
                  "5-min floor (D0 dragged 7 early by the junction edge)");

    const oracle_t oracle1 = oracle_relax(line1.table, 6);
    pin(!oracle1.infeasible && oracle1.bounds == bounds1,
        "M9 my own naive Bellman-Ford oracle (n+1 rounds over MY table): "
        "feasible, bounds IDENTICAL to the library's");

    std::vector<uintlen_t> witness1c{};
    const auto bounds1c =
        calculate_difference_constraint_bounds_checked<version_t{}, int64_t>(
            line1.forest,
            [&](uintlen_t e) noexcept { return line1.weights[e]; }, &witness1c);
    pin(bounds1c == bounds1 && witness1c == witness1,
        "M10 the checked twin carries the same bounds and the same (empty) "
        "witness through its out-parameter");

    std::printf("      the latest timetable (minutes before the reference "
                "0):\n        D0 %lld | D1 %lld | D2 %lld | D3 %lld | D4 "
                "%lld | D5 %lld\n",
                (long long)bounds1[0], (long long)bounds1[1],
                (long long)bounds1[2], (long long)bounds1[3],
                (long long)bounds1[4], (long long)bounds1[5]);
    std::printf("      headways: %lld %lld %lld %lld %lld (floor 5)\n",
                (long long)gaps[0], (long long)gaps[1], (long long)gaps[2],
                (long long)gaps[3], (long long)gaps[4]);
  }

  /* ---- system 2 : the impossible stretch , 3 events ------------------
     x1 <= x0 + 4 ( slot ) , x2 <= x1 + 4 ( hop ) , x2 >= x0 + 12 ( the
     long stretch ) : chaining gives x0 <= x0 - 4 . the negative cycle
     0->1 ( +4 ) , 1->2 ( +4 ) , 2->0 ( -12 ) , sum -4 . this time the
     _checked twin is the primary call ( bounds back , witness walk out ) . */
  std::printf("--- system 2: the impossible stretch, 3 events ---\n");
  const timetable_system_t line2 = make_timetable_system({
      {0, 1, 4, "slot: x1 at most 4 after x0 (crossing slot)"},
      {1, 2, 4, "hop: x2 at most 4 after x1 (short hop)"},
      {2, 0, -12, "stretch: x2 at least 12 after x0 (single-track)"},
  });
  for (const constraint_t &c : line2.table)
    std::printf("        %2llu -> %llu  %+4lld   %s\n",
                (unsigned long long)c.from, (unsigned long long)c.to,
                (long long)c.weight, c.name);

  std::vector<uintlen_t> witness2{};
  const auto bounds2 =
      calculate_difference_constraint_bounds_checked<version_t{}, int64_t>(
          line2.forest, [&](uintlen_t e) noexcept { return line2.weights[e]; },
          &witness2);

  {
    pin(line2.forest.node_count() == 3 && line2.forest.edge_count() == 3 &&
            line2.forest.is_graph(),
        "M11 build: 3 events, 3 constraints, is_graph()");

    pin(!witness2.empty(),
        "M12 witness non-empty == infeasible: no timetable exists (hand: "
        "x0 <= x0 - 4; the two short hops span 8 < the demanded 12)");

    const std::vector<uintlen_t> hand_walk{1, 2, 0};
    pin(witness2 == hand_walk,
        "M13 the witness == my hand trace of the kernel's own SPFA: the "
        "node walk [1 -> 2 -> 0]");

    int64_t walk_sum = 0;
    const bool closed =
        is_closed_negative_walk(line2.table, witness2, &walk_sum);
    pin(closed,
        "M14 the witness is a real closed walk: every step and the closing "
        "step are edges of my table (own scan)");
    pin(closed && walk_sum == -4,
        "M15 the walk's weight sum == -4 < 0 (+4 hop, -12 stretch, +4 "
        "hop-back: the cycle itself is the proof)");

    std::vector<uintlen_t> members = witness2;
    std::sort(members.begin(), members.end());
    const std::vector<uintlen_t> live{0, 1, 2};
    pin(witness2.size() == 3 && members == live,
        "M16 the witness covers exactly the live component's 3 events "
        "{0,1,2}");

    pin(bounds2.size() == 3 && count_violations(line2.table, bounds2) >= 1,
        "M17 the returned bounds are NOT a timetable: at least one "
        "constraint is violated by them (forced: a negative cycle admits "
        "no satisfying assignment at all)");

    const oracle_t oracle2 = oracle_relax(line2.table, 3);
    pin(oracle2.infeasible && !witness2.empty(),
        "M18 my own oracle agrees: the relaxation still moves after n "
        "rounds == a negative cycle == the witness verdict");

    const auto [bounds2c, witness2c] =
        calculate_difference_constraint_bounds<version_t{}, int64_t>(
            line2.forest,
            [&](uintlen_t e) noexcept { return line2.weights[e]; });
    pin(bounds2c == bounds2 && witness2c == witness2,
        "M19 the core face returns the same bounds and the same witness as "
        "the checked twin");

    std::printf("      the negative cycle handed back (node walk): [");
    for (size_t i = 0; i < witness2.size(); ++i)
      std::printf("%s%llu", i ? " -> " : " ", (unsigned long long)witness2[i]);
    std::printf(" ] -> back to %llu\n", (unsigned long long)witness2[0]);
    std::printf("      returned bounds (mid-flight, no contract when "
                "infeasible): %s\n",
                bounds_str(bounds2).c_str());
  }

  /* ---- the degenerate face : zero events , zero constraints ---------- */
  std::printf("--- bonus: the degenerate empty system ---\n");
  {
    const auto empty_bounds =
        calculate_difference_constraint_bounds_checked<version_t{}, int64_t>(
            g::traversal_result_t<>{},
            [](uintlen_t) noexcept { return int64_t(0); });
    pin(empty_bounds.empty(),
        "M20 (bonus) zero events: the kernel answers empty bounds (and no "
        "witness) without ever touching the callback");
  }

  std::printf(failures ? "RESULT: %d FACT(S) FAILED\n"
                       : "RESULT: ALL FACTS VERIFIED (0 failures)\n",
              failures);
  return failures;
}

} // namespace metrotimes_usage

// the gate TU calls run_metrotimes() UNQUALIFIED from a plain main() :
// the lift below makes the entry visible to any TU that just includes
// this header ( the sibling usage files tuck their entries into
// namespaces , so the lift is the first-timer 's own invention ) .
using metrotimes_usage::run_metrotimes;

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : int
// run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) with _ being / -- the
// cmake wrapper ( the generated tus/<slug>.cpp ) calls this face over
// this program 's own run entry ( the historical spelling stays ) .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int run_test_graph_users_usage_metrotimes(int argc, char **argv) {
  (void)argc;
  (void)argv;
  return run_metrotimes();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_GRAPH_USERS_USAGE_METROTIMES_FILE_
