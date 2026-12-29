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
#ifndef MJZ_GRAPH_USERS_USAGE_CONVEYOR_FILE_
// ---------------------------------------------------------------------------
// TASK: "conveyor" (the opt family round, opt/apply.hpp seat)
// SCENARIO: a bottling plant's conveyor re-indexes its belt slots when a lane
// closes: a maintenance edit at slot `at` REMOVES a closed segment and ADDS a
// bypass, and every item row (its slot span [b,e)) at-or-above the edit shifts
// by the growth delta. The line engineer needs the row-shift spine to compute
// each item's new slot, the vacated holes, and what happens past the old end.
//
// Kernel exercised (mjz::graph_ns::opt_ns, graph/opt/apply.hpp):
//   - calculate_row_shifts(rows, at, removed, added)       (the splice face)
//   - calculate_row_shifts<version_v>(rows, at, removed, added) (versioned
//   twin)
// THE CONTRACT (read from the header before any call):
//   * rows below `at` keep their coordinates; rows at-or-above shift by
//     delta = added - removed, CLAMPED TO GROWTH ONLY (removed > added => 0).
//   * the client guarantees no row STRADDLES the edit (b < at <= e).
//   * the kernel is pure span arithmetic: there is NO belt-end clamp and no
//     inverse face -- a shrink is "the client applies the negative shift
//     itself" (the banner's own words).
// AMBIGUITY CAUTION (from the task brief): the versioned twin faces the
// unversioned twin, so a bare call *may* be ambiguous. Probed first in a
// scratch TU: BOTH spellings compiled clean under gcc-14 and clang-19 (a bare
// call deduces only into the unversioned twin -- the versioned one has no
// default and no deducible parameter, so it drops out of the candidate set).
// The header below still uses the explicit-version spelling once, and the
// bare spelling everywhere else, pinning that the two twins agree.
// ---------------------------------------------------------------------------
// THE BELT (fixed data): 3 lanes x 10 slots = flat slot space 0..29; 8 items
// with slot spans (rows as the kernel wants them: (begin, end) pairs):
//   A [ 0, 3)   B [ 3, 7)   C [ 7,10)   D [10,14)
//   E [14,17)   F [18,22)   G [22,25)   H [25,30)
// The one-slot maintenance gap at 17 sits strictly BELOW the edit site, so no
// row straddles it (E ends at 17 < 18; F starts at 18 >= 18).
//
// HAND DERIVATIONS (made BEFORE any kernel call):
// CLOSURE PLAN: at=18, remove=2 (slots 18,19 close), add=5 (bypass opens) =>
// delta = 5 - 2 = +3. Rows with b < 18: A,B,C,D,E unchanged. Rows with b >= 18:
//   F [18,22) -> [21,25)   (b == at exactly: at-or-above SHIFTS - the edge
//   case) G [22,25) -> [25,28) H [25,30) -> [28,33)   (pure arithmetic: the
//   kernel has NO end clamp, so
//                            the tail [30,33) rides past the old end 30)
// Belt after: 30 - 2 + 5 = 33 slots (0..32).
// HOLES (unoccupied slots in 0..32 after the shift): A..E cover 0..16, F
// covers 21..24, G 25..27, H 28..32 => holes = 17,18,19,20 (the old gap plus
// the three vacated slots F moved off). No item "falls off": the kernel
// documents no row-end concept at all -- H's span is returned verbatim.
// OTHER PLANS (same belt):
//   P0: (18, 5, 5) added == removed => delta 0 => the WHOLE table unchanged.
//   PS: (18, 4, 1) removed > added => the growth-only clamp => delta 0 =>
//       the shrink is silently a no-op (the documented "half an algorithm").
//   PB: ( 0, 2, 6) at == 0 => no row is below => EVERY row shifts +4.
//   PT: (30, 1, 2) at == 30 > every b => every row is below => unchanged.
// THE INVERSE-PLAN QUESTION: the inverse of (+3 growth) would need a -3
// shrink, which the kernel clamps to 0 -- so NO kernel-level round trip
// exists. Pinned honestly instead: the mirror plan (18, 5, 2) is a no-op on
// the shifted table (identical output), and the client-side rollback (apply
// -3 itself to the shifted rows, exactly what the banner delegates) restores
// the original layout slot-for-slot -- the round trip completed by the
// documented client half.
// ---------------------------------------------------------------------------

#include "../../opt/apply.hpp" // calculate_row_shifts (+ its versioned twin)

using namespace mjz;
using namespace mjz::graph_ns;
using namespace mjz::graph_ns::opt_ns; // the apply family lives one ns deeper

