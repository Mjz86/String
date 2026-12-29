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
#ifndef MJZ_GRAPH_USERS_USAGE_CROWDLANE_FILE_
#define MJZ_GRAPH_USERS_USAGE_CROWDLANE_FILE_

/* UX-study file ( task "crowdlane" ) : a bus line's day on ONE shared depot
   lane , via mjz::graph_ns::opt_ns 's pressure family , written by a
   FIRST-TIME user ( no session context , only QUICKSTART.md + ALGO.md + the
   headers ) . Plain user code on purpose -- no macros , no main() .

   THE SCENARIO : the lane's day is 60 minutes ( 0..59 ) , ten trips , every
   trip one half-open window [ begin , end ) plus its pickup minutes ( the
   use rows the split kernel wants ) . The questions : the crush load and
   where the peak sits , and where the lane must SPLIT when the crush of 5
   exceeds the 3-bus limit .

      trip   window     pickups    role
      T0     [0,10)     0 , 9      the early bird
      T1     [2,8)      2          the single-pickup shuttle
      T2     [4,12)     4 , 11     the school shuttle
      T3     [6,16)     6 , 15     the long milk run
      T4     [8,14)     8 , 13     the mid-morning express
      T5     [6,12)     6 , 10     the second 6-o'clock departure
      T6     [36,44)    36 , 43    the afternoon starter
      T7     [38,50)    38 , 49    the school run
      T8     [44,52)    44 , 51    touches T6's end at 44
      T9     [46,54)    46 , 53    the evening run

   HAND-DERIVED OCCUPANCY ( my own per-minute scan of MY 10 windows , THE
   ORACLE , written BEFORE any library call ran ) :
      0-1 :1 | 2-3 :2 | 4-5 :3 | 6-9 :5 | 10-11 :4 | 12-13 :2 | 14-15 :1
      | 16-35 :0 ( the midday lull , 20 minutes of nothing ) | 36-37 :1
      | 38-45 :2 | 46-49 :3 | 50-51 :2 | 52-53 :1 | 54-59 :0
      -> the CRUSH LOAD is 5 , sitting on minutes 6..9 ( first crush minute
         6 ) . boundary touching : T1's end 8 == T4's begin 8 -- the load
         stays 5 NOT 6 ; T6's end 44 == T8's begin 44 -- the load stays 2
         NOT 3 ( an end minute is free the moment it turns ; half-open ) .

   HAND-DERIVED SPLIT PLAN ( limit register_count = 3 ; the banner 's pick
   rule : at the first over-pressure minute cut the covering trip whose
   NEXT PICKUP lies furthest away , ties by lower trip id ; a trip boarding
   AT the minute never relieves it ; no pickup left -> the dead tail ,
   resume == uintlen_t ( -1 ) ) :
      minute 6 ( load 5 , shed 2 ) : next pickups after 6 : T0 -> 9 , T1 ->
         none , T2 -> 11 ; T3 / T5 board AT 6 ( disqualified ) . first victim
         T1 ( the DEAD TAIL : surrenders [6,8) outright ) , second victim T2
         ( split at 6 , re-enter at 11 ) . load 5 -> 3 .
      minute 8 ( load 4 : T0 , T3 , T5 , T4 ) : T4 boards AT 8 ( out ) ;
         next pickups : T0 -> 9 , T3 -> 15 , T5 -> 10 -> victim T3 , split
         at 8 , re-enter at 15 . load 4 -> 3 .
      minute 11 : T2 re-enters AT its pickup 11 -> load 3 ( at the limit ) .
      minute 15 : T3 re-enters at its pickup 15 , rides [15,16) alone .
      -> expected emission order : ( T1 , cut 6 , DEAD ) , ( T2 , cut 6 ,
         resume 11 ) , ( T3 , cut 8 , resume 15 ) , return TRUE .
      -> my replay of that plan ( re-scanning the reshaped windows ) :
         0-1 :1 | 2-3 :2 | 4-9 :3 | 10 :2 | 11 :3 | 12-13 :1 | 14 :0 |
         15 :1 | 16-35 :0 | 36-37 :1 | 38-45 :2 | 46-49 :3 | 50-51 :2 |
         52-53 :1 | 54-59 :0  -- max 3 == the limit .

   MICRO-CASE A -- the unhealable night owl : four trips all [2,9) , all
   with their single pickup AT minute 2 , limit 3 : every trip is being read
   at the crush minute , no candidate can relieve -> FALSE with an EMPTY
   split stream ( no partial plan ) .
   MICRO-CASE B -- the clamped night bus : a timeline of 8 minutes , trips
   [3,10) ( clamps to 8 ) , [5,2) ( inverted : nothing ) , [7,7) ( empty :
   nothing ) -> the profile must be { 0,0,0,1,1,1,1,1 } .

   First-timer trail notes ( kept where they were hit ) :
     * the QUICKSTART preamble does NOT reach this family -- the pressure
       kernels live in mjz::graph_ns::opt_ns ( the QUICKSTART does warn a
       paragraph down ; I read all 40 lines first so no error for me , but I
       verified the wall : g++ says 'calculate_pressure_profile' was not
       declared in this scope; did you mean
       'mjz::graph_ns::opt_ns::calculate_pressure_profile'? ) .
     * ALGO.md's split entry does NOT name the inputs in prose -- the
       kernel takes begins/ends + the USES forest + register_count ( the
       profile is built internally ) , not " the profile and a limit " .
     * the uses table rides the CSR forest as a JAGGED ROW CONTAINER :
       node_count == the range count ( begins/ends must match it -- the
       kernel reads begins[r] for r < node_count with NO size guard ) and
       each row = that trip's pickup minutes . NOTE : the profile kernel
       takes range_count EXPLICITLY while the split kernel takes it from
       the forest's node_count -- two faces for one fact . is_graph() is
       MEANINGLESS ( and false ) for the uses forest -- the " targets "
       are minutes , not node ids .
     * the reload-holds-a-register rule is load-bearing : my FIRST hand
       derivation picked T3 as the minute-6 victim ( naive " furthest next
       use " reading : 15 ) . WRONG -- T3 boards AT 6 and can never relieve
       minute 6 . the banner's " a range whose only remaining use sits at p
       itself can never relieve p " set me straight : T1 then T2 .
     * callbacks must be noexcept ( the requires-clause states the arity
       ( +range , +cut , +resume ) -> void ) ; a plain lambda fails deep
       in the notes with '(& on_split)->main()::<lambda(...)>' is not
       'noexcept' . uintlen_t is uint64_t : printf %llu wants casts -- I
       print via std::to_string instead .
*/

