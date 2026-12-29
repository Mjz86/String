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
// usage_dishes.hpp -- "dishes": a ground-station operator scheduling
// satellite downlink passes over the graph lib's TIMELINE-COLORING family
// (graph/color.hpp `color_timeline` -- BOTH template faces, packed and
// unpacked -- + graph/color.hpp `assign_locations_linear_scan_compact`).
// first-time user; every expected answer below was hand-derived on paper
// BEFORE the library ran. `color_graph_greedy` appears ONLY as an oracle
// cross-check (the older undirected face); the answer path is the timeline
// family.
//
// scenario: the station has K dishes. each pass is a timeline interval
// [start, start+duration), encoded as basic_index_range_t{.i=start,
// .n=duration} -- {start, LENGTH}, NOT {start, end}. overlapping passes
// must use different dishes; passes beyond the K dishes spill to recording
// slots. a zero-length pass is never assigned a dish (nor a slot).
//
// ---------------------- hand derivation (paper) ------------------------
// THE MAIN SCHEDULE (pass / start / dur / interval):
//   P0 [0,10)  P1 [5,15)  P2 [8,12)  P3 [15,25)  P4 [16,36)
//   P5 [30,35) P6 [40,40)=EMPTY  P7 [20,30)  P8 [10,20)
// the sweep (from the header: 2 endpoint events per non-empty timeline,
// sorted; at equal bounds END fires before BEGIN; at equal bounds of the
// same kind the lower array index fires first; the free list is a LIFO
// stack):
//   bP0@0 bP1@5 bP2@8 | eP0@10 bP8@10 | eP2@12 | eP1@15 bP3@15 | bP4@16 |
//   eP8@20 bP7@20 | eP3@25 | eP7@30 bP5@30 | eP5@35 | eP4@36   (P6: none)
// free-list trace: bP0 new r0 | bP1 new r1 | bP2 new r2 | eP0 frees 0 |
//   bP8 pops 0 | eP2 frees 2 | eP1 frees 1 | bP3 pops 1 | bP4 pops 2 |
//   eP8 frees 0 | bP7 pops 0 | eP3 frees 1 | eP7 frees 0 | bP5 pops 0 |
//   eP5 frees 0 | eP4 frees 2   ( at bound 30 the END of P7 fires before
//   the BEGIN of P5 , so the free list is [1,0] and P5 pops 0 )
// => colors P0=0 P1=1 P2=2 P3=1 P4=2 P5=0 P6=none(uintlen_t(-1)) P7=0
//   P8=0, color_count=3. max overlap (hand): [8,10) holds P0P1P2, [10,12)
//   holds P1P2P8 => 3 = the count (interval graphs are perfect).
// touching pairs (P0|P8 at 10, P1|P3 at 15, P7|P8 at 20, P5|P7 at 30) MAY
// share a dish -- half-open intervals.
// interference pairs (11, hand-listed): P0P1 P0P2 P1P2 P1P8 P2P8 P3P4
//   P3P7 P3P8 P4P5 P4P7 P4P8.
// greedy-by-iota over MY interference rows (ORACLE ONLY): P0=0 P1=1 P2=2
//   P3=0 P4=1 P5=0 P6=0 P7=2 P8=3 => count 4 -- it OVERSHOOTS the optimal
//   3 (why the timeline face is the answer path, not the old face).
// the compact allocator over the main schedule:
//   K=2: used=2, surplus(spilled)=1. register wave fires in INPUT order:
//        P0 P1 P3 P5 P7 P8 with dishes 0 1 1 0 0 0. spill wave (input
//        order) P2 P4 P6; second sweep over {[8,12), [16,36), [40,40)}:
//        bP2 new s0, eP2 frees 0, bP4 pops 0 => slots 0 0 none => slot
//        count 1 (P2,P4 disjoint -> slot reused; the empty pass gets none
//        although slot 0 exists). full callback order: 0,1,3,5,7,8 then
//        2,4,6 -- P8 fires BEFORE P2 even though P2 rises earlier (the
//        two-wave, out-of-timeline-order friction). pair.second==1 equals
//        the compacted slot count 1, but 3 passes actually spilled: the
//        reported number is the surplus color count, not the pass count.
//   K=1: used=1, surplus=2. registers (dish 0): P0 P5 P7 P8. spilled P1
//        P2 P3 P4 P6; second sweep over {[5,15), [8,12), [15,25),
//        [16,36), [40,40)}: bP1 s0, bP2 s1, eP2 frees 1, eP1 frees 0,
//        bP3 pops 0, bP4 pops 1 => slots P1=0 P2=1 P3=0 P4=1 P6=none.
//   K=0: used=0, surplus=3; every pass spills; the spill sweep is the
//        same as pass 1 => slots == first-pass colors, P6 none.
//   K=3 / K=50: used=3, surplus=0; all 8 non-empty passes in registers;
//        the EMPTY pass P6 still rides the spill wave with location none.
// the dish schedules at K=2 (operator view): dish0 = P0+P8+P7+P5 = [0,35)
//   gapless back-to-back (ends touch begins at 10, 20, 30); dish1 =
//   P1+P3 = [5,25) gapless; recording slot 0 = P2 [8,12) + P4 [16,36), a
//   4-minute gap.
// THE TRIO {P0[0,10), P1[5,15), P2[10,20)}: colors {0,1,0} count 2.
// THE LIFO PROBE {[0,10), [1,9), [2,10), [20,25), [21,26)}: b0->r0, b1->r1,
//   b2->r2, e1@9 frees 1, e0@10 frees 0, e2@10 frees 2 (same-bound ends in
//   index order) => free list [1,0,2]; b3@20 pops 2 (LIFO! a FIFO
//   recycler would hand out 1); b4@21 pops 0 => colors {0,1,2,2,0} cnt 3.
// THE TIE PROBE {[5,15), [5,17), [5,8), [7,11), [7,11)}: same-begin order
//   is array-index order (raw key (i<<1)|1): ids 0,1,2 => dishes 0,1,2;
//   the identical twins both begin @7 => dishes 3,4 (identical intervals
//   NEVER share); => colors {0,1,2,3,4} count 5.
// THE TOUCH PROBE {A[0,5), B[5,10), C[10,15), D[5,15)}: eA@5 < bB@5 < bD@5
//   and eB@10 < bC@10; trace: bA new 0, eA frees 0, bB pops 0, bD new 1,
//   eB frees 0, bC pops 0 => colors {0,0,0,1} count 2 (touching never
//   conflicts).
// THE CASCADE {pass k : [7k, 7k+25)}, k=0..11: each pass overlaps the next
//   3 only => max overlap 4; all begins/ends distinct; b0..b3 open r0..r3,
//   then e0@25 < b4@28 frees-and-reuses r0, e1@32 < b5@35 reuses r1, ...
//   => pass k gets dish k mod 4, count 4.
// BIG COORDINATES (the packed face's ceiling is end < 2^31): {[2^30-5,
//   +10), [2^30, +10), [2^30+5, +10)}: all ends < 2^31; trace b0->r0,
//   b1->r1, e0@2^30+5, b2 pops 0 (the end fires before the begin at the
//   same bound) => colors {0,1,0} count 2, both faces agree. beyond the
//   ceiling only the UNPACKED face is legal ([2^31,+5) => {0}, count 1).
// THE DEGEN SET {d100 [5,5)=EMPTY, d101 [5,6), d102 [2,5), d103 [2,5)}:
//   b102@2 new r0, b103@2 new r1, e102@5, e103@5 (index order), b101@5
//   pops 1 => colors {none,1,0,1} count 2.
//   K=3 => used=2 surplus=0; d101 d102 d103 in registers (dishes 1, 0,
//   1), the empty d100 rides the spill wave with location none.
//   K=1 => used=1 surplus=1; d102=r0; spill sweep over {[5,6), [2,5),
//   [5,0)}: b103@2 s0, e103@5 frees 0, b101@5 pops 0 => d101=d103=s0
//   (touch at 5), d100 none.
// THE SPILL-LIFO PROBE {[0,10), [1,9), [2,10), [20,25), [21,26)} at K=1:
//   pass-1 colors {0,1,2,2,0} => registers = color 0 = passes 0 AND 4;
//   spilled = passes 1,2,3; spill sweep over {[1,9), [2,10), [20,25)}:
//   b1 s0, b2 s1, e1@9 frees 0, e2@10 frees 1, b3@20 pops 1 (LIFO! FIFO
//   would say 0) => slots {0,1,1}, slot count 2 == surplus (3-1).
// ALL-EMPTY / EMPTY-INPUT / SINGLETON: all-empty {3 zero-length passes}
//   => colors {-1,-1,-1} count 0; allocator {0,0} with three
//   (0,0,src,false,none) spill events. empty input => {0,0}, zero
//   callbacks. singleton [7,3): K=1 => {1,0}, one register event;
//   K=0 => {0,1}, one spill event (0,1,src,false,0).
// ----------------------------------------------------------------------

