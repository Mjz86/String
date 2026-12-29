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
// usage_evacmap.hpp -- task "evacmap" (TUI round): an office fire-safety
// smoke audit rendered as terminal art. First-time user of mjz's header-only
// C++20 graph library; EVERY expected fact below was hand-derived on paper
// BEFORE any library kernel was called.
//
// SCENARIO: rooms are nodes, open doorways are directed edges (smoke spreads
// along them, one way per doorway). The auditor lights a "smoke source" in
// the LOBBY and asks: which rooms can the smoke reach (can_reach queries)
// and at which BFS wave (breadth-first level = doorway steps + 1; levels are
// 1-based, 0 = unvisited per QUICKSTART). Rooms unreachable from the source
// stay safe.
//
// ---------------------------- THE FLOOR PLAN --------------------------------
// 12 rooms (node ids): 0 LOBBY (smoke source), 1 HALL-A, 2 HALL-B, 3 HALL-C,
// 4 WING-1, 5 WING-2 (dead-end wing), 6 SERVER (behind a ONE-WAY fire door:
// smoke passes HALL-C -> SERVER and never back), 7 BREAK, 8 KITCHEN,
// 9 COPYRM, 10 VAULT (sealed, safe), 11 ROOF (sealed, safe).
// Doorways (u -> v), i.e. rows of the CSR:
//   0: {1, 1}         LOBBY   -> HALL-A twice (DELIBERATE duplicate edge)
//   1: {2}            HALL-A  -> HALL-B
//   2: {3, 7}         HALL-B  -> HALL-C, -> BREAK
//   3: {1, 4, 6, 4}   HALL-C  -> HALL-A (the corridor LOOP), -> WING-1,
//                      -> SERVER (one-way fire door), -> WING-1 (DUPLICATE)
//   4: {5, 4}         WING-1   -> WING-2, -> WING-1 (DELIBERATE self edge)
//   5: {}             WING-2:  dead end
//   6: {}             SERVER:  fire door lets smoke in, nothing out
//   7: {8}            BREAK    -> KITCHEN
//   8: {9}            KITCHEN  -> COPYRM
//   9: {}             COPYRM:  dead end
//  10: {}             VAULT:   sealed
//  11: {}             ROOF:    sealed
// 13 stored arcs / 10 distinct arcs; the audit graph keeps the duplicates and
// the self loop on purpose: they must change NO answer.
//
// -------------------------- HAND DERIVATIONS -------------------------------
// (A) forward closure from the source LOBBY (0): 0->1; 1->2; 2->{3,7};
//     3->{1(seen),4,6}; 4->{5,(4)}; 7->8; 8->9.
//     reachable set = {0,1,2,3,4,5,6,7,8,9} (10 rooms).
//     safe rooms = {10 VAULT, 11 ROOF} (no doorway path from 0).
// (B) BFS wave levels (1-based; source = level 1; 0 = unvisited):
//     wave 1: LOBBY(0)                       | dist 0
//     wave 2: HALL-A(1)                      | 0->1
//     wave 3: HALL-B(2)                      | 0->1->2
//     wave 4: HALL-C(3), BREAK(7)            | ...->3 and ...->7
//     wave 5: WING-1(4), SERVER(6), KITCHEN(8)
//     wave 6: WING-2(5), COPYRM(9)
//     level[12] = {1,2,3,4,5,6,5,4,5,6,0,0}; max level 6; visited 10.
// (C) SURPRISING FACT (the loop): HALL-A(1) sits on the corridor loop
//     1->2->3->1, so smoke that already reached it can come back to it after
//     4 doorways (0->1->2->3->1). Two paths of DIFFERENT lengths end at
//     HALL-A (1 step vs 4 steps) -- the level answers the SHORTEST: level 2.
// (D) one-way fire door: SERVER(6) is reachable (level 5) but smoke never
//     leaves it: closure(6) = {6}; can_reach(6, 3) = false.
// (E) smoke never returns to the lobby: no edge enters 0, so
//     can_reach(1,0) = can_reach(2,0) = can_reach(3,0) = false.
// (F) dead ends: closure(5) = {5}, closure(9) = {9}; can_reach(9,7) = false
//     while can_reach(7,9) = true (direction matters).
// (G) full 12x12 reachability matrix, hand-derived closure per room:
//     closure(0)  = {0..9}        -> 0x3FF
//     closure(1)  = {1..9}        -> 0x3FE  (loop members never reach LOBBY)
//     closure(2)  = {1..9}        -> 0x3FE
//     closure(3)  = {1..9}        -> 0x3FE
//     closure(4)  = {4,5}         -> 0x30
//     closure(5)  = {5}           -> 0x20
//     closure(6)  = {6}           -> 0x40
//     closure(7)  = {7,8,9}       -> 0x380
//     closure(8)  = {8,9}         -> 0x300
//     closure(9)  = {9}           -> 0x200
//     closure(10) = {10}          -> 0x400  (VAULT sealed both ways)
//     closure(11) = {11}          -> 0x800  (ROOF sealed both ways)
//     can_reach(u,v) == true iff bit v of closure(u) is set.
//     (first-draft note, kept honest: the paper mask for rows 8/9 was first
//     written as 0x180/0x100 -- a bit-index slip the kernel's answers caught;
//     1<<8 = 0x100 and 1<<9 = 0x200, so the correct masks are 0x300/0x200.)
// (H) BFS drain order from seed 0 (queue order; duplicate/self arcs are
//     absorbed by the visited test): 0,1,2,3,7,4,6,8,5,9.
// (I) duplicate/self arcs change NOTHING: a "clean" graph without the
//     0->1 duplicate, the 3->4 duplicate and the 4->4 self loop has the
//     same 12 levels and the same 144 can_reach pairs.
// ---------------------------------------------------------------------------

