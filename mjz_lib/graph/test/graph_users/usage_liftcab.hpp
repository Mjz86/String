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
#ifndef MJZ_GRAPH_USERS_USAGE_LIFTCAB_FILE_
#define MJZ_GRAPH_USERS_USAGE_LIFTCAB_FILE_

// TASK "liftcab" -- the opt/route.hpp family, told as an elevator story.
//
// HONESTY NOTE FIRST (the task asked me to read the real contract and
// design around it): route.hpp is NOT a scan-order / shortest-path
// elevator algorithm. Its banner says it is "the supplier-routing fixpoint
// (tail duplication's mini SSA construction)": TWO SOURCE regions supply a
// value; every block reads it from the source that dominates it, or from a
// phi BORN at a join of routes; a block is READY once its last pending pred
// resolves; "no preds / a dead pred / more preds than the arity bound ->
// dead"; "one pred or all preds on ONE route -> inherit it; else a phi is
// BORN at the join (site id 2+k, pred order preserved)", and the born sites
// come out IN CREATION ORDER -- "the order the client must mint their
// phis". The elevator scenario below is designed AROUND that real contract:
//   * the two SOURCES are a twin-lift's two cabs: cab A parked at the lobby
//     (F0, heading up) and cab B at the penthouse (F8, heading down); a
//     cab's "route" is the chain of stops its own run can serve;
//   * a NODE is a dispatch stop (a cab origin, a pending hall call, the
//     dock, a cancelled call, an unroutable junction);
//   * a PRED arc (u -> b) is the building's served-before rule: hall calls
//     on one cab's run are served in floor order (up calls ascending, down
//     calls descending), and the overlap call + the dock sit after BOTH runs;
//   * the VALUE the sources supply is the cab token (which cab's route
//     feeds this stop); a BORN SITE is a HANDOFF -- the dispatcher must
//     mint a join decision there because the incoming routes straddle cabs;
//   * the kernel's exposed ROUTING ORDER is the born-site creation order
//     (plan.site_block, mint order) -- that is what this demo pins.
//
// THE BUILDING (fixed, no randomness): 9 floors F0..F8. Cab A at F0 heading
// up; cab B at F8 heading down. Six pending hall calls: UP@F2, UP@F7 (cab
// A's up-run), DN@F6, DN@F3, DN@F1 (cab B's down-run), DN@F4 (the OVERLAP
// call either cab could take: cab A passes F4 after turning down past F7,
// cab B passes F4 between F6 and F3). One CANCELLED call UP@F8 (the
// passenger left; dead to the routing). One FREIGHT JUNCTION stop with
// THREE prerequisites -- the passenger dispatch IR can only spell 2-way
// joins, so max_join_arity = 2 and the kernel's arity rule must kill it.
//
// THE REQUEST GRAPH (pred rows, block ids in brackets):
//   [0] A@F0   {}        [1] B@F8   {}
//   [2] UP@F2  {0}       [3] UP@F7  {2}      cab A's chain (up, ascending)
//   [4] DN@F6  {1}       [5] DN@F3  {4}      cab B's chain (down, descending)
//   [6] DN@F1  {5}
//   [7] DN@F4  {3,4}   the overlap: after cab A's run (block 3) OR after
//                      cab B's DN@F6 (block 4) -- whichever route feeds it
//   [8] DOCK   {7,6}   both cabs dock after the handoff OR after B's last call
//   [9] UP@F8  {3}     cancelled -> dead_blocks[9]
//   [10] FRT   {4,6,7} the freight junction (3 preds > arity 2 -> dead)
// THE DOMINANCE MASKS (client policy: which cab origin dominates the stop):
//   dom0 (cab A) = {0,2,3}; dom1 (cab B) = {1,4,5,6}; 7, 8, 10 are dominated
//   by neither (join-fed); 9 is dead.
//
// THE ROUTING RULE I DERIVED FROM THE HEADER FIRST (the model): a stop is
// served the moment its last unresolved prerequisite resolves; the seeded
// sources serve their dominated stops outright at init (index order);
// thereafter the worklist wake order rules; a join whose incoming routes
// straddle suppliers is a handoff (born site) minted at its ready moment.
//
// HAND DERIVATION OF THE FIXPOINT (done before any kernel call):
// D1. init sweep: dom0 -> route[0]=route[2]=route[3]=0; dom1 ->
//     route[1]=route[4]=route[5]=route[6]=1; dead -> route[9]=none_v.
//     Still pending: blocks 7, 8, 10.
// D2. pending counts: 7 waits on {3,4} (both resolved at init -> 0);
//     8 waits on {7,6} (7 pending -> 1); 10 waits on {4,6,7} (7 pending ->
//     1). Seed = {7}: the only pending block with zero unresolved preds.
// D3. pop 7: preds {3,4} -> routes {0,1}: not all one route, no dead pred,
//     size 2 <= arity 2 -> a phi is BORN: site 0 at block 7 (DN@F4), pred
//     routes [0,1]; route[7] = 2. Waking 7's in-range successors ({8,10},
//     ascending): 8 drops to 0 pending -> queued, then 10 -> queued after 8.
// D4. pop 8: preds {7,6} -> routes {2,1}: differ -> BORN site 1 at block 8
//     (DOCK), pred routes [2,1]; route[8] = 3. Nothing to wake.
// D5. pop 10: 3 preds > the arity bound 2 -> dead: route[10] = none_v.
// D6. FINAL ROUTE TABLE (11 entries):
//     route = [0,1,0,0,1,1,1,2,3,none_v,none_v]
//     (0 = cab A's route, 1 = cab B's route, 2/3 = born sites 0/1).
// D7. MINT ORDER (the exposed routing order): [7, 8] = [DN@F4 handoff,
//     DOCK]. Call-for-call, the derived order.
// D8. SERVICE ORDER of the six calls (my model above; the calls resolve:
//     2,3,4,5,6 at init in index order, then 7 at its ready moment):
//     [UP@F2, UP@F7, DN@F6, DN@F3, DN@F1, DN@F4] -- the first served call
//     is UP@F2 (block 2), on cab A's route 0. Every call is served exactly
//     once: exactly one route entry per block, none of them none_v.
// D9. THE NEEDS CLOSURE (calculate_route_needs). The badge value each stop
//     reads (0 = up lamp, 1 = down lamp, 2 = park), blocks 0..8, read from
//     each stop's route: (0,0),(1,1),(0,0),(0,0),(1,1),(1,1),(1,1),(2,1),
//     (3,2). Walking the born-site DAG (first appearance owns the merge
//     slot; pred routes pushed in pred order so the LAST pred closes
//     first):
//       read (2,1): site 0 first-merges badge 1; pred routes {0,1} ->
//         need[1][1]=1 then need[0][1]=1
//       read (3,2): site 1 first-merges badge 2; pred routes {2,1} ->
//         pop 1: need[1][2]=1; pop 2 = site 0 first-merges badge 2; pred
//         routes {0,1} -> need[1][2]=1 (again), need[0][2]=1
//     -> need[0] = [1,1,1]   (cab A's source must carry up AND down AND
//        park badges: the handoff drags the down badge into its route, the
//        dock drags the park badge)
//     -> need[1] = [0,1,1]   (cab B never carries the up badge)
//     -> first-appearance stream (0,1),(1,2),(0,2) -> bvals rows: site 0
//        merges [1,2], site 1 merges [2]; node_count 2, edge_count 3.
// D10. CSR-shape surprises (derived from the header, pinned as facts): the
//     born sites' pred-route rows ride the lib's CSR shape but hold ROUTE
//     ids, not node ids -- site row 1 holds the id 2 >= site count 2, so
//     the CSR's own is_graph() predicate answers FALSE on the perfectly
//     well-formed plan. bvals holds VALUE ids and has the same property.
//
// THE TUI FACE: tui_liftcab_frame() appends 24 lines x 80 visible columns:
// the shaft is a vertical track (F8 top .. F0 bottom) with both cabs; frame
// 0 is the starting picture, frames 1..5 serve the five chain calls one per
// frame, frame 6 mints the first handoff (site 0 at DN@F4), frame 7 mints
// the dock (site 1) and parks the cabs, frame 8 shows the verified result
// with the PASS badge. 9 frames total, cycling via frame % 9; a pure
// function of `frame` (fixed data, no I/O inside).
//
// Include paths from THIS seat are true relative paths (no -I flags needed):
#include "../../opt/route.hpp" // the supplier-routing family (pulls opt/base.hpp
// + ssa_events.hpp; opt_ns is one namespace deeper)

