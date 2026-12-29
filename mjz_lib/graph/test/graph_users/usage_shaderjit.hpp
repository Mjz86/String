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
// usage_shaderjit.hpp -- task "shaderjit": a tiny shader JIT allocates
// physical registers for virtual register intervals, over the graph lib's
// COMPACT-LINEAR-SCAN register allocator family in graph/color.hpp:
//   * assign_locations_linear_scan_compact  (THE answer path -- the compact
//     two-pass location assigner: registers first, then compacted spill
//     slots)
//   * assign_locations_linear_scan           (the plain twin, as an inline-
//     order differential oracle)
//   * color_timeline                          (the underlying sweep, called
//     directly to pin the color table)
//   * build_interference_undirected_graph     (the overlap-pair face used
//     for the all-pairs conflict check)
// first-time user; EVERY expected answer below was hand-derived on paper
// BEFORE any kernel ran. run_shaderjit() returns the FAILED-check count
// (0 = all verified).
//
// scenario: a fragment shader JITs in 16 instructions. 7 virtual registers
// (v0..v6) are live on half-open instruction ranges [begin, begin+span);
// the physical file has 3 registers (r0..r2) plus an unbounded stack of
// spill slots. The allocator answers, per virtual interval, a location:
// a register id (flag true) or a compacted spill slot id (flag false).
//
// ---------------------- hand derivation (paper) ------------------------
// THE INTERVAL SET (virtual / [begin,end) / span):
//   v0 [0,6)   v1 [3,8)   v2 [1,9)   v3 [9,12)  v4 [10,14)  v5 [12,16)
//   v6 [0,10)
// required scenario features, on the set:
//   * CONFLICT PAIR (overlaps, so it must NOT share a register): v0/v1
//     (overlap [3,6)); also v0/v2, v0/v6, v1/v2, v1/v6, v2/v6, v3/v4,
//     v3/v6, v4/v5 -- 9 conflict pairs total (hand-listed in the rows).
//   * PAIRS THAT MUST NOT OVERLAP (touching, half-open): v2/v3 (v2 ends
//     where v3 begins, at 9), v3/v5 (at 12), v6/v4 (at 10) -- these MAY
//     share a register.
//   * NESTED INTERVAL: v2 [1,9) inside v6 [0,10); also v0 [0,6) inside v6.
//   * TWO INTERVALS THAT FIT AFTER SPILLING ONE: at the spill point
//     t in [3,6) FOUR intervals are live (v0, v1, v2, v6) over a 3-register
//     file; the latest-beginning one (v1) gets the sweep's 4th color, so it
//     is the one that spills. After spilling v1, the two other intervals
//     that overlapped the spilled zone -- v2 and v6 -- fit into r2 and r1
//     (the spine v0 keeps r0): the remaining 6 intervals have max overlap
//     exactly 3 == the register budget.
// max overlap (plain point count, hand): 4 at t in [3,6) (v0,v1,v2,v6);
//   [6,8) holds 3 (v1,v2,v6); [8,9) 2; [9,10) 2 (v3,v6); [10,12) 2 (v3,v4);
//   [12,14) 2 (v4,v5); [14,16) 1. The sweep needs 4 colors; the budget is
//   3 -> exactly ONE spill color.
// THE SWEEP (from the color.hpp source, unpacked face): 2 events per
// non-empty timeline, begin key {begin*2+1, (i<<1)|1}, end key {end*2,
// (i<<1)}; at equal bounds END sorts before BEGIN (half-open touching
// never conflicts); at equal keys the lower array index first; the free
// list is a LIFO stack; a new color is minted only when the stack is
// empty. Sorted events for my 7 intervals:
//   b v0@0(1,1)  b v6@0(1,13)  b v2@1(3,5)  b v1@3(7,3)  e v0@6(12,0)
//   e v1@8(16,2)  e v2@9(18,4)  b v3@9(19,7)  e v6@10(20,12)  b v4@10(21,9)
//   e v3@12(24,6)  b v5@12(25,11)  e v4@14(28,8)  e v5@16(32,10)
//   (v2's END fires before v3's BEGIN at 9, v6's END before v4's BEGIN at
//   10, v3's END before v5's BEGIN at 12 -- touching never conflicts)
// free-list trace: bv0 new 0 | bv6 new 1 | bv2 new 2 | bv1 new 3 (count 4)
//   | ev0 push 0 | ev1 push 3 | ev2 push 2 -> [0,3,2] | bv3 pops 2 |
//   ev6 push 1 -> [0,3,1] | bv4 pops 1 | ev3 push 2 | bv5 pops 2 |
//   ev4 push 1 | ev5 push 2
// => colors v0=0 v1=3 v2=2 v3=2 v4=1 v5=2 v6=1, color_count = 4.
// => every color class is pairwise non-overlapping:
//    color 0 = {v0}; color 1 = {v6,v4} (v6 ends where v4 begins, at 10);
//    color 2 = {v2,v3,v5} (v2 touches v3 at 9, v3 touches v5 at 12);
//    color 3 = {v1}.
// THE COMPACT ASSIGNER AT BUDGET K=3: used_registers = min(4,3) = 3;
//   spilled_count = 4-3 = 1. Register wave fires in INPUT (index) order
//   over colors < 3: v0->r0, v2->r2, v3->r2, v4->r1, v5->r2, v6->r1; the
//   spill wave is DEFERRED to the end: v1 rides a second color_timeline
//   pass over {[3,8)} -> slot 0 (one spilled range, one compacted slot).
//   full callback order: v0 v2 v3 v4 v5 v6 | v1 -- v1 fires LAST even
//   though it is 2nd in index order (the documented two-wave friction).
//   every callback carries the totals (reg_count=3, spill_count=1).
// THE PLAIN TWIN AT K=3 (differential): same colors, so same registers,
//   but the spill callback fires INLINE in timeline order (v0,v1,v2,...)
//   and the spill location is colors[i]-K = 0: v1 -> slot 0 at wave
//   position 2, not last. Locations all agree; only the wave shape differs.
// THE INTERFERENCE CSR (build_interference_undirected_graph over the lib's
//   own basic_index_range_t::overlaps): 9 undirected conflict pairs ->
//   18 directed slots, rows ascending:
//   v0:{1,2,6} v1:{0,2,6} v2:{0,1,6} v3:{4,6} v4:{3,5} v5:{4} v6:{0,1,2,3}
// THE CONFLICT LAW: no two overlapping intervals share a register -- over
//   all 9 pairs every conflict sits on DIFFERENT locations (v0/r0 vs
//   v1/S0, v2/r2, v6/r1; v1/S0 vs v2/r2, v6/r1; v2/r2 vs v6/r1; v3/r2 vs
//   v4/r1, v6/r1; v4/r1 vs v5/r2). The register budget is never exceeded
//   (max register id used = 2 == K-1).
// ----------------------------------------------------------------------