#ifndef MJZ_GRAPH_USERS_USAGE_EVACMAP_FILE_
#define MJZ_GRAPH_USERS_USAGE_EVACMAP_FILE_

#include "../../csr.hpp"      // make_basic_forest, traversal_result_t
#include "../../opt/base.hpp" // FIRST-TIMER WALL: the QUICKSTART preamble's
#include "../../reach.hpp"    // reachability_checker_t::can_reach (the oracle)
#include "../../search.hpp"   // calculate_breadth_first_levels_no_parent
// third line (`using namespace mjz::graph_ns::opt_ns;`) does not compile
// unless some opt header has been included -- the graph headers alone never
// define opt_ns. base.hpp is the smallest one, and it is where none_v lives.

using namespace mjz;                   // the scalars (uintlen_t, pair_t, ...)
using namespace mjz::graph_ns;         // the graph family
using namespace mjz::graph_ns::opt_ns; // the opt family (the full preamble)

// ------------------------- fixed scenario tables ---------------------------
inline constexpr uintlen_t evacmap_rooms_v = 12;
inline constexpr uintlen_t evacmap_none_cell_v = uintlen_t(-1);

inline const char *const evacmap_names_v[evacmap_rooms_v] = {
    "LOBBY",  "HALL-A", "HALL-B",  "HALL-C", "WING-1", "WING-2",
    "SERVER", "BREAK",  "KITCHEN", "COPYRM", "VAULT",  "ROOF"};

// hand-derived expected BFS level per room (B); 0 = unvisited/safe.
inline constexpr uintlen_t evacmap_hand_level_v[evacmap_rooms_v] = {
    1, 2, 3, 4, 5, 6, 5, 4, 5, 6, 0, 0};

// hand-derived closure bitmasks (G): bit v set <=> smoke from u reaches v.
inline constexpr std::uint64_t evacmap_hand_closure_v[evacmap_rooms_v] = {
    0x3FFu, 0x3FEu, 0x3FEu, 0x3FEu, 0x30u,  0x20u,
    0x40u,  0x380u, 0x300u, 0x200u, 0x400u, 0x800u};

