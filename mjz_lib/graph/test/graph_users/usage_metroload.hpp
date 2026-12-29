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
// usage_metroload.hpp -- task "metroload": a metro line's natural circuits.
//
// SCENARIO (the TUI face draws exactly this): the Northline is a metro map
// with express shortcuts.  Trains run the directed track graph out of the
// Depot(0).  The line's "circuits" (natural loops) tell the operations desk
// where closing one shortcut traps which stations: every station inside a
// circuit is dominated by the circuit's header, so any depot path to it must
// pass the header first.  One main ring runs Northgate(1) -> Riverside(2) ->
// CENTRAL HUB(3) -> Market(4) -> South Pier(5) -> back to Northgate(1); the
// express shortcut through the Yards(6) closes a SECOND, smaller circuit at
// the HUB itself (3 -> 6 -> 3); the Airport branch (7,8,9,10) is a plain spur
// that never loops back.
//
// THE TRACK GRAPH (11 stations, 12 directed tracks):
//     0 Depot      -> {1}
//     1 Northgate  -> {2}              (main-ring header, ring closure point)
//     2 Riverside  -> {3}
//     3 HUB        -> {4, 6, 7}        (ring / express shortcut / branch)
//     4 Market St  -> {5}
//     5 South Pier -> {1}              <== MAIN-RING BACK EDGE 5->1
//     6 Yards      -> {3}              <== EXPRESS BACK EDGE 6->3
//     7 Westgate   -> {8}
//     8 Airport Jn -> {9}
//     9 Airport Tm -> {10}
//    10 Cargo      -> {}
//
// HAND DERIVATIONS (all done on paper BEFORE any library call; every fact
// below is pinned against the kernel answers in run_metroload()).
//
// (1) Preds (transpose, hand-inverted): preds[0]={}; preds[1]={0,5};
//     preds[2]={1}; preds[3]={2,6}; preds[4]={3}; preds[5]={4}; preds[6]={3};
//     preds[7]={3}; preds[8]={7}; preds[9]={8}; preds[10]={9}.
//
// (2) Reachability from Depot(0): everything is reached (0->1 feeds the whole
//     map); node 10 is a dead end, never re-visited.
//
// (3) Immediate dominators (the only first-arrival road in):
//     idom = [0,0,1,2,3,4,3,3,7,8,9]  (idom[0]=0 root)
//     why idom[3]=2: node 6 (the other pred of 3) is itself only reachable
//     through 3, so every FIRST arrival at the hub comes from Riverside(2).
//
// (4) Full dominance relation dom[v][u] (v dom u), read off the dominator
//     tree 0->1->2->3->{4->5, 6, 7->8->9->10} (pinned as the 11x11 matrix):
//       0 dom all;  1 dom {1..10};  2 dom {2..10};  3 dom {3,4,5,6,7,8,9,10};
//       4 dom {4,5}; 5 dom {5}; 6 dom {6}; 7 dom {7,8,9,10};
//       8 dom {8,9,10}; 9 dom {9,10}; 10 dom {10}.
//
// (5) Back edges (u->v with v dom u): exactly two:
//       5->1  (Northgate dom South Pier -- the ring closes)
//       6->3  (Hub dom Yards -- the express circuit closes)
//     Every other track fails the test (e.g. 0->1: 1 does not dominate the
//     depot; 2->3: 3 does not dominate 2).
//
// (6) MAIN RING = natural loop of back edge 5->1, header Northgate(1):
//     members = {1} + stations reaching 5 without passing 1
//              = {1,2,3,4,5,6}   (six stations)
//     the Yards(6) is a ring member: 6 reaches 5 via 6->3->4->5 avoiding 1.
//
// (7) EXPRESS CIRCUIT = natural loop of back edge 6->3, header HUB(3):
//     members = {3} + stations reaching 6 without passing 3 = {3,6}.
//     The Hub is a member of BOTH circuits ("sharing the hub"): the express
//     circuit is the Hub's own loop, nested INSIDE the ring.
//
// (8) NESTING: express {3,6} is a strict subset of ring {1,2,3,4,5,6}; both
//     circuits are reducible (one header each, no irreducible second entry).
//     loop.hpp's row layout is [header | back-edge sources | rest], so row 1
//     starts [1,5,...] and row 3 starts [3,6,...].
//
// (9) Nesting outputs (emit_empty=true face: row index == station id, 11
//     rows; sizes processed smallest-first, so row 3 (size 2) before row 1
//     (size 6)):
//       inner_most = [-,1,1,3,1,1,3,-,-,-,-]   (- = none, i.e. no circuit)
//       nest_of_loop = all 0 except nest[3] = 1 (one enclosing circuit)
//       outer_most[3] = 1 (the ring), outer_most[1] = 1, others self
//       per-station depth = [0,1,1,2,1,1,2,0,0,0,0]  (the Hub rides both)
//
// (10) The Depot(0) and the Airport branch {7,8,9,10} appear in NO circuit
//     row: no back edge ever closes on them, no row claims them.
//
// (11) "Closing the shortcut" story facts, all derivable from (4):
//     - every ring member m != 1 is dominated by 1 (trapped behind
//       Northgate if 5->1 is the only way onward),
//     - the Yards is dominated by the Hub (6's only exit is the shortcut
//       6->3 itself),
//     - the branch is reachable only through the Hub (3 dom 7,8,9,10), and
//     - the ONLY track leaving the ring set {1..6} is 3->7.
//
// Kernels exercised (all read before use): loop.hpp's
//   calculate_natural_loops_with_header_given_dominance_intervals
//   calculate_nesting_of_natural_loop_headers
// with glue from csr.hpp / dom.hpp / search.hpp / base.hpp
// (calculate_dominators_from_entry, make_dominator_forest_given_dominators,
//  calculate_dominance_intervals_given_dominators_and_forest,
//  is_superset_interval_of_fn).
#ifndef MJZ_GRAPH_USERS_USAGE_METROLOAD_FILE_
#define MJZ_GRAPH_USERS_USAGE_METROLOAD_FILE_