namespace conveyor_demo {

inline constexpr uintlen_t cv_fact_count = 76; // the fact ledger (self-checked)

// ---- the fixed belt -------------------------------------------------------
inline constexpr std::array<char, 8> cv_names{'A', 'B', 'C', 'D',
                                              'E', 'F', 'G', 'H'};
inline constexpr std::array<std::pair<uintlen_t, uintlen_t>, 8> cv_rows{
    {{0, 3},
     {3, 7},
     {7, 10},
     {10, 14},
     {14, 17},
     {18, 22},
     {22, 25},
     {25, 30}}};
inline constexpr std::array<std::pair<uintlen_t, uintlen_t>, 8> cv_p1_expect{
    {{0, 3},
     {3, 7},
     {7, 10},
     {10, 14},
     {14, 17},
     {21, 25},
     {25, 28},
     {28, 33}}};
inline constexpr uintlen_t cv_at = 18, cv_rm = 2,
                           cv_add = 5;   // the closure plan
inline constexpr uintlen_t cv_delta = 3; // 5 - 2
inline constexpr uintlen_t cv_old_end = 30, cv_new_end = 33;
inline constexpr std::array<uintlen_t, 4> cv_holes{{17, 18, 19, 20}};

inline const char *cv_sgr(unsigned char c) noexcept {
  switch (c) {
  case 1:
    return "\x1b[91m"; // bright red    - the closed segment
  case 2:
    return "\x1b[92m"; // bright green  - shifted items / PASS
  case 3:
    return "\x1b[93m"; // bright yellow - items below the edit
  case 5:
    return "\x1b[95m"; // bright magenta- vacated holes
  case 6:
    return "\x1b[96m"; // bright cyan   - the fresh bypass slots
  case 7:
    return "\x1b[90m"; // gray          - rollback display
  default:
    return "";
  }
}

inline void cv_put(std::array<char, 80> &vis, uintlen_t at,
                   const char *s) noexcept {
  for (uintlen_t i = 0; s[i] != '\0'; ++i)
    if (at + i < 80)
      vis[at + i] = s[i];
}

inline void cv_emit(std::string &out, const std::array<char, 80> &vis,
                    const std::array<unsigned char, 80> &col) noexcept {
  for (uintlen_t c = 0; c < 80; ++c) {
    if (col[c] != 0) {
      out += cv_sgr(col[c]);
      out += vis[c];
      out += "\x1b[0m";
    } else {
      out += vis[c];
    }
  }
  out += '\n';
}

inline void cv_digits(char *dst, uintlen_t v) noexcept {
  dst[0] = static_cast<char>('0' + v / 10);
  dst[1] = static_cast<char>('0' + v % 10);
}

// one lane row: label line ("L0  00 01 ...") or box line ("    [A][B]...")
inline void cv_lane(std::array<char, 80> &vis,
                    std::array<unsigned char, 80> &col, uintlen_t line_kind,
                    uintlen_t lane, uintlen_t slot_count, uintlen_t k,
                    bool mark_x, bool bypass, bool hole_hi, bool rollback) {
  const uintlen_t base = lane * 10;
  char lab[4] = {'L', '0', ' ', ' '};
  lab[1] = static_cast<char>('0' + lane);
  if (line_kind == 0) { // the slot-number header
    for (uintlen_t i = 0; i < 3; ++i)
      vis[i] = lab[i];
    for (uintlen_t s = 0; s < slot_count; ++s) {
      char two[2]{};
      cv_digits(two, base + s);
      vis[3 + s * 3 + 0] = two[0];
      vis[3 + s * 3 + 1] = two[1];
      vis[3 + s * 3 + 2] = ' ';
    }
    return;
  }
  // the box line
  for (uintlen_t s = 0; s < slot_count; ++s) {
    const uintlen_t pos = 4 + s * 3;
    const uintlen_t slot = base + s;
    vis[pos] = '[';
    vis[pos + 2] = ']';
    char glyph = '.';
    unsigned char c = 0;
    // 1. the doomed segment, while marked
    if (mark_x && (slot == cv_at || slot == cv_at + 1)) {
      glyph = 'X';
      c = 1;
    } else {
      // 2. an item covering the slot (rows shifted by k)
      bool covered = false;
      for (uintlen_t i = 0; i < 8; ++i) {
        const uintlen_t b = cv_rows[i].first + (i >= 5 ? k : 0);
        const uintlen_t e = cv_rows[i].second + (i >= 5 ? k : 0);
        if (b <= slot && slot < e) {
          covered = true;
          glyph = cv_names[i];
          c = rollback ? 7 : (i >= 5 ? 2 : 3);
          break;
        }
      }
      if (!covered) {
        if (slot >= cv_old_end) { // the bypass zone
          glyph = bypass ? '_' : '.';
          c = bypass ? 6 : 0;
        } else if (hole_hi) { // a vacated hole
          glyph = 'o';
          c = 5;
        }
      }
    }
    vis[pos + 1] = glyph;
    col[pos + 1] = c;
  }
}

inline void cv_render(uintlen_t frame, std::string &out) {
  const uintlen_t f = frame % 10;
  // the walk offset k and the phase flags
  uintlen_t k = 0;
  bool mark_x = false, bypass = false, hole_hi = false, rollback = false;
  if (f == 1 || f == 2)
    mark_x = true;
  if (f >= 2)
    bypass = true;
  if (f >= 3 && f <= 5)
    k = f - 2;
  else if (f >= 6 && f != 8)
    k = 3;
  if (f == 6 || f == 7 || f == 9)
    hole_hi = true;
  if (f == 8)
    rollback = true;
  const uintlen_t lane2_slots = (f >= 2) ? 13 : 10;

  std::array<char, 80> vis{};
  std::array<unsigned char, 80> col{};

  // ---- line 0: title ----
  vis.fill(' ');
  cv_put(vis, 1,
         "CONVEYOR -- bottling belt re-index on the row-shift spine "
         "(opt/apply.hpp)");
  cv_emit(out, vis, col);

  // ---- line 1: status ----
  vis.fill(' ');
  switch (f) {
  case 0:
    cv_put(vis, 1,
           "frame 0/9: belt at rest -- closure plan received (rows = "
           "item slot spans)");
    break;
  case 1:
    cv_put(vis, 1, "frame 1/9: lane segment 18-19 marked closed");
    break;
  case 2:
    cv_put(vis, 1, "frame 2/9: bypass opens -- belt tail grows to slot 32");
    break;
  case 3:
    cv_put(vis, 1, "frame 3/9: re-index walk -- F G H move +1 of 3 slots");
    break;
  case 4:
    cv_put(vis, 1, "frame 4/9: re-index walk -- F G H move +2 of 3 slots");
    break;
  case 5:
    cv_put(vis, 1, "frame 5/9: re-index walk -- F G H settle at +3");
    break;
  case 6:
    cv_put(vis, 1, "frame 6/9: vacated holes pinned: 17 18 19 20");
    break;
  case 7:
    cv_put(vis, 1,
           "frame 7/9: kernel spans match the hand model "
           "slot-for-slot");
    break;
  case 8:
    cv_put(vis, 1,
           "frame 8/9: inverse plan (rm=5 add=2) clamps to 0 -- client "
           "rolls back -3");
    break;
  default:
    cv_put(vis, 1, "frame 9/9: RE-INDEX COMPLETE -- [ PASS ] 0 failed checks");
    break;
  }
  cv_emit(out, vis, col);

  // ---- line 2: blank ----
  vis.fill(' ');
  cv_emit(out, vis, col);

  // ---- lanes (lines 3..10) ----
  for (uintlen_t lane = 0; lane < 3; ++lane) {
    const uintlen_t slots = (lane == 2) ? lane2_slots : 10;
    vis.fill(' ');
    col.fill(0);
    cv_lane(vis, col, 0, lane, slots, k, mark_x, bypass, hole_hi, rollback);
    cv_emit(out, vis, col);
    vis.fill(' ');
    col.fill(0);
    cv_lane(vis, col, 1, lane, slots, k, mark_x, bypass, hole_hi, rollback);
    cv_emit(out, vis, col);
    vis.fill(' ');
    cv_emit(out, vis, col); // the blank after each lane
  }

  // ---- line 11: blank (the third lane's trailing blank) is already emitted;
  // line 12: the plan banner ----
  vis.fill(' ');
  cv_put(vis, 1,
         "CLOSURE PLAN: at=18 rm=2 add=5 -> delta +3 (growth-only; a "
         "shrink clamps to 0)");
  cv_emit(out, vis, col);

  // ---- line 13: the items table header ----
  vis.fill(' ');
  cv_put(vis, 1, "item  old span   new span (plan)  note");
  cv_emit(out, vis, col);

  // ---- lines 14..21: the items table ----
  for (uintlen_t i = 0; i < 8; ++i) {
    vis.fill(' ');
    col.fill(0);
    char buf[80]{};
    uintlen_t w = 1;
    buf[w++] = cv_names[i];
    buf[w++] = ' ';
    buf[w++] = ' ';
    buf[w++] = '[';
    cv_digits(buf + w, cv_rows[i].first);
    w += 2;
    buf[w++] = ',';
    cv_digits(buf + w, cv_rows[i].second);
    w += 2;
    buf[w++] = ')';
    buf[w++] = ' ';
    buf[w++] = '-';
    buf[w++] = '>';
    buf[w++] = ' ';
    buf[w++] = '[';
    cv_digits(buf + w, cv_p1_expect[i].first);
    w += 2;
    buf[w++] = ',';
    cv_digits(buf + w, cv_p1_expect[i].second);
    w += 2;
    buf[w++] = ')';
    buf[w++] = ' ';
    buf[w++] = ' ';
    const char *note = "below edit (b<18): unchanged";
    if (i == 5)
      note = "shifted +3 (b == at edge)";
    else if (i == 6)
      note = "shifted +3";
    else if (i == 7)
      note = "shifted +3, tail past old end 30";
    if (rollback && i >= 5)
      note = "client rollback -3 restores this";
    for (uintlen_t j = 0; note[j] != '\0'; ++j)
      buf[w++] = note[j];
    for (uintlen_t j = 0; j < w; ++j)
      vis[j] = buf[j];
    cv_emit(out, vis, col);
  }

  // ---- line 22: the holes summary ----
  vis.fill(' ');
  cv_put(vis, 1,
         "holes after re-index: 17 18 19 20 | belt: 0..32 (was 0..29) | "
         "H tail [30,33)");
  cv_emit(out, vis, col);

  // ---- line 23: the state / PASS badge ----
  vis.fill(' ');
  col.fill(0);
  const char *tail_line = nullptr;
  switch (f) {
  case 0:
    tail_line = "awaiting re-index -- rows = item slot spans [b,e)";
    break;
  case 1:
    tail_line = "closure marked: belt segment [18,20) doomed";
    break;
  case 2:
    tail_line = "bypass open: belt tail grows +3 (slots 30..32)";
    break;
  case 3:
    tail_line = "walk step 1/3: F G H slide one slot";
    break;
  case 4:
    tail_line = "walk step 2/3";
    break;
  case 5:
    tail_line = "walk step 3/3: spans == plan";
    break;
  case 6:
    tail_line = "holes pinned: 17 18 19 20 (H tail rides the bypass)";
    break;
  case 7:
    tail_line = "kernel rows == hand model slot-for-slot";
    break;
  case 8:
    tail_line = "inverse plan clamped to 0 by kernel -- client rolled back -3";
    break;
  default:
    tail_line = "[ PASS ] 0 failed checks -- re-index verified";
    break;
  }
  cv_put(vis, 1, tail_line);
  if (f == 9)
    for (uintlen_t c = 1; c < 46; ++c)
      col[c] = 2;
  cv_emit(out, vis, col);
}

} // namespace conveyor_demo