// hand-derived BFS drain order (H).
inline constexpr uintlen_t evacmap_hand_drain_v[10] = {0, 1, 2, 3, 7,
                                                       4, 6, 8, 5, 9};

// ------------------------- the TUI face (terminal art) --------------------
// 10 frames, cycling: 0 = starting picture, 1..6 = the smoke front wave by
// wave, 7 = safe rooms, 8 = fully colored map + PASS badge, 9 = the wave
// table + badge. Every frame is EXACTLY 24 lines of EXACTLY 80 visible
// columns (ANSI SGR escapes do not count as visible width). Pure function of
// the frame index: no I/O, fixed data only.

inline constexpr uintlen_t evacmap_frame_count_v = 10;

// the floor plan as a 5x3 grid of room cells (evacmap_none_cell_v = no room)
//   col:     0        1        2        3        4
//   row0:   ROOF    COPYRM    --     WING-2     --
//   row1:   VAULT   KITCHEN  BREAK   WING-1      --
//   row2:   LOBBY   HALL-A   HALL-B  HALL-C    SERVER
inline constexpr uintlen_t evacmap_grid_v[3][5] = {
    {11, 9, evacmap_none_cell_v, 5, evacmap_none_cell_v},
    {10, 8, 7, 4, evacmap_none_cell_v},
    {0, 1, 2, 3, 6}};

// upward doorways drawn on the horizontal borders (per column; the value is
// the TARGET room; its wave decides when the door "heats up").
inline constexpr uintlen_t evacmap_border_none_v[5] = {
    evacmap_none_cell_v, evacmap_none_cell_v, evacmap_none_cell_v,
    evacmap_none_cell_v, evacmap_none_cell_v};
inline constexpr uintlen_t evacmap_up_r0_v[5] = {
    evacmap_none_cell_v, 9, evacmap_none_cell_v, 5, evacmap_none_cell_v};
inline constexpr uintlen_t evacmap_up_r1_v[5] = {
    evacmap_none_cell_v, evacmap_none_cell_v, 7, 4, evacmap_none_cell_v};
// horizontal doorways on the room-name lines, indexed by the wall AFTER
// column c (c = 0..3); value = TARGET room.
inline constexpr uintlen_t evacmap_h_none_v[4] = {
    evacmap_none_cell_v, evacmap_none_cell_v, evacmap_none_cell_v,
    evacmap_none_cell_v};
inline constexpr uintlen_t evacmap_h_r1_v[4] = {
    evacmap_none_cell_v, 8, evacmap_none_cell_v, evacmap_none_cell_v};
inline constexpr uintlen_t evacmap_h_r2_v[4] = {1, 2, 3, 6};

inline const char *const evacmap_wave_color_v[6] = {
    "\x1b[91m", "\x1b[31m", "\x1b[33m", "\x1b[35m", "\x1b[95m", "\x1b[93m"};
inline const char *const evacmap_wave_dim_v[6] = {"\x1b[2;91m", "\x1b[2;31m",
                                                  "\x1b[2;33m", "\x1b[2;35m",
                                                  "\x1b[2;95m", "\x1b[2;93m"};

inline const char *const evacmap_note_a_v[evacmap_frame_count_v] = {
    "audit start: smoke source = LOBBY (room 0). 12 rooms, 13 doorway arcs.",
    "wave 1: LOBBY (the source itself, 0 doorways away).",
    "wave 2: HALL-A (1 doorway).",
    "wave 3: HALL-B (2 doorways).",
    "wave 4: HALL-C, BREAK (3 doorways).",
    "wave 5: WING-1, SERVER, KITCHEN (4 doorways).",
    "wave 6: WING-2, COPYRM (5 doorways). all 10 reachable rooms smoked.",
    "safe rooms: VAULT, ROOF -- zero doorway path from LOBBY (level 0).",
    "verified vs hand derivation: reachable set = 10 of 12 rooms;",
    "wave table (BFS levels, 1-based; 0 = unvisited):"};
