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
// usage_registers.hpp -- "registers": a bytecode interpreter's register
// allocator over graph/color.hpp ( the author 's 9e57c9d folded the
// retired regalloc.hpp faces into it ). first-time user; every expected answer
// was hand-derived on paper BEFORE the library ran.
//
// scenario: 14 straight-line instructions over vregs v0..v8. a live range is
// [def, last_use] inclusive, encoded as {source, begin, span} because
// basic_index_range_t is {i, n} = start + LENGTH, i.e. the half-open
// [def, last_use+1). two vregs interfere iff live during a same instruction.
//
// hand-derived (paper): pressure per instruction = 1 2 3 3 2 3 4 4 4 3 4 4
// 3 2 (max 4). interval graph: 17 edges; K4 clique {v2,v3,v4,v5} at I6/I7
// => >= 4 registers; interval graphs are perfect => minimum = 4.
// pass-1 sweep trace of color_timeline (ends fire before begins at equal
// positions; free list LIFO): v0b->r0 v1b->r1 v2b->r2 v1e frees 1, v8b pops
// 1, v0e frees 0, v8e frees 1, v3b pops 1, v4b pops 0, v5b new r3, v3e
// frees 1, v6b pops 1, v5e frees 3, v7b pops 3 => v0=0 v1=1 v2=2 v3=1 v4=0
// v5=3 v6=1 v7=3 v8=1 (count 4). greedy (iota v0..v8): v0=0 v1=1 v2=2
// v3=0 v4=1 v5=3 v6=0 v7=3 v8=1 (count 4). REVERSED vector (v8..v0):
// v8=0 v7=0 v6=1 v5=0 v4=2 v3=1 v2=3 v1=0 v0=1 (count 4).

#ifndef MJZ_GRAPH_USERS_USAGE_REGISTERS_FILE_
#define MJZ_GRAPH_USERS_USAGE_REGISTERS_FILE_

#include "../../color.hpp" // THE component under test ( the author 's
// 9e57c9d retired the greedy-coloring + interference-forest faces with
// regalloc.hpp itself -- the walk below keeps them via the CURRENT faces :
// the undirected interference graph takes the overlap predicate , the
// greedy allocator recomposes from the current coloring faces ) .

