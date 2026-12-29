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
#ifndef MJZ_GRAPH_USERS_USAGE_WATCHTOWER_FILE_
#define MJZ_GRAPH_USERS_USAGE_WATCHTOWER_FILE_
// ---------------------------------------------------------------------------
// TASK: "watchtower" (the graph family round, search.hpp seat)
// SCENARIO: a ridge watchtower network. From the dispatch tower the patrol
// needs the sightline survey (the breadth-first levels, 1-based) and the
// patrol route numbering (the depth-first interval brackets + parents).
// The relay graph deliberately carries a DUPLICATE relay (1->3 twice), a
// SELF-LOOP relay (2->2) and one UNREACHABLE fog outpost (tower 9).
//
// Kernels exercised (mjz::graph_ns, graph/search.hpp):
//   - calculate_breadth_first_levels_and_parent   (levels + drain + parents)
//   - calculate_breadth_first_levels_no_parent    (the parentless twin)
//   - calculate_depth_first_intervals            (begin/end/parent + 4 edge
//   classes)
// and the shared interval-superset predicate factory is_superset_interval_of_fn
// (graph/base.hpp) for the bracket-nesting cross-check.
// ---------------------------------------------------------------------------
// THE RELAY GRAPH (rows = per-tower successor lists, towers 0..9):
//   0 dispatch: {1, 2}     1 east    : {2, 3, 3}   <- duplicate relay 1->3
//   2 west    : {2, 4}    (self-loop 2->2)          3 saddle : {4, 5}
//   4 pass    : {5, 0, 6}                            5 vista  : {}
//   6 cairn   : {7, 8}    7 beacon  : {8}           8 notch  : {6}
//   9 fog outpost: {}  (nothing points at it - unreachable)
// Flat CSR edge ids (slot-major by row, 0-based):
//   0:0->1  1:0->2 | 2:1->2  3:1->3  4:1->3 | 5:2->2  6:2->4 | 7:3->4  8:3->5
//   | 9:4->5  10:4->0  11:4->6 | 12:6->7  13:6->8 | 14:7->8 | 15:8->6
// => 10 towers, 16 relays.
//
// HAND DERIVATIONS (made BEFORE any kernel call):
//
// BFS from visit_order {0} (levels 1-based, 0 = unvisited; FIFO drain):
//   dequeue 0 (L1): children 1(L2), 2(L2)          -> drain 0,1,2
//   dequeue 1 (L2): row {2,3,3}: 2 visited (non-tree), 3 -> L3 parent 1,
//                   the DUPLICATE arc finds 3 already levelled -> non-tree.
//   dequeue 2 (L2): row {2,4}: the SELF-LOOP 2->2 finds 2 visited -> non-tree;
//                   4 -> L3 parent 2.
//   dequeue 3 (L3): row {4,5}: 4 visited; 5 -> L4 parent 3.
//   dequeue 4 (L3): row {5,0,6}: 5 visited (3 claimed it first), 0 visited,
//                   6 -> L4 parent 4.
//   dequeue 5 (L4): leaf. dequeue 6 (L4): 7 -> L5 p6, 8 -> L5 p6.
//   dequeue 7 (L5): 8 visited.  dequeue 8 (L5): 6 visited.
//   TOWER 9: never touched -> level 0, parent slot untouched by the kernel.
//   levels = [1,2,2,3,3,4,4,5,5,0]   parents = [-1,0,0,1,2,3,4,6,6,*]
//   drain order = [0,1,2,3,4,5,6,7,8]  max_level 5, visited_count 9.
//   tree arcs (slot ids, in event order)   = 0,1,3,6,8,11,12,13
//   non-tree arcs (in event order)         = 2,4,5,7,9,10,14,15
//   entry events (parent,node,level):
//     (-1,0,1) (0,1,2) (0,2,2) (1,3,3) (2,4,3) (3,5,4) (4,6,4) (6,7,5) (6,8,5)
//   (the duplicate arc id 4 and the self-loop id 5 both fire non-tree events;
//    neither creates a second tree edge nor perturbs any level.)
//
// DFS from visit_order {0} -- the successor-order convention derived from the
// header's own cursor arithmetic first: the child cursor is stored inside the
// zero-initialised end row as `next = ~--end[node]`; end starts at 0, so the
// first pop is ~(-1) = 0 -- the walk descends row slots ASCENDING (slot 0
// first). Timer ++'s from 1 on both entry and exit; begin doubles as the
// visited mark; parent[root] = uintlen_t(-1).
// Trace (E=entry, X=exit, times from ++timer):
//   E0 t1 -- slot0 -> E1 t2 -- slot0 -> E2 t3 -- slot0 = 2->2 SELF-LOOP:
//     begin[2] set and end[2] still negative => BACK edge (id 5).
//   -- slot1 -> E4 t4 -- slot0 -> E5 t5; 5 is a leaf: X5 t6; back at 4:
//   slot1 = 4->0: 0 is open on the stack => BACK edge (id 10).
//   -- slot2 -> E6 t7 -- slot0 -> E7 t8 -- slot0 -> E8 t9; slot0 = 8->6:
//     6 open on the stack => BACK edge (id 15); X8 t10, X7 t11; at 6 slot1 =
//     6->8: 8 finished, begin[6]=7 <= begin[8]=9 => FORWARD edge (id 13);
//   X6 t12, X4 t13, X2 t14; back at 1 slot1 -> E3 t15; slot0 = 3->4: 4
//     finished earlier, begin[3]=15 > begin[4]=4 => CROSS edge (id 7);
//     slot1 = 3->5: same relation => CROSS edge (id 8); X3 t16; back at 1
//     slot2 = the DUPLICATE 1->3 (id 4): 3 is a finished descendant =>
//     FORWARD edge (id 4); X1 t17; at 0 slot1 = 0->2: finished descendant =>
//     FORWARD edge (id 1); X0 t18; root -> walk stops.
//   timer = 18
//   begin = [ 1, 2, 3,15, 4, 5, 7, 8, 9, 0]
//   end   = [18,17,14,16,13, 6,12,11,10, 0]
//   parent= [-1, 0, 1, 1, 2, 4, 4, 6, 7, *]  (* = kernel never writes tower 9)
//   tree arcs   = 0,2,6,9,11,12,14,3   back  = 5,10,15
//   cross       = 7,8                   fwd   = 13,4,1
//   preorder (by begin) = 0,1,2,4,5,6,7,8,3
//   entry events: (-1,0,1) (0,1,2) (1,2,3) (2,4,4) (4,5,5) (4,6,7) (6,7,8)
//                 (7,8,9) (1,3,15)
//   exit  events: (4,5,6) (7,8,10) (6,7,11) (4,6,12) (2,4,13) (1,2,14)
//                 (1,3,16) (0,1,17) (-1,0,18)
//   NESTING: T0[1,18] contains T1[2,17] contains both T2[3,14] (with T4[4,13]
//   -> T5[5,6], T6[7,12] -> T7[8,11] -> T8[9,10]) and the sibling T3[15,16].
//   The fog outpost 9 answers level 0 / begin 0 / end 0: NO bracket at all.
// ---------------------------------------------------------------------------