inline const char *const evacmap_note_b_v[evacmap_frame_count_v] = {
    "cool = untouched; arrows mark open doorways, smoke flows the arrow's way.",
    "smoke advances one doorway per wave; levels are 1-based (source = 1).",
    "the loop gives HALL-A a 2nd, 4-step path; the wave answers the SHORTEST.",
    "BREAK branches off HALL-B; VAULT and ROOF stay sealed.",
    "the loop closes HALL-C -> HALL-A: no new rooms, their waves stand.",
    "the one-way fire door passes smoke INTO SERVER; none flows back out.",
    "dead ends WING-2 and COPYRM trap the last smoke; max wave = 6.",
    "SAFE rooms stay cool in every frame: unreachable = clean air.",
    "all 12 wave levels match; safe set {VAULT, ROOF}; 144 can_reach pairs.",
    " LOBBY=1  HALL-A=2 HALL-B=3 HALL-C=4 WING-1=5 WING-2=6"};

// a tiny line builder: tracks VISIBLE width (ANSI escapes excluded) and pads
// each line to exactly 80 visible columns before the '\n'.
struct evacmap_line_t final {
  std::string buf{};
  uintlen_t vis{0};
  void plain(std::string_view t) {
    buf.append(t);
    vis += uintlen_t(t.size());
  }
  void color(std::string_view code, std::string_view t) {
    buf.append(code);
    buf.append(t);
    buf.append("\x1b[0m");
    vis += uintlen_t(t.size());
  }
  void finish(std::string &out) {
    const uintlen_t pad = vis < uintlen_t(80) ? uintlen_t(80) - vis : 0;
    buf.append(pad, ' ');
    buf.push_back('\n');
    out.append(buf);
    buf.clear();
    vis = 0;
  }
};

inline std::string evacmap_center(std::string_view t, uintlen_t w) {
  std::string s;
  if (t.size() >= w) {
    s.assign(t.substr(0, w));
    return s;
  }
  const uintlen_t total_space = w - uintlen_t(t.size());
  const uintlen_t left = total_space / 2;
  s.append(left, ' ');
  s.append(t);
  s.append(total_space - left, ' ');
  return s;
}

// how much of the smoke front frame f shows: 0 at the start, 1..6 during the
// sweep, everything (6) afterwards.
inline uintlen_t evacmap_wave_shown(uintlen_t f) {
  if (f == 0)
    return 0;
  if (f <= 6)
    return f;
  return 6;
}

inline const char *evacmap_room_color(uintlen_t room, uintlen_t f) {
  const uintlen_t shown = evacmap_wave_shown(f);
  if (room >= 10)
    return f >= 7 ? "\x1b[96m" : "\x1b[36m"; // safe rooms: cool cyan
  const uintlen_t lvl = evacmap_hand_level_v[room];
  if (f == 0)
    return room == 0 ? "\x1b[93m" : "\x1b[34m"; // frame 0: source yellow
  if (lvl != 0 && lvl <= shown) {
    if (f <= 6 && lvl == f)
      return evacmap_wave_color_v[lvl - 1]; // the wave front itself
    return f >= 7 ? evacmap_wave_color_v[lvl - 1] : evacmap_wave_dim_v[lvl - 1];
  }
  return "\x1b[34m"; // cool blue = smoke has not arrived
}

inline std::string evacmap_state_token(uintlen_t room, uintlen_t f) {
  const uintlen_t shown = evacmap_wave_shown(f);
  if (room >= 10)
    return f >= 7 ? "SAFE" : "safe";
  const uintlen_t lvl = evacmap_hand_level_v[room];
  if (f == 0)
    return room == 0 ? "source" : "--";
  if (lvl != 0 && lvl <= shown) {
    if (f <= 6 && lvl == f)
      return "wave " + std::to_string(lvl) + "!";
    return "wave " + std::to_string(lvl);
  }
  return "--";
}