#include "../../csr.hpp"
#include "../../dom.hpp"
#include "../../loop.hpp"
#include "../../search.hpp"

namespace metroload_demo {
using namespace mjz;           // the scalars
using namespace mjz::graph_ns; // the graph family

// ------------------------------------------------------------------ scenario
enum : uintlen_t {
  S_depot = 0, // 0: entry (all trains start here)
  S_north,     // 1: Northgate -- main-ring header
  S_river,     // 2: Riverside
  S_hub,       // 3: CENTRAL HUB -- express-circuit header
  S_market,    // 4: Market St
  S_south,     // 5: South Pier (ring latch)
  S_yards,     // 6: Express Yards (express latch)
  S_west,      // 7: Westgate (branch)
  S_airj,      // 8: Airport Junction (branch)
  S_airt,      // 9: Airport Terminal (branch)
  S_cargo,     // 10: Cargo Siding (branch dead end)
  S_count
};
inline constexpr uintlen_t NST = S_count;
inline constexpr uintlen_t ENTRY = S_depot;

// per-station successor lists (the directed tracks)
inline const std::vector<std::vector<uintlen_t>> track_rows{
    {S_north},                   // 0 Depot
    {S_river},                   // 1 Northgate
    {S_hub},                     // 2 Riverside
    {S_market, S_yards, S_west}, // 3 HUB: ring / shortcut / branch
    {S_south},                   // 4 Market St
    {S_north},                   // 5 South Pier (back edge 5->1)
    {S_hub},                     // 6 Yards (back edge 6->3)
    {S_airj},                    // 7 Westgate
    {S_airt},                    // 8 Airport Jn
    {S_cargo},                   // 9 Airport Tm
    {}                           // 10 Cargo Siding
};

// ------------------------------------------------- hand-pinned expectations
inline constexpr uintlen_t pin_idom[NST] = {0, 0, 1, 2, 3, 4, 3, 3, 7, 8, 9};
// pin_dom[v][u] : 1 iff v dominates u (hand-derived; see derivation (4))
inline constexpr bool pin_dom[NST][NST] = {
    {1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1}, {0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1},
    {0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1}, {0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1},
    {0, 0, 0, 0, 1, 1, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1},
    {0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1}, {0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1},
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1}};
// back edges (source,target), hand-derived via "target dominates source"
inline constexpr uintlen_t pin_back_edges[2][2] = {{S_south, S_north},
                                                   {S_yards, S_hub}};
