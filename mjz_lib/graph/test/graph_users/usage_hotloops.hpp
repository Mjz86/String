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
// usage_hotloops.hpp -- a profiler's loop-nesting + control-attribution
// analysis over one hardcoded 9-block CFG, riding graph/loop.hpp + graph/cd.hpp
// (first-time-user driver; every expectation below was hand-derived on paper
// BEFORE the library answers were consulted -- see report_hotloops.md).
//
// the scenario CFG (blocks 0..8; the exact rows are cfg_rows below):
//
//   0:entry -> 1:cond1 --stay--> 2:body_outer -> 3:cond2 --enter-->
//   4:body_inner
//                |                                             |
//                |                                             v
//                |                                        5:inner_latch
//                |                                             |
//                |              (back edge 5->3: the INNER loop)<+
//                |
//                |   3:cond2 --leave--> 6:outer_latch --+
//                |                          ^           |
//                |                          |           |
//                +---stay-------------------+           |
//                |     (back edge 6->1: the OUTER loop)<+
//                |
//                +--exit--> 7:side -> 8:exit   (7 reachable ONLY via that
//                                             branch; it postdominates 1)
//
// hand-derived, all pinned below: back edges 5->3, 6->1; outer loop of 1 =
// {1,2,3,4,5,6} (nest 0); inner loop of 3 = {3,4,5} (nest 1, inside loop 1);
// idom [0,0,1,2,3,4,3,1,7]; ipdom [1,7,3,6,5,3,1,8,8] (ipdom[3]=6, not 1!);
// CD pairs 2->1, 3->1, 6->1, 4->3, 5->3 (nothing depends on 7; 6 is NOT
// dependent on 3); live control for observable {4,8} = {1,3}.
#ifndef MJZ_GRAPH_USERS_USAGE_HOTLOOPS_FILE_
#define MJZ_GRAPH_USERS_USAGE_HOTLOOPS_FILE_

#include "../../cd.hpp"
#include "../../csr.hpp"
#include "../../dom.hpp"
#include "../../loop.hpp"
#include "../../search.hpp"