// one horizontal border of the plan; up_doors[c] = target room of an upward
// doorway in column c's segment (or evacmap_none_cell_v).
inline void evacmap_border_line(evacmap_line_t &ln,
                                const uintlen_t (&up_doors)[5], uintlen_t f) {
  const uintlen_t shown = evacmap_wave_shown(f);
  ln.plain("    ");
  for (uintlen_t c = 0; c < 5; ++c) {
    ln.plain("+");
    for (uintlen_t d = 0; d < 12; ++d) {
      if (d == 6 && up_doors[c] != evacmap_none_cell_v) {
        const uintlen_t tgt = up_doors[c];
        const uintlen_t tw = evacmap_hand_level_v[tgt];
        if (tw != 0 && tw <= shown)
          ln.color(evacmap_wave_color_v[tw - 1], "^");
        else
          ln.color("\x1b[90m", "^");
      } else {
        ln.plain("-");
      }
    }
  }
  ln.plain("+");
}

// the room-name line of one grid row: h_doors[c] = target room of the doorway
// on the wall after column c (or none); dir = the arrow glyph ('>' / '<').
inline void evacmap_name_line(evacmap_line_t &ln, uintlen_t grow,
                              const uintlen_t (&h_doors)[4], char dir,
                              uintlen_t f) {
  const uintlen_t shown = evacmap_wave_shown(f);
  ln.plain("    ");
  for (uintlen_t c = 0; c < 5; ++c) {
    if (c == 0) {
      ln.plain("|");
    } else {
      const uintlen_t tgt = h_doors[c - 1];
      if (tgt == evacmap_none_cell_v) {
        ln.plain("|");
      } else {
        const uintlen_t tw = evacmap_hand_level_v[tgt];
        if (tw != 0 && tw <= shown)
          ln.color(evacmap_wave_color_v[tw - 1],
                   std::string_view(&dir, 1)); // smoke passed: hot arrow
        else
          ln.color("\x1b[90m", std::string_view(&dir, 1)); // still cool
      }
    }
    const uintlen_t room = evacmap_grid_v[grow][c];
    if (room == evacmap_none_cell_v) {
      ln.plain("            ");
    } else {
      const char *const nm = evacmap_names_v[room];
      std::string cell = std::string(" ") + nm;
      cell.append(uintlen_t(12) - uintlen_t(cell.size()), ' ');
      ln.color(evacmap_room_color(room, f), cell);
    }
  }
  ln.plain("|");
}

// the state line (wave badge) of one grid row; walls stay plain here.
inline void evacmap_state_line(evacmap_line_t &ln, uintlen_t grow,
                               uintlen_t f) {
  ln.plain("    ");
  for (uintlen_t c = 0; c < 5; ++c) {
    ln.plain("|");
    const uintlen_t room = evacmap_grid_v[grow][c];
    if (room == evacmap_none_cell_v) {
      ln.plain("            ");
    } else {
      ln.color(evacmap_room_color(room, f),
               evacmap_center(evacmap_state_token(room, f), 12));
    }
  }
  ln.plain("|");
}