#include "../../search.hpp" // calculate_breadth_first_levels_and_parent,
                            // calculate_breadth_first_levels_no_parent,
                            // calculate_depth_first_intervals (pulls csr.hpp +
                            // base.hpp: make_basic_forest, dummy_lambda_t,
                            // is_superset_interval_of_fn)

// NOTE (first-timer finding): the QUICKSTART "whole preamble" names THREE
// using-directives, but the third (mjz::graph_ns::opt_ns) does not compile
// for a search-only seat -- no opt header is in the include graph, so the
// namespace is not declared. Only the first two lines are used here.
using namespace mjz;
using namespace mjz::graph_ns;

namespace watchtower_demo {

inline constexpr uintlen_t wt_none =
    uintlen_t(-1); // the header's own root mark
inline constexpr uintlen_t wt_fact_count =
    167; // the fact ledger (self-checked)

// ---- the hand-derived model tables (written before the first kernel call) --
inline constexpr std::array<uintlen_t, 10> wt_model_level{1, 2, 2, 3, 3,
                                                          4, 4, 5, 5, 0};
inline constexpr std::array<uintlen_t, 10> wt_model_bfs_parent{
    wt_none, 0, 0, 1, 2, 3, 4, 6, 6, wt_none};
inline constexpr std::array<uintlen_t, 9> wt_model_order{0, 1, 2, 3, 4,
                                                         5, 6, 7, 8};
inline constexpr std::array<std::array<uintlen_t, 3>, 9> wt_model_bfs_entry{
    {{wt_none, 0, 1},
     {0, 1, 2},
     {0, 2, 2},
     {1, 3, 3},
     {2, 4, 3},
     {3, 5, 4},
     {4, 6, 4},
     {6, 7, 5},
     {6, 8, 5}}};
inline constexpr std::array<uintlen_t, 8> wt_model_bfs_tree{0, 1,  3,  6,
                                                            8, 11, 12, 13};
inline constexpr std::array<uintlen_t, 8> wt_model_bfs_visited{2, 4,  5,  7,
                                                               9, 10, 14, 15};
inline constexpr std::array<uintlen_t, 10> wt_model_dfs_begin{1, 2, 3, 15, 4,
                                                              5, 7, 8, 9,  0};
inline constexpr std::array<uintlen_t, 10> wt_model_dfs_end{18, 17, 14, 16, 13,
                                                            6,  12, 11, 10, 0};
inline constexpr std::array<uintlen_t, 10> wt_model_dfs_parent{
    wt_none, 0, 1, 1, 2, 4, 4, 6, 7, wt_none};
inline constexpr std::array<std::array<uintlen_t, 3>, 9> wt_model_dfs_entry{
    {{wt_none, 0, 1},
     {0, 1, 2},
     {1, 2, 3},
     {2, 4, 4},
     {4, 5, 5},
     {4, 6, 7},
     {6, 7, 8},
     {7, 8, 9},
     {1, 3, 15}}};
inline constexpr std::array<std::array<uintlen_t, 3>, 9> wt_model_dfs_exit{
    {{4, 5, 6},
     {7, 8, 10},
     {6, 7, 11},
     {4, 6, 12},
     {2, 4, 13},
     {1, 2, 14},
     {1, 3, 16},
     {0, 1, 17},
     {wt_none, 0, 18}}};
inline constexpr std::array<uintlen_t, 8> wt_model_dfs_tree{0,  2,  6,  9,
                                                            11, 12, 14, 3};
inline constexpr std::array<uintlen_t, 3> wt_model_dfs_back{5, 10, 15};
inline constexpr std::array<uintlen_t, 2> wt_model_dfs_cross{7, 8};
inline constexpr std::array<uintlen_t, 3> wt_model_dfs_fwd{13, 4, 1};
inline constexpr std::array<uintlen_t, 9> wt_model_dfs_preorder{0, 1, 2, 4, 5,
                                                                6, 7, 8, 3};

// ------------------------------ the TUI face -------------------------------
// 12 frames x 24 lines x 80 visible columns. frame 0 = the ridge at rest,
// frames 1..5 sweep the BFS wave level by level, frames 6..10 stamp the DFS
// brackets onto the nesting ruler (DFS preorder reveal), frame 11 = the
// verified survey + PASS badge. Everything rendered below comes from the
// hand-derived tables above (the run function pins them against the kernels).

inline constexpr std::array<uintlen_t, 10> wt_tower_row{9, 7, 5, 3, 1,
                                                        0, 1, 3, 5, 11};
inline constexpr std::array<uintlen_t, 10> wt_tower_col{5,  13, 21, 29, 37,
                                                        43, 49, 57, 65, 74};

inline const char *wt_sgr(unsigned char c) noexcept {
  switch (c) {
  case 1:
    return "\x1b[91m"; // bright red
  case 2:
    return "\x1b[92m"; // bright green
  case 3:
    return "\x1b[93m"; // bright yellow
  case 4:
    return "\x1b[94m"; // bright blue
  case 5:
    return "\x1b[95m"; // bright magenta
  case 6:
    return "\x1b[96m"; // bright cyan
  case 7:
    return "\x1b[90m"; // bright black = gray
  default:
    return ""; // plain
  }
}

inline void wt_put(std::array<char, 80> &vis, uintlen_t at,
                   const char *s) noexcept {
  for (uintlen_t i = 0; s[i] != '\0'; ++i)
    if (at + i < 80)
      vis[at + i] = s[i];
}

inline void wt_emit(std::string &out, const std::array<char, 80> &vis,
                    const std::array<unsigned char, 80> &col) noexcept {
  for (uintlen_t c = 0; c < 80; ++c) {
    if (col[c] != 0) {
      out += wt_sgr(col[c]);
      out += vis[c];
      out += "\x1b[0m";
    } else {
      out += vis[c];
    }
  }
  out += '\n';
}

// one ruler entry: "T<n> [<bb>..<ee>] " + an 18-column bracket bar
inline void wt_bar_entry(std::array<char, 80> &vis,
                         std::array<unsigned char, 80> &col, uintlen_t at,
                         uintlen_t node, uintlen_t bb, uintlen_t ee,
                         bool revealed, unsigned char bar_col) noexcept {
  if (at + 30 > 80)
    return;
  vis[at] = 'T';
  vis[at + 1] = static_cast<char>('0' + node);
  vis[at + 2] = ' ';
  vis[at + 3] = '[';
  if (revealed) {
    vis[at + 4] = static_cast<char>('0' + bb / 10);
    vis[at + 5] = static_cast<char>('0' + bb % 10);
    vis[at + 8] = static_cast<char>('0' + ee / 10);
    vis[at + 9] = static_cast<char>('0' + ee % 10);
  } else {
    vis[at + 4] = '?';
    vis[at + 5] = '?';
    vis[at + 8] = '?';
    vis[at + 9] = '?';
  }
  vis[at + 6] = '.';
  vis[at + 7] = '.';
  vis[at + 10] = ']';
  vis[at + 11] = ' ';
  for (uintlen_t t = 1; t <= 18; ++t) {
    const uintlen_t pos = at + 11 + t; // bar columns at+12 .. at+29
    char glyph = '.';
    unsigned char c = 7; // hidden bar = gray dots
    if (revealed) {
      if (t == bb)
        glyph = '[';
      else if (t == ee)
        glyph = ']';
      else if (bb < t && t < ee)
        glyph = '=';
      else {
        glyph = '.';
        c = 0;
      }
      if (glyph != '.')
        c = bar_col;
    }
    vis[pos] = glyph;
    col[pos] = c;
  }
}

inline void wt_render(uintlen_t frame, std::string &out) {
  const uintlen_t f = frame % 12;
  // how many DFS-preorder brackets are stamped on the ruler
  uintlen_t revealed = 0;
  if (f >= 6 && f <= 9)
    revealed = (f - 5) * 2; // 2, 4, 6, 8
  else if (f >= 10)
    revealed = 9; // 10 and 11: all stamped
  const uintlen_t latest =
      revealed ? wt_model_dfs_preorder[revealed - 1] : wt_none;

  std::array<char, 80> vis{};
  std::array<unsigned char, 80> col{};

  // ---- line 0: the title banner ----
  vis.fill(' ');
  wt_put(vis, 1,
         "WATCHTOWER RIDGE -- sightline survey (BFS) + patrol route "
         "(DFS intervals)");
  wt_emit(out, vis, col);

  // ---- line 1: the frame status ----
  vis.fill(' ');
  switch (f) {
  case 0:
    wt_put(vis, 1,
           "frame  0/11: ridge at rest -- dispatch T0 opens the survey "
           "(T9 = fog outpost)");
    break;
  case 1:
    wt_put(vis, 1, "frame  1/11: BFS wave 1 -- level-1 towers light: T0");
    break;
  case 2:
    wt_put(vis, 1, "frame  2/11: BFS wave 2 -- level-2 towers light: T1 T2");
    break;
  case 3:
    wt_put(vis, 1, "frame  3/11: BFS wave 3 -- level-3 towers light: T3 T4");
    break;
  case 4:
    wt_put(vis, 1, "frame  4/11: BFS wave 4 -- level-4 towers light: T5 T6");
    break;
  case 5:
    wt_put(vis, 1,
           "frame  5/11: BFS wave 5 -- level-5 towers light: T7 T8 "
           "(T9 stays dark)");
    break;
  case 6:
  case 7:
  case 8:
  case 9:
  case 10: {
    // hand-rolled formatter (no I/O, no locale, fixed data): splice the
    // frame number and the stamped-bracket count into the status line.
    char buf[80]{};
    uintlen_t w = 0;
    const auto put_s = [&](const char *s) noexcept {
      for (uintlen_t i = 0; s[i] != '\0'; ++i)
        buf[w++] = s[i];
    };
    const auto put_n = [&](uintlen_t v, uintlen_t digits) noexcept {
      for (uintlen_t d = digits; d > 0; --d) {
        buf[w + d - 1] = static_cast<char>('0' + v % 10);
        v /= 10;
      }
      w += digits;
    };
    put_s("frame ");
    put_n(f, 2);
    put_s("/11: DFS stamps the patrol route -- ");
    put_n(revealed, 1);
    put_s("/9 interval brackets pinned");
    wt_put(vis, 1, buf);
    break;
  }
  default:
    wt_put(vis, 1, "frame 11/11: SURVEY COMPLETE -- 0 failed checks [ PASS ]");
    break;
  }
  wt_emit(out, vis, col);

  // ---- lines 2..13: the ridge map (12 map rows) ----
  for (uintlen_t mr = 0; mr < 12; ++mr) {
    vis.fill(' ');
    col.fill(0);
    for (uintlen_t c = 0; c < 80; ++c) {
      const uintlen_t ridge = (c < 43 ? 43 - c : c - 43) / 4;
      if (ridge == mr) {
        vis[c] = '^';
        col[c] = 7; // the gray relay trunk
      }
    }
    for (uintlen_t t = 0; t < 10; ++t) {
      if (wt_tower_row[t] != mr)
        continue;
      const uintlen_t cpos = wt_tower_col[t];
      vis[cpos] = static_cast<char>('0' + t);
      unsigned char tc = 7; // the fog outpost stays gray
      if (t != 9) {
        if (f == 0)
          tc = (t == 0) ? 6 : 4; // dispatch cyan, the rest blue
        else if (f <= 5) {
          if (wt_model_level[t] == 0)
            tc = 4;
          else if (wt_model_level[t] == f)
            tc = 2; // this wave lights now
          else
            tc = 3; // lit in an earlier wave
        } else if (f <= 10)
          tc = (t == latest) ? 2 : 3;
        else
          tc = 2; // final frame: all surveyed towers green
      }
      col[cpos] = tc;
    }
    if (mr == 10) {
      wt_put(vis, 1, "DISPATCH");
      col[1] = 7;
      col[2] = 7;
      col[3] = 7;
      col[4] = 7;
      col[5] = 7;
      col[6] = 7;
      col[7] = 7;
      col[8] = 7;
      wt_put(vis, 76, "FOG");
      col[76] = 7;
      col[77] = 7;
      col[78] = 7;
    }
    wt_emit(out, vis, col);
  }

  // ---- line 14: blank ----
  vis.fill(' ');
  wt_emit(out, vis, col);

  // ---- lines 15..16: the BFS sightline strip ----
  wt_put(vis, 1,
         "SIGHTLINE SURVEY -- BFS levels from T0 (1-based; 0 = "
         "unvisited):");
  wt_emit(out, vis, col);
  vis.fill(' ');
  switch (f) {
  case 0:
    wt_put(vis, 2, "-- survey idle --");
    break;
  case 1:
    wt_put(vis, 2, "L1:0");
    break;
  case 2:
    wt_put(vis, 2, "L1:0  L2:1 2");
    break;
  case 3:
    wt_put(vis, 2, "L1:0  L2:1 2  L3:3 4");
    break;
  case 4:
    wt_put(vis, 2, "L1:0  L2:1 2  L3:3 4  L4:5 6");
    break;
  default:
    wt_put(vis, 2, "L1:0  L2:1 2  L3:3 4  L4:5 6  L5:7 8  unvisited:9");
    break;
  }
  wt_emit(out, vis, col);

  // ---- line 17: blank ----
  vis.fill(' ');
  wt_emit(out, vis, col);

  // ---- line 18: the DFS ruler header ----
  wt_put(vis, 1,
         "PATROL ROUTE -- DFS interval brackets, timer 1..18 (preorder "
         "reveal):");
  wt_emit(out, vis, col);

  // ---- lines 19..23: the nesting ruler (2 entries per line) ----
  const unsigned char bar_col = (f == 11) ? 2 : 6;
  const bool bars_live = f >= 6;
  for (uintlen_t line = 0; line < 5; ++line) {
    vis.fill(' ');
    col.fill(0);
    const uintlen_t first = line * 2;
    for (uintlen_t half = 0; half < 2 && first + half < 9; ++half) {
      const uintlen_t idx = first + half;
      const uintlen_t node = wt_model_dfs_preorder[idx];
      const bool shown = bars_live && idx < revealed;
      wt_bar_entry(vis, col, half * 32, node, wt_model_dfs_begin[node],
                   wt_model_dfs_end[node], shown, bar_col);
    }
    if (line == 4) { // the side slot of the last ruler line
      if (f == 11) {
        wt_put(vis, 32, "[ PASS ] 0 failed checks -- survey verified");
        for (uintlen_t c = 32; c < 75; ++c)
          col[c] = 2;
      } else if (f >= 6) {
        char rbuf[32]{};
        uintlen_t rw = 0;
        for (uintlen_t i = 0; i < 7; ++i)
          rbuf[rw++] = "ruler: "[i];
        rbuf[rw++] = static_cast<char>('0' + revealed);
        rbuf[rw++] = '/';
        rbuf[rw++] = '9';
        rbuf[rw++] = ' ';
        for (uintlen_t i = 0; i < 7; ++i)
          rbuf[rw++] = "stamped"[i];
        wt_put(vis, 32, rbuf);
      } else {
        wt_put(vis, 32, "ruler idle (BFS phase)");
      }
    }
    wt_emit(out, vis, col);
  }
}

} // namespace watchtower_demo

