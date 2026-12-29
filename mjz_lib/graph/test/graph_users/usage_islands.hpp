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
// usage_islands.hpp -- a first-time user's archipelago reclamation survey,
// built on mjz::graph_ns 's disjoint_set_union_t ( graph/dsu.hpp ) .
//
// Scenario: a 4x3 grid of 12 cells; a log of 10 land-raise events; two land
// cells are connected iff they are grid-adjacent ( 4-neighborhood ) . after
// each event we answer: how many islands exist, and are the two named
// corners ( NW and SE ) on the same island .
//
// The expected numbers below were ALL derived by hand on paper BEFORE the
// program ran ( the full trace is in the HAND DERIVATION block ) . a
// brute-force flood-fill oracle re-derives every per-event answer from the
// raw land flags and cross-checks the DSU; the whole log is also replayed
// at COMPILE time ( the DSU is constexpr ) and pinned by static_assert .

#ifndef MJZ_GRAPH_USERS_USAGE_ISLANDS_FILE_
#define MJZ_GRAPH_USERS_USAGE_ISLANDS_FILE_

#include "../../dsu.hpp"

namespace islands_demo {
using namespace mjz;           // the scalars ( uintlen_t , version_t ... )
using namespace mjz::graph_ns; // the graph family ( the DSU )

// ----------------------------------------------------------- the survey grid
// 4 columns x 3 rows , id = row * 4 + col :
//        col:  0   1   2   3
//   row 0:     0   1   2   3          NW = 0
//   row 1:     4   5   6   7          SE = 11
//   row 2:     8   9  10  11
inline constexpr uintlen_t grid_cols = 4;
inline constexpr uintlen_t grid_rows = 3;
inline constexpr uintlen_t cell_count = grid_cols * grid_rows; // 12
inline constexpr uintlen_t NW = 0;                             // ( 0 , 0 )
inline constexpr uintlen_t SE = cell_count - 1;                // ( 2 , 3 )
static_assert(cell_count == 12 && NW == 0 && SE == 11);

// the hand-written adjacency table ( derived on paper from the grid ) .
// entry i lists cell i 's 4-neighbors; only the first hand_adj_count[i]
// entries are meaningful ( the rest is padding ) . the flood-fill oracle
// uses THIS table; the DSU side uses the row/col arithmetic of
// neighbors_of() , and the static_assert below forces the two independent
// derivations to agree .
inline constexpr std::array<std::array<uintlen_t, 4>, cell_count> hand_adj{
    {{1, 4, 0, 0},
     {0, 2, 5, 0},
     {1, 3, 6, 0},
     {2, 7, 0, 0},
     {0, 5, 8, 0},
     {1, 4, 6, 9},
     {2, 5, 7, 10},
     {3, 6, 11, 0},
     {4, 9, 0, 0},
     {5, 8, 10, 0},
     {6, 9, 11, 0},
     {7, 10, 0, 0}}};
inline constexpr std::array<uintlen_t, cell_count> hand_adj_count{
    {2, 3, 3, 2, 3, 4, 4, 3, 2, 3, 3, 2}};

struct neighbors_t {
  std::array<uintlen_t, 4> ids{};
  uintlen_t count{};
};

constexpr neighbors_t neighbors_of(uintlen_t cell) noexcept {
  neighbors_t ret{};
  const uintlen_t row = cell / grid_cols;
  const uintlen_t col = cell % grid_cols;
  if (row != 0) // up
    ret.ids[ret.count++] = cell - grid_cols;
  if (row + 1 != grid_rows) // down
    ret.ids[ret.count++] = cell + grid_cols;
  if (col != 0) // left
    ret.ids[ret.count++] = cell - 1;
  if (col + 1 != grid_cols) // right
    ret.ids[ret.count++] = cell + 1;
  return ret;
}

constexpr bool adjacency_agrees() noexcept {
  // order-insensitive : the hand table lists neighbors in ascending id
  // order while neighbors_of emits them up , down , left , right -- only
  // the CONTENT has to agree between the two independent derivations .
  for (uintlen_t c = 0; c < cell_count; ++c) {
    if (neighbors_of(c).count != hand_adj_count[c])
      return false;
    for (uintlen_t k = 0; k < hand_adj_count[c]; ++k) {
      bool found = false;
      for (uintlen_t m = 0; m < neighbors_of(c).count; ++m)
        found = found || neighbors_of(c).ids[m] == hand_adj[c][k];
      if (!found)
        return false;
    }
  }
  return true;
}
static_assert(adjacency_agrees(), "row/col arithmetic == hand table");

// ------------------------------------------------------------- the event log
// HAND DERIVATION ( done before any code ran ) --------------------------
//  E1  raise 0  ( NW corner ) . land { 0 } .
//        1 island . NW-SE separate . 0 merges .
//  E2  raise 11 ( SE corner ) . land { 0 , 11 } .
//        2 islands . separate . 0 merges .
//  E3  raise 5  ( center ) . 5 's nbs { 1,4,6,9 } all sea -> singleton .
//        3 islands ( the peak ) . 0 merges .
//  E4  raise 1  ( 0,1 ) . nbs { 0* , 5* } both land -> merges { 0 } + { 5 } .
//        land { 0,1,5,11 } . 2 islands ( { 0,1,5 } , { 11 } ) . 2 merges .
//  E5  raise 7  ( 1,3 ) . nbs { 11* } .
//        2 islands ( { 0,1,5 } , { 7,11 } ) . 1 merge .
//        ^-- CHECKPOINT A : is_united ( NW , SE ) == false
//  E6  raise 3  ( 0,3 ) . nbs { 7* } .
//        2 islands ( { 0,1,5 } , { 3,7,11 } ) . 1 merge .
//  E7  raise 9  ( 2,1 ) . nbs { 5* } .
//        2 islands ( { 0,1,5,9 } , { 3,7,11 } ) . 1 merge .
//  E8  raise 6  ( 1,2 ) . nbs { 5* , 7* } -- THE BRIDGE : merges both blobs .
//        land { 0,1,3,5,6,7,9,11 } . 1 island . NW-SE UNITED . 2 merges .
//        ^-- CHECKPOINT B : is_united ( NW , SE ) == true
//  E9  raise 8  ( 2,0 ) . nbs { 9* } .
//        1 island . 1 merge .
//  E10 re-raise 5 ( a duplicate survey entry -- 5 is already land ) .
//        nbs { 1* , 6* , 9* } all land and all one set -> every unite is a
//        no-op . 1 island . 0 merges .
//
//  island series        : 1 , 2 , 3 , 2 , 2 , 2 , 2 , 1 , 1 , 1
//  NW..SE united series : F , F , F , F , F , F , F , T , T , T
//  merge series         : 0 , 0 , 0 , 2 , 1 , 1 , 1 , 2 , 1 , 0   ( sum 8 )
//  land-cell series     : 1 , 2 , 3 , 4 , 5 , 6 , 7 , 8 , 9 , 9
//  final : 9 land cells { 0,1,3,5,6,7,8,9,11 } ; { 2,4,10 } stay sea ;
//          1 island ; 8 merges = 9 cells - 1 island ( spanning count ) .
//
//  rank trace ( union by rank ; on a tie the first operand 's root wins and
//  its rank++ ) :
//    E4 : unite ( 1 , 0 ) tie r0/r0 -> root 1 rank 1 ; 5 joins ( r0 < r1 ) .
//    E5 : unite ( 7 , 11 ) tie r0/r0 -> root 7 rank 1 .
//    E6 : 3 joins 7 ( r0 < r1 ) . E7 : 9 joins 1 ( r0 < r1 ) .
//    E8 : 6 joins 1 ( r0 < r1 ) ; then root-1 r1 vs root-7 r1 -- TIE ->
//         rank 2 . E9 : 8 joins ( r0 < r2 ) .
//  the surviving root 's rank is 2 -- forced : only two rank-1 roots ever
//  exist ( E4 's and E5 's ) and E8 is their only possible meeting , so no
//  rank-3 root can ever appear .
// -----------------------------------------------------------------------
struct raise_event_t {
  uintlen_t cell;
  const char *note;
};
inline constexpr uintlen_t event_count = 10;
inline constexpr std::array<raise_event_t, event_count> the_log{{
    {0, "NW corner (0,0) rises"},
    {11, "SE corner (2,3) rises"},
    {5, "center (1,1) rises"},
    {1, "(0,1) rises: bridges NW + center"},
    {7, "(1,3) rises: joins SE"},
    {3, "(0,3) rises: joins the SE pair"},
    {9, "(2,1) rises: joins the NW blob"},
    {6, "(1,2) rises: THE bridge, NW meets SE"},
    {8, "(2,0) rises: joins via (2,1)"},
    {5, "duplicate entry: (1,1) re-raised (already land)"},
}};

// the four hand-derived series ( see the block above ) :
inline constexpr std::array<uintlen_t, event_count> expected_islands{
    {1, 2, 3, 2, 2, 2, 2, 1, 1, 1}};
inline constexpr std::array<bool, event_count> expected_nw_se_united{
    {false, false, false, false, false, false, false, true, true, true}};
inline constexpr std::array<uintlen_t, event_count> expected_merges{
    {0, 0, 0, 2, 1, 1, 1, 2, 1, 0}};
inline constexpr std::array<uintlen_t, event_count> expected_land{
    {1, 2, 3, 4, 5, 6, 7, 8, 9, 9}};

// ------------------------------------------------- one replay of the log
struct step_t {
  uintlen_t islands{};
  bool nw_se_united{};
  uintlen_t merges{}; // successful unite calls this event
  uintlen_t land_cells{};
  bool operator==(const step_t &) const noexcept = default;
};

struct replay_result_t {
  std::array<step_t, event_count> steps{};
  std::array<std::array<bool, cell_count>, event_count> land_at{};
};

// raises cells one event at a time , uniting the new cell with every land
// 4-neighbor through the caller 's unite face ( ranked or rankless ) .
// NOTE : the DSU has NO component-count face , so islands are counted the
// manual way : every land cell that is its own root is one island . water
// cells are never united with anything , so they stay singleton roots and
// never pollute the count .
template <class Dsu, class Unite>
constexpr replay_result_t replay_log(Dsu &dsu, Unite &&unite) noexcept {
  replay_result_t ret{};
  std::array<bool, cell_count> land{};
  for (uintlen_t e = 0; e < event_count; ++e) {
    const uintlen_t cell = the_log[e].cell;
    land[cell] = true; // a duplicate re-raise is idempotent for the map
    ret.land_at[e] = land;
    uintlen_t merges = 0;
    const neighbors_t nbs = neighbors_of(cell);
    for (uintlen_t k = 0; k < nbs.count; ++k) {
      // find_and_unite_root returns true iff a merge HAPPENED
      // ( different roots found ) -- not an "are united" query .
      if (land[nbs.ids[k]] && unite(cell, nbs.ids[k]))
        ++merges;
    }
    uintlen_t isles = 0;
    uintlen_t lc = 0;
    for (uintlen_t c = 0; c < cell_count; ++c) {
      if (!land[c])
        continue;
      ++lc;
      if (dsu.find_and_cache_root(c) == c) // find_and_cache : compresses
        ++isles;
    }
    // is_united ( NW , SE ) is safe even while SE is still water : a water
    // cell is a singleton set , so this is just a same-root compare .
    ret.steps[e] = step_t{isles, dsu.is_united(NW, SE), merges, lc};
  }
  return ret;
}

// ------------------------------- the brute-force flood-fill oracle ( no DSU )
// recomputes the per-event answers from the raw land flags and the HAND
// adjacency table -- fully independent of the DSU under test .
constexpr std::array<step_t, event_count>
flood_fill_oracle(const std::array<std::array<bool, cell_count>, event_count>
                      &land_at) noexcept {
  std::array<step_t, event_count> oracle{};
  for (uintlen_t e = 0; e < event_count; ++e) {
    const std::array<bool, cell_count> &land = land_at[e];
    std::array<uintlen_t, cell_count> comp{};
    comp.fill(uintlen_t(-1));
    std::array<uintlen_t, cell_count> stack{}; // DFS worklist
    uintlen_t isles = 0;
    for (uintlen_t seed = 0; seed < cell_count; ++seed) {
      if (!land[seed] || comp[seed] != uintlen_t(-1))
        continue;
      const uintlen_t id = isles++;
      uintlen_t top = 0;
      stack[top++] = seed;
      comp[seed] = id;
      while (top != 0) {
        const uintlen_t c = stack[--top];
        for (uintlen_t k = 0; k < hand_adj_count[c]; ++k) {
          const uintlen_t x = hand_adj[c][k];
          if (land[x] && comp[x] == uintlen_t(-1)) {
            comp[x] = id;
            stack[top++] = x;
          }
        }
      }
    }
    const bool united =
        land[NW] && land[SE] && comp[NW] == comp[SE]; // same flood fill
    uintlen_t lc = 0;
    for (uintlen_t c = 0; c < cell_count; ++c)
      lc += land[c] ? 1u : 0u;
    oracle[e] = step_t{isles, united, 0 /* not observable by an oracle */};
    oracle[e].land_cells = lc;
  }
  return oracle;
}

constexpr bool steps_match_oracle(const step_t &dsu_step,
                                  const step_t &oracle_step) noexcept {
  return dsu_step.islands == oracle_step.islands &&
         dsu_step.nw_se_united == oracle_step.nw_se_united &&
         dsu_step.land_cells == oracle_step.land_cells;
}

// ------------------------------------- compile-time replay of the whole log
// the DSU is fully constexpr : the 10-event log , rank mode , compression ,
// is_united and the island counting all run inside static_assert .
constexpr bool compile_time_replay_agrees() noexcept {
  disjoint_set_union_t<version_t{}, std::array<uintlen_t, 2 * cell_count>>
      dsu{};
  dsu.init(cell_count); // storage >= 2n => union by rank is on
  const replay_result_t res =
      replay_log(dsu, [&dsu](uintlen_t a, uintlen_t b) noexcept {
        return dsu.find_and_unite_root(a, b);
      });
  for (uintlen_t e = 0; e < event_count; ++e) {
    if (res.steps[e].islands != expected_islands[e] ||
        res.steps[e].nw_se_united != expected_nw_se_united[e] ||
        res.steps[e].merges != expected_merges[e] ||
        res.steps[e].land_cells != expected_land[e])
      return false;
  }
  return true;
}
static_assert(compile_time_replay_agrees(),
              "the hand-derived series survives a compile-time DSU replay");

// ... and the oracle itself is checked against the hand series at compile
// time too , so the paper derivation , the flood fill and the DSU all
// agree before the program even runs .
constexpr bool compile_time_oracle_agrees() noexcept {
  disjoint_set_union_t<version_t{}, std::array<uintlen_t, 2 * cell_count>>
      dsu{};
  dsu.init(cell_count);
  const replay_result_t res =
      replay_log(dsu, [&dsu](uintlen_t a, uintlen_t b) noexcept {
        return dsu.find_and_unite_root(a, b);
      });
  const std::array<step_t, event_count> oracle = flood_fill_oracle(res.land_at);
  for (uintlen_t e = 0; e < event_count; ++e)
    if (!steps_match_oracle(res.steps[e], oracle[e]))
      return false;
  return true;
}
static_assert(compile_time_oracle_agrees(),
              "flood-fill oracle == hand series , at compile time");

// ------------------------------------------------------------- the run face
static void check(int &failures, bool ok, const char *fact) noexcept {
  std::printf("  [%s] %s\n", ok ? "PASS" : "FAIL", fact);
  if (!ok)
    ++failures;
}

inline int run_islands() {
  int failures = 0;
  std::printf("islands: a 4x3 archipelago survey on disjoint_set_union_t\n");

  // --- two DSU rides of the same log : ranked and rankless --------------
  // storage contract ( from the dsu.hpp catalog entry ) : the DSU owns
  // NOTHING -- the client provides the word range . parents live in
  // [ 0 , n ) ; if the range has room for 2n words the sign trick turns
  // union-by-rank on and ranks live in the back half [ n , 2n ) .
  using dsu_vec_t = disjoint_set_union_t<version_t{}, std::vector<uintlen_t>>;

  dsu_vec_t ranked{}; // ranked ride
  ranked.parent_then_rank.assign(2 * cell_count, 0);
  ranked.init(cell_count);

  dsu_vec_t rankless{}; // rankless ride ( storage exactly n words )
  rankless.parent_then_rank.assign(cell_count, 0);
  rankless.init(cell_count);

  const replay_result_t rr =
      replay_log(ranked, [&ranked](uintlen_t a, uintlen_t b) noexcept {
        return ranked.find_and_unite_root(a, b); // rank mode
      });
  const replay_result_t fr =
      replay_log(rankless, [&rankless](uintlen_t a, uintlen_t b) noexcept {
        return rankless.rankless_find_and_unite_root(a, b); // flat mode
      });

  // the brute-force oracle over the same land history :
  const std::array<step_t, event_count> oracle = flood_fill_oracle(rr.land_at);

  // --- per-event series checks ( pinned , hand-derived ) ----------------
  bool series_ok = true, united_ok = true, merges_ok = true, land_ok = true;
  bool ranked_vs_oracle = true, rankless_vs_oracle = true, modes_agree = true;
  for (uintlen_t e = 0; e < event_count; ++e) {
    series_ok = series_ok && rr.steps[e].islands == expected_islands[e];
    united_ok =
        united_ok && rr.steps[e].nw_se_united == expected_nw_se_united[e];
    merges_ok = merges_ok && rr.steps[e].merges == expected_merges[e];
    land_ok = land_ok && rr.steps[e].land_cells == expected_land[e];
    ranked_vs_oracle =
        ranked_vs_oracle && steps_match_oracle(rr.steps[e], oracle[e]);
    rankless_vs_oracle =
        rankless_vs_oracle && steps_match_oracle(fr.steps[e], oracle[e]);
    modes_agree = modes_agree && (fr.steps[e] == rr.steps[e]);
  }

  check(failures, cell_count == 12 && NW == 0 && SE == 11 && adjacency_agrees(),
        "grid: 4x3 = 12 cells, id = row*4+col, NW = cell 0, SE = cell 11");
  check(failures, series_ok,
        "ranked DSU island series is 1,2,3,2,2,2,2,1,1,1 (hand-derived)");
  check(failures, united_ok,
        "ranked DSU NW-SE series is F,F,F,F,F,F,F,T,T,T (united from event 8)");
  check(failures, rr.steps[0].islands == 1 && !rr.steps[0].nw_se_united,
        "event 1 (NW rises): 1 island, corners separate");
  check(failures, rr.steps[1].islands == 2,
        "event 2 (SE rises): 2 islands, the corners are separate");
  check(failures, rr.steps[2].islands == 3,
        "event 3 (center rises): 3 islands -- the archipelago's peak");
  check(failures, rr.steps[3].islands == 2 && rr.steps[3].merges == 2,
        "event 4: one new cell bridges two islands (count 3->2, 2 merges)");
  check(failures, rr.steps[4].islands == 2 && !rr.steps[4].nw_se_united,
        "checkpoint A (after event 5): 2 islands; NW and SE on DIFFERENT "
        "islands");
  check(failures,
        rr.steps[7].islands == 1 && rr.steps[7].nw_se_united &&
            rr.steps[7].merges == 2,
        "event 8 (the bridge): 1 island; NW and SE now on the SAME island "
        "(2 merges)");
  check(failures, rr.steps[9].islands == 1 && rr.steps[9].merges == 0,
        "event 10 (duplicate re-raise): 0 merges, count unchanged");
  check(failures,
        rr.steps[9].islands == 1 && rr.steps[9].land_cells == 9 && land_ok,
        "final: 1 island over 9 land cells; cells 2, 4, 10 stay sea");
  check(failures, merges_ok,
        "merge series is 0,0,0,2,1,1,1,2,1,0; total 8 = 9 cells - 1 island");

  // --- the oracle cross-checks ------------------------------------------
  check(failures, ranked_vs_oracle,
        "ranked DSU == flood-fill oracle after EVERY event (islands + "
        "united + land)");
  check(failures, rankless_vs_oracle,
        "rankless DSU == flood-fill oracle after every event too");
  check(failures, modes_agree,
        "rankless ride reproduces the ranked ride step-for-step "
        "(incl. merge counts)");

  // --- the DSU faces themselves ------------------------------------------
  const uintlen_t final_root = ranked.find_and_cache_root(NW);
  check(failures,
        ranked.get_range_size() == cell_count && ranked.has_ranks() &&
            !rankless.has_ranks() && ranked.get_rank(final_root) == 2,
        "rank mode is observable: 2n storage turns ranks on, and the "
        "surviving root's rank is 2");

  const dsu_vec_t &const_ranked = ranked; // find_no_cache_root is const
  bool water_ok = true;
  for (uintlen_t w = 0; w < cell_count; ++w) {
    const bool is_water = !rr.land_at[event_count - 1][w];
    if (is_water && const_ranked.find_no_cache_root(w) != w)
      water_ok = false; // a sea cell must be its own singleton root
    if (!is_water &&
        !rr.land_at[event_count - 1][const_ranked.find_no_cache_root(w)])
      water_ok = false; // and no land root may be a sea cell
  }
  check(failures, water_ok,
        "water cells stay their own roots (const find_no_cache_root); no "
        "land root is sea");

  bool invariant_ok = true;
  for (uintlen_t c = 0; c < cell_count; ++c) {
    if (!rr.land_at[event_count - 1][c])
      continue;
    const uintlen_t root = ranked.find_and_cache_root(c);
    invariant_ok = invariant_ok && ranked.is_cache_root_of_found_valid(root, c);
    const uintlen_t flat_root = rankless.find_and_cache_root(c);
    invariant_ok =
        invariant_ok && rankless.is_cache_root_of_found_valid(flat_root, c);
  }
  check(failures, invariant_ok,
        "post-compression invariant holds: is_cache_root_of_found_valid for "
        "every land cell (both modes)");

  check(failures, compile_time_replay_agrees() && compile_time_oracle_agrees(),
        "the whole log also replays at COMPILE time (constexpr DSU + "
        "static_assert)");

  std::printf("%s\n",
              failures == 0 ? "RESULT: ALL CHECKS PASSED" : "RESULT: FAILED");
  return failures; // 0 iff every pinned fact passed
}
} // namespace islands_demo
using islands_demo::run_islands;

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : int
// run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) with _ being / -- the
// cmake wrapper ( the generated tus/<slug>.cpp ) calls this face over
// this program 's own run entry ( the historical spelling stays ) .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int run_test_graph_users_usage_islands(int argc, char **argv) {
  (void)argc;
  (void)argv;
  return run_islands();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_GRAPH_USERS_USAGE_ISLANDS_FILE_
