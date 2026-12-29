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
#ifndef MJZ_GRAPH_USERS_USAGE_KITCHENSINK_FILE_
#define MJZ_GRAPH_USERS_USAGE_KITCHENSINK_FILE_

/* UX-study file ( task "kitchensink" ) : the food truck 's dinner rush --
   a resource-constrained critical-path LIST schedule of 8 prep steps on 2
   station slots , a forgotten mutual dependency ( the cycle case ) , and
   the recurrence MII of the repeatable order line -- written by a
   FIRST-TIME user of the library ( only QUICKSTART.md + ALGO.md +
   opt/schedule.hpp 's banner ) . Plain user code on purpose -- no macros ,
   no main() . Every expectation below was hand-derived BEFORE any
   library call ran -- the pins quote these derivations .

   THE RUSH ( row n = the steps n waits for ; ONE resource class " station
   slot " , capacity 2 , every step holds 1 slot for its whole duration ) :
     0 fire the griddle   4  {}      1 chop salsa veg  3  {}
     2 sear the protein   6  {0}     3 toast tortillas 2  {0}
     4 toss the slaw      3  {1}     5 build the tacos 5  {2,3}
     6 plate & garnish    4  {4,5}   7 bag & hand off   2  {6}
   hand priorities ( longest latency path BELOW each step , leaves first )
   : prio(7)=2 prio(6)=6 prio(5)=11 prio(4)=9 prio(2)=17 prio(3)=13
   prio(1)=12 prio(0)=max(17,13)+4=21 ; critical path 0-2-5-6-7 =
   4+6+5+4+2 = 21 cycles -- no schedule with ANY station count beats 21 .
   hand-tracing the banner 's scheduler ( ready max-heap , priority desc /
   ties by id ; the head starts at max ( dep finishes , the k-th smallest
   unit free time with k = use count = 1 ) ; the FIRST unit in arena order
   with free <= start takes the step ) :
     pop 0 -> start 0 , A [0,4)        pop 2 -> dep 4 -> 4 , A [4,10)
     pop 3 -> dep 4 -> 4 , B [4,6)     pop 1 -> min free 6 -> 6 , B [6,9)
     pop 5 -> dep 10 -> 10 , A [10,15) pop 4 -> dep 9 -> 9 , B [9,12)
     pop 6 -> dep 15 -> 15 , B [15,19) pop 7 -> dep 19 -> 19 , A [19,21)
   -> order [0 2 3 1 5 4 6 7] , starts {0,6,4,4,9,10,15,19} , makespan 21 .
   two surprises the trace forced on me ( kept as hit ) :
     * the greedy is NOT work-conserving : unit B idles [0,4) although
       step 1 is ready from cycle 0 ( the ready LIST 's priority order
       rules ) . my own work-conserving time-stepped two-station
       simulation still lands on 21 == the critical-path bound : the
       kernel 's greedy schedule is optimal under 2 stations .
     * which STATION serves a step is MY reconstruction , not the kernel 's
       answer : the tuple carries start cycles only , no unit identity .
   THE CYCLE ( closing-time chaos ) : 0 preheat lamp 2 waits {} ; 1 baste
   3 waits {2} ; 2 glaze 4 waits {1} ( the FORGOTTEN MUTUAL dependency --
   each waits for the other ) ; 3 rest 1 waits {3} ( a self dep , a one
   step cycle ) ; 4 plate specials 5 waits {1} ( downstream of a cycle ) .
   hand : {1,2} is a nontrivial SCC and 3 self-loops -> the banner 's
   unschedulable contract : all three leave on_unschedulable ASCENDING
   ( 1 , 2 , 3 ) and keep the -1 start sentinel . the two leaves ,
   prio(4)=5 > prio(0)=2 -> pop 4 then 0 , both start 0 ( two free
   stations ) -> order [4 0] , makespan 5 . my FIRST paper pass BLOCKED
   step 4 ( it waits for the cyclic step 1 -- forever ) ; the banner 's
   exact wording " the ready nodes ( every SCHEDULABLE dep done ) " says
   otherwise : an unschedulable dep is DROPPED from the readiness and
   the start accounting , not awaited -- step 4 still runs at start 0 .
   THE RECURRENCE MII ( the repeatable order line ) : the line takes an
   order ( 6 ) , grills the fill ( 9 ) , wraps & hands off ( 7 ) ; every
   dependence carries distance 1 ( the next order 's stage waits for
   this order 's stage ) , so the 3-dependence loop spans 3 orders :
     rows 0:{2} 1:{0} 2:{1} : e0 = 0 waits 2 ( the wrap , lat 7 ) ,
     e1 = 1 waits 0 ( the take , lat 6 ) , e2 = 2 waits 1 ( the grill ,
     lat 9 ) -> line ratio ( 7+6+9 ) / ( 1+1+1 ) = 22/3 = 7 1/3 -> 8
   the fryer loop : drop fries ( 6 ) <-> salt & basket ( 5 ) , both
   distance 1 ( a 2-order loop ) : rows 3:{4} 4:{3} , e3 lat 5 , e4 lat 6
   -> fryer ratio ( 5+6 ) / ( 1+1 ) = 11/2 = 5.5 -> 6 . combined ( the
   5-stage graph , both loops ) : RecMII = ceil ( max ( 22/3 , 11/2 ) )
   = ceil ( 22/3 ) = 8 -- the line loop binds . the rush graph is a DAG
   : no cycle -> 0 ( the cyclic-core restriction answers without one dp
   cell ) . a zero-distance self recurrence ( lat 5 , dist 0 ) is the
   banner 's unbounded case : the latency cap max edge latency *
   node count = 5 * 1 = 5 .

   First-timer trail notes ( kept where they were hit ) :
     * the QUICKSTART preamble does NOT reach this family : the schedule
       kernels live one namespace deeper , mjz::graph_ns::opt_ns . my
       first probe compile said so , exactly :
         error: 'calculate_critical_path_list_schedule' was not declared
         in this scope; did you mean
         'mjz::graph_ns::opt_ns::calculate_critical_path_list_schedule'?
       ( QUICKSTART 's combinatorics paragraph DOES say it -- I read too
       fast and tripped it anyway . )
     * the answer is a 3-tuple ( order , start per node , makespan ) --
       structured bindings work ( mjz::tuple_t carries the tuple faces ) .
       the start vector is NODE-indexed with uintlen_t(-1) sentinels for
       unscheduled nodes , while the order vector is by schedule POSITION
       -- conflating the two is the easy first-timer mistake .
     * the MII weight callbacks are keyed by FLAT CSR EDGE IDS (
       row-major ) , not by ( node , dep ) pairs : I filled my per-edge
       tables through index_range() and double-checked every id 's (
       from , to ) with get_edge_from/get_edge_to before trusting any
       number .
     * schedule.hpp is a clean-rows CONTRACT file ( the catalog 's own
       warning ) : junk deps are UB -- I fed it exact rows only .
     * the QUICKSTART 's no-op g::dummy_lambda_t{} works for the
       scheduler 's event callbacks ( verified below on on_unschedulable ) .
*/