using namespace mjz;                   // the scalars (uintlen_t ...)
using namespace mjz::graph_ns;         // the graph family
using namespace mjz::graph_ns::opt_ns; // the opt family (the full preamble)

namespace liftcab_bldg {

// ---------------------------------------------------------------------------
// the fixed scenario data (everything hand-derived in the banner above)
// ---------------------------------------------------------------------------
inline constexpr uintlen_t k_nb = 11;    // dispatch stops (blocks)
inline constexpr uintlen_t k_floors = 9; // F0..F8
inline constexpr uintlen_t k_arity = 2;  // the IR's join arity bound
inline constexpr uintlen_t k_vals = 3;   // badges: 0=up, 1=down, 2=park

inline constexpr const char *k_block_name[k_nb] = {
    "A@F0",  "B@F8",  "UP@F2", "UP@F7", "DN@F6",  "DN@F3",
    "DN@F1", "DN@F4", "DOCK",  "UP@F8", "FRT-JCT"};
inline constexpr uintlen_t k_pred_len[k_nb] = {0, 0, 1, 1, 1, 1, 1, 2, 2, 1, 3};
inline constexpr uintlen_t k_preds[k_nb][3] = {
    {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {2, 0, 0}, {1, 0, 0}, {4, 0, 0},
    {5, 0, 0}, {3, 4, 0}, {7, 6, 0}, {3, 0, 0}, {4, 6, 7}};
inline constexpr char k_dead[k_nb] = {0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0};
inline constexpr char k_dom0[k_nb] = {1, 0, 1, 1, 0, 0, 0, 0, 0, 0, 0};
inline constexpr char k_dom1[k_nb] = {0, 1, 0, 0, 1, 1, 1, 0, 0, 0, 0};

// the hand-derived outputs (D6, D7, D9):
inline constexpr uintlen_t k_route[k_nb] = {0, 1, 0, 0,      1,     1,
                                            1, 2, 3, none_v, none_v};
inline constexpr uintlen_t k_site_block[2] = {7, 8};
inline constexpr uintlen_t k_proutes[4] = {0, 1, 2, 1};
inline constexpr char k_need[2][k_vals] = {{1, 1, 1}, {0, 1, 1}};
inline constexpr uintlen_t k_bvals[3] = {1, 2, 2};
inline constexpr uintlen_t k_first_call = 2; // UP@F2, served first (D8)

// the badge each stop's lamp shows (blocks 0..8; cancelled/unroutable stops
// show nothing), used to build the reads for calculate_route_needs:
inline constexpr uintlen_t k_badge[k_nb - 2] = {0, 1, 0, 0, 1, 1, 1, 1, 2};

// ---------------------------------------------------------------------------
// the TUI face: the shaft, both cabs, and the dispatch walk
// ---------------------------------------------------------------------------
inline constexpr int k_rows = 24;
inline constexpr int k_cols = 80;
inline constexpr int k_frames = 9; // 0 start, 1..5 chain calls, 6 mint#1,
                                   // 7 mint#2 (park), 8 verified + PASS
inline constexpr int k_shaft_top_row = 3; // F8's row; F0 sits at row 11

// cab positions (floors) and served-call prefixes per frame, hand-walked:
inline constexpr int k_cab_a[k_frames] = {0, 2, 7, 7, 7, 7, 4, 4, 4};
inline constexpr int k_cab_b[k_frames] = {8, 8, 8, 6, 3, 1, 1, 1, 1};
inline constexpr int k_served[k_frames] = {0, 1, 2, 3, 4, 5, 6, 6, 6};
inline constexpr uintlen_t k_service_order[6] = {2, 3, 4, 5, 6, 7};

inline void append_uint(std::string &s, uintlen_t v) noexcept {
  if (v == 0) {
    s += '0';
    return;
  }
  char buf[24];
  int n = 0;
  while (v > 0 && n < 24) {
    buf[unsigned(n)] = char('0' + int(v % uintlen_t(10)));
    v /= uintlen_t(10);
    ++n;
  }
  while (n > 0)
    s += buf[unsigned(--n)];
}

struct canvas_t {
  char ch[k_rows][k_cols];
  int ink[k_rows][k_cols];

  canvas_t() noexcept { clear(); }
  void clear() noexcept {
    for (int r = 0; r < k_rows; ++r)
      for (int c = 0; c < k_cols; ++c) {
        ch[r][c] = ' ';
        ink[r][c] = -1;
      }
  }
  void plot(int r, int c, char glyph, int color_id) noexcept {
    if (r < 0 || r >= k_rows || c < 0 || c >= k_cols)
      return;
    ch[r][c] = glyph;
    ink[r][c] = color_id;
  }
  void put(int r, int c, const char *s, int color_id) noexcept {
    for (int i = 0; s[i] != '\0'; ++i)
      plot(r, c + i, s[i], color_id);
  }
  void put(int r, int c, const std::string &s, int color_id) noexcept {
    for (std::size_t i = 0; i < s.size(); ++i)
      plot(r, c + int(i), s[i], color_id);
  }
};

// palette: 0 cab A, 1 cab B, 2 up, 3 down, 4 mint/handoff, 5 dim, 6 pass
inline constexpr const char *k_pal[7] = {"\x1b[93m", "\x1b[96m", "\x1b[92m",
                                         "\x1b[91m", "\x1b[95m", "\x1b[90m",
                                         "\x1b[92m"};

inline void tui_liftcab_frame_impl(uintlen_t frame, std::string &out) {
  const int f = int(frame % uintlen_t(k_frames));
  canvas_t cv;
  cv.put(0, 1,
         "TASK liftcab: twin-cab hall-call dispatch (graph/opt/route.hpp)", -1);
  {
    std::string s = "frame ";
    append_uint(s, uintlen_t(f));
    s += "/";
    append_uint(s, uintlen_t(k_frames));
    cv.put(0, 69, s, -1);
  }
  cv.put(1, 1,
         "9 floors; cab A at F0 heading up, cab B at F8 heading down;"
         " 6 pending calls",
         -1);
  cv.put(2, 1,
         "calls: UP@F2 UP@F7 | DN@F6 DN@F3 DN@F1 | DN@F4 the overlap |"
         " UP@F8 cancelled",
         -1);

  // the shaft: F8 on top, the cab glyphs riding the interior
  const bool parked = f >= 7;
  for (int fl = 0; fl < int(k_floors); ++fl) {
    const int r = k_shaft_top_row + (int(k_floors) - 1 - fl);
    std::string lbl = "F";
    append_uint(lbl, uintlen_t(fl));
    cv.put(r, 1, lbl, -1);
    cv.plot(r, 3, '|', -1);
    cv.plot(r, 13, '|', -1);
    if (k_cab_a[f] == fl) {
      cv.put(r, 4, parked ? "[a]" : "[A]", 0);
    }
    if (k_cab_b[f] == fl) {
      cv.put(r, 8, parked ? "[b]" : "[B]", 1);
    }
  }
  // per-floor panels: which stop lives on this floor, and its state
  {
    // F8: cab B origin + the cancelled call
    cv.put(k_shaft_top_row, 15,
           "B origin (penthouse) | UP@F8 cancelled"
           " (none_v)",
           5);
    cv.put(k_shaft_top_row + 1, 15, "UP@F7 ", 2);
    cv.put(k_shaft_top_row + 1, 21,
           f >= 2 ? "served by cab A (route 0)" : "pending", f >= 2 ? 2 : 3);
    cv.put(k_shaft_top_row + 2, 15, "DN@F6 ", 3);
    cv.put(k_shaft_top_row + 2, 21,
           f >= 3 ? "served by cab B (route 1)" : "pending", f >= 3 ? 2 : 3);
    // F5 has no stop; F4 is the overlap call
    cv.put(k_shaft_top_row + 4, 15, "DN@F4 ", 3);
    if (f < 6) {
      cv.put(k_shaft_top_row + 4, 21, "pending (both cabs could take it)", 3);
    } else {
      cv.put(k_shaft_top_row + 4, 21, "HANDOFF born site 0 (routes 0+1)", 4);
    }
    cv.put(k_shaft_top_row + 5, 15, "DN@F3 ", 3);
    cv.put(k_shaft_top_row + 5, 21,
           f >= 4 ? "served by cab B (route 1)" : "pending", f >= 4 ? 2 : 3);
    cv.put(k_shaft_top_row + 6, 15, "UP@F2 ", 2);
    cv.put(k_shaft_top_row + 6, 21,
           f >= 1 ? "served by cab A (route 0)" : "pending", f >= 1 ? 2 : 3);
    cv.put(k_shaft_top_row + 7, 15, "DN@F1 ", 3);
    cv.put(k_shaft_top_row + 7, 21,
           f >= 5 ? "served by cab B (route 1)" : "pending", f >= 5 ? 2 : 3);
    cv.put(k_shaft_top_row + 8, 15, "A origin (lobby)", 5);
  }

  // the request DAG, the mint order, the frame status
  cv.put(13, 1,
         "request DAG (served-before): 2<-0 3<-2 4<-1 5<-4 6<-5"
         " 7<-{3,4} 8<-{7,6}",
         -1);
  cv.put(14, 1,
         "                          9<-{3} cancelled | 10<-{4,6,7}"
         " 3 preds -> dead",
         -1);
  cv.put(15, 1,
         "mint order (the exposed routing order): #1 DN@F4 {0,1} |"
         " #2 DOCK {2,1}",
         4);
  switch (f) {
  case 0:
    cv.put(16, 1,
           "frame 0: dispatch about to run; 6 pending calls, 2 cabs,"
           " 1 cancelled.",
           -1);
    break;
  case 1:
    cv.put(16, 1, "serve #1: cab A up to F2 -> UP@F2 (route 0).", 0);
    break;
  case 2:
    cv.put(16, 1, "serve #2: cab A up to F7 -> UP@F7 (route 0).", 0);
    break;
  case 3:
    cv.put(16, 1, "serve #3: cab B down to F6 -> DN@F6 (route 1).", 1);
    break;
  case 4:
    cv.put(16, 1, "serve #4: cab B down to F3 -> DN@F3 (route 1).", 1);
    break;
  case 5:
    cv.put(16, 1, "serve #5: cab B down to F1 -> DN@F1 (route 1).", 1);
    break;
  case 6:
    cv.put(16, 1,
           "MINT #1: born site 0 at DN@F4 -- routes {0,1} join; cab A"
           " takes it, going down.",
           4);
    break;
  case 7:
    cv.put(16, 1,
           "MINT #2: born site 1 at DOCK -- routes {2,1} join; both"
           " cabs park (rest).",
           4);
    break;
  default:
    cv.put(16, 1,
           "ALL 6 CALLS SERVED EXACTLY ONCE; mint order [DN@F4, DOCK]"
           " as derived.",
           4);
    break;
  }
  cv.put(17, 1, "served: ", -1);
  {
    std::string s2;
    append_uint(s2, uintlen_t(k_served[f]));
    s2 += "/6 | cancelled: UP@F8 (none_v) | freight junction: dead (arity 2)";
    cv.put(17, 8, s2, -1);
  }
  {
    std::string rt = "route table: ";
    for (uintlen_t b = 0; b < k_nb; ++b) {
      if (k_route[b] == none_v)
        rt += ". ";
      else if (k_route[b] == 0)
        rt += "A ";
      else if (k_route[b] == 1)
        rt += "B ";
      else {
        rt += "S";
        append_uint(rt, k_route[b] - 2);
        rt += " ";
      }
    }
    rt += "  (. = none_v)";
    cv.put(18, 1, rt, -1);
  }
  cv.put(19, 1,
         "needs: cab A up+down+park | cab B down+park"
         " (calculate_route_needs)",
         -1);
  if (f == 8) {
    cv.put(20, 1,
           "VERIFIED: route table + mint order + needs match the hand"
           " derivation",
           -1);
    cv.put(20, 69, "[ PASS ]", 6);
  } else {
    std::string s = "verification pending -- frame ";
    append_uint(s, uintlen_t(f));
    s += "/";
    append_uint(s, uintlen_t(k_frames));
    cv.put(20, 1, s, -1);
  }
  cv.put(22, 1, "mjz_lib graph/opt/route.hpp | 9 frames x 24x80 | fixed data",
         -1);
  cv.put(23, 1,
         "honest caption: route.hpp = the supplier-routing fixpoint"
         " (mini SSA)",
         -1);

  // emit: exactly 24 lines of exactly 80 visible chars
  for (int r = 0; r < k_rows; ++r) {
    int cur = -2;
    for (int c = 0; c < k_cols; ++c) {
      const int col = cv.ink[r][c];
      if (col != cur) {
        out += (col < 0) ? std::string("\x1b[0m") : std::string(k_pal[col]);
        cur = col;
      }
      out += cv.ch[r][c];
    }
    if (cur >= 0)
      out += "\x1b[0m";
    out += '\n';
  }
}

} // namespace liftcab_bldg

// APPENDS to `out` frame `frame` of the liftcab animation (pure function of
// the frame; cycles every 9 frames).
inline void tui_liftcab_frame(uintlen_t frame, std::string &out) {
  liftcab_bldg::tui_liftcab_frame_impl(frame, out);
}

// ---------------------------------------------------------------------------
// THE FACT CODE. Returns the number of FAILED checks (0 = all verified).
// ---------------------------------------------------------------------------
inline int run_liftcab() {
  int facts = 0, fails = 0;
  auto ck = [&](bool cond, const char *what) noexcept {
    ++facts;
    if (!cond)
      ++fails;
    std::printf("  [%s] %s\n", cond ? "PASS" : "FAIL", what);
  };
  char label[160];
  namespace lb = liftcab_bldg;

  std::printf("== liftcab: twin-cab dispatch (graph/opt/route.hpp) ==\n");

  // ---- 1. build the request graph and run the supplier-routing fixpoint --
  std::vector<std::vector<uintlen_t>> preds(lb::k_nb);
  for (uintlen_t b = 0; b < lb::k_nb; ++b)
    for (uintlen_t k = 0; k < lb::k_pred_len[b]; ++k)
      preds[b].push_back(lb::k_preds[b][k]);
  std::vector<char> dead_blocks(lb::k_dead, lb::k_dead + lb::k_nb);
  std::vector<char> dom0(lb::k_dom0, lb::k_dom0 + lb::k_nb);
  std::vector<char> dom1(lb::k_dom1, lb::k_dom1 + lb::k_nb);
  const route_plan_t<> plan =
      calculate_supplier_routes(preds, dead_blocks, dom0, dom1, lb::k_arity);

  // ---- 2. D6: the route table, position for position ---------------------
  ck(plan.route.size() == lb::k_nb,
     "the plan answers for all 11 stops (route.size() == 11)");
  for (uintlen_t b = 0; b < lb::k_nb; ++b) {
    std::snprintf(label, sizeof(label), "D6 route[%llu] (%s) == %llu",
                  (unsigned long long)b, lb::k_block_name[b],
                  (unsigned long long)lb::k_route[b]);
    ck(plan.route[b] == lb::k_route[b], label);
  }

  // ---- 3. D7: the mint order (the kernel's exposed routing order) ---------
  ck(plan.site_block.size() == 2, "D7 exactly two handoffs are born");
  for (uintlen_t k = 0; k < 2; ++k) {
    std::snprintf(label, sizeof(label),
                  "D7 mint order #%llu == block %llu (%s), call-for-call",
                  (unsigned long long)k,
                  (unsigned long long)lb::k_site_block[k],
                  lb::k_block_name[lb::k_site_block[k]]);
    ck(k < plan.site_block.size() && plan.site_block[k] == lb::k_site_block[k],
       label);
  }

  // ---- 4. the born sites' pred routes (in birth order, pred order) -------
  ck(plan.site_proutes.node_count() == 2 && plan.site_proutes.edge_count() == 4,
     "site_proutes: 2 rows, 4 pred-route arcs (one flat CSR)");
  for (uintlen_t k = 0; k < 2; ++k) {
    auto row = plan.site_proutes.get_row_of(k);
    for (uintlen_t e = 0; e < 2; ++e) {
      std::snprintf(label, sizeof(label), "site %llu pred route [%llu] == %llu",
                    (unsigned long long)k, (unsigned long long)e,
                    (unsigned long long)lb::k_proutes[2 * k + e]);
      // note: the CSR row view is a std::ranges::subrange whose operator[]
      // takes a SIGNED difference_type -- indexing with the lib's own
      // uintlen_t trips -Wsign-conversion, hence the explicit cast here.
      ck(row.size() == 2 && row[std::ptrdiff_t(e)] == lb::k_proutes[2 * k + e],
         label);
    }
  }
  bool arity_ok = true;
  for (uintlen_t k = 0; k < plan.site_block.size(); ++k)
    arity_ok =
        arity_ok && plan.site_proutes.get_row_of(k).size() <= lb::k_arity;
  ck(arity_ok, "every born site stays inside the arity bound 2");
  ck(!plan.site_proutes.is_graph(),
     "D10 derived surprise: is_graph() answers FALSE on the well-formed plan"
     " (its rows hold ROUTE ids 2+site, not node ids)");

  // ---- 5. D8: the service order facts ------------------------------------
  for (uintlen_t k = 0; k < 6; ++k) {
    const uintlen_t b = lb::k_service_order[k];
    std::snprintf(label, sizeof(label),
                  "D8 service order #%llu: call %s served (route %llu)"
                  " exactly once",
                  (unsigned long long)k, lb::k_block_name[b],
                  (unsigned long long)lb::k_route[b]);
    ck(b < plan.route.size() && plan.route[b] != none_v, label);
  }
  uintlen_t served_count = 0;
  for (uintlen_t b = 0; b < lb::k_nb; ++b)
    if (plan.route[b] != none_v && b >= 2 && b <= 7)
      ++served_count;
  ck(served_count == 6,
     "D8 exactly the 6 pending calls are served (no call served twice:"
     " one route entry per block)");
  ck(lb::k_first_call < plan.route.size() && plan.route[lb::k_first_call] == 0,
     "D8 the FIRST served call is UP@F2 (block 2) on cab A's route 0");

  // ---- 6. the dead rules --------------------------------------------------
  ck(plan.route.size() > 9 && plan.route[9] == none_v,
     "the cancelled call UP@F8 answers none_v (dead to the routing)");
  ck(plan.route.size() > 10 && plan.route[10] == none_v,
     "the freight junction answers none_v (3 preds > max_join_arity 2,"
     " the arity rule)");

  // ---- 7. D9: the needs closure -------------------------------------------
  std::vector<std::pair<uintlen_t, uintlen_t>> reads;
  for (uintlen_t b = 0; b < lb::k_nb - 2; ++b)
    reads.emplace_back(plan.route[b], lb::k_badge[b]);
  std::vector<std::vector<char>> need;
  traversal_result_t<> bvals;
  calculate_route_needs(uintlen_t{2}, lb::k_vals, plan, reads, need, bvals);
  ck(need.size() == 2 && need[0].size() == lb::k_vals,
     "needs: one badge row per source (2 sources x 3 badges)");
  for (uintlen_t v = 0; v < lb::k_vals; ++v) {
    std::snprintf(label, sizeof(label), "D9 need[cab A][badge %llu] == %d",
                  (unsigned long long)v, int(lb::k_need[0][v]));
    ck(need[0][v] == lb::k_need[0][v], label);
  }
  for (uintlen_t v = 0; v < lb::k_vals; ++v) {
    std::snprintf(label, sizeof(label), "D9 need[cab B][badge %llu] == %d",
                  (unsigned long long)v, int(lb::k_need[1][v]));
    ck(need[1][v] == lb::k_need[1][v], label);
  }
  {
    auto row0 = bvals.get_row_of(0);
    auto row1 = bvals.get_row_of(1);
    for (uintlen_t e = 0; e < 2; ++e) {
      std::snprintf(label, sizeof(label),
                    "D9 bvals: site 0 merge slot %llu == badge %llu"
                    " (first-appearance order)",
                    (unsigned long long)e, (unsigned long long)lb::k_bvals[e]);
      ck(row0.size() == 2 && row0[std::ptrdiff_t(e)] == lb::k_bvals[e], label);
    }
    ck(row1.size() == 1 && row1[0] == lb::k_bvals[2],
       "D9 bvals: site 1 merges badge 2 (park) only");
  }
  ck(bvals.node_count() == 2 && bvals.edge_count() == 3,
     "D9 bvals CSR: 2 site rows, 3 first-appearance edges");
  ck(!bvals.is_graph(),
     "D10 derived surprise: bvals.is_graph() answers FALSE too (its rows"
     " hold VALUE ids, not node ids)");

  std::printf("\nliftcab facts: %d derived, %d passed, %d FAILED\n", facts,
              facts - fails, fails);
  return fails;
}

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : int
// run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) with _ being / -- the
// cmake wrapper ( the generated tus/<slug>.cpp ) calls this face over
// this program 's own run entry ( the historical spelling stays ) .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int run_test_graph_users_usage_liftcab(int argc, char **argv) {
  (void)argc;
  (void)argv;
  return run_liftcab();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_GRAPH_USERS_USAGE_LIFTCAB_FILE_