// circuit member masks, hand-derived (rows 1 and 3 of the loop forest)
inline constexpr bool pin_ring[NST] = {false, true,  true,  true,  true, true,
                                       true,  false, false, false, false};
inline constexpr bool pin_express[NST] = {
    false, false, false, true, false, false, true, false, false, false, false};
// nesting outputs of calculate_nesting_of_natural_loop_headers with the
// emit_empty=true face (loop row index == station id), hand-derived:
inline constexpr uintlen_t pin_inner_most[NST] = {uintlen_t(-1),
                                                  1,
                                                  1,
                                                  3,
                                                  1,
                                                  1,
                                                  3,
                                                  uintlen_t(-1),
                                                  uintlen_t(-1),
                                                  uintlen_t(-1),
                                                  uintlen_t(-1)};
inline constexpr uintlen_t pin_nest[NST] = {0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0};
inline constexpr uintlen_t pin_outer_most[NST] = {0, 1, 2, 1, 4, 5,
                                                  6, 7, 8, 9, 10};
inline constexpr uintlen_t pin_depth[NST] = {0, 1, 1, 2, 1, 1, 2, 0, 0, 0, 0};

// ------------------------------------------------------------- test plumbing
struct metroload_report_t {
  uintlen_t fails{};
  uintlen_t total{};
};
inline void check(metroload_report_t &rep, bool ok, const char *what,
                  const char *detail = "") noexcept {
  ++rep.total;
  rep.fails += !ok;
  std::printf("[%s] check %2u : %s%s%s\n", ok ? "PASS" : "FAIL",
              (unsigned)rep.total, what, *detail ? "  -> " : "", detail);
}
// tiny rotating set formatter (ids < 11; up to 12 members printed)
inline const char *fmt_set(const uintlen_t *p, uintlen_t n) noexcept {
  static char buf[12][96];
  static uintlen_t rot{};
  char *w = buf[rot % 12];
  rot = (rot + 1) % 12;
  *w++ = '{';
  for (uintlen_t i = 0; i < n && i < 12; ++i) {
    if (i)
      *w++ = ',';
    w += std::snprintf(w, 32, "%u", unsigned(p[i]));
  }
  *w++ = '}';
  *w = 0;
  return buf[(rot + 11) % 12];
}
template <class Forest>
inline const char *fmt_row_of(const Forest &f, uintlen_t r) noexcept {
  uintlen_t tmp[16];
  uintlen_t n = 0;
  for (uintlen_t m : f.get_row_of(r))
    if (n < 16)
      tmp[n++] = m;
  return fmt_set(tmp, n);
}
template <class Forest>
inline bool row_has(const Forest &f, uintlen_t r, uintlen_t x) noexcept {
  for (uintlen_t m : f.get_row_of(r))
    if (m == x)
      return true;
  return false;
}
template <class Forest>
inline uintlen_t row_size_of(const Forest &f, uintlen_t r) noexcept {
  uintlen_t n = 0;
  for (uintlen_t q : f.get_row_of(r)) {
    (void)q;
    ++n;
  }
  return n;
}
template <class Forest>
inline bool row_set_is(const Forest &f, uintlen_t r, const bool *pin) noexcept {
  for (uintlen_t u = 0; u < NST; ++u)
    if (row_has(f, r, u) != pin[u])
      return false;
  return true;
}
template <class Forest>
inline void row_prefix_of(const Forest &f, uintlen_t r, uintlen_t &p0,
                          uintlen_t &p1) noexcept {
  p0 = p1 = 99; // first two entries of a row (99 = absent)
  uintlen_t i = 0;
  for (uintlen_t m : f.get_row_of(r)) {
    if (!i)
      p0 = m;
    else if (i == 1)
      p1 = m;
    ++i;
  }
}
// every cell of an NST x NST relation must match the hand pin
inline bool all_pairs(auto &&rel, const bool (&pin)[NST][NST]) noexcept {
  for (uintlen_t v = 0; v < NST; ++v)
    for (uintlen_t u = 0; u < NST; ++u)
      if (bool(rel(v, u)) != pin[v][u])
        return false;
  return true;
}