// the TUI face (global scope, the seat's public render entry):
// 12 frames, 24 lines x 80 visible columns, cycling on `frame % 12`.
inline void tui_watchtower_frame(uintlen_t frame, std::string &out) {
  watchtower_demo::wt_render(frame, out);
}

// --------------------------- the fact checking ------------------------------
// Returns the FAILED-check count (0 = every derived fact verified).
inline int run_watchtower() {
  using namespace watchtower_demo;
  uintlen_t failed = 0;
  uintlen_t total = 0;
  auto ok = [&](bool cond) noexcept {
    ++total;
    if (!cond)
      ++failed;
  };

  // ---- the relay graph (CSR) ----
  traversal_result_t<> ridge = make_basic_forest(
      std::vector<std::vector<uintlen_t>>{{1, 2},    // 0 dispatch
                                          {2, 3, 3}, // 1 east (dup 1->3)
                                          {2, 4},    // 2 west (self 2->2)
                                          {4, 5},    // 3 saddle
                                          {5, 0, 6}, // 4 pass
                                          {},        // 5 vista
                                          {7, 8},    // 6 cairn
                                          {8},       // 7 beacon
                                          {6},       // 8 notch
                                          {}});      // 9 fog outpost
  const uintlen_t n = ridge.node_count();

  // A. the builder kept the graph verbatim (facts 1..8)
  ok(n == 10);                  // 1
  ok(ridge.edge_count() == 16); // 2
  const auto row1 = ridge.get_row_of(1);
  ok(uintlen_t(row1.size()) == 3); // 3 duplicate preserved
  ok(row1[0] == 2);                // 4
  ok(row1[1] == 3);                // 5
  ok(row1[2] == 3);                // 6 the duplicate arc
  const auto row2 = ridge.get_row_of(2);
  ok(uintlen_t(row2.size()) == 2); // 7
  ok(row2[0] == 2);                // 8 self-loop preserved

  // ---- B. BFS with parents (facts 9..70) ----
  std::vector<uintlen_t> level(n, 0), order(n, 0), parent(n, wt_none);
  std::vector<std::array<uintlen_t, 3>> bfs_entry{};
  std::vector<uintlen_t> bfs_tree{}, bfs_visited{};
  bfs_entry.reserve(9);
  bfs_tree.reserve(8);
  bfs_visited.reserve(8);
  std::array<uintlen_t, 1> start{0};
  // flat CSR arc -> source-tower lookup (an arc IS its flat slot id)
  std::vector<uintlen_t> arc_from(ridge.edge_count(), 0);
  for (uintlen_t i = 0; i < n; ++i) {
    const uintlen_t b0 = ridge.begin_of_node(i);
    const uintlen_t rlen = uintlen_t(ridge.get_row_of(i).size());
    for (uintlen_t s = 0; s < rlen; ++s)
      arc_from[b0 + s] = i;
  }
  const auto [bfs_max_level, bfs_visited_count] =
      calculate_breadth_first_levels_and_parent(
          level, order, parent, ridge, start,
          [&](uintlen_t p, uintlen_t v, uintlen_t l) noexcept {
            bfs_entry.push_back({p, v, l});
          },
          [&](edge_id_t<> e) noexcept { bfs_tree.push_back(e.index); },
          [&](edge_id_t<> e) noexcept { bfs_visited.push_back(e.index); });
  ok(bfs_max_level == 5);     // 9   max level
  ok(bfs_visited_count == 9); // 10  visited count
  for (uintlen_t i = 0; i < n; ++i)
    ok(level[i] == wt_model_level[i]); // 11..20
  for (uintlen_t i = 0; i < n; ++i)
    ok(parent[i] == wt_model_bfs_parent[i]); // 21..30 (9's prefill survives)
  for (uintlen_t i = 0; i < 9; ++i)
    ok(order[i] == wt_model_order[i]); // 31..39 drain order
  ok(bfs_entry.size() == 9);           // 40
  for (uintlen_t i = 0; i < 9; ++i)
    ok(bfs_entry[i] == wt_model_bfs_entry[i]); // 41..49
  ok(bfs_tree.size() == 8);                    // 50
  for (uintlen_t i = 0; i < 8; ++i)
    ok(bfs_tree[i] == wt_model_bfs_tree[i]); // 51..58
  ok(bfs_visited.size() == 8);               // 59
  for (uintlen_t i = 0; i < 8; ++i)
    ok(bfs_visited[i] == wt_model_bfs_visited[i]); // 60..67
  ok(bfs_tree.size() == bfs_visited_count - 1);    // 68 tree = visited - root
  {
    // 69: for every visited non-root tower the parent's level is exactly one
    // less (the BFS level invariant), read off the kernel's own arrays.
    bool lvl_ok = true;
    for (uintlen_t v = 0; v < n; ++v) {
      if (level[v] == 0 || parent[v] == wt_none)
        continue;
      if (level[parent[v]] != level[v] - 1)
        lvl_ok = false;
    }
    ok(lvl_ok); // 69
  }
  {
    // 70: every BFS tree arc (from -> to) answers parent[to] == from, using
    // the flat CSR arc id as the arc's own identity (the header's commit face).
    bool tp_ok = true;
    for (uintlen_t i = 0; i < bfs_tree.size(); ++i) {
      const uintlen_t idx = bfs_tree[i];
      const uintlen_t to = ridge.get_edge_to(idx);
      if (parent[to] != arc_from[idx])
        tp_ok = false;
    }
    ok(tp_ok); // 70
  }

  // ---- C. the parentless BFS twin (facts 71..91) ----
  std::vector<uintlen_t> level2(n, 0), order2(n, 0);
  const auto [bfs2_max_level, bfs2_visited_count] =
      calculate_breadth_first_levels_no_parent(
          level2, order2, ridge, start, dummy_lambda_t{}, dummy_lambda_t{},
          dummy_lambda_t{});
  ok(bfs2_max_level == 5);     // 71
  ok(bfs2_visited_count == 9); // 72
  for (uintlen_t i = 0; i < n; ++i)
    ok(level2[i] == wt_model_level[i]); // 73..82
  for (uintlen_t i = 0; i < 9; ++i)
    ok(order2[i] == wt_model_order[i]); // 83..91

  // ---- D. the DFS interval walk (facts 92..167) ----
  std::vector<uintlen_t> beg(n, 0), end_t(n, 0), dfs_p(n, wt_none);
  std::vector<std::array<uintlen_t, 3>> dfs_entry{}, dfs_exit_{};
  std::vector<uintlen_t> dfs_tree{}, dfs_back{}, dfs_cross{}, dfs_fwd{};
  dfs_entry.reserve(9);
  dfs_exit_.reserve(9);
  dfs_tree.reserve(8);
  dfs_back.reserve(3);
  dfs_cross.reserve(2);
  dfs_fwd.reserve(3);
  const uintlen_t timer = calculate_depth_first_intervals(
      beg, end_t, dfs_p, ridge, start,
      [&](uintlen_t p, uintlen_t v, uintlen_t t) noexcept {
        dfs_entry.push_back({p, v, t});
      },
      [&](edge_id_t<> e) noexcept { dfs_tree.push_back(e.index); },
      [&](edge_id_t<> e) noexcept { dfs_back.push_back(e.index); },
      [&](edge_id_t<> e) noexcept { dfs_cross.push_back(e.index); },
      [&](edge_id_t<> e) noexcept { dfs_fwd.push_back(e.index); },
      [&](uintlen_t p, uintlen_t v, uintlen_t t) noexcept {
        dfs_exit_.push_back({p, v, t});
      });
  ok(timer == 18); // 92
  for (uintlen_t i = 0; i < n; ++i)
    ok(beg[i] == wt_model_dfs_begin[i]); // 93..102
  for (uintlen_t i = 0; i < n; ++i)
    ok(end_t[i] == wt_model_dfs_end[i]); // 103..112
  for (uintlen_t i = 0; i < n; ++i)
    ok(dfs_p[i] == wt_model_dfs_parent[i]); // 113..122 (9 untouched)
  ok(dfs_entry.size() == 9);                // 123
  for (uintlen_t i = 0; i < 9; ++i)
    ok(dfs_entry[i] == wt_model_dfs_entry[i]); // 124..132
  ok(dfs_exit_.size() == 9);                   // 133
  for (uintlen_t i = 0; i < 9; ++i)
    ok(dfs_exit_[i] == wt_model_dfs_exit[i]); // 134..142
  ok(dfs_tree.size() == 8);                   // 143
  for (uintlen_t i = 0; i < 8; ++i)
    ok(dfs_tree[i] == wt_model_dfs_tree[i]); // 144..151
  ok(dfs_back.size() == 3);                  // 152
  for (uintlen_t i = 0; i < 3; ++i)
    ok(dfs_back[i] == wt_model_dfs_back[i]); // 153..155 (self-loop id 5 here)
  ok(dfs_cross.size() == 2);                 // 156
  for (uintlen_t i = 0; i < 2; ++i)
    ok(dfs_cross[i] == wt_model_dfs_cross[i]); // 157..158
  ok(dfs_fwd.size() == 3);                     // 159
  for (uintlen_t i = 0; i < 3; ++i)
    ok(dfs_fwd[i] == wt_model_dfs_fwd[i]); // 160..162 (duplicate arc id 4 here)
  ok(dfs_tree.size() + dfs_back.size() + dfs_cross.size() + dfs_fwd.size() ==
     16); // 163 every arc classified exactly once
  {
    std::vector<std::pair<uintlen_t, uintlen_t>> by_time{};
    by_time.reserve(9);
    for (uintlen_t i = 0; i < n; ++i)
      if (beg[i] != 0)
        by_time.push_back({beg[i], i});
    std::sort(by_time.begin(), by_time.end());
    bool pre_ok = by_time.size() == 9;
    for (uintlen_t i = 0; i < by_time.size(); ++i)
      if (by_time[i].second != wt_model_dfs_preorder[i])
        pre_ok = false;
    ok(pre_ok); // 164 preorder by begin time
  }
  {
    // the library's own bracket predicate: every DFS parent's interval
    // contains its child's (the factory wants the version spelled out).
    auto sup = is_superset_interval_of_fn<version_t{}>(beg, end_t);
    bool nest_ok = true;
    for (uintlen_t v = 0; v < n; ++v) {
      if (beg[v] == 0 || dfs_p[v] == wt_none)
        continue;
      if (!sup(dfs_p[v], v))
        nest_ok = false;
    }
    ok(nest_ok);    // 165
    ok(!sup(2, 3)); // 166 sibling brackets do not nest (T3 outside T2)
    ok(sup(1, 3));  // 167 T3 nests inside its parent T1
  }

  // ---- the ledger (not itself a fact: a self-check of this file) ----
  std::printf("watchtower: relay graph: 10 towers, 16 relays (dup 1->3, self "
              "2->2, fog outpost 9)\n");
  std::printf("watchtower: BFS max_level=%llu visited=%llu | DFS timer=%llu, "
              "preorder 0 1 2 4 5 6 7 8 3\n",
              (unsigned long long)bfs_max_level,
              (unsigned long long)bfs_visited_count, (unsigned long long)timer);
  if (total != wt_fact_count)
    ++failed; // the ledger itself must match wt_fact_count
  std::printf("watchtower: %llu facts derived (expected %llu), %llu passed, "
              "%llu failed\n",
              (unsigned long long)total,
              (unsigned long long)watchtower_demo::wt_fact_count,
              (unsigned long long)(total - failed), (unsigned long long)failed);
  return static_cast<int>(failed);
}

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : int
// run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) with _ being / -- the
// cmake wrapper ( the generated tus/<slug>.cpp ) calls this face over
// this program 's own run entry ( the historical spelling stays ) .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int run_test_graph_users_usage_watchtower(int argc, char **argv) {
  (void)argc;
  (void)argv;
  return run_watchtower();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_GRAPH_USERS_USAGE_WATCHTOWER_FILE_