#ifndef MJZ_GRAPH_USERS_USAGE_SHADERJIT_FILE_
#define MJZ_GRAPH_USERS_USAGE_SHADERJIT_FILE_

#include "../../color.hpp" // color_timeline + assign_locations_linear_scan(+_compact) + build_interference_undirected_graph

using namespace mjz;           // the scalars
using namespace mjz::graph_ns; // the graph family
// NOTE (first-timer finding): the QUICKSTART preamble's third line,
// `using namespace mjz::graph_ns::opt_ns;`, does NOT compile here: opt_ns
// only comes into existence once an opt/*.hpp header is included, and
// color.hpp (graph family only) never reaches it -- "error: 'opt_ns' is
// not a namespace-name". This task needs nothing from the opt family, so
// the third line is dropped rather than pulling in an unneeded header.

namespace shaderjit_demo {

using ull = unsigned long long;
using br = basic_index_range_t<>;

// --------------------- the scenario data (hand) -------------------------
inline constexpr uintlen_t N_VREG = 7;
inline constexpr uintlen_t N_INSTR = 16;
inline constexpr uintlen_t REG_BUDGET = 3;

// {source, begin, span} in input order -- the assigner's live-range shape:
struct vreg_t {
  uintlen_t source, begin, span;
};
inline constexpr std::array<vreg_t, N_VREG> vregs{{
    {0, 0, 6},  // v0 [0,6)   the spine
    {1, 3, 5},  // v1 [3,8)   the spilled one
    {2, 1, 8},  // v2 [1,9)   nested in v6
    {3, 9, 3},  // v3 [9,12)  touches v2 at 9 and v5 at 12
    {4, 10, 4}, // v4 [10,14) touches v6 at 10
    {5, 12, 4}, // v5 [12,16)
    {6, 0, 10}, // v6 [0,10)  the long background interval
}};

// --------------------- the hand answers (paper) -------------------------
inline constexpr std::array<uintlen_t, N_VREG> hand_colors{
    {0, 3, 2, 2, 1, 2, 1}};
inline constexpr uintlen_t hand_color_count = 4;
inline constexpr std::array<bool, N_VREG> hand_is_reg{
    {true, false, true, true, true, true, true}};
inline constexpr std::array<uintlen_t, N_VREG> hand_loc{{0, 0, 2, 2, 1, 2, 1}};
inline constexpr uintlen_t hand_used_regs = 3;
inline constexpr uintlen_t hand_spilled = 1;
// the compact assigner's callback wave (registers in index order, spill
// deferred last); the plain twin's wave is simply the index order:
inline constexpr std::array<uintlen_t, N_VREG> hand_wave_compact{
    {0, 2, 3, 4, 5, 6, 1}};
// the interference rows (ascending, hand-drawn):
inline constexpr std::array<std::array<uintlen_t, 4>, N_VREG> hand_rows{
    {{{1, 2, 6}},
     {{0, 2, 6}},
     {{0, 1, 6}},
     {{4, 6}},
     {{3, 5}},
     {{4}},
     {{0, 1, 2, 3}}}};
inline constexpr std::array<uintlen_t, N_VREG> hand_row_len{
    {3, 3, 3, 2, 2, 1, 4}};
inline constexpr uintlen_t hand_undirected_edges = 9;
inline constexpr uintlen_t hand_csr_slots = 18;

// --------------------- hand-data self pins (compile time) ---------------
constexpr bool c_ov(uintlen_t a0, uintlen_t a1, uintlen_t b0,
                    uintlen_t b1) noexcept {
  return a0 < b1 && b0 < a1; // half-open overlap
}
static_assert(c_ov(0, 6, 3, 8), "hand: v0/v1 conflict");
static_assert(!c_ov(1, 9, 9, 12), "hand: v2/v3 touch -> must not overlap");
static_assert(!c_ov(9, 12, 12, 16), "hand: v3/v5 touch");
static_assert(!c_ov(0, 10, 10, 14), "hand: v6/v4 touch");
static_assert(1 >= 0 && 9 <= 10, "hand: v2 nested in v6");
static_assert(0 >= 0 && 6 <= 10, "hand: v0 nested in v6");
static_assert(!c_ov(1, 9, 9, 12) && !c_ov(9, 12, 12, 16) && !c_ov(1, 9, 12, 16),
              "hand: color class {v2,v3,v5} is pairwise non-overlapping");
static_assert(!c_ov(0, 10, 10, 14), "hand: color class {v6,v4} disjoint");

// --------------------- the check bookkeeping ---------------------------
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

// my plain half-open overlap, over the scenario table:
constexpr bool my_overlap(uintlen_t a, uintlen_t b) noexcept {
  const vreg_t &ra = vregs[a];
  const vreg_t &rb = vregs[b];
  return c_ov(ra.begin, ra.begin + ra.span, rb.begin, rb.begin + rb.span);
}

// --------------------- the fact code ------------------------------------
inline void run_facts() {
  std::printf("=== shaderjit: 7 virtual intervals over 3 registers "
              "(color.hpp: compact linear scan) ===\n");

  // 0. the hand interval table itself
  std::printf("\nthe intervals (half-open [begin, begin+span)):\n");
  for (const vreg_t &r : vregs) {
    std::printf("  v%llu [%2llu,%2llu)  span %llu\n", (ull)r.source,
                (ull)r.begin, (ull)(r.begin + r.span), (ull)r.span);
  }

  // 1. the interval semantics
  {
    std::printf("\n== 1. the interval semantics (lib overlaps vs my paper "
                "test) ==\n");
    bool ok = true;
    uintlen_t pairs = 0;
    for (uintlen_t a = 0; a < N_VREG; ++a) {
      for (uintlen_t b = 0; b < N_VREG; ++b) {
        const bool lib = br{.i = vregs[a].begin, .n = vregs[a].span}.overlaps(
            br{.i = vregs[b].begin, .n = vregs[b].span});
        ok = ok && (lib == my_overlap(a, b));
        pairs += uintlen_t(a < b && lib);
      }
    }
    check("lib overlaps() == my half-open test on all 42 ordered pairs "
          "(touching never conflicts; v2/v3, v3/v5, v6/v4 are NOT conflicts)",
          ok);
    check("the overlap set has exactly 9 unordered pairs (the hand-listed "
          "conflicts)",
          pairs == hand_undirected_edges);
    check("hand: max simultaneous live == 4 (t in [3,6): v0 v1 v2 v6) -- "
          "one over budget",
          []() {
            uintlen_t best = 0;
            for (uintlen_t t = 0; t < N_INSTR; ++t) {
              uintlen_t live = 0;
              for (const vreg_t &r : vregs) {
                live += uintlen_t(r.begin <= t && t < r.begin + r.span);
              }
              best = (live > best) ? live : best;
            }
            return best == 4;
          }());
    check("hand: v2 is nested inside v6 (lib has_inside) and they still "
          "conflict",
          br{.i = 0, .n = 10}.has_inside(br{.i = 1, .n = 8}) &&
              my_overlap(2, 6));
  }

  // 2. color_timeline directly (both template faces)
  {
    std::printf("\n== 2. color_timeline (the sweep) on the 7 intervals ==\n");
    std::array<br, N_VREG> tls{};
    for (uintlen_t i = 0; i < N_VREG; ++i) {
      tls[i] = br{.i = vregs[i].begin, .n = vregs[i].span};
    }
    const auto plain = color_timeline<>(tls);
    const auto packed = color_timeline<version_t{}, true>(tls);
    std::printf("  colors:");
    for (uintlen_t i = 0; i < N_VREG; ++i) {
      std::printf(" v%llu=%llu", (ull)i, (ull)plain.first[i]);
    }
    std::printf("   (color_count=%llu)\n", (ull)plain.second);
    {
      bool ok =
          plain.second == hand_color_count && plain.first.size() == N_VREG;
      for (uintlen_t i = 0; i < N_VREG; ++i) {
        ok = ok && plain.first[i] == hand_colors[i];
      }
      check("the sweep answers the hand free-list trace "
            "{v0=0, v1=3, v2=2, v3=2, v4=1, v5=2, v6=1}, count 4",
            ok);
    }
    {
      bool ok = packed.second == plain.second &&
                packed.first.size() == plain.first.size();
      for (uintlen_t i = 0; i < N_VREG; ++i) {
        ok = ok && packed.first[i] == plain.first[i];
      }
      check("the packed_keys face answers identical colors + count (both "
            "spellings of the same sweep; my bounds are far under 2^31)",
            ok);
    }
  }

  // 3. the compact assigner -- THE answer path
  {
    std::printf("\n== 3. assign_locations_linear_scan_compact (K=%llu) ==\n",
                (ull)REG_BUDGET);
    std::array<uintlen_t, N_VREG> wave{}; // sources in callback order
    std::array<bool, N_VREG> is_reg{};
    std::array<uintlen_t, N_VREG> loc{};
    std::array<uintlen_t, N_VREG> seen{};
    std::array<uintlen_t, N_VREG> totals_a{};
    std::array<uintlen_t, N_VREG> totals_b{};
    uintlen_t calls = 0;
    const auto cb = [&](uintlen_t tregs, uintlen_t tspill, uintlen_t src,
                        bool reg, uintlen_t at) noexcept {
      if (src < N_VREG && calls < N_VREG) {
        wave[calls] = src;
        is_reg[src] = reg;
        loc[src] = at;
        totals_a[calls] = tregs;
        totals_b[calls] = tspill;
      }
      if (src < N_VREG) {
        ++seen[src];
      }
      ++calls;
    };
    const pair_t<uintlen_t, uintlen_t> got =
        assign_locations_linear_scan_compact<>(vregs, REG_BUDGET, cb);
    std::printf("  returned {regs=%llu, spilled=%llu} after %llu callbacks\n",
                (ull)got.first, (ull)got.second, (ull)calls);
    {
      bool ok = calls == N_VREG;
      for (uintlen_t i = 0; i < N_VREG; ++i) {
        ok = ok && seen[i] == 1;
      }
      check("exactly 7 callbacks fire, and every interval exactly once", ok);
    }
    {
      bool ok = true;
      for (uintlen_t i = 0; i < N_VREG; ++i) {
        ok = ok && wave[i] == hand_wave_compact[i];
      }
      check("callback wave == hand: v0 v2 v3 v4 v5 v6 THEN the spill v1 "
            "(registers in index order, spill deferred out of timeline "
            "order)",
            ok);
    }
    {
      bool ok = true;
      for (uintlen_t i = 0; i < N_VREG; ++i) {
        ok = ok && is_reg[i] == hand_is_reg[i] && loc[i] == hand_loc[i];
      }
      check("the assignment == hand interval-for-interval: v0->r0, "
            "v1->SLOT0(spill), v2->r2, v3->r2, v4->r1, v5->r2, v6->r1",
            ok);
    }
    {
      bool ok = true;
      for (uintlen_t i = 0; i < N_VREG; ++i) {
        ok = ok && totals_a[i] == hand_used_regs && totals_b[i] == hand_spilled;
      }
      check("every callback carries the totals (regs=3, spilled=1)", ok);
    }
    check("returned pair == {3, 1}: all 3 registers used, exactly 1 spill "
          "color (sweep count 4 - budget 3)",
          got.first == hand_used_regs && got.second == hand_spilled);
    check("the register budget is never exceeded (max register id == 2 == "
          "K-1; nothing beyond the physical file)",
          [&] {
            for (uintlen_t i = 0; i < N_VREG; ++i) {
              if (hand_is_reg[i] && hand_loc[i] >= REG_BUDGET) {
                return false;
              }
            }
            return true;
          }());
  }

  // 4. the interference CSR + the all-pairs conflict law
  {
    std::printf("\n== 4. build_interference_undirected_graph + the conflict "
                "law ==\n");
    const traversal_result_t<> inter = build_interference_undirected_graph(
        N_VREG, [](uintlen_t a_, uintlen_t b_) noexcept {
          return br{.i = vregs[a_].begin, .n = vregs[a_].span}.overlaps(
              br{.i = vregs[b_].begin, .n = vregs[b_].span});
        });
    check("the interference CSR is a graph over 7 nodes",
          inter.is_graph() && inter.node_count() == N_VREG);
    check("edge_count == 18 directed slots == 2 x the 9 hand conflict pairs",
          inter.edge_count() == hand_csr_slots);
    {
      bool ok = true;
      uintlen_t slots = 0;
      for (uintlen_t u = 0; u < N_VREG; ++u) {
        std::printf("  v%llu: {", (ull)u);
        uintlen_t j = 0;
        for (uintlen_t v : inter.get_row_of(u)) {
          std::printf("%sv%llu", j ? " " : "", (ull)v);
          ok = ok && j < hand_row_len[u] && v == hand_rows[u][j];
          ++j;
          ++slots;
        }
        std::printf("}\n");
        ok = ok && j == hand_row_len[u];
      }
      check("every interference row == the hand-drawn adjacency "
            "(ascending, exact)",
            ok && slots == hand_csr_slots);
    }
    {
      // the law itself: over ALL overlapping pairs, no shared location.
      bool ok = true;
      uintlen_t checked_pairs = 0;
      for (uintlen_t u = 0; u < N_VREG; ++u) {
        for (uintlen_t v : inter.get_row_of(u)) {
          ++checked_pairs;
          if (hand_is_reg[u] && hand_is_reg[v] && hand_loc[u] == hand_loc[v]) {
            ok = false; // two overlapping intervals in the SAME register
          }
          if (!hand_is_reg[u] && !hand_is_reg[v] &&
              hand_loc[u] == hand_loc[v]) {
            ok = false; // two overlapping spills in the SAME stack slot
          }
        }
      }
      check("all 18 directed conflict slots (9 pairs) checked: NO "
            "overlapping pair shares a register or a spill slot",
            ok && checked_pairs == hand_csr_slots);
    }
    {
      // my 21-pair loop must reproduce the CSR's edges exactly
      bool ok = true;
      for (uintlen_t a = 0; a < N_VREG; ++a) {
        for (uintlen_t b = a + 1; b < N_VREG; ++b) {
          const bool mine = my_overlap(a, b);
          bool theirs = false;
          for (uintlen_t v : inter.get_row_of(a)) {
            theirs = theirs || (v == b);
          }
          ok = ok && (mine == theirs);
        }
      }
      check("my plain 21-pair overlap loop == the lib's CSR edges (no "
            "missing, no extra)",
            ok);
    }
  }

  // 5. the reuse discipline (what the touching pairs bought us)
  {
    std::printf("\n== 5. the reuse discipline ==\n");
    check("register r2 holds {v2,v3,v5}: pairwise NON-overlapping (v2 "
          "touches v3 at 9, v3 touches v5 at 12) -- reuse is legal",
          !my_overlap(2, 3) && !my_overlap(3, 5) && !my_overlap(2, 5));
    check("...and they really share r2 (loc 2 for all three)",
          hand_loc[2] == 2 && hand_loc[3] == 2 && hand_loc[5] == 2);
    check("register r1 holds {v6,v4}, touching at 10 -- v6 [0,10) + v4 "
          "[10,14) back-to-back in one register",
          !my_overlap(6, 4) && hand_loc[6] == 1 && hand_loc[4] == 1);
    check("every conflict pair sits on different locations (the nested v2 "
          "in v6 gets r2 vs r1; the conflict v0/v1 gets REGISTER 0 vs "
          "SPILL SLOT 0 -- same id, different kind: comparing raw ids "
          "without the bool flag is exactly the collision the ALGO.md "
          "warns about, and it bit my first draft of this check)",
          (hand_is_reg[2] != hand_is_reg[6] || hand_loc[2] != hand_loc[6]) &&
              (hand_is_reg[0] != hand_is_reg[1] || hand_loc[0] != hand_loc[1]));
    check("after spilling ONE interval (v1), the remaining 6 fit the "
          "3-register file (max overlap of the rest == 3): v2 and v6 -- the "
          "two that overlapped the spilled zone -- fit into r2/r1",
          []() {
            uintlen_t best = 0;
            for (uintlen_t t = 0; t < N_INSTR; ++t) {
              uintlen_t live = 0;
              for (const vreg_t &r : vregs) {
                if (r.source == 1) {
                  continue; // v1 is spilled
                }
                live += uintlen_t(r.begin <= t && t < r.begin + r.span);
              }
              best = (live > best) ? live : best;
            }
            return best == 3;
          }());
  }

  // 6. the plain twin as a differential oracle
  {
    std::printf("\n== 6. the plain twin (inline spill wave) ==\n");
    std::array<uintlen_t, N_VREG> wave2{};
    std::array<uintlen_t, N_VREG> loc2{};
    std::array<bool, N_VREG> reg2{};
    uintlen_t calls = 0;
    const pair_t<uintlen_t, uintlen_t> got =
        assign_locations_linear_scan<>(vregs, REG_BUDGET,
                                       [&](uintlen_t, uintlen_t, uintlen_t src,
                                           bool r, uintlen_t at) noexcept {
                                         if (src < N_VREG && calls < N_VREG) {
                                           wave2[calls] = src;
                                           loc2[src] = at;
                                           reg2[src] = r;
                                         }
                                         ++calls;
                                       });
    bool ok = calls == N_VREG && got.first == 3 && got.second == 1;
    for (uintlen_t i = 0; i < N_VREG; ++i) {
      ok = ok && wave2[i] == i && reg2[i] == hand_is_reg[i] &&
           loc2[i] == hand_loc[i];
    }
    check("plain twin: wave == index order v0 v1 v2 v3 v4 v5 v6 (the spill "
          "fires INLINE at position 2, not deferred), same locations, "
          "same {3,1}",
          ok);
  }

  std::printf("\nshaderjit: %llu checks, %llu failed.\n", (ull)g_checks,
              (ull)g_failed);
}

// ============================ the TUI face ==============================
// deterministic terminal art: EXACTLY 24 lines of EXACTLY 80 visible
// columns per frame, pure string building (no I/O), 9 frames cycling.
// frame 0 = the starting picture; frames 1..7 walk the compact assigner's
// callback wave one interval at a time; frame 8 = the verified result.

inline constexpr uintlen_t FRAMES = 9;

// helper: one line's builder (visible-width accounting ignores ANSI SGR)
struct line_t {
  std::string s{};
  uintlen_t vis{0};
  void txt(std::string_view t) {
    s.append(t);
    vis += uintlen_t(t.size());
  }
  void ch(char c, uintlen_t n = 1) {
    s.append(n, c);
    vis += n;
  }
  void num(uintlen_t x) { txt(std::to_string(x)); }
  // ANSI SGR codes ride the bytes but NOT the visible-width count:
  void esc(std::string_view e) { s.append(e); }
  void nl(std::string &out) {
    while (vis < 80) {
      s.push_back(' ');
      ++vis;
    }
    s.push_back('\n');
    out.append(s);
  }
};

inline constexpr std::string_view k_reset{"\x1b[0m"};
inline constexpr std::string_view k_gray{"\x1b[90m"};
inline constexpr std::string_view k_red{"\x1b[31m"};
inline constexpr std::string_view k_green{"\x1b[32m"};
inline constexpr std::string_view k_yellow{"\x1b[33m"};
inline constexpr std::string_view k_blue{"\x1b[34m"};
inline constexpr std::string_view k_bright{"\x1b[97m"};
inline constexpr std::string_view k_pass{"\x1b[92m"};

// which intervals have already landed at frame f (frames 1..7 assign one
// each, in the compact assigner's callback-wave order; frame 8 = final):
inline bool landed(uintlen_t f, uintlen_t src) {
  if (f == 0) {
    return false;
  }
  if (f >= 8) {
    return true;
  }
  for (uintlen_t k = 0; k < f; ++k) {
    if (hand_wave_compact[k] == src) {
      return true;
    }
  }
  return false;
}

// one register/spill lane: 16 instruction columns; a landed interval that
// lives on this lane draws its own digit at its [begin,end) columns.
inline void lane_line(line_t &L, uintlen_t f, std::string_view name,
                      std::string_view col, uintlen_t lane_loc,
                      bool spill_lane) {
  L.txt(" ");
  L.txt(name);
  L.txt(" |");
  for (uintlen_t t = 0; t < N_INSTR; ++t) {
    bool drawn = false;
    for (uintlen_t i = 0; i < N_VREG; ++i) {
      if (!landed(f, i) || hand_is_reg[i] == spill_lane ||
          hand_loc[i] != lane_loc) {
        continue;
      }
      const vreg_t &r = vregs[i];
      if (r.begin <= t && t < r.begin + r.span) {
        L.esc(col);
        L.ch(char('0' + int(i)));
        drawn = true;
        break;
      }
    }
    if (!drawn) {
      L.esc(k_gray);
      L.ch('.');
    }
  }
  L.esc(k_reset);
  L.txt("|");
}

inline void interval_line(line_t &L, uintlen_t f, uintlen_t i) {
  const vreg_t &r = vregs[i];
  L.txt(" v");
  L.num(i);
  L.txt(" [");
  L.num(r.begin);
  L.txt(",");
  L.num(r.begin + r.span);
  L.txt(") ");
  if (!landed(f, i)) {
    L.esc(k_gray);
    L.txt(".. pending");
    L.esc(k_reset);
  } else if (hand_is_reg[i]) {
    L.esc(k_green);
    L.txt("-> r");
    L.num(hand_loc[i]);
    L.esc(k_reset);
  } else {
    L.esc(k_blue);
    L.txt("-> SLOT ");
    L.num(hand_loc[i]);
    L.txt(" (spilled)");
    L.esc(k_reset);
  }
  if (i == 0) {
    L.txt("  the spine");
  } else if (i == 1) {
    L.txt("  4th color at the [3,6) crunch");
  } else if (i == 2) {
    L.txt("  nested in v6");
  } else if (i == 3) {
    L.txt("  touches v2 at 9: r2 reused");
  } else if (i == 4) {
    L.txt("  touches v6 at 10: r1 reused");
  } else if (i == 5) {
    L.txt("  touches v3 at 12: r2 reused");
  } else if (i == 6) {
    L.txt("  the long background interval");
  }
}

inline void render_frame(uintlen_t frame, std::string &out) {
  const uintlen_t f = frame % FRAMES;
  // L1: title
  {
    line_t L;
    L.esc(k_bright);
    L.txt(" shaderjit: tiny shader JIT regalloc -- color.hpp compact "
          "linear scan");
    L.esc(k_reset);
    L.nl(out);
  }
  // L2: the step line
  {
    line_t L;
    L.esc(k_yellow);
    L.txt(" frame ");
    L.num(f);
    L.txt("/");
    L.num(FRAMES - 1);
    L.txt(": ");
    switch (f) {
    case 0:
      L.txt("7 virtual intervals, 3 physical registers: nothing assigned");
      break;
    case 1:
      L.txt("assign v0 [0,6) -> r0 (the spine)");
      break;
    case 2:
      L.txt("assign v2 [1,9) -> r2 (nested in v6)");
      break;
    case 3:
      L.txt("assign v3 [9,12) -> r2 (touches v2 at 9: same register)");
      break;
    case 4:
      L.txt("assign v4 [10,14) -> r1 (conflicts v3 and v5)");
      break;
    case 5:
      L.txt("assign v5 [12,16) -> r2 (touches v3 at 12: r2 reused)");
      break;
    case 6:
      L.txt("assign v6 [0,10) -> r1 (v4 touches it at 10)");
      break;
    case 7:
      L.txt("spill wave: v1 [3,8) -> stack slot 0 (4th color > budget)");
      break;
    default:
      L.txt("conflicts re-checked; budget held -- verified");
      break;
    }
    L.esc(k_reset);
    L.nl(out);
  }
  // L3: separator
  {
    line_t L;
    L.ch('-', 80);
    L.nl(out);
  }
  // L4: the instruction axis
  {
    line_t L;
    L.txt(" instr  ");
    for (uintlen_t t = 0; t < N_INSTR; ++t) {
      L.ch(char('0' + int(t % 10)));
    }
    L.txt("  (16 slots, half-open [begin,end))");
    L.nl(out);
  }
  // L5-L8: the lanes
  {
    line_t L;
    lane_line(L, f, "r0", k_red, 0, false);
    if (f >= 1) {
      L.txt(" v0 the spine");
    }
    L.nl(out);
  }
  {
    line_t L;
    lane_line(L, f, "r1", k_green, 1, false);
    if (f >= 8) {
      L.txt(" v6+v4 back-to-back (touch at 10)");
    }
    L.nl(out);
  }
  {
    line_t L;
    lane_line(L, f, "r2", k_yellow, 2, false);
    if (f >= 8) {
      L.txt(" v2|v3|v5 (touches at 9 and 12)");
    }
    L.nl(out);
  }
  {
    line_t L;
    lane_line(L, f, "S0", k_blue, 0, true);
    L.txt(" the stack (compacted spill slots)");
    L.nl(out);
  }
  // L9: separator
  {
    line_t L;
    L.ch('-', 80);
    L.nl(out);
  }
  // L10-L16: the per-interval ledger
  for (uintlen_t i = 0; i < N_VREG; ++i) {
    line_t L;
    interval_line(L, f, i);
    L.nl(out);
  }
  // L17: separator
  {
    line_t L;
    L.ch('-', 80);
    L.nl(out);
  }
  // L18: the callback wave
  {
    line_t L;
    L.txt(" wave: v0 v2 v3 v4 v5 v6 | spill: v1");
    L.txt(f >= 8 ? "  (spills deferred past every register)"
                 : "  (registers first, spill deferred)");
    L.nl(out);
  }
  // L19: the budget line
  {
    line_t L;
    L.txt(" budget: 3 physical registers; the sweep needs 4 colors -> 1 "
          "spill color");
    L.nl(out);
  }
  // L20: conflict tally
  {
    line_t L;
    if (f >= 8) {
      L.esc(k_green);
      L.txt(" conflicts: all 9 pairs checked, 0 shared-register "
            "violations");
      L.esc(k_reset);
    } else {
      L.esc(k_gray);
      L.txt(" conflicts: re-checked at the end of the walk");
      L.esc(k_reset);
    }
    L.nl(out);
  }
  // L21: reuse summary
  {
    line_t L;
    L.txt(" reuse: r1 = v6+v4 | r2 = v2+v3+v5 (touches at 9, 10 and 12)");
    L.nl(out);
  }
  // L22: legend
  {
    line_t L;
    L.esc(k_gray);
    L.txt(" legend: a lane digit = that interval live on that lane; '.' = "
          "free");
    L.esc(k_reset);
    L.nl(out);
  }
  // L23: the kernel's answer line
  {
    line_t L;
    if (f >= 8) {
      L.txt(" returned {regs=3, spilled=1}; color_timeline count = 4; "
            "v1 -> slot 0");
    } else {
      L.esc(k_gray);
      L.txt(" the assigner's answer lands with the walk...");
      L.esc(k_reset);
    }
    L.nl(out);
  }
  // L24: the badge
  {
    line_t L;
    if (f >= 8) {
      L.esc(k_pass);
      L.txt(" [PASS] shaderjit: every hand-derived fact verified "
            "(run_shaderjit() == 0)");
      L.esc(k_reset);
    } else {
      L.esc(k_gray);
      uintlen_t done = 0;
      for (uintlen_t i = 0; i < N_VREG; ++i) {
        done += uintlen_t(landed(f, i));
      }
      L.txt(" step ");
      L.num(f);
      L.txt(" of the walk: ");
      L.num(done);
      L.txt(" of 7 intervals landed");
      L.esc(k_reset);
    }
    L.nl(out);
  }
}

} // namespace shaderjit_demo

// the TUI face (global scope): appends frame `frame` of the animation --
// 24 lines of exactly 80 visible columns each -- to `out`.
inline void tui_shaderjit_frame(uintlen_t frame, std::string &out) {
  shaderjit_demo::render_frame(frame, out);
}

// the run (global scope): returns the FAILED-check count (0 = all good).
inline int run_shaderjit() noexcept {
  shaderjit_demo::run_facts();
  return int(shaderjit_demo::g_failed);
}

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : int
// run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) with _ being / -- the
// cmake wrapper ( the generated tus/<slug>.cpp ) calls this face over
// this program 's own run entry ( the historical spelling stays ) .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int run_test_graph_users_usage_shaderjit(int argc, char **argv) {
  (void)argc;
  (void)argv;
  return run_shaderjit();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_GRAPH_USERS_USAGE_SHADERJIT_FILE_
