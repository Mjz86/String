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
#ifndef MJZ_GRAPH_USERS_USAGE_RANKDAY_FILE_
#define MJZ_GRAPH_USERS_USAGE_RANKDAY_FILE_

/* UX-study file ( task "rankday" ) : the photo desk -- 7 photos , 10
   pairwise editor votes ( " photo A before photo B " ) with two
   deadlocked trios -- ranked with mjz::graph_ns 's minimum feedback arc
   set family , written by a FIRST-TIME user of the library ( no session
   context , only QUICKSTART.md + ALGO.md + the headers ) . Plain user
   code on purpose -- no macros , no main() .

   All expectations hand-derived FIRST , below , BEFORE any library call
   was run -- the pins quote these derivations .

   The desk ( votes as CSR rows {{1,3},{2},{0},{4},{5},{3},{0,1,3}} ,
   arc ids row-major ) :
        arc0 0->1 dawn before portrait      arc5 4->5 macro before night
        arc1 0->3 dawn before dusk          arc6 5->3 night before dusk
        arc2 1->2 portrait before street    arc7 6->0 crowd before dawn
        arc3 2->0 street before dawn        arc8 6->1 crowd before portrait
        arc4 3->4 dusk before macro         arc9 6->3 crowd before dusk
   photos : 0 dawn 1 portrait 2 street ( the LIGHT trio ) , 3 dusk 4
   macro 5 night ( the TONE trio ) , 6 crowd ( the favorite ) .

   Hand cycle census : EXACTLY two cycles , both 3-cycles , edge-disjoint
   -- the light trio C1={arc0,arc2,arc3} and the tone trio
   C2={arc4,arc5,arc6} . no other cycle can exist : nothing points at
   crowd ( 6 ) ; the tone trio never points back out ; the one light->tone
   vote ( arc1 dawn>dusk ) has no return path . so any feedback arc set
   must cut C1 AND C2 -> at least 2 votes . trying every single-arc
   removal : each arc lies in at most ONE cycle ( arcs 1,7,8,9 in none )
   , so the other trio survives -- 10/10 single discounts still cyclic .
   two votes suffice ( one per trio ) -> exactly 3x3 = 9 two-vote FAS 's .

   Hand-held-karp trace ( every vote weighs 1 ) . closed form :
   f[S] = [S contains all of {0,1,2}] + [S contains all of {3,4,5}] --
   the induced votes are cyclic exactly when a full trio is inside , and
   the cross votes never close a cycle . f[all 7] = 2 . the certificate
   replay , hand-run ( tie rule from the code : v scans 0..6 ascending ,
   a strict ` cost < best ` keeps the FIRST/lowest vertex of every tie ) :
     S={0,1,2,3,4,5,6} costs v0:3 v1:3 v2:2 v3:4 v4:2 v5:2 v6:2 -> pick 2
   (street) , arc2 backward S={0,1,3,4,5,6}   costs v0:2 v1:3 v3:3 v4:1 v5:1
   v6:1         -> pick 4 (macro) , arc4 backward S={0,1,3,5,6}     costs v0:1
   v1:2 v3:3 v5:0 v6:0               -> pick 5 (night) S={0,1,3,6}       costs
   v0:1 v1:2 v3:2 v6:0                     -> pick 6 (crowd) S={0,1,3} costs
   v0:0 v1:1 v3:1                           -> pick 0 (dawn) S={1,3} costs v1:0
   v3:0                                -> pick 1 (portrait) S={3} -> pick 3
   (dusk)
   -> PINNED EXPECTATIONS : removed INPUT arc ids [2,4] ( ascending ) ,
   total weight 2 , survivors ' order [2,4,5,6,0,1,3] = street , macro ,
   night , crowd , dawn , portrait , dusk . sanity : all 8 surviving
   votes run forward in that order ; both discounted votes backward .

   Bonus hand derivation ( transitive reduction of the survivors ) : the
   survivors are rows {{1,3},{},{0},{},{5},{3},{0,1,3}} -- 8 arcs ,
   renumbered row-major to survivor ids 0..7 . own waves : w0 {2,4,6}
   w1 {0,5} w2 {1,3} . the TR sweep walks nodes in DESCENDING wave order
   , each node 's successors in ascending ( wave , arc id ) :
     node 6 : (6->0) id5 [w1] first -- keep , merge reach(0)={1,3} ;
              (6->1) id6 [w2] -- 1 already covered -> DROP ;
              (6->3) id7 [w2] -- 3 already covered -> DROP
     nodes 0,2,4,5 : no sibling coverage -- keep every arc
   -> keep_edges [0,1,2,3,4,5] ( survivor ids ) = original votes
   {0,1,3,5,6,7} ; the two dropped are crowd>portrait and crowd>dusk ,
   each implied via crowd>dawn plus dawn 's two votes .

   First-timer trail notes ( kept where they were hit ) :
     * the QUICKSTART now DOES warn that the opt families live one
       namespace deeper ( mjz::graph_ns::opt_ns ) -- I still walked into
       the wall once for the record :
         error: 'calculate_minimum_feedback_arc_set_events' was not
         declared in this scope; did you mean
         'mjz::graph_ns::opt_ns::calculate_minimum_feedback_arc_set_events'?
     * the requires-clause idiom `{ weight_of_edge(+edge_index) }noexcept;`
       -- the unary + reads like a typo until you squint ( it forces a
       VALUE , not a declaration ) . a plain non-noexcept lambda dies :
         note: '(& weight_of_edge)->main()::<lambda(mjz::uintlen_t)>'
         '((+ edge_index))' is not 'noexcept'
     * the weight face : votes are unweighted -> the callback answers 1
       for every arc id , and weight_t is whatever the callback RETURNS
       ( here uintlen_t ) .
     * the exact tie rule ( lowest vertex on equal cost ) is in the DP
       loop , NOT in the banner -- the banner alone predicts the removed
       ids and the weight but not the exact order . I read the sweep to
       pin the order .
     * asserts( n < 26 ) rides the kernel : exponential ON PURPOSE ( the
       banner says 2^V plainly -- I like the honesty ) .
     * uintlen_t is uint64_t -- printf casts or to_string , never %u .
*/