// ---------------------------------------------------------------- the oracle
// my own brute-force machinery, written directly over the hardcoded track
// rows (the library only ever sees forests built from them).
// can a train walk from -> to without visiting 'avoid'? (avoid==NST: none)
inline bool brute_reach(uintlen_t from, uintlen_t to,
                        uintlen_t avoid) noexcept {
  if (from == avoid || to == avoid)
    return false;
  bool seen[NST] = {};
  uintlen_t stack[NST], top = 0;
  seen[from] = true;
  stack[top++] = from;
  while (top) {
    uintlen_t x = stack[--top];
    if (x == to)
      return true;
    for (uintlen_t y : track_rows[x])
      if (y != avoid && !seen[y]) {
        seen[y] = true;
        stack[top++] = y;
      }
  }
  return false;
}
// v dominates u <=> every depot->u route passes v <=> no depot->u route in
// the map without v
inline bool brute_dom(uintlen_t v, uintlen_t u) noexcept {
  return v == u || !brute_reach(ENTRY, u, v);
}

// ------------------------------------------------------------------ the demo
inline int run_metroload() noexcept {
  metroload_report_t rep{};
  std::printf("== metroload: 11 stations, 12 tracks, 2 natural circuits ==\n");
  // glue: the CSR + the dominator analyses feeding loop.hpp
  const traversal_result_t<> g = make_basic_forest(track_rows);
  const traversal_result_t<> preds = g.make_inv();
  const std::vector<uintlen_t> idoms =
      calculate_dominators_from_entry(ENTRY, g, preds);
  const auto dom_forest =
      make_dominator_forest_given_dominators<version_t{}>(idoms);
  const auto ivs = calculate_dominance_intervals_given_dominators_and_forest(
      dom_forest, idoms); // (begin,end) dominance intervals

  // ---- A. the graph itself, pinned ----------------------------------------
  check(rep, g.is_graph() && g.node_count() == NST && g.edge_count() == 12,
        "CSR built: 11 stations, 12 tracks, is_graph()");
  {
    bool ok =
        row_has(preds, S_north, S_depot) && row_has(preds, S_north, S_south) &&
        row_has(preds, S_hub, S_river) && row_has(preds, S_hub, S_yards) &&
        row_has(preds, S_cargo, S_airt) && row_size_of(preds, S_depot) == 0 &&
        row_size_of(preds, S_cargo) == 1;
    check(rep, ok, "direction pin: preds rows hold CFG predecessors",
          "preds[1]={0,5} preds[3]={2,6} preds[0]={} preds[10]={9}");
  }
  {
    bool all = true;
    for (uintlen_t i = 0; i < NST; ++i)
      all = all && brute_reach(ENTRY, i, NST);
    check(rep, all, "every station is reached from the Depot",
          "(licenses the removal-based dominator oracle)");
  }
  // ---- B. the dominator oracle (dom.hpp + my own) -------------------------
  {
    bool ok = idoms.size() == NST;
    for (uintlen_t i = 0; ok && i < NST; ++i)
      ok = idoms[i] == pin_idom[i];
    check(rep, ok, "dom.hpp idom array == hand-pinned [0,0,1,2,3,4,3,3,7,8,9]");
  }
  check(rep, all_pairs(brute_dom, pin_dom),
        "oracle: brute dominance == hand matrix (121 ordered pairs)");
  {
    auto dominates =
        is_superset_interval_of_fn<version_t{}>(ivs.first, ivs.second);
    check(rep, all_pairs(dominates, pin_dom),
          "interval dominance == hand matrix (121 ordered pairs)");
  }
  {
    bool ok = true;
    for (uintlen_t i = 0; i < NST; ++i)
      ok = ok && ivs.first[i] != 0; // begin==0 is the unset sentinel
    check(rep, ok, "no station is interval-less (all reachable from Depot)");
  }
  { // back edges: u->v iff v dom u, over all 12 tracks, two independent ways
    auto dominates =
        is_superset_interval_of_fn<version_t{}>(ivs.first, ivs.second);
    uintlen_t found = 0;
    uintlen_t src[4], dst[4];
    for (uintlen_t u = 0; u < NST; ++u)
      for (uintlen_t v : track_rows[u])
        if (dominates(v, u)) {
          src[found] = u;
          dst[found] = v;
          ++found;
        }
    bool ok = found == 2;
    for (uintlen_t k = 0; ok && k < 2; ++k) {
      bool pinned = false;
      for (auto &e : pin_back_edges)
        pinned = pinned || (e[0] == src[k] && e[1] == dst[k]);
      ok = ok && pinned && brute_dom(dst[k], src[k]);
    }
    check(rep, ok, "back edges == hand pins {(5->1),(6->3)} on both oracles",
          fmt_set(src, found));
  }
  // ---- C. natural loops (loop.hpp) -----------------------------------------
  const traversal_result_t<> loops =
      calculate_natural_loops_with_header_given_dominance_intervals(
          ivs.first, ivs.second, preds, true);
  {
    bool ok = loops.node_count() == NST;
    for (uintlen_t r = 0; ok && r < NST; ++r) {
      uintlen_t n = row_size_of(loops, r);
      ok = ok && ((r == S_north || r == S_hub) ? n > 1 : n == 0);
      if (n) // non-empty rows start with the header (row id == station id)
        ok = ok && *loops.get_row_of(r).begin() == r;
    }
    check(rep, ok,
          "loop.hpp emit_empty face -> 11 rows, row index == station id,"
          " only headers Northgate(1)+Hub(3) own circuits, header first");
  }
  {
    uintlen_t p0, p1;
    row_prefix_of(loops, S_north, p0, p1);
    check(rep,
          p0 == S_north && p1 == S_south &&
              row_set_is(loops, S_north, pin_ring),
          "MAIN RING of Northgate(1): members {1,2,3,4,5,6}, prefix [1|5]",
          fmt_row_of(loops, S_north));
  }
  {
    uintlen_t p0, p1;
    row_prefix_of(loops, S_hub, p0, p1);
    check(rep,
          p0 == S_hub && p1 == S_yards && row_set_is(loops, S_hub, pin_express),
          "EXPRESS CIRCUIT of Hub(3): members {3,6}, prefix [3|6]",
          fmt_row_of(loops, S_hub));
  }
  check(rep, row_size_of(loops, S_north) == 6 && row_size_of(loops, S_hub) == 2,
        "circuit sizes: ring == 6 stations, express == 2 stations");
  // ---- D. nesting (loop.hpp) ----------------------------------------------
  {
    std::vector<uintlen_t> inner_most(NST), outer_most(NST), nest_of_loop(NST);
    calculate_nesting_of_natural_loop_headers(loops, inner_most, outer_most,
                                              nest_of_loop);
    {
      bool ok = true;
      for (uintlen_t i = 0; i < NST; ++i)
        ok = ok && inner_most[i] == pin_inner_most[i];
      check(rep, ok,
            "inner_most == hand pin [-,1,1,3,1,1,3,-,-,-,-] (Hub's innermost"
            " circuit = the express loop)");
    }
    {
      bool ok = nest_of_loop[S_hub] == 1 && nest_of_loop[S_north] == 0;
      for (uintlen_t i = 0; i < NST; ++i)
        if (i != S_hub)
          ok = ok && nest_of_loop[i] == pin_nest[i];
      check(rep, ok,
            "nest_of_loop: express(row 3) == 1, ring(row 1) == 0, rest 0");
    }
    {
      bool ok = outer_most[S_hub] == S_north && outer_most[S_north] == S_north;
      for (uintlen_t i = 0; i < NST; ++i)
        if (i != S_hub)
          ok = ok && outer_most[i] == pin_outer_most[i];
      check(rep, ok,
            "outer_most: outermost circuit of express(row 3) == ring(row 1)");
    }
    {
      bool dok = true; // per-station depth: walk outer chain from inner_most
      for (uintlen_t b = 0; b < NST; ++b) {
        uintlen_t d = 0, l = inner_most[b];
        if (l != uintlen_t(-1))
          for (++d; outer_most[l] != l; ++d)
            l = outer_most[l];
        dok = dok && d == pin_depth[b];
      }
      check(rep, dok, "per-station circuit depth == [0,1,1,2,1,1,2,0,0,0,0]",
            "the Hub rides both circuits");
    }
  }
  { // inner ⊆ outer, as member sets
    bool ok = true;
    for (uintlen_t u = 0; u < NST; ++u)
      ok = ok && (!row_has(loops, S_hub, u) || row_has(loops, S_north, u));
    check(rep, ok,
          "nesting pin: every express member is a ring member (inner ⊆ outer)");
  }
  check(rep, row_has(loops, S_north, S_hub) && row_has(loops, S_hub, S_hub),
        "the Hub(3) is SHARED: a member of both circuits (ring + express)");
  { // depot + branch appear in NO circuit row
    const uintlen_t outers[5] = {S_depot, S_west, S_airj, S_airt, S_cargo};
    bool ok = true;
    for (uintlen_t r = 0; r < NST; ++r)
      for (uintlen_t k = 0; k < 5; ++k)
        ok = ok && !row_has(loops, r, outers[k]);
    check(rep, ok,
          "Depot(0) + Airport branch {7,8,9,10} lie in NO circuit row");
  }
  // ---- E. the ops-desk story, all from (hand) dominance --------------------
  {
    auto dominates =
        is_superset_interval_of_fn<version_t{}>(ivs.first, ivs.second);
    bool ok = true;
    for (uintlen_t m : loops.get_row_of(S_north))
      ok = ok &&
           (m == S_north || (dominates(S_north, m) && brute_dom(S_north, m)));
    for (uintlen_t m : loops.get_row_of(S_hub))
      ok = ok && (m == S_hub || (dominates(S_hub, m) && brute_dom(S_hub, m)));
    check(rep, ok,
          "trap story: every circuit member is dominated by its header"
          " (ring members behind Northgate, Yards behind the Hub)");
  }
  {
    bool ok = brute_dom(S_hub, S_west) && brute_dom(S_hub, S_airj) &&
              brute_dom(S_hub, S_airt) && brute_dom(S_hub, S_cargo);
    check(rep, ok,
          "the Airport branch is reachable only through the Hub"
          " (3 dom 7,8,9,10)");
  }
  { // the only track leaving the ring set is the Hub's branch feed
    uintlen_t exits = 0, ex_u = 99, ex_v = 99;
    for (uintlen_t u = 0; u < NST; ++u)
      for (uintlen_t v : track_rows[u])
        if (pin_ring[u] && !pin_ring[v]) {
          ++exits;
          ex_u = u;
          ex_v = v;
        }
    check(rep, exits == 1 && ex_u == S_hub && ex_v == S_west,
          "exactly one track leaves the ring: 3->7 (the branch feed at the"
          " Hub)");
  }
  { // the other knob value: rows only for the two headers
    const auto loops2 =
        calculate_natural_loops_with_header_given_dominance_intervals(
            ivs.first, ivs.second, preds, false);
    uintlen_t p0, p1, q0, q1;
    row_prefix_of(loops2, 0, p0, p1);
    row_prefix_of(loops2, 1, q0, q1);
    check(rep, loops2.node_count() == 2 && p0 == S_north && q0 == S_hub,
          "loop.hpp knob: emit_empty=false -> 2 rows [Northgate ...]"
          " [Hub ...]");
  }
  std::printf("RESULT: metroload %u checks, %u failed -> %s\n",
              (unsigned)rep.total, (unsigned)rep.fails,
              rep.fails ? "FAILURE" : "ALL PINS HOLD");
  return int(rep.fails);
}