#include "../../opt/pressure.hpp" // the pressure family: profile + splits

namespace crowdlane_usage {

namespace g = ::mjz::graph_ns;
using namespace mjz::graph_ns::opt_ns; // the family lives one ns deeper
using mjz::uintlen_t;                  // the scalar lives in PARENT ns mjz

/* ---- my own oracle helpers ( plain code , no library calls ) ---------- */

// one emitted split : trip , cut minute , resume minute ( -1 = dead tail )
struct split_t {
  uintlen_t range{}, cut{}, resume{};
  bool operator==(const split_t &) const = default;
};

// ( length , value ) runs -> the flat profile ( the banner's hand tables )
inline std::vector<uintlen_t>
runs_to_profile(const std::vector<std::pair<uintlen_t, uintlen_t>> &runs) {
  std::vector<uintlen_t> out{};
  for (const auto &run : runs)
    for (uintlen_t i = 0; i < run.first; ++i)
      out.push_back(run.second);
  return out;
}

// the naive per-minute occupancy scan of [b,e) windows ( THE oracle )
inline std::vector<uintlen_t>
naive_load_scan(uintlen_t point_count, const std::vector<uintlen_t> &begins,
                const std::vector<uintlen_t> &ends) {
  std::vector<uintlen_t> out(point_count, 0);
  for (uintlen_t m = 0; m < point_count; ++m)
    for (uintlen_t r = 0; r < begins.size(); ++r)
      if (begins[r] <= m && m < ends[r])
        ++out[m];
  return out;
}

// the minutes a profile spends at its maximum ( where the peak sits )
inline std::vector<uintlen_t> peak_minutes_of(const std::vector<uintlen_t> &p) {
  uintlen_t peak = 0;
  for (uintlen_t v : p)
    peak = peak < v ? v : peak;
  std::vector<uintlen_t> ms{};
  for (uintlen_t m = 0; m < p.size(); ++m)
    if (p[m] == peak)
      ms.push_back(m);
  return ms;
}

// every minute in [lo,hi] carries zero ( a zero stretch probe )
inline bool all_zero(const std::vector<uintlen_t> &prof, uintlen_t lo,
                     uintlen_t hi) {
  for (uintlen_t m = lo; m <= hi; ++m)
    if (prof[m])
      return false;
  return true;
}

// my own replay of a split plan : the cut ends the in-flight piece , a
// split's remainder re-enters at the resume ( a dead tail adds none ) --
// then the naive scan over the pieces
inline std::vector<uintlen_t>
replay_load_scan(uintlen_t point_count, const std::vector<uintlen_t> &begins,
                 const std::vector<uintlen_t> &ends,
                 const std::vector<split_t> &plan) {
  std::vector<std::vector<std::pair<uintlen_t, uintlen_t>>> pieces(
      begins.size());
  for (uintlen_t r = 0; r < begins.size(); ++r)
    pieces[r].emplace_back(begins[r], ends[r]);
  for (const split_t &s : plan) {
    std::pair<uintlen_t, uintlen_t> &cur = pieces[s.range].back();
    const uintlen_t cur_end = cur.second;
    cur.second = s.cut;
    if (s.resume != uintlen_t(-1))
      pieces[s.range].emplace_back(s.resume, cur_end);
  }
  std::vector<uintlen_t> out(point_count, 0);
  for (uintlen_t m = 0; m < point_count; ++m)
    for (uintlen_t r = 0; r < pieces.size(); ++r)
      for (const auto &piece : pieces[r])
        if (piece.first <= m && m < piece.second)
          ++out[m];
  return out;
}

// "1 1 2 2 ..." -- a profile row
inline std::string profile_str(const std::vector<uintlen_t> &prof) {
  std::string s{};
  for (uintlen_t i = 0; i < prof.size(); ++i) {
    if (i)
      s += ' ';
    s += std::to_string(prof[i]);
  }
  return s;
}

// "[T1 off@6 (dead tail), T2 off@6 back@11, ...]" -- a split plan
inline std::string splits_str(const std::vector<split_t> &splits) {
  std::string s{"["};
  for (uintlen_t i = 0; i < splits.size(); ++i) {
    if (i)
      s += ", ";
    s += "T" + std::to_string(splits[i].range) + " off@" +
         std::to_string(splits[i].cut);
    s += (splits[i].resume == uintlen_t(-1))
             ? " (dead tail)"
             : " back@" + std::to_string(splits[i].resume);
  }
  return s + "]";
}

inline int run_crowdlane() {
  int failures = 0;
  const auto pin = [&failures](bool ok, const std::string &fact) {
    std::printf("  [%s] %s\n", ok ? "PASS" : "FAIL", fact.c_str());
    if (!ok)
      ++failures;
  };

  std::printf("=== crowdlane: one shared depot lane, ten trips, a 60-minute "
              "day (first-time user of the pressure family) ===\n");
  // the lane's day : 60 minutes , 10 trips , all windows half-open [b,e)
  const uintlen_t P = 60;
  const std::vector<uintlen_t> begins{0, 2, 4, 6, 8, 6, 36, 38, 44, 46};
  const std::vector<uintlen_t> ends{10, 8, 12, 16, 14, 12, 44, 50, 52, 54};
  // each row = that trip's pickup minutes ( the split kernel's use rows )
  const std::vector<std::vector<uintlen_t>> use_rows{
      {0, 9},  {2},      {4, 11},  {6, 15},  {8, 13},
      {6, 10}, {36, 43}, {38, 49}, {44, 51}, {46, 53}};
  /* ---- section H : the oracle -- my own per-minute occupancy scan ------ */
  std::printf("--- the oracle first: my own per-minute occupancy scan (no "
              "library call yet) ---\n");
  const std::vector<uintlen_t> my_scan = naive_load_scan(P, begins, ends);
  const std::vector<uintlen_t> my_peaks = peak_minutes_of(my_scan);
  pin(my_peaks.size() == 4 && my_peaks[0] == 6 && my_peaks[3] == 9 &&
          my_scan[my_peaks[0]] == 5,
      "H0 hand table holds: crush load 5 on minutes 6..9 (first crush "
      "minute 6) -- own naive scan of my 10 windows");
  pin(all_zero(my_scan, 16, 35) && my_scan[15] == 1 && my_scan[36] == 1,
      "H1 hand table holds: the midday lull minutes 16..35 is 20 minutes "
      "of zero (nothing runs; load 1 on either side)");
  pin(all_zero(my_scan, 54, 59) && my_scan[53] == 1,
      "H2 hand table holds: the evening wind-down minutes 54..59 is zero "
      "(6 minutes)");
  pin(my_scan[8] == 5 && my_scan[44] == 2,
      "H3 half-open hand rule: minute 8 (T1 end == T4 begin) carries 5 not "
      "6; minute 44 (T6 end == T8 begin) carries 2 not 3 -- closed windows "
      "would stack both");
  std::printf("      my scan: %s\n", profile_str(my_scan).c_str());

  /* ---- section P : the crush load -- the difference-array profile ------ */
  std::printf("--- the crush load: calculate_pressure_profile (the "
              "difference array) ---\n");
  const std::vector<uintlen_t> prof =
      calculate_pressure_profile(P, uintlen_t(begins.size()), begins, ends);
  pin(prof.size() == P,
      "P0 build: one entry per minute (size == 60 == point_count)");
  pin(prof.size() == my_scan.size() &&
          std::equal(prof.begin(), prof.end(), my_scan.begin()),
      "P1 the difference array == my naive scan at ALL 60 minutes (the "
      "O(R+P) kernel matches the quadratic brute force exactly)");

  const std::vector<std::pair<uintlen_t, uintlen_t>> hand_runs{
      {2, 1}, {2, 2}, {2, 3}, {4, 5}, {2, 4}, {2, 2}, {2, 1}, {20, 0},
      {2, 1}, {6, 2}, {2, 2}, {4, 3}, {2, 2}, {2, 1}, {6, 0}};
  const std::vector<uintlen_t> hand = runs_to_profile(hand_runs);
  pin(hand.size() == P && std::equal(prof.begin(), prof.end(), hand.begin()),
      "P2 profile == the hand table pinned in the banner (the run list, "
      "written before any library call)");
  const std::vector<uintlen_t> lib_peaks = peak_minutes_of(prof);
  pin(lib_peaks.size() == 4 && lib_peaks[0] == 6 && lib_peaks[3] == 9 &&
          prof[lib_peaks[0]] == 5,
      "P3 the crush load is 5 and it sits on minutes 6..9 (where the peak "
      "is)");
  pin(all_zero(prof, 16, 35),
      "P4 the midday lull: minutes 16..35 all zero (the overlap-free gap)");
  pin(prof[8] == 5 && prof[44] == 2,
      "P5 the half-open contract: minute 8 == 5 (not 6), minute 44 == 2 "
      "(not 3) -- one trip's end == another's begin never stacks; the end "
      "minute is free the moment it turns");
  std::printf("      profile: %s\n", profile_str(prof).c_str());

  /* ---- section S : over the limit -- where the lane must split --------- */
  std::printf("--- over the limit: calculate_live_range_splits, "
              "register_count = 3 ---\n");
  // the uses forest : 10 rows , copied verbatim ( is_graph() is meaningless
  // here -- the forest is a jagged row container , see the trail notes )
  const g::traversal_result_t<> trip_uses = g::make_basic_forest(use_rows);
  pin(trip_uses.node_count() == 10 && trip_uses.edge_count() == 19,
      "S0 the uses forest: 10 rows (one per trip), 19 pickup entries (rows "
      "copied verbatim, no sentinel padding)");

  std::vector<split_t> splits{};
  const bool healed = calculate_live_range_splits(
      P, begins, ends, trip_uses, 3,
      [&](uintlen_t range, uintlen_t cut, uintlen_t resume) noexcept {
        splits.push_back(split_t{range, cut, resume});
      });
  pin(healed, "S1 healable: returns true (after the plan the pressure fits "
              "the 3-bus limit)");
  const std::vector<split_t> hand_plan{split_t{1, 6, uintlen_t(-1)},
                                       split_t{2, 6, 11}, split_t{3, 8, 15}};
  pin(splits.size() == hand_plan.size() &&
          std::equal(splits.begin(), splits.end(), hand_plan.begin()),
      "S2 exact plan == hand trace: T1 off@6 (dead tail, resume == "
      "uintlen_t(-1)), T2 off@6 back@11, T3 off@8 back@15, in that "
      "emission order");
  std::printf("      plan: %s\n", splits_str(splits).c_str());

  // my own next-pickup probe over MY rows ( the pick rule's oracle )
  const auto next_pickup_after = [&](uintlen_t trip, uintlen_t minute) {
    uintlen_t best = uintlen_t(-1);
    for (uintlen_t u : use_rows[trip])
      if (minute < u && (best == uintlen_t(-1) || u < best))
        best = u;
    return best;
  };
  const bool resumes_ok =
      splits.size() == 3 &&
      splits[0].resume == next_pickup_after(1, 6) && // none -> dead tail
      splits[1].resume == next_pickup_after(2, 6) && // 11
      splits[2].resume == next_pickup_after(3, 8);   // 15
  pin(resumes_ok,
      "S3 the pick rule: every resume == the victim's next pickup after the "
      "cut (T1 none after 6 -> dead tail; T2 -> 11; T3 -> 15); the boarders "
      "AT the cut minutes (T3/T5 at 6, T4 at 8) were rightly never picked "
      "there (the reload-holds-a-register rule)");

  const std::vector<uintlen_t> replay =
      replay_load_scan(P, begins, ends, splits);
  uintlen_t replay_max = 0;
  bool none_over = true;
  for (uintlen_t v : replay) {
    replay_max = replay_max < v ? v : replay_max;
    none_over = none_over && v <= 3;
  }
  pin(replay_max == 3 && none_over,
      "S4 the replay: applying the plan to my own windows re-scans to max "
      "== 3 == the limit, no minute over (the kernel's replay promise, "
      "checked with my own scan)");

  const std::vector<std::pair<uintlen_t, uintlen_t>> plan_runs{
      {2, 1}, {2, 2},  {2, 3}, {2, 3}, {2, 3}, {1, 2}, {1, 3}, {2, 1}, {1, 0},
      {1, 1}, {20, 0}, {2, 1}, {6, 2}, {2, 2}, {4, 3}, {2, 2}, {2, 1}, {6, 0}};
  const std::vector<uintlen_t> plan_hand = runs_to_profile(plan_runs);
  pin(plan_hand.size() == P &&
          std::equal(replay.begin(), replay.end(), plan_hand.begin()),
      "S5 the replay == hand table 2: the crush minutes 6..9 drop 5 -> 3, "
      "minute 10 -> 2, T2's pickup 11 back to 3, minute 14 -> 0, T3's "
      "one-minute re-entry 15 -> 1, the lull stays 0");
  std::printf("      replay: %s\n", profile_str(replay).c_str());

  /* ---- section U : micro-case -- the unhealable night owl ------------- */
  std::printf("--- micro-case: the unhealable night owl (four trips all "
              "board at minute 2) ---\n");
  {
    const uintlen_t P2 = 12;
    const std::vector<uintlen_t> nb{2, 2, 2, 2}, ne{9, 9, 9, 9};
    const std::vector<std::vector<uintlen_t>> rows{{2}, {2}, {2}, {2}};
    const g::traversal_result_t<> uses2 = g::make_basic_forest(rows);
    std::vector<split_t> plan2{};
    const bool ok2 = calculate_live_range_splits(
        P2, nb, ne, uses2, 3,
        [&](uintlen_t range, uintlen_t cut, uintlen_t resume) noexcept {
          plan2.push_back(split_t{range, cut, resume});
        });
    pin(!ok2, "U0 unhealable: returns false -- four trips all being READ at "
              "minute 2 (the reload-holds-a-register rule), limit 3, no "
              "candidate can relieve");
    pin(plan2.empty(),
        "U1 no partial plan: the split stream stays empty on the false "
        "path (an honest failure, no garbage cuts)");
  }

  /* ---- section C : micro-case -- the clamped night bus ---------------- */
  std::printf("--- micro-case: the clamped night bus (end past the "
              "timeline, inverted and empty windows) ---\n");
  {
    const std::vector<uintlen_t> cb{3, 5, 7}, ce{10, 2, 7};
    const std::vector<uintlen_t> clamp =
        calculate_pressure_profile(8, 3, cb, ce);
    const std::vector<uintlen_t> clamp_hand{0, 0, 0, 1, 1, 1, 1, 1};
    pin(clamp.size() == 8 &&
            std::equal(clamp.begin(), clamp.end(), clamp_hand.begin()),
        "C0 the end clamps to point_count: [3,10) on an 8-minute timeline "
        "loads minutes 3..7 only (profile {0,0,0,1,1,1,1,1}, size 8)");
    pin(clamp[2] == 0 && clamp[3] == 1 && clamp[4] == 1 && clamp[7] == 1,
        "C1 inverted [5,2) and empty [7,7) windows cover nothing (minutes "
        "2..4 and 7 carry the night bus alone -- begin >= end is skipped)");
  }

  std::printf(failures ? "RESULT: %d FACT(S) FAILED\n"
                       : "RESULT: ALL FACTS VERIFIED (0 failures)\n",
              failures);
  return failures;
}

} // namespace crowdlane_usage

// the entry must also be visible UNQUALIFIED for a plain TU that just
// includes this header and calls run_crowdlane() ( the gate's shape ) --
// copied from the mailroute sibling's discovery .
using crowdlane_usage::run_crowdlane;

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : int
// run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) with _ being / -- the
// cmake wrapper ( the generated tus/<slug>.cpp ) calls this face over
// this program 's own run entry ( the historical spelling stays ) .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int run_test_graph_users_usage_crowdlane(int argc, char **argv) {
  (void)argc;
  (void)argv;
  return run_crowdlane();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_GRAPH_USERS_USAGE_CROWDLANE_FILE_