#include "../../opt/schedule.hpp" // the family: list schedule + recurrence MII

namespace kitchensink_usage {

namespace g = ::mjz::graph_ns;
using namespace mjz::graph_ns::opt_ns; // see the trail note above
using mjz::uintlen_t;                  // the scalar lives in PARENT ns mjz

/* ---- oracle 1 : my own leaf-first critical-path priorities -------------
   prio( n ) = lat( n ) + max over users ( prio ) , the longest latency path
   below n -- a fixpoint relaxation over MY rows ( acyclic : it converges to
   exactly the leaf-first DP ) . */
inline std::vector<uintlen_t>
own_priorities(const std::vector<std::vector<uintlen_t>> &rows,
               const std::vector<uintlen_t> &lat) {
  const uintlen_t n = uintlen_t(rows.size());
  std::vector<std::vector<uintlen_t>> users(n);
  for (uintlen_t u = 0; u < n; ++u)
    for (uintlen_t dep : rows[u])
      users[dep].push_back(u); // u waits for dep -> dep 's user is u
  std::vector<uintlen_t> prio(n, 0);
  bool changed = true;
  while (changed) {
    changed = false;
    for (uintlen_t u = 0; u < n; ++u) {
      uintlen_t below = 0;
      for (uintlen_t user : users[u])
        if (prio[user] > below)
          below = prio[user];
      const uintlen_t want = below + lat[u];
      if (want != prio[u]) {
        prio[u] = want;
        changed = true;
      }
    }
  }
  return prio;
}

/* ---- oracle 2 : my own two-station discrete-event simulation ------------
   dumb integer time steps : whenever a station is free at t it starts the
   highest-priority step whose deps are all finished ( ties by id ) . the
   POLICY is my hand priority table , the ENGINE plain time-stepping --
   nothing like the kernel 's event-driven heap , and work-conserving
   where the kernel 's greedy is not . */
inline uintlen_t
simulate_two_stations(const std::vector<std::vector<uintlen_t>> &rows,
                      const std::vector<uintlen_t> &lat,
                      const std::vector<uintlen_t> &prio) {
  const uintlen_t n = uintlen_t(rows.size());
  uintlen_t total = 0;
  for (uintlen_t v = 0; v < n; ++v)
    total += lat[v];
  std::vector<uintlen_t> finish(n, uintlen_t(-1)); // -1 : not started yet
  uintlen_t station_free[2]{0, 0};
  uintlen_t done = 0, span = 0;
  for (uintlen_t t = 0; done < n && t <= total + 1; ++t) {
    for (uintlen_t s = 0; s < 2; ++s) {
      if (station_free[s] > t)
        continue; // busy
      uintlen_t best = uintlen_t(-1);
      for (uintlen_t v = 0; v < n; ++v) {
        if (finish[v] != uintlen_t(-1))
          continue; // already started
        bool ready = true;
        for (uintlen_t dep : rows[v])
          if (finish[dep] == uintlen_t(-1) || finish[dep] > t) {
            ready = false;
            break;
          }
        if (!ready)
          continue;
        if (best == uintlen_t(-1) || prio[v] > prio[best] ||
            (prio[v] == prio[best] && v < best))
          best = v;
      }
      if (best == uintlen_t(-1))
        continue; // the station idles this cycle
      finish[best] = t + lat[best];
      station_free[s] = finish[best];
      ++done;
      if (finish[best] > span)
        span = finish[best];
    }
  }
  return span;
}

/* ---- oracle 3 : my own strict replay of the kernel 's answer -------------
   deps respected ; two stations never double-booked ( greedy interval
   packing : sort the windows by start , hand each to the earliest-free
   station , a station still busy at the window 's start = overload ) ;
   every schedulable step scheduled exactly once . */
struct replay_report_t {
  bool deps_respected{true};
  bool stations_enough{true};
  bool order_complete{true};
  uintlen_t span{}; // my own makespan off the replayed windows
};

inline replay_report_t
replay_schedule(const std::vector<std::vector<uintlen_t>> &rows,
                const std::vector<uintlen_t> &lat,
                const std::vector<uintlen_t> &order,
                const std::vector<uintlen_t> &start_of) {
  replay_report_t r{};
  const uintlen_t n = uintlen_t(rows.size());
  std::vector<uintlen_t> end(n, 0);
  for (uintlen_t v = 0; v < n; ++v) {
    if (start_of[v] == uintlen_t(-1))
      continue;
    end[v] = start_of[v] + lat[v];
    if (end[v] > r.span)
      r.span = end[v];
  }
  for (uintlen_t v = 0; v < n; ++v) {
    if (start_of[v] == uintlen_t(-1))
      continue;
    for (uintlen_t dep : rows[v]) {
      if (start_of[dep] == uintlen_t(-1))
        continue; // the dropped ( unschedulable ) dep rule
      if (start_of[v] < end[dep])
        r.deps_respected = false; // started before its dep finished
    }
  }
  std::vector<std::pair<uintlen_t, uintlen_t>> windows{};
  for (uintlen_t v = 0; v < n; ++v)
    if (start_of[v] != uintlen_t(-1))
      windows.push_back({start_of[v], end[v]});
  std::sort(windows.begin(), windows.end());
  uintlen_t station_end[2]{0, 0};
  for (const auto &w : windows) {
    const uintlen_t pick = station_end[0] <= station_end[1] ? 0 : 1;
    if (station_end[pick] > w.first)
      r.stations_enough = false; // both stations busy inside this window
    station_end[pick] = w.second;
  }
  std::vector<uintlen_t> seen(n, 0);
  for (uintlen_t v : order) {
    if (v >= n || seen[v] || start_of[v] == uintlen_t(-1)) {
      r.order_complete = false;
      continue;
    }
    seen[v] = 1;
  }
  for (uintlen_t v = 0; v < n; ++v)
    if ((start_of[v] != uintlen_t(-1)) != (seen[v] != 0))
      r.order_complete = false; // scheduled but missing , or vice versa
  return r;
}

// "[0 6 4 ...]" -- a uint vector , the mailroute idiom
inline std::string vec_str(const std::vector<uintlen_t> &v) {
  std::string s{"["};
  for (std::size_t i = 0; i < v.size(); ++i) {
    if (i)
      s += ' ';
    s += std::to_string(v[i]);
  }
  return s + "]";
}

// "[0 - - - 0]" -- a start vector with the -1 sentinel printed as '-'
inline std::string sent_str(const std::vector<uintlen_t> &v) {
  std::string s{"["};
  for (std::size_t i = 0; i < v.size(); ++i) {
    if (i)
      s += ' ';
    if (v[i] == uintlen_t(-1))
      s += '-';
    else
      s += std::to_string(v[i]);
  }
  return s + "]";
}

// "0:[0,4) 2:[4,10) ..." -- the schedule as (start,end) windows by start
inline std::string timeline_str(const std::vector<uintlen_t> &start_of,
                                const std::vector<uintlen_t> &lat) {
  std::vector<std::pair<uintlen_t, uintlen_t>> by_start{};
  for (uintlen_t v = 0; v < start_of.size(); ++v)
    if (start_of[v] != uintlen_t(-1))
      by_start.push_back({start_of[v], v});
  std::sort(by_start.begin(), by_start.end());
  std::string s{};
  for (std::size_t i = 0; i < by_start.size(); ++i) {
    if (i)
      s += ' ';
    const uintlen_t v = by_start[i].second;
    s += std::to_string(v) + ":[";
    s += std::to_string(start_of[v]) + ',';
    s += std::to_string(start_of[v] + lat[v]) + ')';
  }
  return s;
}

inline int run_kitchensink() {
  int failures = 0;
  const auto pin = [&failures](bool ok, const std::string &fact) {
    std::printf("  [%s] %s\n", ok ? "PASS" : "FAIL", fact.c_str());
    if (!ok)
      ++failures;
  };

  std::printf("=== kitchensink: the food truck's dinner rush (first-time "
              "user of mjz::graph_ns) ===\n");

  /* ---- THE RUSH : 8 prep steps , 2 station slots ---------------------- */
  std::printf("--- the rush: 8 prep steps, 2 station slots, the "
              "critical-path list schedule ---\n");
  const std::vector<std::vector<uintlen_t>> rows{{},  {},     {0},    {0},
                                                 {1}, {2, 3}, {4, 5}, {6}};
  const g::traversal_result_t<> rush = g::make_basic_forest(rows);
  {
    pin(rush.node_count() == 8 && rush.edge_count() == 8 && rush.is_graph(),
        "R0 build: 8 steps, 8 dep arcs (rows copied verbatim), is_graph()");

    const std::vector<uintlen_t> lat{4, 3, 6, 2, 3, 5, 4, 2};
    const char *const name[8] = {"fire the griddle", "chop salsa veg",
                                 "sear the protein", "toast tortillas",
                                 "toss the slaw",    "build the tacos",
                                 "plate & garnish",  "bag & hand off"};
    std::printf("      steps (cycles, waits-for):\n");
    for (uintlen_t v = 0; v < 8; v += 2)
      std::printf("        %u %-16s %ux waits %-6s | %u %-16s %ux waits %s\n",
                  (unsigned)v, name[v], (unsigned)lat[v],
                  vec_str(rows[v]).c_str(), (unsigned)(v + 1), name[v + 1],
                  (unsigned)lat[v + 1], vec_str(rows[v + 1]).c_str());

    const std::vector<uintlen_t> prio = own_priorities(rows, lat);
    const std::vector<uintlen_t> hand_prio{21, 12, 17, 13, 9, 11, 6, 2};
    pin(prio == hand_prio,
        "R1 own leaf-first DP == hand priority table [21,12,17,13,9,11,6,2] "
        "(critical path 0-2-5-6-7 = 4+6+5+4+2 = 21 cycles)");

    // the plain face returns the 3-tuple , the events face streams pairs ,
    // on_unschedulable is the QUICKSTART 's documented no-op ( a DAG has
    // nothing to report -- R9 pins that nothing was dropped ) .
    std::vector<uintlen_t> ev_node{}, ev_start{};
    auto [order, start_of, makespan] = calculate_critical_path_list_schedule(
        rush, [&](uintlen_t node) noexcept { return lat[node]; }, uintlen_t{1},
        [](uintlen_t, uintlen_t) noexcept { return uintlen_t{1}; },
        [](uintlen_t) noexcept { return uintlen_t{2}; },
        [&](uintlen_t node, uintlen_t start) noexcept {
          ev_node.push_back(node);
          ev_start.push_back(start);
        },
        g::dummy_lambda_t{});

    const std::vector<uintlen_t> hand_order{0, 2, 3, 1, 5, 4, 6, 7};
    pin(order == hand_order,
        "R2 exact schedule order == hand trace [0,2,3,1,5,4,6,7] (ready "
        "max-heap keyed priority desc, ties by id)");

    const std::vector<uintlen_t> hand_start{0, 6, 4, 4, 9, 10, 15, 19};
    pin(start_of == hand_start,
        "R3 exact starts == hand table [0,6,4,4,9,10,15,19] (the greedy is "
        "NOT work-conserving: unit B idles [0,4) though step 1 is ready)");

    pin(makespan == uintlen_t{21}, "R4 makespan == 21 (hand trace)");
    std::printf("      kernel order : %s   starts: %s\n",
                vec_str(order).c_str(), vec_str(start_of).c_str());
    std::printf("      timeline     : %s\n",
                timeline_str(start_of, lat).c_str());

    const uintlen_t sim_span = simulate_two_stations(rows, lat, prio);
    pin(sim_span == uintlen_t{21},
        "R5 own two-station time-stepped simulation lands on makespan 21 "
        "(oracle cross-check: work-conserving engine, same hand "
        "priorities)");
    std::printf("      makespan: kernel %llu , my simulation %llu , "
                "critical path 21\n",
                (unsigned long long)makespan, (unsigned long long)sim_span);

    pin(makespan == uintlen_t{21} && sim_span == makespan,
        "R6 makespan 21 == the hand critical-path bound (0-2-5-6-7): the "
        "2-station greedy schedule is optimal -- the resource bound never "
        "binds here");

    const replay_report_t rep = replay_schedule(rows, lat, order, start_of);
    pin(rep.deps_respected,
        "R7 strict replay: every step starts at or after every dep's "
        "finish (own check off the returned starts)");
    pin(rep.stations_enough,
        "R8 strict replay: the two stations are never double-booked (own "
        "greedy interval packing of the returned windows -- they fit, "
        "with slack)");
    pin(rep.order_complete,
        "R9 strict replay: all 8 steps scheduled exactly once (nothing "
        "dropped as unschedulable, nothing duplicated)");
    pin(rep.span == makespan,
        "R10 replay span == returned makespan == max(start+lat) (my own "
        "max agrees with the kernel's scalar)");

    bool stream_ok = ev_node.size() == order.size();
    for (std::size_t i = 0; stream_ok && i < order.size(); ++i)
      stream_ok = ev_node[i] == order[i] && ev_start[i] == start_of[order[i]];
    pin(stream_ok,
        "R11 events face == plain face: on_schedule(node,start) fires "
        "exactly (order, starts) in schedule order");
  }

  /* ---- THE CYCLE : the forgotten mutual dependency -------------------- */
  std::printf("--- the cycle: a forgotten mutual dependency (closing "
              "time) ---\n");
  const std::vector<std::vector<uintlen_t>> rows_c{{}, {2}, {1}, {3}, {1}};
  const std::vector<uintlen_t> lat_c{2, 3, 4, 1, 5};
  const g::traversal_result_t<> chaos = g::make_basic_forest(rows_c);
  {
    pin(chaos.node_count() == 5 && chaos.edge_count() == 4 && chaos.is_graph(),
        "C0 build: 5 steps, 4 dep arcs (1<->2 mutual, 3->3 self, 4->1), "
        "is_graph()");

    std::vector<uintlen_t> unsched{}, ev_c{};
    auto [order_c, start_c, span_c] = calculate_critical_path_list_schedule(
        chaos, [&](uintlen_t node) noexcept { return lat_c[node]; },
        uintlen_t{1},
        [](uintlen_t, uintlen_t) noexcept { return uintlen_t{1}; },
        [](uintlen_t) noexcept { return uintlen_t{2}; },
        [&](uintlen_t node, uintlen_t start) noexcept {
          ev_c.push_back(node);
          ev_c.push_back(start);
        },
        [&](uintlen_t node) noexcept { unsched.push_back(node); });

    const std::vector<uintlen_t> hand_unsched{1, 2, 3};
    pin(unsched == hand_unsched,
        "C1 on_unschedulable fires for exactly the cyclic trio, ascending: "
        "[1,2,3] (the nontrivial SCC {1,2} plus the self-dep step 3)");

    pin(start_c[1] == uintlen_t(-1) && start_c[2] == uintlen_t(-1) &&
            start_c[3] == uintlen_t(-1),
        "C2 the unschedulable trio keeps the start sentinel uintlen_t(-1) "
        "(the node-indexed start vector)");
    std::printf("      starts: %s   unschedulable: %s\n",
                sent_str(start_c).c_str(), vec_str(unsched).c_str());

    const std::vector<uintlen_t> hand_order_c{4, 0};
    pin(order_c == hand_order_c,
        "C3 order == [4,0]: the cyclic trio never enters the schedule (the "
        "SCC filter drops them; prio(4)=5 > prio(0)=2)");

    pin(span_c == uintlen_t{5},
        "C4 makespan == 5 (plate specials [0,5) on one station, preheat "
        "lamp [0,2) on the other, both start 0)");

    pin(start_c[4] == uintlen_t{0} && start_c[0] == uintlen_t{0},
        "C5 step 4 -- which waits on the CYCLIC step 1 -- still runs at "
        "start 0: an unschedulable dep is DROPPED (\"every SCHEDULABLE "
        "dep done\"), not awaited");

    const std::vector<uintlen_t> hand_stream_c{4, 0, 0, 0};
    pin(ev_c == hand_stream_c,
        "C6 on_schedule stream == (4,0),(0,0) in schedule order (events "
        "face == plain face again)");
  }

  /* ---- THE RECURRENCE MII : the repeatable order line ----------------- */
  std::printf("--- the steady state: the recurrence MII of the repeatable "
              "order line ---\n");
  {
    // the combined recurrence graph: the 3-stage line loop + the fryer loop
    const std::vector<std::vector<uintlen_t>> rows_m{{2}, {0}, {1}, {4}, {3}};
    const g::traversal_result_t<> line = g::make_basic_forest(rows_m);
    const uintlen_t m = line.edge_count();
    // per-(row, position) design tables -- the flat edge ids are row-major
    const std::vector<std::vector<uintlen_t>> lat_d{{7}, {6}, {9}, {5}, {6}};
    const std::vector<std::vector<uintlen_t>> dist_d{{1}, {1}, {1}, {1}, {1}};
    std::vector<uintlen_t> lat_e(m, 0), dist_e(m, 0);
    bool aligned = true;
    for (uintlen_t u = 0; u < 5; ++u) {
      const auto ids = line.index_range()[u];
      for (uintlen_t j = 0; j < rows_m[u].size(); ++j) {
        const uintlen_t e = ids[j];
        if (e >= m || line.get_edge_from(e) != u ||
            line.get_edge_to(e) != rows_m[u][j])
          aligned = false;
        lat_e[e] = lat_d[u][j];
        dist_e[e] = dist_d[u][j];
      }
    }
    pin(line.node_count() == 5 && m == 5 && line.is_graph() && aligned,
        "M0 build: 5 stages, 5 recurrence arcs; the flat edge ids are "
        "row-major and my (u,v,lat,dist) fill aligns (own "
        "get_edge_from/get_edge_to check on every edge)");

    const uintlen_t mii = calculate_recurrence_mii(
        line, [&](uintlen_t e) noexcept { return lat_e[e]; },
        [&](uintlen_t e) noexcept { return dist_e[e]; });
    pin(mii == uintlen_t{8},
        "M1 combined MII == 8 == ceil(22/3): the line loop (take 6 + grill "
        "9 + wrap 7 over 3 orders) is the binding recurrence, the exact "
        "max cycle ratio is the rational 22/3");
    std::printf("      line loop : 22/3 = 7 1/3 -> 8 ; fryer loop : "
                "11/2 = 5.5 -> 6 ; combined answer %llu\n",
                (unsigned long long)mii);

    {
      const std::vector<std::vector<uintlen_t>> rows_a{{2}, {0}, {1}};
      const g::traversal_result_t<> loop = g::make_basic_forest(rows_a);
      const std::vector<uintlen_t> lat_a{7, 6, 9}, dist_a{1, 1, 1};
      const uintlen_t mii_a = calculate_recurrence_mii(
          loop, [&](uintlen_t e) noexcept { return lat_a[e]; },
          [&](uintlen_t e) noexcept { return dist_a[e]; });
      pin(mii_a == uintlen_t{8},
          "M2 the line loop alone == 8 (cycle ratio 22/3, ceil 8)");
    }
    {
      const std::vector<std::vector<uintlen_t>> rows_b{{1}, {0}};
      const g::traversal_result_t<> fry = g::make_basic_forest(rows_b);
      const std::vector<uintlen_t> lat_b{5, 6}, dist_b{1, 1};
      const uintlen_t mii_b = calculate_recurrence_mii(
          fry, [&](uintlen_t e) noexcept { return lat_b[e]; },
          [&](uintlen_t e) noexcept { return dist_b[e]; });
      pin(mii_b == uintlen_t{6},
          "M3 the fryer loop alone == 6 (cycle ratio 11/2 = 5.5, ceil 6)");
    }
    {
      const uintlen_t mii_dag = calculate_recurrence_mii(
          rush, [](uintlen_t) noexcept { return uintlen_t{1}; },
          [](uintlen_t) noexcept { return uintlen_t{1}; });
      pin(mii_dag == uintlen_t{0},
          "M4 the 8-step rush graph (a DAG) answers 0: no dependence cycle "
          "-> no recurrence bound (the cyclic-core restriction)");
    }
    {
      const std::vector<std::vector<uintlen_t>> rows_u{{0}};
      const g::traversal_result_t<> hold = g::make_basic_forest(rows_u);
      const uintlen_t mii_u = calculate_recurrence_mii(
          hold, [](uintlen_t) noexcept { return uintlen_t{5}; },
          [](uintlen_t) noexcept { return uintlen_t{0}; });
      pin(mii_u == uintlen_t{5},
          "M5 (bonus) a zero-distance self recurrence answers the unbounded "
          "sentinel: max edge latency * node count = 5 * 1 = 5");
    }
  }

  std::printf(failures ? "RESULT: %d FACT(S) FAILED\n"
                       : "RESULT: ALL FACTS VERIFIED (0 failures)\n",
              failures);
  return failures;
}

} // namespace kitchensink_usage

// the entry must also be visible UNQUALIFIED for a plain TU that just
// includes this header and calls run_kitchensink() ( the gate 's shape ) --
// the same lift the sibling usage files need at their suite boundary .
using kitchensink_usage::run_kitchensink;

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : int
// run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) with _ being / -- the
// cmake wrapper ( the generated tus/<slug>.cpp ) calls this face over
// this program 's own run entry ( the historical spelling stays ) .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int run_test_graph_users_usage_kitchensink(int argc, char **argv) {
  (void)argc;
  (void)argv;
  return run_kitchensink();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_GRAPH_USERS_USAGE_KITCHENSINK_FILE_