inline void tui_evacmap_frame(uintlen_t frame, std::string &out) {
  const uintlen_t f = frame % evacmap_frame_count_v;
  evacmap_line_t ln;

  // lines 1-2: title block
  ln.color("\x1b[1;96m", "  EVACMAP -- office fire-safety smoke audit");
  ln.finish(out);
  ln.color(
      "\x1b[93m",
      "  smoke source: LOBBY (room 0) -- smoke spreads along open doorways");
  ln.finish(out);

  // line 3: blank
  ln.finish(out);

  // lines 4-13: the floor plan (3 rows of room cells, doorways on the walls)
  evacmap_border_line(ln, evacmap_border_none_v, f); // top edge: no doors
  ln.finish(out);
  evacmap_name_line(ln, 0, evacmap_h_none_v, ' ', f);
  ln.finish(out);
  evacmap_state_line(ln, 0, f);
  ln.finish(out);
  evacmap_border_line(ln, evacmap_up_r0_v, f); // between rows 0 and 1
  ln.finish(out);
  evacmap_name_line(ln, 1, evacmap_h_r1_v, '<', f);
  ln.finish(out);
  evacmap_state_line(ln, 1, f);
  ln.finish(out);
  evacmap_border_line(ln, evacmap_up_r1_v, f); // between rows 1 and 2
  ln.finish(out);
  evacmap_name_line(ln, 2, evacmap_h_r2_v, '>', f);
  ln.finish(out);
  evacmap_state_line(ln, 2, f);
  ln.finish(out);
  evacmap_border_line(ln, evacmap_border_none_v, f); // bottom edge
  ln.finish(out);

  // line 14: the corridor-loop return line under HALL-A (col 1) <- HALL-C
  {
    const bool loop_lit = evacmap_wave_shown(f) >= 4;
    const char *const loop_col = loop_lit ? "\x1b[35m" : "\x1b[90m";
    ln.plain("                        "); // up to the HALL-A column center
    ln.color(loop_col, "+<");
    ln.color(loop_col, "- corridor loop C->A --"); // 23 dash-filled columns
    ln.color(loop_col, "+");
    ln.finish(out);
  }

  // line 15: blank
  ln.finish(out);

  // lines 16-17: the per-frame narration
  ln.plain(evacmap_note_a_v[f]);
  ln.finish(out);
  ln.plain(evacmap_note_b_v[f]);
  ln.finish(out);

  // line 18: blank
  ln.finish(out);

  // lines 19-20: legend (or the second half of the wave table on frame 9)
  if (f == 9) {
    ln.plain(" SERVER=5 BREAK=4  KITCHEN=5 COPYRM=6  VAULT=0   ROOF=0");
    ln.finish(out);
    ln.color("\x1b[93m",
             "loop surprise: HALL-A reachable in 1 and 4 doorways; level = 2.");
    ln.finish(out);
  } else {
    ln.color("\x1b[90m",
             "legend: '>' '<' '^' = open doorway (smoke direction); the line");
    ln.finish(out);
    ln.color("\x1b[90m",
             "below the map = corridor loop; door into SERVER = fire door.");
    ln.finish(out);
  }

  // line 21: blank
  ln.finish(out);

  // lines 22-23: coverage / PASS badge
  if (f >= 8) {
    ln.color("\x1b[92m",
             "[PASS] verified: 10-room reachable set, 12 wave levels, 2 safe");
    ln.finish(out);
    ln.color(
        "\x1b[92m",
        "rooms, 144/144 can_reach pairs -- all match the hand derivation.");
    ln.finish(out);
  } else {
    const uintlen_t shown = evacmap_wave_shown(f);
    uintlen_t smoked = 0;
    for (uintlen_t r = 0; r < 10; ++r)
      if (evacmap_hand_level_v[r] != 0 && evacmap_hand_level_v[r] <= shown)
        ++smoked;
    ln.plain("coverage after wave " + std::to_string(shown) + ": " +
             std::to_string(smoked) + "/10 rooms smoked, 2 safe");
    ln.finish(out);
    ln.finish(out);
  }

  // line 24: footer
  ln.color("\x1b[90m",
           "frame " + std::to_string(f) + "/10 -- evacmap -- mjz::graph_ns");
  ln.color("\x1b[90m", " reach.hpp + search.hpp -- waves 1-based");
  ln.finish(out);
}

// ------------------------- the run: facts + checks -------------------------
inline void evacmap_check(int &fails, uintlen_t &total, const char *what,
                          bool ok) {
  ++total;
  std::cout << "  [" << (ok ? "PASS" : "FAIL") << "] " << what << '\n';
  if (!ok)
    ++fails;
}