// ------------------------------------------------------------------ the TUI
// 24 lines x 80 visible columns per frame; pure function of `frame`; the
// metro map below is the scenario drawn as a track diagram.  Colors:
//   \x1b[36m ring      \x1b[93m express circuit   \x1b[95m the shared Hub
//   \x1b[90m depot/branch (plain track)  \x1b[97m branch-lit frames
struct tui_row_t {
  std::string s{};
  uintlen_t vis{};
  void at(uintlen_t col) noexcept {
    while (vis < col) {
      s += ' ';
      ++vis;
    }
  }
  void txt(uintlen_t col, const std::string &t, const char *c) noexcept {
    at(col);
    if (c && *c) {
      s += c;
      s += t;
      s += "\x1b[0m";
    } else {
      s += t;
    }
    vis += uintlen_t(t.size());
  }
  void fin(std::string &out) noexcept {
    at(80);
    out += s;
    out += '\n';
    s.clear(); // one row per fin(): the builder resets for the next line
    vis = 0;
  }
};

inline void tui_metroload_frame(uintlen_t frame, std::string &out) noexcept {
  const uintlen_t f = frame % 8;
  const bool ring_on = (f == 1 || f == 2 || f >= 4);
  const bool express_on = (f == 3 || f >= 4);
  const bool branch_on = (f == 5 || f == 7);
  const char *c_ring = ring_on ? "\x1b[36m" : "";
  const char *c_exp = express_on ? "\x1b[93m" : "";
  const char *c_hub = (ring_on && express_on) ? "\x1b[95m"
                      : express_on            ? "\x1b[93m"
                      : ring_on               ? "\x1b[36m"
                                              : "";
  const char *c_dep = "\x1b[90m";
  const char *c_br = branch_on ? "\x1b[97m" : "\x1b[90m";
  char tag[16];
  std::snprintf(tag, sizeof tag, "frame %u/8", (unsigned)f);
  tui_row_t r;
  // y0: title
  r.txt(0, "METROLOAD -- the Northline's natural circuits (loop.hpp)", "");
  r.txt(66, tag, "");
  r.fin(out);
  // y1: blank
  r.fin(out);
  // y2: depot feed, ring header, ring back edge
  r.txt(2, "[0 Depot]", c_dep);
  r.txt(11, "------>", "");
  r.txt(18, "[1 Northgate]", c_ring);
  r.txt(31, "<====", c_ring);
  r.txt(36, "[5 South Pier]", c_ring);
  r.txt(51, "(5->1)", c_ring);
  r.fin(out);
  // y3
  r.txt(24, "|", c_ring);
  r.txt(26, "(1->2)", "");
  r.txt(45, "^", c_ring);
  r.txt(47, "(4->5)", "");
  r.fin(out);
  // y4
  r.txt(24, "v", c_ring);
  r.txt(45, "|", c_ring);
  r.fin(out);
  // y5
  r.txt(18, "[2 Riverside]", c_ring);
  r.fin(out);
  // y6
  r.txt(24, "|", c_ring);
  r.txt(26, "(2->3)", "");
  r.txt(45, "^", c_ring);
  r.fin(out);
  // y7
  r.txt(24, "v", c_ring);
  r.txt(45, "|", c_ring);
  r.fin(out);
  // y8: the hub + the market feed
  r.txt(18, "[3 CENTRAL HUB]", c_hub);
  r.txt(34, "------>", c_ring);
  r.txt(44, "[4 Market St]", c_ring);
  r.fin(out);
  // y9: express pair + branch feed
  r.txt(20, "|", c_exp);
  r.txt(22, "^", c_exp);
  r.txt(33, "\\", c_br);
  r.txt(36, "(3->7)", c_br);
  r.fin(out);
  // y10
  r.txt(20, "v", c_exp);
  r.txt(22, "|", c_exp);
  r.txt(24, "(6->3)", c_exp);
  r.txt(34, "\\", c_br);
  r.fin(out);
  // y11: yards + westgate
  r.txt(8, "[6 Express Yards]", c_exp);
  r.txt(30, "[7 Westgate]", c_br);
  r.fin(out);
  // y12..y13: branch chain
  r.txt(35, "|", c_br);
  r.fin(out);
  r.txt(35, "v", c_br);
  r.fin(out);
  r.txt(28, "[8 Airport Junction]", c_br);
  r.fin(out);
  r.txt(35, "|", c_br);
  r.fin(out);
  r.txt(35, "v", c_br);
  r.fin(out);
  r.txt(28, "[9 Airport Terminal]", c_br);
  r.fin(out);
  r.txt(35, "|", c_br);
  r.fin(out);
  r.txt(35, "v", c_br);
  r.fin(out);
  r.txt(28, "[10 Cargo Siding]", c_br);
  r.fin(out);
  // y21..y23: the per-frame narration
  const char *msg3[8][3] = {
      {"THE NORTHLINE: 11 stations, 12 directed tracks, one depot feed 0->1.",
       "ops desk hunts natural circuits: tracks that loop back behind a "
       "header.",
       "station 3 = the CENTRAL HUB. scanning the dominance intervals..."},
      {"MAIN RING: the back edge 5->1 (South Pier -> Northgate) closes it.",
       "header Northgate(1) owns every station that reaches 5 avoiding 1.",
       "walk: 1 Northgate -> 2 Riverside -> 3 Hub -> 4 Market -> 5 S.Pier."},
      {"ring members {1,2,3,4,5,6}: six stations, hub and yards included.",
       "all dominated by 1: any depot route to a member passes Northgate.",
       "closing 5->1 traps 2,3,4,5,6 behind Northgate. kernel row size 6."},
      {"EXPRESS CIRCUIT: the shortcut 6->3 (Yards -> Hub) closes a 2nd one.",
       "header = the Hub(3): members {3,6} -- 6 reaches its latch only via 3.",
       "closing 6->3 traps Express Yards behind the Hub."},
      {"NESTING: express {3,6} sits INSIDE the ring {1,2,3,4,5,6}.",
       "the Hub(3) is shared: member of both; its innermost loop = express.",
       "nest depths: ring = 0, express = 1 (one enclosing circuit)."},
      {"the Airport branch {7,8,9,10} and the Depot(0) own NO circuit.",
       "no back edge ever closes on them; branch reached only through 3.",
       "loop membership mask of 7,8,9,10 == empty in every circuit row."},
      {"nest table (kernel == hand): innermost = [-,1,1,3,1,1,3,-,-,-,-].",
       "nest[row 3] = 1; nest[row 1] = 0; outermost[row 3] = row 1 (ring).",
       "per-station depths [0,1,1,2,1,1,2,0,0,0,0]: the Hub rides both."},
      {"VERDICT: exactly 2 natural circuits, headers Northgate(1)+Hub(3).",
       "ring {1,2,3,4,5,6} (outer) contains express {3,6} (inner); branch ok.",
       "[PASS] every hand-derived pin verified -- metroload audit holds"}};
  r.txt(0, msg3[f][0], "");
  r.fin(out);
  r.txt(0, msg3[f][1], "");
  r.fin(out);
  r.txt(0, msg3[f][2], f == 7 ? "\x1b[92m" : "");
  r.txt(66, tag, "");
  r.fin(out);
}
} // namespace metroload_demo
using metroload_demo::run_metroload;
using metroload_demo::tui_metroload_frame;

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : int
// run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) with _ being / -- the
// cmake wrapper ( the generated tus/<slug>.cpp ) calls this face over
// this program 's own run entry ( the historical spelling stays ) .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int run_test_graph_users_usage_metroload(int argc, char **argv) {
  (void)argc;
  (void)argv;
  return run_metroload();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_GRAPH_USERS_USAGE_METROLOAD_FILE_