namespace registers_demo {
using namespace mjz;
using namespace mjz::graph_ns;
using ull = unsigned long long;

inline uintlen_t g_checks = 0;
inline uintlen_t g_failed = 0;
inline void check(const char *what, bool ok) noexcept {
  ++g_checks;
  std::printf("  [%s] check %2llu: %s\n", ok ? "PASS" : "FAIL", (ull)g_checks,
              what);
  if (!ok) {
    ++g_failed;
  }
}

// --------------------- the scenario data (hand) ------------------------
inline constexpr uintlen_t N_INSN = 14;
inline constexpr uintlen_t N_VREG = 9;

// the program (defs and last uses; the range table follows from it):
//  I0 v0=const10 | I1 v1=const20 | I2 v2=add v0,v1 | I3 v8=copy v0 (v8 is
//  never read -- dead def; v0 dies) | I4 v3=const30 | I5 v4=mul v3,v2 |
//  I6 v5=const40 | I7 store v3 (v3 dies) | I8 v6=add v5,v4 (v5 dies) |
//  I9 store v4 | I10 v7=xor v2,v6 | I11 store v6 (v6 dies) | I12 store v4
//  (v4 dies) | I13 call print, v2, v7 (v2 v7 die).
// hand-derived live ranges {vreg, begin=def, span=last-def+1}:
inline constexpr std::array<std::array<uintlen_t, 3>, N_VREG> hand_ranges{{
    {0, 0, 4},  // v0 [0,4)
    {1, 1, 2},  // v1 [1,3)
    {2, 2, 12}, // v2 [2,14)
    {3, 4, 4},  // v3 [4,8)
    {4, 5, 8},  // v4 [5,13)
    {5, 6, 3},  // v5 [6,9)
    {6, 8, 4},  // v6 [8,12)
    {7, 10, 4}, // v7 [10,14)
    {8, 3, 1},  // v8 [3,4): defined, never read -- 1-instruction range
}};
inline constexpr std::array<uintlen_t, N_INSN> hand_depth{
    {1, 2, 3, 3, 2, 3, 4, 4, 4, 3, 4, 4, 3, 2}}; // pressure at I0..I13
inline constexpr std::array<std::array<uintlen_t, 2>, 17> hand_edges{{{0, 1},
                                                                      {0, 2},
                                                                      {0, 8},
                                                                      {1, 2},
                                                                      {2, 3},
                                                                      {2, 4},
                                                                      {2, 5},
                                                                      {2, 6},
                                                                      {2, 7},
                                                                      {2, 8},
                                                                      {3, 4},
                                                                      {3, 5},
                                                                      {4, 5},
                                                                      {4, 6},
                                                                      {4, 7},
                                                                      {5, 6},
                                                                      {6, 7}}};
inline constexpr std::array<std::array<uintlen_t, 8>, N_VREG> hand_rows{{
    {{1, 2, 8}},
    {{0, 2}},
    {{0, 1, 3, 4, 5, 6, 7, 8}},
    {{2, 4, 5}},
    {{2, 3, 5, 6, 7}},
    {{2, 3, 4, 6}},
    {{2, 4, 5, 7}},
    {{2, 4, 6}},
    {{0, 2}},
}};
inline constexpr std::array<uintlen_t, N_VREG> hand_row_len{
    {3, 2, 8, 3, 5, 4, 4, 3, 2}};
inline constexpr std::array<std::array<uintlen_t, 3>, N_VREG> hand_ranges_rev{
    {{8, 3, 1},
     {7, 10, 4},
     {6, 8, 4},
     {5, 6, 3},
     {4, 5, 8},
     {3, 4, 4},
     {2, 2, 12},
     {1, 1, 2},
     {0, 0, 4}}}; // reversed, section 8
// hand-traced answers, as {vreg, is_register, location}:
inline constexpr std::array<std::array<uintlen_t, 3>, N_VREG> hand_ls_k5{
    {{0, 1, 0},
     {1, 1, 1},
     {2, 1, 2},
     {3, 1, 1},
     {4, 1, 0},
     {5, 1, 3},
     {6, 1, 1},
     {7, 1, 3},
     {8, 1, 1}}}; // compact K=5
inline constexpr std::array<std::array<uintlen_t, 3>, N_VREG> hand_ls_k2{
    {{0, 1, 0},
     {1, 1, 1},
     {2, 0, 0},
     {3, 1, 1},
     {4, 1, 0},
     {5, 0, 1},
     {6, 1, 1},
     {7, 0, 1},
     {8, 1, 1}}}; // compact K=2
inline constexpr std::array<std::array<uintlen_t, 3>, N_VREG> hand_greedy_k5{
    {{0, 1, 0},
     {1, 1, 1},
     {2, 1, 2},
     {3, 1, 0},
     {4, 1, 1},
     {5, 1, 3},
     {6, 1, 0},
     {7, 1, 3},
     {8, 1, 1}}}; // greedy K=5
inline constexpr std::array<std::array<uintlen_t, 3>, N_VREG> hand_greedy_k2{
    {{0, 1, 0},
     {1, 1, 1},
     {2, 0, 0},
     {3, 1, 0},
     {4, 1, 1},
     {5, 0, 1},
     {6, 1, 0},
     {7, 0, 1},
     {8, 1, 1}}}; // greedy K=2
inline constexpr std::array<std::array<uintlen_t, 3>, N_VREG>
    hand_greedy_rev_k5{{{0, 1, 1},
                        {1, 1, 0},
                        {2, 1, 3},
                        {3, 1, 1},
                        {4, 1, 2},
                        {5, 1, 0},
                        {6, 1, 1},
                        {7, 1, 0},
                        {8, 1, 0}}}; // greedy K=5, reversed
// the degenerate trio (sources 20..23, clear of the main vreg ids):
//  d20: never appears at all (span 0 -- not even defined)
//  d21: single-instruction live range [5,6)
//  d22/d23: two IDENTICAL ranges [2,5)
inline constexpr std::array<std::array<uintlen_t, 3>, 4> degen_ranges{
    {{20, 5, 0}, {21, 5, 1}, {22, 2, 3}, {23, 2, 3}}};
inline constexpr std::array<std::array<uintlen_t, 3>, 4> hand_degen_ls{
    {{20, 0, uintlen_t(-1)}, {21, 1, 1}, {22, 1, 0}, {23, 1, 1}}}; // K=3
inline constexpr std::array<std::array<uintlen_t, 3>, 4> hand_degen_greedy{
    {{20, 1, 0}, {21, 1, 0}, {22, 1, 0}, {23, 1, 1}}}; // greedy K=3

// ---------------------- small local helpers ---------------------------
inline bool my_overlaps(uintlen_t b1, uintlen_t n1, uintlen_t b2,
                        uintlen_t n2) noexcept { // my own half-open overlap
  return n1 != 0 && n2 != 0 && b1 < b2 + n2 && b2 < b1 + n1;
}
struct assignment_rec_t { // what one on_assignment callback reported
  bool seen{false};
  bool is_reg{false};
  uintlen_t loc{uintlen_t(-1)};
  uintlen_t rep_regs{0};
  uintlen_t rep_spills{0};
  uintlen_t ordinal{uintlen_t(-1)};
};
struct recorder_t { // callbacks MUST be noexcept
  std::array<assignment_rec_t, 32> per{};
  uintlen_t calls{};
  void operator()(uintlen_t reg_count, uintlen_t spill_count, uintlen_t source,
                  bool is_reg, uintlen_t location) noexcept {
    if (source < 32) {
      per[source] = {true, is_reg, location, reg_count, spill_count, calls};
    }
    ++calls;
  }
};
template <uintlen_t N> // every row {vreg, is_reg, loc} seen exactly once
inline bool assignment_matches(
    const recorder_t &rec,
    const std::array<std::array<uintlen_t, 3>, N> &want) noexcept {
  if (rec.calls != N) {
    return false;
  }
  for (const auto &w : want) {
    const assignment_rec_t &a = rec.per[w[0]];
    if (!a.seen || a.is_reg != (w[1] != 0) || a.loc != w[2]) {
      return false;
    }
  }
  return true;
}
template <uintlen_t M> // conflict-free over hand edges (class OR location)
inline bool
pairwise_ok(const recorder_t &rec,
            const std::array<std::array<uintlen_t, 2>, M> &edges) noexcept {
  for (const auto &e : edges) {
    const assignment_rec_t &a = rec.per[e[0]];
    const assignment_rec_t &b = rec.per[e[1]];
    if (!a.seen || !b.seen || (a.is_reg == b.is_reg && a.loc == b.loc)) {
      return false;
    }
  }
  return true;
}
inline bool bt_color( // brute-force k-colorability (backtracking oracle)
    const std::array<std::array<bool, N_VREG>, N_VREG> &adj, uintlen_t k,
    std::array<uintlen_t, N_VREG> &col, uintlen_t v) noexcept {
  if (v == N_VREG) {
    return true;
  }
  for (uintlen_t c = 0; c < k; ++c) {
    bool ok = true;
    for (uintlen_t w = 0; w < v && ok; ++w) {
      ok = !(adj[v][w] && col[w] == c);
    }
    if (ok) {
      col[v] = c;
      if (bt_color(adj, k, col, v + 1)) {
        return true;
      }
      col[v] = 0;
    }
  }
  return false;
}
inline void print_assignment(const char *tag, const recorder_t &rec) noexcept {
  std::printf("  %s:", tag);
  for (uintlen_t v = 0; v < N_VREG; ++v) {
    std::printf(" v%llu=%s%llu", (ull)v, rec.per[v].is_reg ? "r" : "slot",
                (ull)rec.per[v].loc);
  }
  std::printf("\n");
}
inline void print_answer(const char *tag,
                         const pair_t<uintlen_t, uintlen_t> &ans) noexcept {
  std::printf("  %s: {used=%llu, spilled=%llu}\n", tag, (ull)ans.first,
              (ull)ans.second);
}
// the retired greedy-coloring location face , recomposed from the CURRENT
// faces ( the interference graph + the iota greedy coloring + the packed
// spill pass -- exactly what the deleted regalloc.hpp face was ) : every
// hand table below keeps its answer .
inline traversal_result_t<> my_interference(const auto &ranges) noexcept {
  return build_interference_undirected_graph(
      uintlen_t(ranges.size()), [&ranges](uintlen_t a_, uintlen_t b_) noexcept {
        return basic_index_range_t<>{.i = ranges[a_][1], .n = ranges[a_][2]}
            .overlaps(
                basic_index_range_t<>{.i = ranges[b_][1], .n = ranges[b_][2]});
      });
}
inline pair_t<uintlen_t, uintlen_t>
my_greedy_coloring(const auto &ranges, uintlen_t k, auto &&on_assignment) {
  const traversal_result_t<> interference = my_interference(ranges);
  const auto [colors, color_count] = color_graph_greedy(interference);
  const uintlen_t used = std::min(color_count, k);
  std::vector<basic_index_range_t<>> spilled{};
  std::vector<uintlen_t> spilled_source{};
  for (uintlen_t p = 0; p < uintlen_t(ranges.size()); ++p) {
    if (colors[p] < k) {
      on_assignment(used, color_count - used, ranges[p][0], true, colors[p]);
    } else {
      spilled.push_back(
          basic_index_range_t<>{.i = ranges[p][1], .n = ranges[p][2]});
      spilled_source.push_back(ranges[p][0]);
    }
  }
  if (!spilled.empty()) {
    const auto [slot_colors, slot_count] = color_timeline(spilled);
    std::ignore = slot_count;
    for (uintlen_t p = 0; p < uintlen_t(spilled.size()); ++p)
      on_assignment(used, color_count - used, spilled_source[p], false,
                    slot_colors[p]);
  }
  return {used, color_count - used};
}

// ------------------------------ the run --------------------------------
inline int run_registers() noexcept {
  std::printf("=== registers: a bytecode interpreter's register allocator "
              "(graph/color.hpp) ===\n");
  // 0. print the scenario: the hand-drawn interval graph ('#'=live)
  std::printf("\nthe hand-drawn interval graph (row = vreg, col = I0..I13,"
              " '#'=live):\n      ");
  for (uintlen_t t = 0; t < N_INSN; ++t) {
    std::printf("I%-2llu ", (ull)t);
  }
  std::printf("\n");
  for (const auto &r : hand_ranges) {
    std::printf("  v%llu  ", (ull)r[0]);
    for (uintlen_t t = 0; t < N_INSN; ++t) {
      std::printf("%s   ", (r[1] <= t && t < r[1] + r[2]) ? "#" : ".");
    }
    std::printf("\n");
  }
  // 1. the hand data pins
  std::printf("\n== 1. the hand derivation (self-pins) ==\n");
  {
    bool ok = true;
    for (uintlen_t t = 0; t < N_INSN; ++t) {
      uintlen_t live = 0;
      for (const auto &r : hand_ranges) {
        live += uintlen_t(r[1] <= t && t < r[1] + r[2]);
      }
      ok = ok && live == hand_depth[t];
    }
    check("pressure per instruction == hand table {1,2,3,3,2,3,4,4,4,3,4,4,"
          "3,2} (recomputed from the range table)",
          ok);
    uintlen_t maxd = 0;
    for (uintlen_t d : hand_depth) {
      maxd = std::max(maxd, d);
    }
    check("max pressure == 4 -> hand-drawn minimum register count is 4 "
          "(v2,v3,v4,v5 all live at I6/I7)",
          maxd == 4);
  }
  std::array<std::array<bool, N_VREG>, N_VREG> adj{};
  for (const auto &e : hand_edges) {
    adj[e[0]][e[1]] = adj[e[1]][e[0]] = true;
  }
  {
    bool ok = true;
    uintlen_t cnt = 0;
    for (uintlen_t a = 0; a < N_VREG; ++a) {
      for (uintlen_t b = 0; b < N_VREG; ++b) {
        cnt += uintlen_t(a != b && adj[a][b]);
      }
      for (uintlen_t b = a + 1; b < N_VREG; ++b) {
        ok = ok &&
             adj[a][b] == my_overlaps(hand_ranges[a][1], hand_ranges[a][2],
                                      hand_ranges[b][1], hand_ranges[b][2]);
      }
    }
    check("my own half-open overlap math reproduces the 17-edge hand interval"
          " graph exactly (34 directed slots, no missing, no extra)",
          ok && cnt == 34);
  }
  // 2. brute-force k-colorability oracle
  std::printf("\n== 2. brute-force oracle (my own backtracking) ==\n");
  uintlen_t min_k = 0;
  for (uintlen_t k = 1; k <= N_VREG; ++k) {
    std::array<uintlen_t, N_VREG> col{};
    if (bt_color(adj, k, col, 0)) {
      min_k = k;
      break;
    }
  }
  std::printf("  brute force: k=1..3 infeasible (K4 clique), min k = %llu\n",
              (ull)min_k);
  check("brute-force minimum == 4 (all 1-,2-,3-colorings fail)", min_k == 4);
  // 3. build_interference_undirected_graph
  std::printf("\n== 3. the library's interference structure ==\n");
  // the current interference face takes the overlap predicate itself :
  // the {source, begin, span} rows answer it through the lib 's own
  // half-open overlap ( span-0 never interferes ) .
  const traversal_result_t<> forest = build_interference_undirected_graph(
      N_VREG, [](uintlen_t a_, uintlen_t b_) noexcept {
        return basic_index_range_t<>{.i = hand_ranges[a_][1],
                                     .n = hand_ranges[a_][2]}
            .overlaps(basic_index_range_t<>{.i = hand_ranges[b_][1],
                                            .n = hand_ranges[b_][2]});
      });
  check("forest.is_graph() && node_count == 9",
        forest.is_graph() && forest.node_count() == N_VREG);
  check("forest.edge_count == 34 slots (17 undirected interference edges)",
        forest.edge_count() == 34);
  {
    bool ok = true;
    for (uintlen_t u = 0; u < N_VREG; ++u) {
      std::printf("  v%llu: {", (ull)u);
      uintlen_t j = 0;
      for (uintlen_t v : forest.get_row_of(u)) {
        std::printf("%sv%llu", j ? " " : "", (ull)v);
        ok = ok && j < hand_row_len[u] && v == hand_rows[u][j];
        ++j;
      }
      std::printf("}\n");
      ok = ok && j == hand_row_len[u];
    }
    check("every interference row == the hand-drawn adjacency (ascending, "
          "exact; the dead def v8 still interferes with v0/v2 while live)",
          ok);
  }
  {
    std::array<std::array<bool, N_VREG>, N_VREG> lib{};
    bool ok = true;
    for (uintlen_t u = 0; u < N_VREG; ++u) {
      for (uintlen_t v : forest.get_row_of(u)) {
        lib[u][v] = true;
      }
    }
    for (uintlen_t a = 0; a < N_VREG && ok; ++a) {
      for (uintlen_t b = 0; b < N_VREG; ++b) {
        ok = ok && lib[a][b] == adj[a][b];
      }
    }
    bool clique = true;
    const uintlen_t k4[4] = {2, 3, 4, 5};
    for (uintlen_t i = 0; i < 4 && clique; ++i) {
      for (uintlen_t j = i + 1; j < 4; ++j) {
        clique = clique && lib[k4[i]][k4[j]];
      }
    }
    check("library adjacency matrix == hand matrix (symmetric, complete); "
          "the K4 clique {v2,v3,v4,v5} is present -> 4 registers "
          "unavoidable",
          ok && clique);
  }
  // 4. compact linear scan, K=5 (generous)
  std::printf("\n== 4. assign_locations_linear_scan_compact, K=5 ==\n");
  recorder_t rec;
  const pair_t<uintlen_t, uintlen_t> ans =
      assign_locations_linear_scan_compact(hand_ranges, 5, rec);
  print_assignment("assignment", rec);
  print_answer("pair_t answer", ans);
  check("pair_t == {used=4, spilled=0}; assignment == hand-traced sweep "
        "{v0=r0 v1=r1 v2=r2 v3=r1 v4=r0 v5=r3 v6=r1 v7=r3 v8=r1} (all 9 in "
        "registers)",
        ans.first == 4 && ans.second == 0 &&
            assignment_matches(rec, hand_ls_k5));
  {
    bool ok = rec.calls == N_VREG;
    for (uintlen_t v = 0; v < N_VREG; ++v) {
      const assignment_rec_t &a = rec.per[v];
      ok = ok && a.seen && a.rep_regs == 4 && a.rep_spills == 0 &&
           a.ordinal == v;
    }
    check("9 callbacks, each reports (reg_count=4, spill_count=0), fired in "
          "vreg order",
          ok);
  }
  check("all 17 interfering pairs hold different (class, location) -- the "
        "full pairwise property over the hand graph",
        pairwise_ok(rec, hand_edges));
  {
    bool ok = true;
    for (uintlen_t u = 0; u < N_VREG; ++u) {
      for (uintlen_t v : forest.get_row_of(u)) {
        ok = ok && rec.per[u].loc != rec.per[v].loc;
      }
    }
    check("same property over the library's own 34 interference slots", ok);
  }
  {
    bool ok = true;
    uintlen_t maxloc = 0;
    for (uintlen_t v = 0; v < N_VREG; ++v) {
      ok = ok && rec.per[v].is_reg && rec.per[v].loc < ans.first;
      maxloc = std::max(maxloc, rec.per[v].loc);
    }
    check("every location < used; max location == 3 -> registers ACTUALLY "
          "used == 4",
          ok && maxloc == 3);
    check("library count (4) == brute-force minimum (4) == hand minimum (4):"
          " the same register count as my hand-drawn optimum",
          ans.first == min_k && min_k == 4);
  }
  // 5. starvation: K=2
  std::printf("\n== 5. starvation: K=2 ==\n");
  recorder_t rec2;
  const pair_t<uintlen_t, uintlen_t> ans2 =
      assign_locations_linear_scan_compact(hand_ranges, 2, rec2);
  print_assignment("assignment", rec2);
  print_answer("pair_t answer", ans2);
  check("pair_t == {used=2, spilled=2}; assignment == hand table (registers "
        "v0=r0 v4=r0, v1/v3/v6/v8=r1; spills v2=slot0, v5=v7=slot1; no "
        "failure -- a packed spill answer)",
        ans2.first == 2 && ans2.second == 2 &&
            assignment_matches(rec2, hand_ls_k2));
  {
    uintlen_t spill_cbs = 0;
    for (uintlen_t v = 0; v < N_VREG; ++v) {
      spill_cbs += uintlen_t(!rec2.per[v].is_reg);
    }
    check("DECODE of pair.second: 3 ranges take the spill path (v2,v5,v7) but "
          "the answer says 2 -- pair.second counts surplus pass-1 COLORS "
          "(color_count - K), NOT spilled ranges",
          spill_cbs == 3 && ans2.second == 2 && spill_cbs != ans2.second);
  }
  {
    bool ok = rec2.per[2].ordinal == 6 && rec2.per[5].ordinal == 7 &&
              rec2.per[7].ordinal == 8 && rec2.calls == N_VREG;
    const uintlen_t regs[6] = {0, 1, 3, 4, 6, 8};
    for (uintlen_t v : regs) {
      ok = ok && rec2.per[v].ordinal < 6 && rec2.per[v].is_reg &&
           rec2.per[v].loc < 2;
    }
    check("the 3 spill callbacks fire AFTER all 6 register callbacks "
          "(ordinals 6,7,8 vs 0..5); every register location < K=2",
          ok);
  }
  check("the K=2 answer is conflict-free over all 17 hand edges (registers "
        "differ; spills vs registers differ in class)",
        pairwise_ok(rec2, hand_edges));
  check("spill-slot compaction: disjoint spilled pair (v5,v7) SHARES slot 1; "
        "overlapping spilled pair (v2,v7) differs (slot 0 vs 1); the longest "
        "range v2 (degree 8) is spilled",
        !rec2.per[5].is_reg && !rec2.per[7].is_reg &&
            rec2.per[5].loc == rec2.per[7].loc &&
            rec2.per[2].loc != rec2.per[7].loc && !rec2.per[2].is_reg);
  // 6. greedy coloring, K=5
  std::printf("\n== 6. greedy interference coloring (recomposed), K=5 ==\n");
  recorder_t rec3;
  const pair_t<uintlen_t, uintlen_t> ans3 =
      my_greedy_coloring(hand_ranges, 5, rec3);
  print_assignment("assignment", rec3);
  print_answer("pair_t answer", ans3);
  check("pair_t == {used=4, spilled=0}; greedy assignment == hand-traced iota"
        " coloring {v0=r0 v1=r1 v2=r2 v3=r0 v4=r1 v5=r3 v6=r0 v7=r3 v8=r1}",
        ans3.first == 4 && ans3.second == 0 &&
            assignment_matches(rec3, hand_greedy_k5));
  check("greedy is conflict-free over all 17 hand edges (full pairwise)",
        pairwise_ok(rec3, hand_edges));
  {
    uintlen_t diffs = 0;
    for (uintlen_t v = 0; v < N_VREG; ++v) {
      diffs += uintlen_t(rec3.per[v].loc != rec.per[v].loc);
    }
    check("comparison vs my hand-drawn optimum: SAME register count (4 = "
          "optimal), a DIFFERENT optimal coloring (greedy flips v3, v4, v6)",
          ans3.first == ans.first && ans3.first == 4 && diffs == 3);
  }
  // 7. greedy, K=2
  std::printf("\n== 7. greedy, K=2 ==\n");
  recorder_t rec4;
  const pair_t<uintlen_t, uintlen_t> ans4 =
      my_greedy_coloring(hand_ranges, 2, rec4);
  print_assignment("assignment", rec4);
  print_answer("pair_t answer", ans4);
  check("pair_t == {used=2, spilled=2}; assignment == hand table (v0/v3/v6=r0,"
        " v1/v4/v8=r1, spills v2=slot0 v5=v7=slot1)",
        ans4.first == 2 && ans4.second == 2 &&
            assignment_matches(rec4, hand_greedy_k2));
  {
    bool same = true;
    const uintlen_t spills[3] = {2, 5, 7};
    for (uintlen_t v : spills) {
      same = same && !rec4.per[v].is_reg && !rec2.per[v].is_reg &&
             rec4.per[v].loc == rec2.per[v].loc;
    }
    check("greedy K=2 spills the SAME set {v2,v5,v7} with the SAME slots "
          "{0,1,1} as the compact face, and is conflict-free",
          same && pairwise_ok(rec4, hand_edges));
  }
  // 8. order sensitivity (greedy, reversed vector)
  std::printf("\n== 8. the same ranges REVERSED, greedy K=5 ==\n");
  recorder_t rec5;
  const pair_t<uintlen_t, uintlen_t> ans5 =
      my_greedy_coloring(hand_ranges_rev, 5, rec5);
  print_assignment("assignment", rec5);
  print_answer("pair_t answer", ans5);
  check("reversed-vector greedy: pair_t == {used=4, spilled=0} (count stable "
        "here) but the assignment CHANGES to the hand table {v0=r1 v1=r0 "
        "v2=r3 v3=r1 v4=r2 v5=r0 v6=r1 v7=r0 v8=r0} -- the face's answer "
        "depends on range order",
        ans5.first == 4 && ans5.second == 0 &&
            assignment_matches(rec5, hand_greedy_rev_k5));
  check("the reversed assignment is still conflict-free over all 17 hand "
        "edges",
        pairwise_ok(rec5, hand_edges));
  // 9. degenerates
  std::printf("\n== 9. degenerates: never-used vreg (span 0), single-"
              "instruction range, two identical ranges ==\n");
  const traversal_result_t<> dforest = my_interference(degen_ranges);
  {
    bool ok = dforest.is_graph() && dforest.node_count() == 4 &&
              dforest.edge_count() == 2;
    const uintlen_t want_len[4] = {0, 0, 1, 1};
    for (uintlen_t u = 0; u < 4; ++u) {
      uintlen_t j = 0;
      for (uintlen_t v MJZ_MAYBE_UNUSED : dforest.get_row_of(u)) {
        ++j;
      }
      ok = ok && j == want_len[u];
    }
    // the two non-empty rows, exactly (node POSITIONS, not sources -- the
    // forest indexes ranges by position; sources do not ride):
    uintlen_t r22 = 0, r23 = 0, seen22 = 0;
    for (uintlen_t v : dforest.get_row_of(2)) {
      r22 = v;
      ++seen22;
    }
    for (uintlen_t v : dforest.get_row_of(3)) {
      r23 = v;
    }
    ok = ok && seen22 == 1 && r22 == 3 && r23 == 2;
    check("degenerate forest: 4 nodes, edge_count == 2 slots (ONE undirected "
          "edge d22-d23, in range-POSITION space: row2={3}, row3={2}); the "
          "span-0 range has NO edges; the boundary pair [2,5) vs [5,6) does "
          "NOT interfere; the identical ranges DO",
          ok);
  }
  recorder_t drec;
  recorder_t grec;
  {
    const pair_t<uintlen_t, uintlen_t> da =
        assign_locations_linear_scan_compact(degen_ranges, 3, drec);
    print_answer("compact K=3", da);
    std::printf("  d20: is_reg=%d loc=%llu (uintlen_t(-1) = no-location "
                "sentinel)\n",
                int(drec.per[20].is_reg), (ull)drec.per[20].loc);
    check("compact K=3: pair_t == {used=2, spilled=0}; d21=r1 d22=r0 d23=r1; "
          "the never-used vreg d20 answers is_reg=FALSE with location "
          "uintlen_t(-1)",
          da.first == 2 && da.second == 0 &&
              assignment_matches(drec, hand_degen_ls) && !drec.per[20].is_reg);
    check("d20's callback fires LAST (ordinal 3) though it is FIRST in the "
          "vector (deferred to the spill pass); all four callbacks report "
          "spill_count == 0 even though one range took the spill path",
          drec.calls == 4 && drec.per[20].ordinal == 3 &&
              drec.per[21].ordinal == 0 && drec.per[22].ordinal == 1 &&
              drec.per[23].ordinal == 2 && drec.per[20].rep_spills == 0 &&
              drec.per[21].rep_spills == 0);
  }
  {
    const pair_t<uintlen_t, uintlen_t> ga =
        my_greedy_coloring(degen_ranges, 3, grec);
    print_answer("greedy K=3", ga);
    std::printf("  d20: is_reg=%d loc=%llu\n", int(grec.per[20].is_reg),
                (ull)grec.per[20].loc);
    check("greedy K=3: pair_t == {used=2, spilled=0}; the SAME never-used "
          "vreg d20 lands in REGISTER 0 (d20=r0 d21=r0 d22=r0 d23=r1) -- the "
          "two faces DISAGREE on the degenerate input (compact: no location;"
          " greedy: register 0)",
          ga.first == 2 && ga.second == 0 &&
              assignment_matches(grec, hand_degen_greedy) &&
              grec.per[20].is_reg && grec.per[20].loc == 0);
    check("the two IDENTICAL ranges d22/d23 never share a location in either "
          "face (r0 vs r1 in both runs)",
          drec.per[22].is_reg && drec.per[22].loc == 0 &&
              drec.per[23].loc == 1 && grec.per[22].is_reg &&
              grec.per[22].loc == 0 && grec.per[23].loc == 1);
  }
  // 10. oracle: color.hpp's non-compact linear scan
  std::printf("\n== 10. oracle cross-check: color.hpp "
              "assign_locations_linear_scan ==\n");
  {
    recorder_t orec;
    const pair_t<uintlen_t, uintlen_t> oans =
        assign_locations_linear_scan(hand_ranges, 5, orec);
    check("oracle K=5: pair_t == {used=4, spilled=0} and the assignment "
          "matches the compact face's table exactly (no spills -> identical)",
          oans.first == 4 && oans.second == 0 &&
              assignment_matches(orec, hand_ls_k5));
  }
  {
    recorder_t orec2;
    const pair_t<uintlen_t, uintlen_t> oans2 =
        assign_locations_linear_scan(hand_ranges, 2, orec2);
    check("oracle K=2: pair_t == {used=2, spilled=2}; same split and same "
          "spilled locations {v2=0, v5=1, v7=1} (naive color-K == the "
          "compacted packing here); the oracle reports spills INLINE (v2 at "
          "ordinal 2) while the compact face defers them (ordinal 6)",
          oans2.first == 2 && oans2.second == 2 && !orec2.per[2].is_reg &&
              orec2.per[2].loc == 0 && !orec2.per[5].is_reg &&
              orec2.per[5].loc == 1 && !orec2.per[7].is_reg &&
              orec2.per[7].loc == 1 && orec2.per[2].ordinal == 2 &&
              rec2.per[2].ordinal == 6);
  }
  std::printf("\nRESULT: %llu/%llu checks passed, %llu failed\n",
              (ull)(g_checks - g_failed), (ull)g_checks, (ull)g_failed);
  return int(g_failed);
}

} // namespace registers_demo

using registers_demo::run_registers;

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : int
// run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) with _ being / -- the
// cmake wrapper ( the generated tus/<slug>.cpp ) calls this face over
// this program 's own run entry ( the historical spelling stays ) .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int run_test_graph_users_usage_registers(int argc, char **argv) {
  (void)argc;
  (void)argv;
  return run_registers();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_GRAPH_USERS_USAGE_REGISTERS_FILE_