inline int run_evacmap() {
  int fails = 0;
  uintlen_t total = 0;
  std::cout << "=== evacmap: office fire-safety smoke audit ===\n";

  // the audit graph (with the 3 deliberate duplicate/self arcs) ...
  const std::vector<std::vector<uintlen_t>> dirty_rows = {
      {1, 1},       // 0 LOBBY   (duplicate 0->1)
      {2},          // 1 HALL-A
      {3, 7},       // 2 HALL-B
      {1, 4, 6, 4}, // 3 HALL-C  (loop, wing, fire door, duplicate 3->4)
      {5, 4},       // 4 WING-1  (dead-end wing, self edge 4->4)
      {},           // 5 WING-2
      {},           // 6 SERVER
      {8},          // 7 BREAK
      {9},          // 8 KITCHEN
      {},           // 9 COPYRM
      {},           // 10 VAULT
      {}};          // 11 ROOF
  // ... and the clean control graph (I).
  const std::vector<std::vector<uintlen_t>> clean_rows = {
      {1}, {2}, {3, 7}, {1, 4, 6}, {5}, {}, {}, {8}, {9}, {}, {}, {}};

  const auto g = make_basic_forest(dirty_rows);
  const auto gc = make_basic_forest(clean_rows);
  evacmap_check(fails, total, "dirty CSR: 12 nodes / 13 arcs / is_graph()",
                g.node_count() == evacmap_rooms_v && g.edge_count() == 13 &&
                    g.is_graph());
  evacmap_check(fails, total, "clean CSR: 12 nodes / 10 arcs / is_graph()",
                gc.node_count() == evacmap_rooms_v && gc.edge_count() == 10 &&
                    gc.is_graph());

  // BFS waves from the smoke source (levels are 1-based, 0 = unvisited).
  std::vector<uintlen_t> level(evacmap_rooms_v, 0);
  std::vector<uintlen_t> order(evacmap_rooms_v, 0);
  std::vector<uintlen_t> drain;
  drain.reserve(evacmap_rooms_v);
  // the callback contract (search.hpp requires-clause): entry gets
  // (node, level); edge callbacks get one edge id each; all must be noexcept.
  const auto entry = [&](uintlen_t node, uintlen_t) noexcept {
    drain.push_back(node);
  };
  const auto waves = calculate_breadth_first_levels_no_parent(
      level, order, g, std::views::single(uintlen_t(0)), entry,
      dummy_lambda_t{}, dummy_lambda_t{});

  for (uintlen_t r = 0; r < evacmap_rooms_v; ++r) {
    const std::string what = std::string("level of ") + evacmap_names_v[r] +
                             " == " + std::to_string(evacmap_hand_level_v[r]) +
                             " (hand-derived wave)";
    evacmap_check(fails, total, what.c_str(),
                  level[r] == evacmap_hand_level_v[r]);
  }
  evacmap_check(fails, total,
                "BFS answers max_level 6 / visited 10 (source included)",
                waves.first == 6 && waves.second == 10);
  evacmap_check(fails, total,
                "BFS drain order == hand order 0,1,2,3,7,4,6,8,5,9",
                drain == std::vector<uintlen_t>(evacmap_hand_drain_v,
                                                evacmap_hand_drain_v + 10));

  // clean control: the duplicate/self arcs must not move any level.
  std::vector<uintlen_t> level_c(evacmap_rooms_v, 0);
  std::vector<uintlen_t> order_c(evacmap_rooms_v, 0);
  (void)calculate_breadth_first_levels_no_parent(
      level_c, order_c, gc, std::views::single(uintlen_t(0)), dummy_lambda_t{},
      dummy_lambda_t{}, dummy_lambda_t{});
  evacmap_check(fails, total,
                "duplicate/self arcs change no level (clean == dirty)",
                level_c == level);

  // the reachability oracle (reach.hpp) on both graphs. NOTE: can_reach is a
  // NON-CONST member (it mutates the pair cache / traversed-root bits as it
  // answers), so the oracle itself must not be declared const.
  reachability_checker_t<> oracle(dirty_rows);
  reachability_checker_t<> oracle_clean(clean_rows);

  for (uintlen_t r = 0; r < evacmap_rooms_v; ++r) {
    const bool want = ((evacmap_hand_closure_v[0] >> r) & 1u) != 0u;
    const std::string what =
        std::string("can_reach(LOBBY, ") + evacmap_names_v[r] +
        (want ? ") == true (smoked)" : ") == false (safe)");
    evacmap_check(fails, total, what.c_str(), oracle.can_reach(0, r) == want);
  }

  // the full 12x12 matrix, both graphs, vs (G).
  uintlen_t bad_dirty = 0, bad_clean = 0, bad_cross = 0;
  for (uintlen_t u = 0; u < evacmap_rooms_v; ++u)
    for (uintlen_t v = 0; v < evacmap_rooms_v; ++v) {
      const bool want = ((evacmap_hand_closure_v[u] >> v) & 1u) != 0u;
      if (oracle.can_reach(u, v) != want)
        ++bad_dirty;
      if (oracle_clean.can_reach(u, v) != want)
        ++bad_clean;
      if (oracle_clean.can_reach(u, v) != oracle.can_reach(u, v))
        ++bad_cross;
    }
  evacmap_check(fails, total,
                "all 144 can_reach pairs match the hand matrix (dirty graph)",
                bad_dirty == 0);
  evacmap_check(fails, total,
                "all 144 can_reach pairs match the hand matrix (clean graph)",
                bad_clean == 0);
  evacmap_check(
      fails, total,
      "all 144 can_reach pairs identical clean vs dirty (dupes inert)",
      bad_cross == 0);

  // spot facts: the fire door, the lobby, the dead ends, the loop.
  evacmap_check(fails, total,
                "one-way fire door: HALL-C -> SERVER yes, SERVER -> HALL-C no",
                oracle.can_reach(3, 6) && !oracle.can_reach(6, 3));
  evacmap_check(fails, total,
                "SERVER traps its smoke: closure(SERVER) == {SERVER}",
                !oracle.can_reach(6, 0) && !oracle.can_reach(6, 1) &&
                    !oracle.can_reach(6, 2) && !oracle.can_reach(6, 3) &&
                    !oracle.can_reach(6, 4) && !oracle.can_reach(6, 5) &&
                    !oracle.can_reach(6, 7) && !oracle.can_reach(6, 8) &&
                    !oracle.can_reach(6, 9) && !oracle.can_reach(6, 10) &&
                    !oracle.can_reach(6, 11));
  evacmap_check(fails, total,
                "smoke never returns to the LOBBY (no arcs enter room 0)",
                !oracle.can_reach(1, 0) && !oracle.can_reach(2, 0) &&
                    !oracle.can_reach(3, 0));
  evacmap_check(fails, total,
                "safe rooms are sealed both ways (VAULT/ROOF vs source)",
                !oracle.can_reach(0, 10) && !oracle.can_reach(0, 11) &&
                    !oracle.can_reach(10, 0) && !oracle.can_reach(11, 0));
  evacmap_check(fails, total,
                "dead ends: COPYRM reachable from BREAK, never back",
                oracle.can_reach(7, 9) && !oracle.can_reach(9, 7) &&
                    oracle.can_reach(4, 5) && !oracle.can_reach(5, 4));
  evacmap_check(fails, total,
                "loop surprise: HALL-A has 1- and 4-step paths, level stays 2",
                level[1] == 2 && oracle.can_reach(3, 1) &&
                    oracle.can_reach(1, 3) && oracle.can_reach(1, 1));

  std::cout << "=== evacmap: " << total << " facts, " << fails
            << " failed; audit " << (fails ? "FAILED" : "verified") << " ===\n";
  return fails;
}

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : int
// run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) with _ being / -- the
// cmake wrapper ( the generated tus/<slug>.cpp ) calls this face over
// this program 's own run entry ( the historical spelling stays ) .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int run_test_graph_users_usage_evacmap(int argc, char **argv) {
  (void)argc;
  (void)argv;
  return run_evacmap();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_GRAPH_USERS_USAGE_EVACMAP_FILE_