#ifndef MJZ_GRAPH_USERS_USAGE_DISHES_FILE_
#define MJZ_GRAPH_USERS_USAGE_DISHES_FILE_

#include "../../color.hpp" // color_timeline (BOTH faces) -- the answer path
#include "../../color.hpp" // assign_locations_linear_scan_compact -- the
                           // current register-assignment face
// ( color_graph_greedy is used below as an ORACLE ONLY , on an
// interference graph I build myself with plain loops -- it is the older
// undirected face and NOT the answer path . )

namespace dishes_demo {
using namespace mjz;           // the scalars
using namespace mjz::graph_ns; // the graph family
using ull = unsigned long long;
using br = basic_index_range_t<>;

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
inline constexpr uintlen_t N_PASS = 9;
// {pass_id (the allocator's "source"), start, duration} in input order:
inline constexpr std::array<std::array<uintlen_t, 3>, N_PASS> passes{{
    {0, 0, 10},  // P0 [0,10)
    {1, 5, 10},  // P1 [5,15)
    {2, 8, 4},   // P2 [8,12)
    {3, 15, 10}, // P3 [15,25)
    {4, 16, 20}, // P4 [16,36)
    {5, 30, 5},  // P5 [30,35)
    {6, 40, 0},  // P6 [40,40) EMPTY PASS
    {7, 20, 10}, // P7 [20,30)
    {8, 10, 10}, // P8 [10,20)
}};
inline constexpr uintlen_t NONE = uintlen_t(-1);
inline constexpr std::array<uintlen_t, N_PASS> hand_colors{
    {0, 1, 2, 1, 2, 0, NONE, 0, 0}};
inline constexpr uintlen_t hand_count = 3;
inline constexpr std::array<std::array<uintlen_t, 2>, 11> hand_edges{{
    {0, 1},
    {0, 2},
    {1, 2},
    {1, 8},
    {2, 8},
    {3, 4},
    {3, 7},
    {3, 8},
    {4, 5},
    {4, 7},
    {4, 8},
}};
// greedy-by-iota over the interference graph (hand-traced; oracle only):
inline constexpr std::array<uintlen_t, N_PASS> hand_greedy{
    {0, 1, 2, 0, 1, 0, 0, 2, 3}};
inline constexpr uintlen_t hand_greedy_count = 4;
// the compact-allocator hand answers as {source, is_register, location}
// tables IN CALLBACK ORDER (register wave in input order, then the spill
// wave in input order):
inline constexpr std::array<std::array<uintlen_t, 3>, N_PASS> hand_k2{{
    {0, 1, 0},
    {1, 1, 1},
    {3, 1, 1},
    {5, 1, 0},
    {7, 1, 0},
    {8, 1, 0},
    {2, 0, 0},
    {4, 0, 0},
    {6, 0, NONE},
}};
inline constexpr std::array<std::array<uintlen_t, 3>, N_PASS> hand_k1{{
    {0, 1, 0},
    {5, 1, 0},
    {7, 1, 0},
    {8, 1, 0},
    {1, 0, 0},
    {2, 0, 1},
    {3, 0, 0},
    {4, 0, 1},
    {6, 0, NONE},
}};
inline constexpr std::array<std::array<uintlen_t, 3>, N_PASS> hand_k0{{
    {0, 0, 0},
    {1, 0, 1},
    {2, 0, 2},
    {3, 0, 1},
    {4, 0, 2},
    {5, 0, 0},
    {6, 0, NONE},
    {7, 0, 0},
    {8, 0, 0},
}};
inline constexpr std::array<std::array<uintlen_t, 3>, N_PASS> hand_k3{{
    {0, 1, 0},
    {1, 1, 1},
    {2, 1, 2},
    {3, 1, 1},
    {4, 1, 2},
    {5, 1, 0},
    {7, 1, 0},
    {8, 1, 0},
    {6, 0, NONE},
}};
// the callback order at K=2 (register wave in input order, then the spill
// wave in input order -- out of timeline order):
inline constexpr std::array<uintlen_t, N_PASS> hand_k2_order{
    {0, 1, 3, 5, 7, 8, 2, 4, 6}};
// the small probes (hand-traced above):
inline constexpr std::array<uintlen_t, 5> hand_lifo{{0, 1, 2, 2, 0}};
inline constexpr std::array<uintlen_t, 5> hand_ties{{0, 1, 2, 3, 4}};
inline constexpr std::array<uintlen_t, 4> hand_touch{{0, 0, 0, 1}};
inline constexpr std::array<uintlen_t, 3> hand_big{{0, 1, 0}};
inline constexpr std::array<uintlen_t, 4> hand_degen{{NONE, 1, 0, 1}};
// the degen night-shift set (sources clear of the main pass ids):
inline constexpr std::array<std::array<uintlen_t, 3>, 4> degen{{
    {100, 5, 0}, // d100 EMPTY
    {101, 5, 1}, // d101 [5,6)
    {102, 2, 3}, // d102 [2,5)
    {103, 2, 3}, // d103 [2,5) identical to d102
}};
// the spill-LIFO probe passes:
inline constexpr std::array<std::array<uintlen_t, 3>, 5> probe{{
    {0, 0, 10},
    {1, 1, 8},
    {2, 2, 8},
    {3, 20, 5},
    {4, 21, 5},
}};

// my own {start,length} -> interval conversion (plain, constexpr):
template <uintlen_t N>
inline constexpr std::array<br, N>
make_timelines(const std::array<std::array<uintlen_t, 3>, N> &in) noexcept {
  std::array<br, N> out{};
  for (uintlen_t i = 0; i < N; ++i) {
    out[i] = br{.i = in[i][1], .n = in[i][2]};
  }
  return out;
}

// ---------------- MY OWN ORACLE (plain loops, from scratch) ------------
// my half-open overlap test; empty passes overlap nothing:
inline bool my_overlaps(uintlen_t b1, uintlen_t n1, uintlen_t b2,
                        uintlen_t n2) noexcept {
  return n1 != 0 && n2 != 0 && b1 < b2 + n2 && b2 < b1 + n1;
}
// my max-overlap counter: the max, over every pass's start point, of how
// many passes are active there (plain loops):
template <uintlen_t N>
inline uintlen_t
my_max_overlap(const std::array<std::array<uintlen_t, 3>, N> &in) noexcept {
  uintlen_t best = 0;
  for (uintlen_t p = 0; p < N; ++p) {
    if (!in[p][2]) {
      continue;
    }
    uintlen_t live = 0;
    for (uintlen_t q = 0; q < N; ++q) {
      live += uintlen_t(in[q][2] && in[q][1] <= in[p][1] &&
                        in[p][1] < in[q][1] + in[q][2]);
    }
    best = std::max(best, live);
  }
  return best;
}
// my own interval partitioner: passes sorted by start (my insertion sort,
// stable by input index), each pass grabs the first dish whose last end is
// <= its start, else a new dish. fills dish[] (NONE for empty passes),
// returns the dish count. plain loops, no lib kernel:
template <uintlen_t N>
inline uintlen_t my_partition(const std::array<std::array<uintlen_t, 3>, N> &in,
                              std::array<uintlen_t, N> &dish) noexcept {
  std::array<uintlen_t, N> idx{};
  for (uintlen_t i = 0; i < N; ++i) {
    idx[i] = i;
  }
  for (uintlen_t i = 1; i < N; ++i) { // insertion sort by (start, index)
    for (uintlen_t j = i;
         j && (in[idx[j - 1]][1] > in[idx[j]][1] ||
               (in[idx[j - 1]][1] == in[idx[j]][1] && idx[j - 1] > idx[j]));
         --j) {
      uintlen_t t = idx[j - 1];
      idx[j - 1] = idx[j];
      idx[j] = t;
    }
  }
  std::array<uintlen_t, N> free_at{}; // per dish: next free minute
  uintlen_t dishes = 0;
  dish.fill(NONE);
  for (uintlen_t k = 0; k < N; ++k) {
    const uintlen_t p = idx[k];
    if (!in[p][2]) {
      continue; // empty pass: no dish, ever
    }
    uintlen_t d = dishes;
    for (uintlen_t c = 0; c < dishes; ++c) {
      if (free_at[c] <= in[p][1]) {
        d = c;
        break;
      }
    }
    if (d == dishes) {
      free_at[dishes++] = 0;
    }
    dish[p] = d;
    free_at[d] = in[p][1] + in[p][2];
  }
  return dishes;
}
// my feasibility check: a dish plan is valid iff every overlapping pair
// holds different dishes and every empty pass holds NONE:
template <uintlen_t N>
inline bool my_feasible(const std::array<std::array<uintlen_t, 3>, N> &in,
                        const std::array<uintlen_t, N> &colors) noexcept {
  for (uintlen_t a = 0; a < N; ++a) {
    if (!in[a][2] && colors[a] != NONE) {
      return false;
    }
    for (uintlen_t b = a + 1; b < N; ++b) {
      if (my_overlaps(in[a][1], in[a][2], in[b][1], in[b][2]) &&
          colors[a] == colors[b]) {
        return false;
      }
    }
  }
  return true;
}
template <uintlen_t N>
inline bool my_feasible(const std::array<std::array<uintlen_t, 3>, N> &in,
                        const std::vector<uintlen_t> &colors) noexcept {
  if (colors.size() != N) {
    return false;
  }
  std::array<uintlen_t, N> c{};
  for (uintlen_t i = 0; i < N; ++i) {
    c[i] = colors[i];
  }
  return my_feasible<N>(in, c);
}
// pairwise-only checker (for the graph-coloring oracle: a graph face must
// color EVERY vertex -- it cannot express "none", so the empty-pass rule
// does not apply there):
template <uintlen_t N>
inline bool my_pairwise_ok(const std::array<std::array<uintlen_t, 3>, N> &in,
                           const std::vector<uintlen_t> &colors) noexcept {
  if (colors.size() != N) {
    return false;
  }
  for (uintlen_t a = 0; a < N; ++a) {
    for (uintlen_t b = a + 1; b < N; ++b) {
      if (my_overlaps(in[a][1], in[a][2], in[b][1], in[b][2]) &&
          colors[a] == colors[b]) {
        return false;
      }
    }
  }
  return true;
}

// ---------------------- the callback recorder --------------------------
// the on_assignment contract (the requires-clause spells it):
//   (reg_count, spill_count, source_index, is_register, location_index)
struct event_t {
  uintlen_t src{NONE};
  uintlen_t loc{NONE};
  uintlen_t regs{0};
  uintlen_t spills{0};
  bool is_reg{false};
};
struct recorder_t { // callbacks MUST be noexcept
  std::array<event_t, 64> seq{};
  uintlen_t calls{};
  void operator()(uintlen_t reg_count, uintlen_t spill_count, uintlen_t source,
                  bool is_reg, uintlen_t location) noexcept {
    if (calls < 64) {
      seq[calls] = {source, location, reg_count, spill_count, is_reg};
    }
    ++calls;
  }
  bool seen(uintlen_t source) const noexcept {
    for (uintlen_t i = 0; i < calls; ++i) {
      if (seq[i].src == source) {
        return true;
      }
    }
    return false;
  }
  const event_t *find(uintlen_t source) const noexcept {
    for (uintlen_t i = 0; i < calls; ++i) {
      if (seq[i].src == source) {
        return &seq[i];
      }
    }
    return nullptr;
  }
};
template <uintlen_t N> // recorded sequence == {src,is_reg,loc} table, and
inline bool            // every event reports (regs, spills)
seq_matches(const recorder_t &rec,
            const std::array<std::array<uintlen_t, 3>, N> &want, uintlen_t regs,
            uintlen_t spills) noexcept {
  if (rec.calls != N) {
    return false;
  }
  for (uintlen_t i = 0; i < N; ++i) {
    if (rec.seq[i].src != want[i][0] ||
        rec.seq[i].is_reg != (want[i][1] != 0) ||
        rec.seq[i].loc != want[i][2] || rec.seq[i].regs != regs ||
        rec.seq[i].spills != spills) {
      return false;
    }
  }
  return true;
}
inline void print_colors(const char *tag,
                         const std::vector<uintlen_t> &c) noexcept {
  std::printf("  %s:", tag);
  for (uintlen_t p = 0; p < c.size(); ++p) {
    if (c[p] == NONE) {
      std::printf(" P%llu=none", (ull)p);
    } else {
      std::printf(" P%llu=r%llu", (ull)p, (ull)c[p]);
    }
  }
  std::printf("\n");
}
inline void print_events(const char *tag, const recorder_t &rec) noexcept {
  std::printf("  %s:", tag);
  for (uintlen_t i = 0; i < rec.calls && i < 64; ++i) {
    const event_t &e = rec.seq[i];
    if (e.loc == NONE) {
      std::printf(" %llu=none", (ull)e.src);
    } else {
      std::printf(" %llu=%s%llu", (ull)e.src, e.is_reg ? "d" : "s", (ull)e.loc);
    }
  }
  std::printf("\n");
}
inline void print_pair(const char *tag,
                       const pair_t<uintlen_t, uintlen_t> &ans) noexcept {
  std::printf("  %s: {used=%llu, spilled=%llu}\n", tag, (ull)ans.first,
              (ull)ans.second);
}

// ------------------- the constexpr replay (static pins) ---------------
// the family is MJZ_CX_FN (constexpr), so the replay runs at compile time.
inline constexpr std::array<br, 3> ce_trio{{
    br{.i = 0, .n = 10},
    br{.i = 5, .n = 10},
    br{.i = 10, .n = 10},
}};
inline constexpr std::array<br, 2> ce_empty{
    {br{.i = 7, .n = 0}, br{.i = 3, .n = 0}}};
inline constexpr std::array<br, 0> ce_none{};
inline constexpr std::array<br, 5> ce_lifo{{
    br{.i = 0, .n = 10},
    br{.i = 1, .n = 8},
    br{.i = 2, .n = 8},
    br{.i = 20, .n = 5},
    br{.i = 21, .n = 5},
}};
inline constexpr std::array<br, 5> ce_ties{{
    br{.i = 5, .n = 10},
    br{.i = 5, .n = 12},
    br{.i = 5, .n = 3},
    br{.i = 7, .n = 4},
    br{.i = 7, .n = 4},
}};
inline constexpr std::array<br, 4> ce_touch{
    {br{.i = 0, .n = 5}, br{.i = 5, .n = 5}, br{.i = 10, .n = 5},
     br{.i = 5, .n = 10}}};
inline constexpr std::array<br, 4> ce_degen{
    {br{.i = 5, .n = 0}, br{.i = 5, .n = 1}, br{.i = 2, .n = 3},
     br{.i = 2, .n = 3}}};
inline constexpr std::array<br, 3> ce_big{{
    br{.i = (uintlen_t(1) << 30) - 5, .n = 10},
    br{.i = uintlen_t(1) << 30, .n = 10},
    br{.i = (uintlen_t(1) << 30) + 5, .n = 10},
}};
inline constexpr std::array<br, 12> ce_cascade{[]() constexpr {
  std::array<br, 12> a{};
  for (uintlen_t k = 0; k < 12; ++k) {
    a[k] = br{.i = 7 * k, .n = 25};
  }
  return a;
} // namespace dishes_demo
                                               ()};
inline constexpr std::array<std::array<uintlen_t, 3>, N_PASS> ce_passes{{
    {0, 0, 10},
    {1, 5, 10},
    {2, 8, 4},
    {3, 15, 10},
    {4, 16, 20},
    {5, 30, 5},
    {6, 40, 0},
    {7, 20, 10},
    {8, 10, 10},
}};
// the DEFAULT face (packed_keys = false) -- all hand-derived above:
static_assert(color_timeline<>(ce_trio).second == 2);
static_assert(color_timeline<>(ce_trio).first ==
              std::vector<uintlen_t>{0, 1, 0});
static_assert(color_timeline<>(ce_empty).second == 0);
static_assert(color_timeline<>(ce_empty).first.size() == 2);
static_assert(color_timeline<>(ce_empty).first[0] == NONE &&
              color_timeline<>(ce_empty).first[1] == NONE);
static_assert(color_timeline<>(ce_none).second == 0);
static_assert(color_timeline<>(ce_none).first.empty());
static_assert(color_timeline<>(ce_lifo).second == 3);
static_assert(color_timeline<>(ce_lifo).first ==
              std::vector<uintlen_t>{0, 1, 2, 2, 0});
static_assert(color_timeline<>(ce_ties).second == 5);
static_assert(color_timeline<>(ce_ties).first ==
              std::vector<uintlen_t>{0, 1, 2, 3, 4});
static_assert(color_timeline<>(ce_touch).second == 2);
static_assert(color_timeline<>(ce_touch).first ==
              std::vector<uintlen_t>{0, 0, 0, 1});
static_assert(color_timeline<>(ce_degen).second == 2);
static_assert(color_timeline<>(ce_degen).first ==
              std::vector<uintlen_t>{NONE, 1, 0, 1});
static_assert(color_timeline<>(ce_big).second == 2);
static_assert(color_timeline<>(ce_big).first ==
              std::vector<uintlen_t>{0, 1, 0});
static_assert(color_timeline<>(ce_cascade).second == 4);
static_assert([]() constexpr {
  auto c = color_timeline<>(ce_cascade);
  for (uintlen_t k = 0; k < 12; ++k) {
    if (c.first[k] != k % 4) {
      return false;
    }
  }
  return true;
}());
static_assert(std::same_as<decltype(color_timeline<>(ce_trio)),
                           pair_t<std::vector<uintlen_t>, uintlen_t>>);
static_assert(br::from_the_iota_bounds(5, 15) == br{.i = 5, .n = 10});
static_assert(br{.i = 5, .n = 10}.bounds() ==
              pair_t<uintlen_t, uintlen_t>{5, 15});
// the {start,end} spelling is REJECTED -- the interval is {start,length}:
// ( the dependent-concept spelling is the portable way to say "the call is
// ill-formed" ; a non-dependent requires { color_timeline<>(x); } body is
// a hard error on this g++ , not a false -- a wall I hit and worked around
// )
inline constexpr std::array<std::array<uintlen_t, 2>, 2> raw_start_end{{
    {3, 7},
    {5, 9},
}};
template <class T>
concept colorable_timelines_c = requires(const T &t) { color_timeline<>(t); };
static_assert(!colorable_timelines_c<std::array<std::array<uintlen_t, 2>, 2>>);
static_assert(colorable_timelines_c<std::array<br, 2>>);
static_assert(!colorable_timelines_c<std::vector<std::array<uintlen_t, 2>>>);
static_assert(colorable_timelines_c<std::vector<br>>);
inline constexpr bool raw_start_end_rejected =
    !colorable_timelines_c<std::array<std::array<uintlen_t, 2>, 2>>;
// the PACKED face (packed_keys = true) agrees on identical inputs:
static_assert(color_timeline<version_t{}, true>(ce_trio).second == 2);
static_assert(color_timeline<version_t{}, true>(ce_trio).first ==
              std::vector<uintlen_t>{0, 1, 0});
static_assert(color_timeline<version_t{}, true>(ce_empty).first[0] == NONE);
static_assert(color_timeline<version_t{}, true>(ce_lifo).first ==
              std::vector<uintlen_t>{0, 1, 2, 2, 0});
static_assert(color_timeline<version_t{}, true>(ce_ties).first ==
              std::vector<uintlen_t>{0, 1, 2, 3, 4});
static_assert(color_timeline<version_t{}, true>(ce_touch).first ==
              std::vector<uintlen_t>{0, 0, 0, 1});
static_assert(color_timeline<version_t{}, true>(ce_degen).first ==
              std::vector<uintlen_t>{NONE, 1, 0, 1});
static_assert(color_timeline<version_t{}, true>(ce_big).first ==
              std::vector<uintlen_t>{0, 1, 0});
static_assert(color_timeline<version_t{}, true>(ce_cascade).second == 4);
static_assert(color_timeline<version_t{}, true>(ce_none).first.empty());
// the compact allocator replays at compile time too: {used, surplus,
// callback count} = 219 (K=2), 129 (K=1), 309 (K=3) on the main schedule:
static_assert([]() constexpr {
  uintlen_t calls{};
  auto a = assign_locations_linear_scan_compact(
      ce_passes, 2,
      [&](uintlen_t, uintlen_t, uintlen_t, bool, uintlen_t) noexcept {
        ++calls;
      });
  return a.first * 100 + a.second * 10 + calls;
}() == 219);
static_assert([]() constexpr {
  uintlen_t calls{};
  auto a = assign_locations_linear_scan_compact(
      ce_passes, 1,
      [&](uintlen_t, uintlen_t, uintlen_t, bool, uintlen_t) noexcept {
        ++calls;
      });
  return a.first * 100 + a.second * 10 + calls;
}() == 129);
static_assert([]() constexpr {
  uintlen_t calls{};
  auto a = assign_locations_linear_scan_compact(
      ce_passes, 3,
      [&](uintlen_t, uintlen_t, uintlen_t, bool, uintlen_t) noexcept {
        ++calls;
      });
  return a.first * 100 + a.second * 10 + calls;
}() == 309);

// ------------------------------ the run --------------------------------
inline int run_dishes() noexcept {
  std::printf("=== dishes: ground-station downlink scheduling "
              "(color.hpp: color_timeline + the compact assigner) ===\n");

  // 0. print the schedule (row = pass, col = minute 0..35, '#'=tracking):
  std::printf("\nthe schedule (hand table; P6 is a zero-length pass):\n"
              "            ");
  for (uintlen_t t = 0; t < 36; ++t) {
    std::printf("%llu", (ull)(t % 10));
  }
  std::printf("\n");
  for (const auto &p : passes) {
    std::printf("  P%llu [%2llu,%2llu)", (ull)p[0], (ull)p[1],
                (ull)(p[1] + p[2]));
    for (uintlen_t t = 0; t < 36; ++t) {
      std::printf("%s", (p[2] && p[1] <= t && t < p[1] + p[2]) ? "#" : ".");
    }
    std::printf("%s\n", p[2] ? "" : "  (empty)");
  }

  // 1. the hand data self-pins
  std::printf("\n== 1. the hand derivation (self-pins) ==\n");
  {
    bool ok = true;
    for (const auto &p : passes) {
      ok = ok && br::from_the_iota_bounds(p[1], p[1] + p[2]) ==
                     br{.i = p[1], .n = p[2]};
    }
    check("every pass encodes as {start,length}: from_the_iota_bounds(s, "
          "s+dur) == {.i=s,.n=dur} for all 9 (the interval is NOT "
          "{start,end})",
          ok);
  }
  {
    uintlen_t both = 0;
    for (uintlen_t a = 0; a < N_PASS; ++a) {
      for (uintlen_t b = 0; b < N_PASS; ++b) {
        both += uintlen_t(a != b && my_overlaps(passes[a][1], passes[a][2],
                                                passes[b][1], passes[b][2]));
      }
    }
    bool ok = both == 22;
    for (const auto &e : hand_edges) {
      ok = ok && my_overlaps(passes[e[0]][1], passes[e[0]][2], passes[e[1]][1],
                             passes[e[1]][2]);
    }
    check("my plain-loop overlap test reproduces the 11 hand interference "
          "pairs (22 directed slots, none missing, none extra; P6 overlaps "
          "nothing)",
          ok);
  }
  check("my plain-loop sweep-point counter: max overlap == 3 (at [8,10) "
        "P0P1P2 rise together; at [10,12) P1P2P8)",
        my_max_overlap(passes) == 3);

  // 2. color_timeline, the DEFAULT face (packed_keys = false), main run
  std::printf("\n== 2. color_timeline<> (default face) on the schedule ==\n");
  const std::array<br, N_PASS> tls = make_timelines(passes);
  auto run_plain = color_timeline<>(tls);
  print_colors("dishes", run_plain.first);
  check("returned color count == 3 (the hand-swept max overlap)",
        run_plain.second == hand_count);
  {
    bool ok = run_plain.first.size() == N_PASS;
    for (uintlen_t p = 0; p < N_PASS; ++p) {
      ok = ok && run_plain.first[p] == hand_colors[p];
    }
    check("the dish assignment == the hand free-list trace "
          "{0,1,2,1,2,0,none,0,0} (and the array keeps all 9 slots)",
          ok);
  }
  check("the EMPTY pass P6 gets exactly uintlen_t(-1) -- the none "
        "sentinel, not a dish",
        run_plain.first[6] == NONE);
  {
    bool ok = true;
    for (uintlen_t p = 0; p < N_PASS; ++p) {
      if (passes[p][2]) {
        ok = ok && run_plain.first[p] < hand_count;
      }
    }
    check("every non-empty pass holds a dish id in [0,3) (the palette is "
          "compacted, no holes)",
          ok);
  }
  {
    bool ok = true;
    for (const auto &e : hand_edges) {
      ok = ok && run_plain.first[e[0]] != run_plain.first[e[1]];
    }
    check("all 11 overlapping pairs hold different dishes (feasible "
          "against my hand interference table)",
          ok);
  }
  check("half-open touching: P0 [0,10) and P8 [10,20) share dish 0, and "
        "P1 [5,15) and P3 [15,25) share dish 1 (an end at t never collides "
        "with a begin at t)",
        run_plain.first[0] == run_plain.first[8] &&
            run_plain.first[1] == run_plain.first[3]);
  {
    auto again = color_timeline<>(tls);
    bool ok =
        again.second == run_plain.second && again.first == run_plain.first;
    check("determinism: a second identical call returns the same pair", ok);
  }
  {
    std::array<std::array<uintlen_t, 3>, N_PASS - 1> no_empty{};
    for (uintlen_t i = 0, w = 0; i < N_PASS; ++i) {
      if (i != 6) {
        no_empty[w++] = passes[i];
      }
    }
    auto r = color_timeline<>(make_timelines(no_empty));
    bool ok = r.second == 3;
    for (uintlen_t i = 0, w = 0; i < N_PASS; ++i) {
      if (i != 6) {
        ok = ok && r.first[w++] == hand_colors[i];
      }
    }
    check("deleting the empty pass changes nothing: the 8 real passes keep "
          "their dishes and the count stays 3 (empty timelines never bump "
          "the count)",
          ok);
  }

  // 3. the PACKED face (packed_keys = true) -- agreement on every input
  std::printf("\n== 3. color_timeline<version_t{}, true> (packed face) "
              "==\n");
  {
    auto run_packed = color_timeline<version_t{}, true>(tls);
    bool ok = run_packed.second == run_plain.second &&
              run_packed.first == run_plain.first;
    check("THE agreement pin: the packed face returns the identical "
          "(colors, count) as the default face on the main schedule",
          ok);
  }
  {
    auto a = color_timeline<>(ce_trio);
    auto b = color_timeline<version_t{}, true>(ce_trio);
    auto c = color_timeline<version_t{}>(ce_trio); // explicit-version
                                                   // spelling of the default
    check("the trio {[0,10), [5,15), [10,20)}: colors {0,1,0}, count 2 on "
          "all three spellings (default, explicit version_t{}, packed)",
          a.second == 2 && a.first == std::vector<uintlen_t>{0, 1, 0} &&
              b.first == a.first && b.second == 2 && c.first == a.first);
  }
  {
    auto a = color_timeline<>(ce_lifo);
    auto b = color_timeline<version_t{}, true>(ce_lifo);
    check("the LIFO probe: colors {0,1,2,2,0}, count 3, both faces agree",
          a.second == 3 && a.first == std::vector<uintlen_t>{0, 1, 2, 2, 0} &&
              b.first == a.first && b.second == 3);
  }
  {
    auto a = color_timeline<>(ce_ties);
    auto b = color_timeline<version_t{}, true>(ce_ties);
    check("the tie probe: colors {0,1,2,3,4}, count 5, both faces agree",
          a.second == 5 && a.first == std::vector<uintlen_t>{0, 1, 2, 3, 4} &&
              b.first == a.first && b.second == 5);
  }
  {
    auto a = color_timeline<>(ce_touch);
    auto b = color_timeline<version_t{}, true>(ce_touch);
    check("the touch probe: colors {0,0,0,1}, count 2, both faces agree",
          a.second == 2 && a.first == std::vector<uintlen_t>{0, 0, 0, 1} &&
              b.first == a.first && b.second == 2);
  }
  {
    auto a = color_timeline<>(ce_degen);
    auto b = color_timeline<version_t{}, true>(ce_degen);
    check("the degen set: colors {none,1,0,1}, count 2, both faces agree",
          a.second == 2 && a.first == std::vector<uintlen_t>{NONE, 1, 0, 1} &&
              b.first == a.first && b.second == 2);
  }
  {
    auto a = color_timeline<>(ce_big);
    auto b = color_timeline<version_t{}, true>(ce_big);
    check("big coordinates near the packed 33/32/1-bit ceiling (ends just "
          "under 2^31): colors {0,1,0}, count 2, both faces agree",
          a.second == 2 && a.first == std::vector<uintlen_t>{0, 1, 0} &&
              b.first == a.first && b.second == 2);
  }
  {
    auto a = color_timeline<>(ce_cascade);
    auto b = color_timeline<version_t{}, true>(ce_cascade);
    bool ok = a.second == 4 && b.second == 4 && b.first == a.first;
    for (uintlen_t k = 0; k < 12; ++k) {
      ok = ok && a.first[k] == k % 4;
    }
    check("the 12-pass cascade {[7k, 7k+25)}: pass k gets dish k mod 4, "
          "count 4, both faces agree",
          ok);
  }
  {
    std::vector<br> vec(tls.begin(), tls.end());
    auto a = color_timeline<>(vec);
    check("the timelines parameter is a plain sized random-access range: a "
          "std::vector input gives the same pair as the std::array input",
          a.second == run_plain.second && a.first == run_plain.first);
  }
  {
    std::array<std::array<uintlen_t, 3>, N_PASS> rev{};
    for (uintlen_t i = 0; i < N_PASS; ++i) {
      rev[i] = passes[N_PASS - 1 - i];
    }
    auto a = color_timeline<>(make_timelines(rev));
    auto b = color_timeline<version_t{}, true>(make_timelines(rev));
    bool ok = a.second == 3 && b.second == 3 && b.first == a.first;
    for (uintlen_t p = 0; p < N_PASS; ++p) {
      ok = ok && a.first[N_PASS - 1 - p] == hand_colors[p];
    }
    check("input order does not matter (no equal same-kind bounds here): "
          "the REVERSED schedule colors every pass identically, and the "
          "packed face agrees there too",
          ok);
  }

  // 4. oracle triangulation: my partitioner + the greedy ORACLE
  std::printf("\n== 4. the oracles (my plain-loops partitioner; "
              "color_graph_greedy as cross-check ONLY) ==\n");
  {
    std::array<uintlen_t, N_PASS> dish{};
    const uintlen_t used = my_partition(passes, dish);
    check("my own first-free-dish partitioner needs exactly 3 dishes and "
          "its plan is feasible per my pairwise checker",
          used == 3 && my_feasible(passes, dish));
    check("agreement of three independents: my partitioner count == my "
          "max-overlap count == the lib's color count == 3 (interval "
          "graphs are perfect; the lib is optimal)",
          used == my_max_overlap(passes) && used == run_plain.second);
  }
  {
    // I build the interference graph MYSELF (plain loops, my overlap
    // test); make_basic_forest is only the container builder;
    // color_graph_greedy is the ORACLE, not the answer path.
    std::vector<std::vector<uintlen_t>> rows(N_PASS);
    for (uintlen_t a = 0; a < N_PASS; ++a) {
      for (uintlen_t b = a + 1; b < N_PASS; ++b) {
        if (my_overlaps(passes[a][1], passes[a][2], passes[b][1],
                        passes[b][2])) {
          rows[a].push_back(b);
          rows[b].push_back(a);
        }
      }
    }
    const traversal_result_t<> forest = make_basic_forest(rows);
    auto greedy = color_graph_greedy(forest);
    bool ok = forest.is_graph() && forest.node_count() == N_PASS &&
              forest.edge_count() == 22 && greedy.second == hand_greedy_count;
    for (uintlen_t p = 0; p < N_PASS; ++p) {
      ok = ok && greedy.first[p] == hand_greedy[p];
    }
    check("the ORACLE: greedy-by-iota over my 22-slot interference graph "
          "gives the hand-traced {0,1,2,0,1,0,0,2,3}, count 4",
          ok);
    check("the ORACLE's coloring is itself feasible over every overlapping "
          "pair (as a graph coloring it must color EVERY vertex -- even the "
          "empty pass gets a color 0 there; only the timeline face can say "
          "'none')",
          my_pairwise_ok(passes, greedy.first));
    check("the oracle OVERSHOOTS: greedy count 4 > timeline count 3 -- the "
          "old undirected face wastes a dish here; the timeline sweep is "
          "the optimal answer path",
          greedy.second > run_plain.second);
  }
  {
    std::array<std::array<uintlen_t, 3>, 3> trio_passes{{
        {0, 0, 10},
        {1, 5, 10},
        {2, 10, 10},
    }};
    std::vector<std::vector<uintlen_t>> rows(3);
    for (uintlen_t a = 0; a < 3; ++a) {
      for (uintlen_t b = a + 1; b < 3; ++b) {
        if (my_overlaps(trio_passes[a][1], trio_passes[a][2], trio_passes[b][1],
                        trio_passes[b][2])) {
          rows[a].push_back(b);
          rows[b].push_back(a);
        }
      }
    }
    auto greedy = color_graph_greedy(make_basic_forest(rows));
    auto tl = color_timeline<>(make_timelines(trio_passes));
    check("the trio: the oracle happens to be optimal too (greedy count 2 "
          "== timeline count 2 == my max overlap)",
          greedy.second == 2 && tl.second == 2 &&
              my_max_overlap(trio_passes) == 2);
  }
  {
    std::array<std::array<uintlen_t, 3>, 12> cascade_passes{};
    for (uintlen_t k = 0; k < 12; ++k) {
      cascade_passes[k] = {k, 7 * k, 25};
    }
    std::vector<std::vector<uintlen_t>> rows(12);
    for (uintlen_t a = 0; a < 12; ++a) {
      for (uintlen_t b = a + 1; b < 12; ++b) {
        if (my_overlaps(cascade_passes[a][1], cascade_passes[a][2],
                        cascade_passes[b][1], cascade_passes[b][2])) {
          rows[a].push_back(b);
          rows[b].push_back(a);
        }
      }
    }
    auto greedy = color_graph_greedy(make_basic_forest(rows));
    std::array<uintlen_t, 12> dish{};
    check("the cascade: greedy count 4 == timeline count 4 == my "
          "partitioner 4 == my max overlap 4 (every independent agrees)",
          greedy.second == 4 && my_partition(cascade_passes, dish) == 4 &&
              my_max_overlap(cascade_passes) == 4 &&
              color_timeline<>(ce_cascade).second == 4);
  }

  // 5. the sweep contracts in the sharp cases (exact ids, not just counts)
  std::printf("\n== 5. the sweep contracts (LIFO reuse, ties, touching, "
              "ceilings) ==\n");
  {
    auto a = color_timeline<>(ce_lifo);
    check("LIFO free list: after ends free 1, then 0, then 2, the next "
          "begin pops dish 2 (a FIFO recycler would hand out 1) -- pinned "
          "as colors[3] == 2",
          a.first[3] == 2 && a.first == std::vector<uintlen_t>{0, 1, 2, 2, 0});
  }
  {
    auto a = color_timeline<>(ce_ties);
    check("same-begin ties fire in array-index order: the first three get "
          "dishes 0,1,2; the IDENTICAL twins [7,11)x2 get dishes 3 and 4 "
          "-- identical intervals never share",
          a.first[0] == 0 && a.first[1] == 1 && a.first[2] == 2 &&
              a.first[3] == 3 && a.first[4] == 4 && a.first[3] != a.first[4]);
  }
  {
    auto a = color_timeline<>(ce_touch);
    check("ends fire before begins at equal bounds: A[0,5), B[5,10), "
          "C[10,15) ALL share dish 0; only D[5,15) needs dish 1",
          a.first[0] == 0 && a.first[1] == 0 && a.first[2] == 0 &&
              a.first[3] == 1);
  }
  {
    std::array<br, 1> beyond{{br{.i = uintlen_t(1) << 31, .n = 5}}};
    auto a = color_timeline<>(beyond);
    check("beyond the packed ceiling (end >= 2^31) only the DEFAULT face is "
          "legal: it colors [2^31, 2^31+5) as {0}, count 1 (the packed "
          "face asserts end < 2^31 -- not run there)",
          a.second == 1 && a.first[0] == 0);
  }
  {
    std::array<br, 2> two_empty{{br{.i = 7, .n = 0}, br{.i = 3, .n = 0}}};
    auto a = color_timeline<>(two_empty);
    auto b = color_timeline<version_t{}, true>(two_empty);
    check("an all-empty timeline: colors {none,none}, count 0, array size "
          "2 -- both faces agree (zero passes never mint a dish)",
          a.second == 0 && a.first.size() == 2 && a.first[0] == NONE &&
              a.first[1] == NONE && b.first == a.first && b.second == 0);
  }
  {
    std::array<br, 0> none_in{};
    auto a = color_timeline<>(none_in);
    auto b = color_timeline<version_t{}, true>(none_in);
    check("the empty INPUT: ({}, count 0) on both faces",
          a.second == 0 && a.first.empty() && b.second == 0 && b.first.empty());
  }

  // 6. the dishes allocator: assign_locations_linear_scan_compact, K=2
  std::printf("\n== 6. assign_locations_linear_scan_compact, K=2 dishes "
              "==\n");
  recorder_t rec2;
  const pair_t<uintlen_t, uintlen_t> ans2 =
      assign_locations_linear_scan_compact(passes, 2, rec2);
  print_events("assignment", rec2);
  print_pair("pair_t answer", ans2);
  check("the returned pair == {used=2, spilled=1}",
        ans2.first == 2 && ans2.second == 1);
  check("exactly 9 callbacks -- one per pass, the empty pass included",
        rec2.calls == N_PASS);
  check("the full event sequence == the hand table "
        "{P0=d0 P1=d1 P3=d1 P5=d0 P7=d0 P8=d0 P2=s0 P4=s0 P6=none}, every "
        "event reporting (reg_count=2, spill_count=1)",
        seq_matches(rec2, hand_k2, 2, 1));
  {
    bool ok = true;
    for (uintlen_t i = 0; i < 6; ++i) {
      ok = ok && rec2.seq[i].is_reg;
    }
    for (uintlen_t i = 6; i < 9; ++i) {
      ok = ok && !rec2.seq[i].is_reg;
    }
    check("the wave structure: the first 6 callbacks are the REGISTER "
          "wave (input order P0,P1,P3,P5,P7,P8), the last 3 are the SPILL "
          "wave (input order P2,P4,P6)",
          ok && rec2.seq[0].src == 0 && rec2.seq[1].src == 1 &&
              rec2.seq[2].src == 3 && rec2.seq[3].src == 5 &&
              rec2.seq[4].src == 7 && rec2.seq[5].src == 8 &&
              rec2.seq[6].src == 2 && rec2.seq[7].src == 4 &&
              rec2.seq[8].src == 6);
  }
  {
    bool ok = true;
    for (uintlen_t i = 0; i < N_PASS; ++i) {
      ok = ok && rec2.seq[i].src == hand_k2_order[i];
    }
    check("the callbacks arrive OUT OF TIMELINE ORDER: P8 ([10,20)) fires "
          "before P2 ([8,12)) -- two waves, each in input order (the "
          "operator must re-sort if they want timeline order)",
          ok);
  }
  {
    uintlen_t spilled_passes = 0;
    for (uintlen_t i = 0; i < rec2.calls; ++i) {
      spilled_passes += uintlen_t(!rec2.seq[i].is_reg);
    }
    check("the UNDERCOUNT friction: pair.second reports 1 but THREE passes "
          "actually spilled (P2, P4, P6) -- the reported number is the "
          "surplus color count, not the spilled-pass count",
          ans2.second == 1 && spilled_passes == 3);
  }
  {
    std::array<std::array<uintlen_t, 3>, 3> spilled_set{{
        {2, 8, 4},
        {4, 16, 20},
        {6, 40, 0},
    }};
    std::array<uintlen_t, 3> slot{};
    check("the std::ignore wart: the lib discards the second pass's slot "
          "count, but my own partitioner over the spilled set needs "
          "exactly 1 recording slot == pair.second (the latent equality)",
          my_partition(spilled_set, slot) == 1 &&
              my_partition(spilled_set, slot) == ans2.second);
  }
  {
    uintlen_t dishes[8] = {NONE, NONE, NONE, NONE, NONE, NONE, NONE, NONE};
    uintlen_t distinct = 0;
    for (uintlen_t i = 0; i < rec2.calls; ++i) {
      if (rec2.seq[i].is_reg) {
        bool fresh = true;
        for (uintlen_t j = 0; j < distinct; ++j) {
          fresh = fresh && dishes[j] != rec2.seq[i].loc;
        }
        if (fresh && distinct < 8) {
          dishes[distinct++] = rec2.seq[i].loc;
        }
      }
    }
    check("used == the number of DISTINCT dish ids in the register wave "
          "== 2 (dishes 0 and 1 both carry passes)",
          distinct == 2 && ans2.first == distinct);
  }
  {
    // the operator view: dish 0 = P0+P8+P7+P5 gapless [0,35); dish 1 =
    // P1+P3 gapless [5,25); slot 0 = P2+P4 with a 4-minute gap.
    uintlen_t d0_span = 0, d0_sum = 0, d1_span = 0, d1_sum = 0;
    for (const auto &p : passes) {
      const event_t *e = rec2.find(p[0]);
      if (e && e->is_reg && e->loc == 0) {
        d0_span = std::max(d0_span, p[1] + p[2]);
        d0_sum += p[2];
      }
      if (e && e->is_reg && e->loc == 1) {
        d1_span = std::max(d1_span, p[1] + p[2]);
        d1_sum += p[2];
      }
    }
    check("dish 0 runs GAPLESS [0,35): P0 [0,10) + P8 [10,20) + P7 "
          "[20,30) + P5 [30,35) back-to-back (span 35 == sum 35)",
          d0_span == 35 && d0_sum == 35);
    check("dish 1 holds P1+P3 back-to-back [5,25) gapless (span 20 == sum "
          "20)",
          d1_span == 25 && d1_sum == 20);
    const event_t *e2 = rec2.find(2);
    const event_t *e4 = rec2.find(4);
    check("recording slot 0 is REUSED by the two disjoint spills P2 "
          "[8,12) and P4 [16,36) (they do not overlap, 4-minute gap)",
          e2 && e4 && !e2->is_reg && !e4->is_reg && e2->loc == 0 &&
              e4->loc == 0 &&
              !my_overlaps(passes[2][1], passes[2][2], passes[4][1],
                           passes[4][2]));
  }

  // 7. the K sweep (dishes 0, 1, 3, 50) + the empty-pass contract
  std::printf("\n== 7. the K sweep ==\n");
  {
    recorder_t r;
    auto a = assign_locations_linear_scan_compact(passes, 0, r);
    print_pair("K=0", a);
    check("K=0 (no dishes at all): {used=0, spilled=3}; every pass rides "
          "the spill wave and each slot id == the first-pass dish id "
          "(the spill sweep is the same sweep)",
          a.first == 0 && a.second == 3 && seq_matches(r, hand_k0, 0, 3));
  }
  {
    recorder_t r;
    auto a = assign_locations_linear_scan_compact(passes, 1, r);
    print_pair("K=1", a);
    print_events("assignment", r);
    check("K=1: {used=1, spilled=2}; registers P0,P5,P7,P8 all on dish 0; "
          "slots P1=0 P2=1 P3=0 P4=1 P6=none -- the hand table",
          a.first == 1 && a.second == 2 && seq_matches(r, hand_k1, 1, 2));
    const event_t *p1 = r.find(1), *p3 = r.find(3), *p2 = r.find(2),
                  *p4 = r.find(4);
    check("K=1 spill-slot reuse: P1 [5,15) and P3 [15,25) share slot 0 "
          "(touch at 15); P2 [8,12) and P4 [16,36) share slot 1 (disjoint)",
          p1 && p3 && p2 && p4 && p1->loc == 0 && p3->loc == 0 &&
              p2->loc == 1 && p4->loc == 1 &&
              !my_overlaps(passes[1][1], passes[1][2], passes[3][1],
                           passes[3][2]) &&
              !my_overlaps(passes[2][1], passes[2][2], passes[4][1],
                           passes[4][2]));
    std::array<std::array<uintlen_t, 3>, 5> spilled_set{{
        {1, 5, 10},
        {2, 8, 4},
        {3, 15, 10},
        {4, 16, 20},
        {6, 40, 0},
    }};
    std::array<uintlen_t, 5> slot{};
    check("K=1: my own partitioner over the 5 spilled passes needs 2 "
          "recording slots == pair.second (the latent equality again)",
          my_partition(spilled_set, slot) == 2 &&
              my_partition(spilled_set, slot) == a.second);
  }
  {
    recorder_t r;
    auto a = assign_locations_linear_scan_compact(passes, 3, r);
    print_pair("K=3", a);
    check("K=3: {used=3, spilled=0}; all 8 real passes in registers "
          "(dishes 0,1,2 exactly as color_timeline said)",
          a.first == 3 && a.second == 0 && seq_matches(r, hand_k3, 3, 0));
    const event_t *p6 = r.find(6);
    check("K=3, dishes to spare: the EMPTY pass P6 STILL rides the spill "
          "wave with location none -- it is never assigned a dish even "
          "when dishes sit idle",
          p6 && !p6->is_reg && p6->loc == NONE);
  }
  {
    recorder_t r;
    auto a = assign_locations_linear_scan_compact(passes, 50, r);
    print_pair("K=50", a);
    const event_t *p6 = r.find(6);
    check("K=50: the reported reg_count CAPS at the color count 3 (not "
          "50): {used=3, spilled=0}; and P6 still spills with none",
          a.first == 3 && a.second == 0 && seq_matches(r, hand_k3, 3, 0) &&
              p6 && !p6->is_reg && p6->loc == NONE);
  }
  {
    bool ok = true;
    for (uintlen_t k = 0; k < 5; ++k) {
      const uintlen_t dishes_k[5] = {0, 1, 2, 3, 50};
      recorder_t r;
      assign_locations_linear_scan_compact(passes, dishes_k[k], r);
      const event_t *p6 = r.find(6);
      ok = ok && r.calls == N_PASS && p6 && !p6->is_reg && p6->loc == NONE;
    }
    check("THE empty-pass contract, swept over K in {0,1,2,3,50}: a "
          "zero-length pass is NEVER assigned a dish -- always "
          "is_register=false, always location uintlen_t(-1), in every "
          "run",
          ok);
  }

  // 8. degenerate shapes for the allocator
  std::printf("\n== 8. degenerate shapes ==\n");
  {
    std::array<std::array<uintlen_t, 3>, 0> none_in{};
    recorder_t r;
    auto a = assign_locations_linear_scan_compact(none_in, 4, r);
    check("empty input: {used=0, spilled=0} and ZERO callbacks",
          a.first == 0 && a.second == 0 && r.calls == 0);
  }
  {
    std::array<std::array<uintlen_t, 3>, 3> empties{{
        {80, 5, 0},
        {81, 6, 0},
        {82, 9, 0},
    }};
    recorder_t r;
    auto a = assign_locations_linear_scan_compact(empties, 2, r);
    bool ok = a.first == 0 && a.second == 0 && r.calls == 3;
    for (uintlen_t i = 0; i < 3; ++i) {
      ok = ok && r.seq[i].src == 80 + i && !r.seq[i].is_reg &&
           r.seq[i].loc == NONE && r.seq[i].regs == 0 && r.seq[i].spills == 0;
    }
    check("three zero-length passes: {0,0}; three spill events "
          "(0,0,src,false,none) -- no dish, and no recording slot either",
          ok);
  }
  {
    std::array<std::array<uintlen_t, 3>, 1> one{{{90, 7, 3}}};
    recorder_t r1;
    auto a1 = assign_locations_linear_scan_compact(one, 1, r1);
    recorder_t r0;
    auto a0 = assign_locations_linear_scan_compact(one, 0, r0);
    check("a single pass [7,3): K=1 -> {1,0} with one register event "
          "(1,0,90,true,0); K=0 -> {0,1} with one spill event "
          "(0,1,90,false,0)",
          a1.first == 1 && a1.second == 0 && r1.calls == 1 &&
              r1.seq[0].is_reg && r1.seq[0].loc == 0 && a0.first == 0 &&
              a0.second == 1 && r0.calls == 1 && !r0.seq[0].is_reg &&
              r0.seq[0].loc == 0);
  }
  {
    recorder_t r;
    auto a = assign_locations_linear_scan_compact(degen, 3, r);
    print_events("degen K=3", r);
    bool ok = a.first == 2 && a.second == 0 && r.calls == 4 &&
              r.seq[0].src == 101 && r.seq[0].is_reg && r.seq[0].loc == 1 &&
              r.seq[1].src == 102 && r.seq[1].is_reg && r.seq[1].loc == 0 &&
              r.seq[2].src == 103 && r.seq[2].is_reg && r.seq[2].loc == 1 &&
              r.seq[3].src == 100 && !r.seq[3].is_reg && r.seq[3].loc == NONE;
    check("the night-shift degen set, K=3: {2,0}; d101=d1 d102=d0 d103=d1 "
          "in the register wave, then the EMPTY d100 spills with none "
          "(4 callbacks although spilled==0)",
          ok);
  }
  {
    recorder_t r;
    auto a = assign_locations_linear_scan_compact(degen, 1, r);
    print_events("degen K=1", r);
    bool ok = a.first == 1 && a.second == 1 && r.calls == 4 &&
              r.seq[0].src == 102 && r.seq[0].is_reg && r.seq[0].loc == 0 &&
              r.seq[1].src == 100 && !r.seq[1].is_reg && r.seq[1].loc == NONE &&
              r.seq[2].src == 101 && !r.seq[2].is_reg && r.seq[2].loc == 0 &&
              r.seq[3].src == 103 && !r.seq[3].is_reg && r.seq[3].loc == 0;
    check("degen K=1: {1,1}; d102 keeps dish 0; d101 [5,6) and d103 [2,5) "
          "SHARE recording slot 0 (they touch at 5); d100 none",
          ok);
  }
  {
    recorder_t r;
    auto a = assign_locations_linear_scan_compact(probe, 1, r);
    print_events("spill-LIFO probe K=1", r);
    bool ok = a.first == 1 && a.second == 2 && r.calls == 5 &&
              r.seq[0].src == 0 && r.seq[0].is_reg && r.seq[0].loc == 0 &&
              r.seq[1].src == 4 && r.seq[1].is_reg && r.seq[1].loc == 0 &&
              r.seq[2].src == 1 && !r.seq[2].is_reg && r.seq[2].loc == 0 &&
              r.seq[3].src == 2 && !r.seq[3].is_reg && r.seq[3].loc == 1 &&
              r.seq[4].src == 3 && !r.seq[4].is_reg && r.seq[4].loc == 1;
    check("the spill-LIFO probe, K=1: {1,2}; registers are passes 0 AND 4 "
          "(both color 0); the spill pass pops slots LIFO: T3 pops slot 1 "
          "(a FIFO recycler would say 0) => slots {0,1,1}",
          ok);
  }

  // 9. the constexpr replay, echoed at runtime
  std::printf("\n== 9. the constexpr replay (static_asserts above, echoed "
              "at runtime) ==\n");
  {
    auto rt = color_timeline<>(ce_trio);
    auto rp = color_timeline<version_t{}, true>(ce_trio);
    check("compile-time == runtime on the trio: both faces color {0,1,0} "
          "count 2 inside the static_asserts and here",
          rt.second == 2 && rt.first == std::vector<uintlen_t>{0, 1, 0} &&
              rp.second == 2 && rp.first == rt.first);
  }
  {
    auto rt = color_timeline<>(ce_cascade);
    auto rp = color_timeline<version_t{}, true>(ce_cascade);
    bool ok = rt.second == 4 && rp.second == 4 && rp.first == rt.first;
    for (uintlen_t k = 0; k < 12; ++k) {
      ok = ok && rt.first[k] == k % 4;
    }
    check("compile-time == runtime on the 12-pass cascade: dish k mod 4, "
          "count 4, both faces",
          ok);
  }
  {
    uintlen_t calls = 0;
    auto a = assign_locations_linear_scan_compact(
        passes, 2,
        [&](uintlen_t, uintlen_t, uintlen_t, bool, uintlen_t) noexcept {
          ++calls;
        });
    check("the allocator replays INSIDE the constant evaluation "
          "(static_assert): used=2, spilled=1, 9 callbacks -- identical "
          "at runtime",
          a.first == 2 && a.second == 1 && calls == 9);
  }
  check("the negative compile-time pin: raw {start,end} pairs "
        "(std::array<uintlen_t,2>) are REJECTED by the usable_type_range "
        "concept -- the timeline type is {start,length} only",
        raw_start_end_rejected);

  std::printf("\n=== dishes: %llu checks, %llu failed ===\n", (ull)g_checks,
              (ull)g_failed);
  return int(g_failed);
}
} // namespace dishes_demo

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : int
// run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) with _ being / -- the
// cmake wrapper ( the generated tus/<slug>.cpp ) calls this face over
// this program 's own run entry ( the historical spelling stays ) .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int run_test_graph_users_usage_dishes(int argc, char **argv) {
  (void)argc;
  (void)argv;
  return dishes_demo::run_dishes();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_GRAPH_USERS_USAGE_DISHES_FILE_