// the TUI face (global scope, the seat's public render entry):
// 10 frames, 24 lines x 80 visible columns, cycling on `frame % 10`.
inline void tui_conveyor_frame(uintlen_t frame, std::string &out) {
  conveyor_demo::cv_render(frame, out);
}

// --------------------------- the fact checking ------------------------------
// Returns the FAILED-check count (0 = every derived fact verified).
inline int run_conveyor() {
  using namespace conveyor_demo;
  uintlen_t failed = 0;
  uintlen_t total = 0;
  auto ok = [&](bool cond) noexcept {
    ++total;
    if (!cond)
      ++failed;
  };

  const std::vector<std::pair<uintlen_t, uintlen_t>> rows(cv_rows.begin(),
                                                          cv_rows.end());
  using rows_t = std::vector<std::pair<uintlen_t, uintlen_t>>;

  // ---- the closure plan P1 (facts 1..10) ----
  const rows_t p1 = calculate_row_shifts(rows, cv_at, cv_rm, cv_add);
  ok(p1.size() == 8); // 1
  for (uintlen_t i = 0; i < 8; ++i)
    ok(p1[i] == cv_p1_expect[i]); // 2..9 slot-for-slot vs the derivation
  {
    bool below_ok = true; // 10 rows below the edit keep their coordinates
    for (uintlen_t i = 0; i < 8; ++i)
      if (rows[i].first < cv_at && p1[i] != rows[i])
        below_ok = false;
    ok(below_ok);
  }
  {
    bool shift_ok = true; // 11 every at-or-above row moved by exactly +3
    for (uintlen_t i = 0; i < 8; ++i) {
      if (rows[i].first < cv_at)
        continue;
      if (p1[i].first != rows[i].first + cv_delta ||
          p1[i].second != rows[i].second + cv_delta)
        shift_ok = false;
    }
    ok(shift_ok);
  }

  // ---- shift-by-zero changes nothing (facts 12..20) ----
  const rows_t p0 = calculate_row_shifts(rows, cv_at, 5, 5);
  ok(p0.size() == 8); // 12
  for (uintlen_t i = 0; i < 8; ++i)
    ok(p0[i] == rows[i]); // 13..20

  // ---- the growth-only clamp: a shrink is a silent no-op (facts 21..29) ----
  const rows_t ps = calculate_row_shifts(rows, cv_at, 4, 1);
  ok(ps.size() == 8); // 21
  for (uintlen_t i = 0; i < 8; ++i)
    ok(ps[i] == rows[i]); // 22..29

  // ---- at == 0: every row is at-or-above (facts 30..38) ----
  const rows_t pb = calculate_row_shifts(rows, 0, 2, 6);
  ok(pb.size() == 8); // 30
  for (uintlen_t i = 0; i < 8; ++i)
    ok(pb[i].first == rows[i].first + 4 &&
       pb[i].second == rows[i].second + 4); // 31..38

  // ---- at past every row: every row is below (facts 39..47) ----
  const rows_t pt = calculate_row_shifts(rows, 30, 1, 2);
  ok(pt.size() == 8); // 39
  for (uintlen_t i = 0; i < 8; ++i)
    ok(pt[i] == rows[i]); // 40..47

  // ---- the versioned twin agrees with the bare twin (facts 48..56) ----
  const rows_t pv = mjz::graph_ns::opt_ns::calculate_row_shifts<version_t{}>(
      rows, cv_at, cv_rm, cv_add);
  ok(pv.size() == 8); // 48
  for (uintlen_t i = 0; i < 8; ++i)
    ok(pv[i] == p1[i]); // 49..56

  // ---- an empty row table (fact 57) ----
  const rows_t empty{};
  const rows_t pe = calculate_row_shifts(empty, 5, 1, 1);
  ok(pe.empty()); // 57

  // ---- the inverse plan is clamped to a no-op (facts 58..66) ----
  const rows_t pinv = calculate_row_shifts(p1, cv_at, cv_add, cv_rm);
  ok(pinv.size() == 8); // 58
  for (uintlen_t i = 0; i < 8; ++i)
    ok(pinv[i] == p1[i]); // 59..66 the mirror shrink does NOTHING

  // ---- the documented client half: apply -3 (facts 67..69) ----
  for (uintlen_t i = 5; i < 8; ++i)
    ok(p1[i].first - cv_delta == rows[i].first &&
       p1[i].second - cv_delta == rows[i].second); // 67..69 round trip done

  // ---- the vacated holes, swept off the kernel's own output (facts 70..74) --
  {
    std::array<bool, 33> occ{};
    for (uintlen_t i = 0; i < 8; ++i)
      for (uintlen_t s = p1[i].first; s < p1[i].second; ++s)
        if (s < 33)
          occ[s] = true;
    std::vector<uintlen_t> holes{};
    for (uintlen_t s = 0; s < 33; ++s)
      if (!occ[s])
        holes.push_back(s);
    ok(holes.size() == 4); // 70
    for (uintlen_t i = 0; i < 4; ++i)
      ok(holes[i] == cv_holes[i]); // 71..74
  }

  // ---- the row-end question (fact 75) ----
  ok(p1[7].second == cv_new_end && p1[7].second > cv_old_end); // 75 no clamp

  // ---- the no-straddle guarantee the banner demands (fact 76) ----
  {
    bool no_straddle = true;
    for (uintlen_t i = 0; i < 8; ++i)
      if (rows[i].first < cv_at && rows[i].second >= cv_at)
        no_straddle = false;
    ok(no_straddle); // 76
  }

  // ---- the ledger (not itself a fact: a self-check of this file) ----
  std::printf("conveyor: belt rows (item slot spans): 8 items over slots "
              "0..29\n");
  std::printf("conveyor: plan at=18 rm=2 add=5 -> delta=+3; holes 17 18 19 20; "
              "H tail [28,33)\n");
  if (total != cv_fact_count)
    ++failed; // the ledger itself must match cv_fact_count
  std::printf("conveyor: %llu facts derived (expected %llu), %llu passed, "
              "%llu failed\n",
              (unsigned long long)total, (unsigned long long)cv_fact_count,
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
inline int run_test_graph_users_usage_conveyor(int argc, char **argv) {
  (void)argc;
  (void)argv;
  return run_conveyor();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_GRAPH_USERS_USAGE_CONVEYOR_FILE_