#include "../../opt/rmas.hpp" // the minimum arc set family: FAS + TR faces

namespace rankday_usage {

namespace g = ::mjz::graph_ns;
using namespace mjz::graph_ns::opt_ns; // see the trail note above
using mjz::uintlen_t;                  // the scalar lives in PARENT ns mjz

/* ---- my own vote table ( the ground truth , in CSR row-major order ) ---- */
using vote_t = std::pair<uintlen_t, uintlen_t>; // (from, to): from before to
constexpr std::array<vote_t, 10> desk_votes{{
    vote_t{0, 1},
    vote_t{0, 3},
    vote_t{1, 2},
    vote_t{2, 0},
    vote_t{3, 4},
    vote_t{4, 5},
    vote_t{5, 3},
    vote_t{6, 0},
    vote_t{6, 1},
    vote_t{6, 3},
}};

inline const char *photo_name(uintlen_t p) {
  constexpr const char *names[7]{"dawn",  "portrait", "street", "dusk",
                                 "macro", "night",    "crowd"};
  return p < 7 ? names[p] : "?";
}

/* "[2 4 5 6 ...]" -- an id list */
template <class Vec> inline std::string ids_str(const Vec &xs) {
  std::string s{"["};
  for (uintlen_t i = 0; i < xs.size(); ++i) {
    if (i)
      s += ' ';
    s += std::to_string(xs[i]);
  }
  return s + "]";
}

/* "street > macro > ..." -- a ranking the order array spells */
inline std::string ranking_str(const std::vector<uintlen_t> &order) {
  std::string s{};
  for (uintlen_t i = 0; i < order.size(); ++i) {
    if (i)
      s += " > ";
    s += photo_name(order[i]);
  }
  return s;
}

/* ---- MY ORACLE #1 : naive Kahn peeling ( no library code ) ---------------
   Repeatedly peel a node whose surviving in-count is zero . fewer than 7
   peeled nodes = some cycle is still standing . O(n * votes) on purpose . */
inline bool votes_peel_to_dag(const std::vector<vote_t> &live) {
  std::vector<uintlen_t> indeg(7, 0);
  for (const vote_t &a : live)
    ++indeg[a.second];
  std::vector<uintlen_t> ready{};
  for (uintlen_t u = 0; u < 7; ++u)
    if (indeg[u] == 0)
      ready.push_back(u);
  uintlen_t peeled = 0;
  while (!ready.empty()) {
    const uintlen_t u = ready.back();
    ready.pop_back();
    ++peeled;
    for (const vote_t &a : live)
      if (a.first == u && --indeg[a.second] == 0)
        ready.push_back(a.second);
  }
  return peeled == 7;
}

/* ---- MY ORACLE #2 : naive BFS reachability ( no library code ) ----------- */
inline bool vote_reaches(const std::vector<vote_t> &live, uintlen_t s,
                         uintlen_t t) {
  std::vector<char> seen(7, 0);
  seen[s] = 1;
  std::vector<uintlen_t> q{s};
  for (uintlen_t i = 0; i < q.size(); ++i)
    for (const vote_t &a : live)
      if (a.first == q[i] && !seen[a.second]) {
        seen[a.second] = 1;
        q.push_back(a.second);
      }
  return seen[t] != 0;
}

/* ---- MY ORACLE #3 : exhaustive FAS enumeration ( no library code ) -------
   Sweep ALL 1024 discount masks : which masks leave a DAG ? the smallest
   popcount is MY minimum FAS size -- the brute force the small n buys . */
struct fas_scan_t {
  uintlen_t best_size{11};
  uintlen_t best_count{0};
  bool pair_2_4_works{false};
};

inline fas_scan_t brute_force_scan(const std::array<vote_t, 10> &votes) {
  fas_scan_t r{};
  for (uintlen_t mask = 0; mask < (uintlen_t(1) << 10); ++mask) {
    std::vector<vote_t> live{};
    for (uintlen_t e = 0; e < 10; ++e)
      if (!(mask & (uintlen_t(1) << e)))
        live.push_back(votes[e]);
    if (!votes_peel_to_dag(live))
      continue; // still cyclic: not a feedback arc set
    uintlen_t k = 0;
    for (uintlen_t m = mask; m; m &= m - 1)
      ++k; // Kernighan popcount, plain code
    if (k < r.best_size) {
      r.best_size = k;
      r.best_count = 1;
    } else if (k == r.best_size)
      ++r.best_count;
    if (mask == (uintlen_t(1) << 2 | uintlen_t(1) << 4))
      r.pair_2_4_works = true; // the pair the hand trace predicts
  }
  return r;
}

inline int run_rankday() {
  int failures = 0;
  const auto pin = [&failures](bool ok, const std::string &fact) {
    std::printf("  [%s] %s\n", ok ? "PASS" : "FAIL", fact.c_str());
    if (!ok)
      ++failures;
  };

  std::printf("=== rankday: seven photos, ten editor votes, two deadlocked "
              "trios (first-time user of mjz::graph_ns) ===\n");

  /* ---- the desk : build the CSR , check it against MY table ---------- */
  std::printf("--- the desk: the votes and the two deadlocked trios ---\n");
  const std::vector<std::vector<uintlen_t>> rows{{1, 3}, {2}, {0},      {4},
                                                 {5},    {3}, {0, 1, 3}};
  const g::traversal_result_t<> desk = g::make_basic_forest(rows);
  {
    pin(desk.node_count() == 7 && desk.edge_count() == 10 && desk.is_graph(),
        "R0 build: 7 photos, 10 votes, is_graph()");

    // my table == the CSR arc list ( every id , own get_edge_from/to scan )
    bool table_ok = true;
    for (uintlen_t e = 0; e < desk_votes.size(); ++e)
      table_ok = table_ok && desk.get_edge_from(e) == desk_votes[e].first &&
                 desk.get_edge_to(e) == desk_votes[e].second;
    pin(table_ok, "R1 my vote table == the CSR arc list (all 10 ids, own "
                  "get_edge_from/get_edge_to scan)");

    // every single-arc discount leaves a cycle ( own peeling , 10/10 )
    bool singles_all_fail = true;
    for (uintlen_t drop = 0; drop < 10; ++drop) {
      std::vector<vote_t> live{};
      for (uintlen_t e = 0; e < 10; ++e)
        if (e != drop)
          live.push_back(desk_votes[e]);
      singles_all_fail = singles_all_fail && !votes_peel_to_dag(live);
    }
    pin(singles_all_fail, "R2 no single-vote discount helps: all 10 leave a "
                          "cycle standing (own Kahn peeling)");

    const fas_scan_t scan = brute_force_scan(desk_votes);
    pin(scan.best_size == 2 && scan.best_count == 9 && scan.pair_2_4_works,
        "R3 my brute force over all 1024 masks: minimum FAS is exactly 2 "
        "votes, exactly 9 such pairs (one per trio), and {2,4} is one of "
        "them");
    std::printf("      votes: [0]dawn>portrait [1]dawn>dusk "
                "[2]portrait>street [3]street>dawn\n"
                "              [4]dusk>macro [5]macro>night [6]night>dusk "
                "[7]crowd>dawn [8]crowd>portrait [9]crowd>dusk\n");
  }

  /* ---- the kernel : the exact Held-Karp sweep ----------------------- */
  std::printf("--- the kernel: the exact minimum feedback arc set ---\n");
  std::vector<uintlen_t> removed_stream{};
  const auto result = calculate_minimum_feedback_arc_set_events(
      desk, [](uintlen_t) noexcept { return uintlen_t(1); }, // unweighted votes
      [&](uintlen_t e) noexcept { removed_stream.push_back(e); });
  {
    const std::vector<uintlen_t> hand_removed{2, 4};
    const std::vector<uintlen_t> hand_order{2, 4, 5, 6, 0, 1, 3};
    pin(result.removed_arcs == hand_removed,
        "R4 discounted votes == hand trace [2,4] (INPUT arc ids, ascending): "
        "portrait>street and dusk>macro");
    pin(result.total_weight == uintlen_t(2),
        "R5 total weight == 2 (one vote per trio, weight 1 each)");
    pin(result.order == hand_order,
        "R6 surviving ranking == hand-held-karp replay [2,4,5,6,0,1,3]");

    // the survivors : MY table minus the kernel 's own answer
    const auto is_removed = [&result](uintlen_t e) {
      return std::find(result.removed_arcs.begin(), result.removed_arcs.end(),
                       e) != result.removed_arcs.end();
    };
    std::vector<vote_t> live{};
    for (uintlen_t e = 0; e < 10; ++e)
      if (!is_removed(e))
        live.push_back(desk_votes[e]);

    pin(votes_peel_to_dag(live),
        "R7 the 8 surviving votes peel to a DAG (own Kahn peeling on the "
        "kernel's own answer)");

    std::vector<uintlen_t> pos(7, 0);
    for (uintlen_t i = 0; i < result.order.size(); ++i)
      pos[result.order[i]] = i;
    bool forward = true;
    for (const vote_t &a : live)
      forward = forward && pos[a.first] < pos[a.second];
    pin(forward, "R8 the certificate order is a true topo order: every "
                 "surviving vote runs forward (own position scan)");
    bool backward = true;
    for (uintlen_t e : result.removed_arcs)
      backward =
          backward && pos[desk_votes[e].first] > pos[desk_votes[e].second];
    pin(backward, "R9 both discounted votes run backward in the order (the "
                  "certificate is honest, own scan)");

    pin(removed_stream == result.removed_arcs,
        "R10 on_remove stream == removed_arcs, same ascending order (events "
        "face)");
    std::printf("      discounted: %s   ranking: %s\n",
                ids_str(result.removed_arcs).c_str(),
                ranking_str(result.order).c_str());

    // the range face ( ten 1s ) agrees with the events face
    const std::vector<uintlen_t> ones(10, 1);
    const auto ranged = calculate_minimum_feedback_arc_set(desk, ones);
    pin(ranged.removed_arcs == result.removed_arcs &&
            ranged.total_weight == result.total_weight &&
            ranged.order == result.order,
        "R11 range face (weights = ten 1s) agrees: same removed set, weight, "
        "order");

    const std::vector<uintlen_t> trio_light{0, 2, 3}, trio_tone{4, 5, 6};
    const auto in_trio = [](uintlen_t e, const std::vector<uintlen_t> &t) {
      return std::find(t.begin(), t.end(), e) != t.end();
    };
    pin(result.removed_arcs.size() == 2 &&
            in_trio(result.removed_arcs[0], trio_light) &&
            in_trio(result.removed_arcs[1], trio_tone) &&
            desk_votes[2] == vote_t{1, 2} && desk_votes[4] == vote_t{3, 4},
        "R12 the two discounts hit exactly one vote of each trio: arc2 "
        "(portrait>street) from the light trio, arc4 (dusk>macro) from the "
        "tone trio (own table lookup)");
  }

  /* ---- bonus : the transitive reduction of the surviving votes -------
     The survivors are a DAG ( pinned R7 ) , so the TR kernel is legal .
     Two MORE votes turn out to be redundant information : crowd>portrait
     and crowd>dusk are both implied by crowd>dawn . */
  std::printf("--- bonus: the transitive reduction of the surviving votes "
              "---\n");
  const std::vector<std::vector<uintlen_t>> survivor_rows{
      {1, 3}, {}, {0}, {}, {5}, {3}, {0, 1, 3}};
  {
    const g::traversal_result_t<> survivors =
        g::make_basic_forest(survivor_rows);
    std::vector<vote_t> survivor_votes{};
    for (uintlen_t e = 0; e < survivors.edge_count(); ++e)
      survivor_votes.push_back(
          vote_t{survivors.get_edge_from(e), survivors.get_edge_to(e)});
    pin(survivors.node_count() == 7 && survivors.edge_count() == 8 &&
            survivors.is_graph() && votes_peel_to_dag(survivor_votes),
        "T0 survivor rebuild: 8 votes, is_graph(), and acyclic by my own "
        "peeling (the TR contract)");

    std::vector<uintlen_t> keep_stream{};
    const auto tr = calculate_transitive_reduction_dag_events(
        survivors, [&](uintlen_t e) noexcept { keep_stream.push_back(e); });
    const std::vector<uintlen_t> hand_kept{0, 1, 2, 3, 4, 5};
    pin(tr.keep_edges == hand_kept,
        "T1 TR keeps exactly [0,1,2,3,4,5] of the survivor ids == the hand "
        "sweep (six votes)");
    pin(survivors.edge_count() - tr.keep_edges.size() == 2 &&
            survivors.get_edge_from(6) == 6 && survivors.get_edge_to(6) == 1 &&
            survivors.get_edge_from(7) == 6 && survivors.get_edge_to(7) == 3,
        "T2 the two dropped survivor ids 6,7 are the votes crowd>portrait and "
        "crowd>dusk (own endpoint read)");
    pin(keep_stream == tr.keep_edges,
        "T3 on_keep stream == keep_edges, ascending (events face)");

    // reachability is unchanged : my own BFS on both sides , all 49 pairs
    std::vector<vote_t> kept_votes{};
    for (uintlen_t e : tr.keep_edges)
      kept_votes.push_back(survivor_votes[e]);
    bool same_reach = true;
    for (uintlen_t s = 0; s < 7; ++s)
      for (uintlen_t t = 0; t < 7; ++t)
        same_reach = same_reach && vote_reaches(kept_votes, s, t) ==
                                       vote_reaches(survivor_votes, s, t);
    pin(same_reach,
        "T4 the reduction loses no information: for all 49 pairs my own BFS "
        "reach on the 6 kept votes == on all 8 survivors");
    std::printf("      kept votes: %s   dropped: crowd>portrait, "
                "crowd>dusk (both implied via crowd>dawn)\n",
                ids_str(tr.keep_edges).c_str());
  }

  std::printf(failures ? "RESULT: %d FACT(S) FAILED\n"
                       : "RESULT: ALL FACTS VERIFIED (0 failures)\n",
              failures);
  return failures;
}

} // namespace rankday_usage

// the entry must also be visible UNQUALIFIED for a plain TU that just
// includes this header and calls run_rankday() ( the gate 's shape ) --
// the sibling usage files tuck their entries into namespaces , so a bare
// `run_rankday()` in main() needs this lift .
using rankday_usage::run_rankday;

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : int
// run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) with _ being / -- the
// cmake wrapper ( the generated tus/<slug>.cpp ) calls this face over
// this program 's own run entry ( the historical spelling stays ) .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int run_test_graph_users_usage_rankday(int argc, char **argv) {
  (void)argc;
  (void)argv;
  return run_rankday();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_GRAPH_USERS_USAGE_RANKDAY_FILE_