namespace hotloops_demo {
using namespace mjz;           // the scalars
using namespace mjz::graph_ns; // the graph family

// ------------------------------------------------------------------ scenario
enum : uintlen_t {
  B_entry = 0,   // 0: entry
  B_cond1,       // 1: outer-loop header + branch (stay vs exit-path)
  B_body_outer,  // 2: straight-line outer body
  B_cond2,       // 3: inner-loop header + branch (inner body vs outer latch)
  B_body_inner,  // 4: hot inner body (the profiler sample lands here)
  B_inner_latch, // 5: inner latch; back edge 5->3
  B_outer_latch, // 6: outer latch; back edge 6->1
  B_side,        // 7: side branch; ONLY reachable via cond1's exit branch
  B_exit,        // 8: exit
  B_count
};
inline constexpr uintlen_t N = B_count;
inline constexpr uintlen_t ENTRY = B_entry, EXIT = B_exit;

// per-block successor lists (the CFG rows: where each block branches TO)
inline const std::vector<std::vector<uintlen_t>> cfg_rows{
    {B_cond1},                     // 0 entry
    {B_body_outer, B_side},        // 1 cond1: stay in loop / take exit path
    {B_cond2},                     // 2 body_outer
    {B_body_inner, B_outer_latch}, // 3 cond2: inner body / leave inner loop
    {B_inner_latch},               // 4 body_inner
    {B_cond2},                     // 5 inner latch (back edge 5->3)
    {B_cond1},                     // 6 outer latch (back edge 6->1)
    {B_exit},                      // 7 side branch
    {}};                           // 8 exit

// ------------------------------------------------- hand-pinned expectations
inline constexpr uintlen_t pin_idom[N] = {0, 0, 1, 2, 3, 4, 3, 1, 7};
inline constexpr uintlen_t pin_ipdom[N] = {1, 7, 3, 6, 5, 3, 1, 8, 8};
// pin_dom[v][u]/pin_pdom[v][u]: 1 iff v dominates / post-dominates u
// (hand-derived; row = the (post-)dominator, 3 matrix rows per line)
inline constexpr bool pin_dom[N][N] = {
    {1, 1, 1, 1, 1, 1, 1, 1, 1}, {0, 1, 1, 1, 1, 1, 1, 1, 1},
    {0, 0, 1, 1, 1, 1, 1, 0, 0}, {0, 0, 0, 1, 1, 1, 1, 0, 0},
    {0, 0, 0, 0, 1, 1, 0, 0, 0}, {0, 0, 0, 0, 0, 1, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 1, 0, 0}, {0, 0, 0, 0, 0, 0, 0, 1, 1},
    {0, 0, 0, 0, 0, 0, 0, 0, 1}};
inline constexpr bool pin_pdom[N][N] = {
    {1, 0, 0, 0, 0, 0, 0, 0, 0}, {1, 1, 1, 1, 1, 1, 1, 0, 0},
    {0, 0, 1, 0, 0, 0, 0, 0, 0}, {0, 0, 1, 1, 1, 1, 0, 0, 0},
    {0, 0, 0, 0, 1, 0, 0, 0, 0}, {0, 0, 0, 0, 1, 1, 0, 0, 0},
    {0, 0, 1, 1, 1, 1, 1, 0, 0}, {1, 1, 1, 1, 1, 1, 1, 1, 0},
    {1, 1, 1, 1, 1, 1, 1, 1, 1}};
// control dependences, hand-derived: pin_cd_pairs[k] = {dependent,controller}
inline constexpr uintlen_t pin_cd_pairs[5][2] = {
    {2, 1}, {3, 1}, {6, 1}, {4, 3}, {5, 3}};
// back edges (source,target), hand-derived via "target dominates source"
inline constexpr uintlen_t pin_back_edges[2][2] = {{5, 3}, {6, 1}};
// natural-loop member sets, hand-derived (header-first)
inline constexpr bool pin_loop_outer[N] = {false, true, true,  true, true,
                                           true,  true, false, false};
inline constexpr bool pin_loop_inner[N] = {false, false, false, true, true,
                                           true,  false, false, false};
// nesting outputs of calculate_nesting_of_natural_loop_headers (emit_empty
// face: loop row index == node id), hand-derived:
inline constexpr uintlen_t pin_inner_most[N] = {
    uintlen_t(-1), 1, 1, 3, 3, 3, 1, uintlen_t(-1), uintlen_t(-1)};
inline constexpr uintlen_t pin_nest_of_loop[N] = {0, 0, 0, 1, 0, 0, 0, 0, 0};
inline constexpr uintlen_t pin_outer_most[N] = {0, 1, 2, 1, 4, 5, 6, 7, 8};
// per-block loop depth = walk outer_most from inner_most (hand-derived)
inline constexpr uintlen_t pin_block_depth[N] = {0, 1, 1, 2, 2, 2, 1, 0, 0};

// ------------------------------------------------------------- test plumbing
struct hotloops_report_t {
  uintlen_t fails{};
  uintlen_t total{};
};
inline void check(hotloops_report_t &rep, bool ok, const char *what,
                  const char *detail = "") noexcept {
  ++rep.total;
  rep.fails += !ok;
  std::printf("[%s] check %2u : %s%s%s\n", ok ? "PASS" : "FAIL",
              (unsigned)rep.total, what, *detail ? "  -> " : "", detail);
}
// tiny rotating set formatter (ids here are < 10; up to 10 members printed)
inline const char *fmt_set(const uintlen_t *p, uintlen_t n) noexcept {
  static char buf[12][96];
  static uintlen_t rot{};
  char *w = buf[rot++ % 12];
  *w++ = '{';
  for (uintlen_t i = 0; i < n && i < 10; ++i) {
    if (i)
      *w++ = ',';
    w += std::snprintf(w, 32, "%u", unsigned(p[i]));
  }
  *w++ = '}';
  *w = 0;
  return buf[(rot - 1) % 12];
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
  for (uintlen_t u = 0; u < N; ++u)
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
// every cell of an N x N relation must match the hand pin
inline bool all_pairs(auto &&rel, const bool (&pin)[N][N]) noexcept {
  for (uintlen_t v = 0; v < N; ++v)
    for (uintlen_t u = 0; u < N; ++u)
      if (bool(rel(v, u)) != pin[v][u])
        return false;
  return true;
}

// ---------------------------------------------------------------- the oracle
// my own brute-force machinery, written directly over the hardcoded rows
// (the library only ever sees forests built from them).
// can we walk from -> to without visiting 'avoid'? (avoid==N: block nobody)
inline bool brute_reach(uintlen_t from, uintlen_t to,
                        uintlen_t avoid) noexcept {
  if (from == avoid || to == avoid)
    return false;
  bool seen[N] = {};
  uintlen_t stack[N], top = 0;
  seen[from] = true;
  stack[top++] = from;
  while (top) {
    uintlen_t x = stack[--top];
    if (x == to)
      return true;
    for (uintlen_t y : cfg_rows[x])
      if (y != avoid && !seen[y]) {
        seen[y] = true;
        stack[top++] = y;
      }
  }
  return false;
}
// v dominates u <=> every entry->u path passes v <=> no entry->u path in G-v
inline bool brute_dom(uintlen_t v, uintlen_t u) noexcept {
  return v == u || !brute_reach(ENTRY, u, v);
}
// v post-dominates u <=> (v==u) or (u cannot reach the exit once v removed)
inline bool brute_pdom(uintlen_t v, uintlen_t u) noexcept {
  return v == u || !brute_reach(u, EXIT, v);
}
// the classic definition, implemented directly over the rows: B is
// control-dependent on A iff B!=A, B postdominates some successor of A,
// and B does not postdominate A.
inline bool brute_cd(uintlen_t b, uintlen_t a) noexcept {
  if (b == a || brute_pdom(b, a))
    return false;
  for (uintlen_t s : cfg_rows[a])
    if (brute_pdom(b, s))
      return true;
  return false;
}
// my own natural loops: back edges via brute dominators, then reverse
// reachability from the back-edge sources, blocked at the header.
inline uintlen_t brute_loop(uintlen_t header, uintlen_t *members) noexcept {
  bool in[N] = {};
  uintlen_t n = 0, stack[N], top = 0;
  for (uintlen_t u = 0; u < N; ++u) { // back-edge sources: u->header, hdr dom u
    bool edge = false;
    for (uintlen_t t : cfg_rows[u])
      edge = edge || (t == header);
    if (edge && brute_dom(header, u) && !in[u]) {
      in[u] = true;
      stack[top++] = u;
    }
  }
  if (!top)
    return 0; // not a loop header
  in[header] = true;
  while (top) {
    uintlen_t y = stack[--top];
    for (uintlen_t x = 0; x < N; ++x) // x -> y ?
      for (uintlen_t t : cfg_rows[x])
        if (t == y && x != header && !in[x]) {
          in[x] = true;
          stack[top++] = x;
        }
  }
  for (uintlen_t i = 0; i < N; ++i)
    if (in[i])
      members[n++] = i;
  return n;
}

// ------------------------------------------------------------------ the demo
inline int run_hotloops() noexcept {
  hotloops_report_t rep{};
  std::printf(
      "== hotloops: 9-block CFG, two-level loop nest + side branch ==\n");
  // glue: the CSR containers + the dominator analyses feeding loop.hpp/cd.hpp
  const traversal_result_t<> g = make_basic_forest(cfg_rows);
  const traversal_result_t<> preds = g.make_inv();
  const std::vector<uintlen_t> idoms =
      calculate_dominators_from_entry(ENTRY, g, preds);
  const std::vector<uintlen_t> ipdoms =
      calculate_post_dominators_from_exit(EXIT, g, preds);
  const auto dom_forest =
      make_dominator_forest_given_dominators<version_t{}>(idoms);
  const auto ivs = calculate_dominance_intervals_given_dominators_and_forest(
      dom_forest, idoms); // (begin,end) dominance intervals

  // ---- A. setup sanity + the direction convention, pinned ----------------
  check(rep, g.is_graph() && g.node_count() == N && g.edge_count() == 10,
        "CSR built: 9 nodes, 10 edges, is_graph()");
  {
    const uintlen_t want[4][2] = {{1, 0}, {1, 6}, {3, 2}, {8, 7}};
    bool ok = true;
    for (auto &w : want)
      ok = ok && row_has(preds, w[0], w[1]);
    check(rep, ok, "direction pin: preds rows hold CFG predecessors",
          "preds[1]={0,6} preds[3] contains 2,5 preds[8]={7}");
  }
  {
    bool all = true;
    for (uintlen_t i = 0; i < N; ++i)
      all = all && brute_reach(ENTRY, i, N) && brute_reach(i, EXIT, N);
    check(rep, all, "every block is reached from entry and reaches the exit",
          "(licenses the removal-based pdom oracle)");
  }
  // ---- B. the dominator oracle (dom.hpp + my own) -------------------------
  {
    bool ok = idoms.size() == N;
    for (uintlen_t i = 0; ok && i < N; ++i)
      ok = idoms[i] == pin_idom[i];
    check(rep, ok, "dom.hpp idom array == hand-pinned [0,0,1,2,3,4,3,1,7]");
  }
  {
    auto dominates =
        is_superset_interval_of_fn<version_t{}>(ivs.first, ivs.second);
    check(rep, all_pairs(dominates, pin_dom) && all_pairs(brute_dom, pin_dom),
          "interval dominance == hand sets == brute dominance (81 pairs)");
  }
  { // idom(u) is the deepest strict dominator of u (entry aside)
    bool ok = true;
    for (uintlen_t u = 0; u < N && ok; ++u) {
      if (u == ENTRY) {
        ok = idoms[u] == ENTRY;
        continue;
      }
      ok = idoms[u] != u && brute_dom(idoms[u], u);
      for (uintlen_t w = 0; ok && w < N; ++w)
        if (w != u && brute_dom(w, u))
          ok = brute_dom(w, idoms[u]); // every strict dom dominates idom(u)
    }
    check(rep, ok, "dom.hpp idom is the deepest strict brute dominator");
  }
  // ---- C. natural loops + nesting (loop.hpp) ------------------------------
  const traversal_result_t<> loops =
      calculate_natural_loops_with_header_given_dominance_intervals(
          ivs.first, ivs.second, preds, true);
  {
    bool ok = loops.node_count() == N;
    for (uintlen_t r = 0; ok && r < N; ++r) {
      uintlen_t n = row_size_of(loops, r);
      ok = ok && ((r == B_cond1 || r == B_cond2) ? n > 1 : n == 0);
      if (n) // non-empty rows start with the header (row id == node id)
        ok = ok && *loops.get_row_of(r).begin() == r;
    }
    check(rep, ok,
          "loop.hpp: emit_empty face -> 9 rows, row index == node id,"
          " only headers 1,3 non-empty, header first");
  }
  {
    uintlen_t p0, p1;
    row_prefix_of(loops, B_cond1, p0, p1);
    check(rep,
          p0 == B_cond1 && p1 == B_outer_latch &&
              row_set_is(loops, B_cond1, pin_loop_outer),
          "outer loop of cond1(1): members {1,2,3,4,5,6}, prefix [1|6]",
          fmt_row_of(loops, B_cond1));
  }
  {
    uintlen_t p0, p1;
    row_prefix_of(loops, B_cond2, p0, p1);
    check(rep,
          p0 == B_cond2 && p1 == B_inner_latch &&
              row_set_is(loops, B_cond2, pin_loop_inner),
          "inner loop of cond2(3): members {3,4,5}, prefix [3|5]",
          fmt_row_of(loops, B_cond2));
  }
  { // my own back-edge detection + natural loops, vs loop.hpp
    uintlen_t members[N];
    uintlen_t n1 = brute_loop(B_cond1, members);
    bool ok1 = n1 == 6;
    for (uintlen_t k = 0; k < n1; ++k)
      ok1 = ok1 && pin_loop_outer[members[k]];
    uintlen_t n3 = brute_loop(B_cond2, members);
    bool ok3 = n3 == 3;
    for (uintlen_t k = 0; k < n3; ++k)
      ok3 = ok3 && pin_loop_inner[members[k]];
    bool be_ok = true; // second entry of a header's row == the back-edge source
    for (auto &e : pin_back_edges) {
      uintlen_t p0, p1;
      row_prefix_of(loops, e[1], p0, p1);
      be_ok = be_ok && p1 == e[0] && brute_dom(e[1], e[0]);
    }
    check(rep, ok1 && ok3 && be_ok,
          "oracle: brute back edges {(5->3),(6->1)};"
          " both natural loops agree with loop.hpp rows");
  }
  { // the nesting face
    std::vector<uintlen_t> inner_most(N), outer_most(N), nest_of_loop(N);
    calculate_nesting_of_natural_loop_headers(loops, inner_most, outer_most,
                                              nest_of_loop);
    bool ok = true;
    for (uintlen_t i = 0; i < N; ++i)
      ok = ok && inner_most[i] == pin_inner_most[i] &&
           nest_of_loop[i] == pin_nest_of_loop[i] &&
           outer_most[i] == pin_outer_most[i];
    check(rep, ok,
          "nesting: inner_most=[-,1,1,3,3,3,1,-1,-1];"
          " nest[outer=1]=0, nest[inner=3]=1, outer_most[loop3]=1");
    bool dok = true; // per-block depth: walk outer chain from inner_most
    for (uintlen_t b = 0; b < N; ++b) {
      uintlen_t d = 0, l = inner_most[b];
      if (l != uintlen_t(-1))
        for (++d; outer_most[l] != l; ++d)
          l = outer_most[l];
      dok = dok && d == pin_block_depth[b];
    }
    check(rep, dok, "per-block loop depth == [0,1,1,2,2,2,1,0,0]");
  }
  { // the other knob value: no empty rows, rows only for headers
    const auto loops2 =
        calculate_natural_loops_with_header_given_dominance_intervals(
            ivs.first, ivs.second, preds, false);
    uintlen_t p0, p1, q0, q1;
    row_prefix_of(loops2, 0, p0, p1);
    row_prefix_of(loops2, 1, q0, q1);
    check(rep, loops2.node_count() == 2 && p0 == B_cond1 && q0 == B_cond2,
          "loop.hpp knob: emit_empty=false -> 2 rows [cond1 ...] [cond2 ...]");
  }
  // ---- D. control dependences (cd.hpp) ------------------------------------
  const traversal_result_t<> cd = make_control_dependence_forest(ipdoms, g);
  {
    bool ok = cd.node_count() == N; // cd row b = the controllers of b
    uintlen_t total = 0;
    for (uintlen_t b = 0; b < N; ++b) {
      total += row_size_of(cd, b);
      for (uintlen_t a : cd.get_row_of(b)) {
        bool pinned = false;
        for (auto &p : pin_cd_pairs)
          pinned = pinned || (p[0] == b && p[1] == a);
        ok = ok && pinned;
      }
      if (b != 2 && b != 3 && b != 4 && b != 5 && b != 6)
        ok = ok && row_size_of(cd, b) == 0; // the rest are empty
    }
    check(rep, ok && total == 5,
          "cd.hpp forest: row B = controllers of B =="
          " {2:{1},3:{1},4:{3},5:{3},6:{1}}, rest empty");
  }
  { // brute cross-check of every ordered pair, straight from the definition
    bool ok = true; // brute relation == the 5 hand pairs, nothing else
    for (uintlen_t b = 0; b < N && ok; ++b)
      for (uintlen_t a = 0; a < N; ++a) {
        bool pinned = false;
        for (auto &p : pin_cd_pairs)
          pinned = pinned || (p[0] == b && p[1] == a);
        if (brute_cd(b, a) != pinned) {
          ok = false;
          break;
        }
      }
    bool lib_ok = true; // lib rows == the same 5 pairs
    for (auto &p : pin_cd_pairs)
      lib_ok = lib_ok && row_has(cd, p[0], p[1]);
    uintlen_t libn = 0;
    for (uintlen_t b = 0; b < N; ++b) {
      libn += row_size_of(cd, b);
      for (uintlen_t a : cd.get_row_of(b))
        lib_ok = lib_ok && brute_cd(b, a); // every lib entry is brute-true
    }
    check(rep, ok && lib_ok && libn == 5,
          "oracle: classic CD definition"
          " (postdom-of-successor + not-pdom) == hand pins == cd.hpp,"
          " all 81 ordered pairs");
  }
  { // controllers are branch blocks; single-controller scenario; and the
    // scenario invariant that each controller dominates its dependent
    bool ok = true;
    for (uintlen_t b = 0; b < N; ++b) {
      for (uintlen_t a : cd.get_row_of(b))
        ok = ok && cfg_rows[a].size() >= 2 && brute_dom(a, b);
      ok = ok && row_size_of(cd, b) <= 1;
    }
    check(rep, ok,
          "every controller is a branch block; each dependent has one"
          " controller; each controller dominates its dependent (1 dom 2,3,6;"
          " 3 dom 4,5)");
  }
  { // the two trap pairs a naive pdom analysis gets wrong
    bool ok = !brute_cd(B_side, B_cond1) && !brute_cd(B_outer_latch, B_cond2) &&
              !row_has(cd, B_side, B_cond1) &&
              !row_has(cd, B_outer_latch, B_cond2);
    check(rep, ok,
          "traps: side(7) NOT dep on cond1 (7 pdom 1); outer_latch(6)"
          " NOT dep on cond2 (6 pdom 3)");
  }
  { // the dominator-oracle comparison the scenario asks for
    bool ok = true;
    for (uintlen_t b = 0; b < N; ++b)
      for (uintlen_t a : cd.get_row_of(b)) {
        bool witness = false;
        for (uintlen_t s : cfg_rows[a])
          witness = witness || brute_pdom(b, s);
        ok = ok && witness && !brute_pdom(b, a);
      }
    check(rep, ok,
          "dominator oracle: every CD pair has a postdominated"
          " successor (reachable-from-one-side) and is not itself"
          " postdominated");
  }
  {
    bool ok = ipdoms.size() == N;
    for (uintlen_t i = 0; ok && i < N; ++i)
      ok = ipdoms[i] == pin_ipdom[i];
    check(rep, ok, "dom.hpp ipdom array == hand-pinned [1,7,3,6,5,3,1,8,8]");
    check(rep, all_pairs(brute_pdom, pin_pdom),
          "oracle: brute pdom relation == hand post-dominator sets (81 pairs)");
  }
  // ---- E. sample attribution (the profiler story) -------------------------
  { // walk the CD chain of a sample in body_inner(4) up to the root
    uintlen_t chain[N], n = 0, b = B_body_inner;
    for (;;) {
      uintlen_t next = uintlen_t(-1);
      for (uintlen_t a : cd.get_row_of(b)) {
        next = a; // single-controller scenario
        break;
      }
      if (next == uintlen_t(-1) || n == N)
        break;
      chain[n++] = next;
      b = next;
    }
    check(rep, n == 2 && chain[0] == B_cond2 && chain[1] == B_cond1,
          "attribution: sample in body_inner(4) depends on cond2(3) THEN"
          " cond1(1) -- chain [3,1]",
          fmt_set(chain, n));
  }
  check(rep, row_size_of(cd, B_side) == 0,
        "attribution: sample in side(7) depends on NO branch outcome"
        " (7 postdominates cond1: loop-termination-controlled)");
  // ---- F. live control dependences (the ADCE face) ------------------------
  {
    auto live =
        calculate_live_control_dependences(cd, [](uintlen_t b) noexcept {
          return b == B_body_inner || b == B_exit;
        });
    check(rep, live.size() == 2 && live[0] == B_cond1 && live[1] == B_cond2,
          "live control dependences for observable {body_inner, exit}"
          " == {cond1, cond2}",
          fmt_set(live.data(), uintlen_t(live.size())));
  }
  {
    auto live = calculate_live_control_dependences(
        cd, [](uintlen_t b) noexcept { return b == B_side; });
    check(rep, live.empty(),
          "live control dependences for observable {side}"
          " == {} (the side branch keeps nothing alive)");
  }
  {
    auto live =
        calculate_live_control_dependences(cd, [](uintlen_t b) noexcept {
          return b == B_body_inner || b == B_inner_latch ||
                 b == B_outer_latch || b == B_exit;
        });
    check(rep, live.size() == 2 && live[0] == B_cond1 && live[1] == B_cond2,
          "live control dependences for observable {4,5,6,8} == {1,3}"
          " (adding loop latches keeps the same two branches)",
          fmt_set(live.data(), uintlen_t(live.size())));
  }
  std::printf("RESULT: hotloops %u checks, %u failed -> %s\n",
              (unsigned)rep.total, (unsigned)rep.fails,
              rep.fails ? "FAILURE" : "ALL PINS HOLD");
  return int(rep.fails);
}
} // namespace hotloops_demo
using hotloops_demo::run_hotloops;

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : int
// run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) with _ being / -- the
// cmake wrapper ( the generated tus/<slug>.cpp ) calls this face over
// this program 's own run entry ( the historical spelling stays ) .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int run_test_graph_users_usage_hotloops(int argc, char **argv) {
  (void)argc;
  (void)argv;
  return run_hotloops();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_GRAPH_USERS_USAGE_HOTLOOPS_FILE_
