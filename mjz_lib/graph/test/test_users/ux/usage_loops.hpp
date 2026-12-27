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
// usage_loops.hpp
//
// First-time-user UX driver for the public faces of:
//   mjz_lib/graph/loop.hpp  -> natural-loop discovery + loop nesting
//   mjz_lib/graph/cd.hpp    -> control-dependence forest + live control deps
//
// Written by reading ONLY the headers themselves (plus their include chains).
// Graphs are hand-built CSR "rows of targets"; the dominance tables (Euler
// pre/post numbering of the dominator tree, cf. is_superset_interval_of_fn in
// base.hpp) and all expected outputs are hand-computed on paper.
//
// Everything here is `inline` (the header may be included from several TUs).

#ifndef MJZ_UX_LOOPS_USAGE_FILE_
#define MJZ_UX_LOOPS_USAGE_FILE_

// std::sort
// std::printf
// std::vector

// True-relative includes from mjz_lib/test_users/ux/ :
#include "../../../cd.hpp"   // control dependence + live control deps
#include "../../../csr.hpp"  // make_basic_forest / basic_forest_t row access
#include "../../../loop.hpp" // natural loops + nesting

namespace ux_loops_ns {

using mjz::graph_ns::uintlen_t;

// The loop.hpp / cd.hpp faces take a `version_t version_v` non-type template
// parameter with NO default, so a first-time user must spell one out.
// `version_t{}` is the default used everywhere else in the library headers,
// so that is the spelling a newcomer discovers by imitation:
inline constexpr mjz::graph_ns::version_t ux_v{};

using forest_t = mjz::graph_ns::traversal_result_t<ux_v>;

// ---- CSR forest from rows of targets ----
inline forest_t make_forest(const std::vector<std::vector<uintlen_t>> &rows) {
  return mjz::graph_ns::make_basic_forest<ux_v>(rows);
}

// ---- check bookkeeping ----
struct ux_log_t {
  unsigned passed = 0;
  unsigned failed = 0;
};

inline void ux_check(ux_log_t &log, bool ok, const char *what) {
  if (ok) {
    log.passed++;
  } else {
    log.failed++;
  }
  std::printf("[%s] check %u: %s\n", ok ? "PASS" : "FAIL",
              log.passed + log.failed, what);
}

// ---- row helpers (rows of a basic_forest_t via get_toes_of) ----
inline std::vector<uintlen_t> sorted_row(const forest_t &f, uintlen_t i) {
  std::vector<uintlen_t> out{};
  for (uintlen_t m : f.get_toes_of(i)) {
    out.push_back(m);
  }
  std::sort(out.begin(), out.end());
  return out;
}

inline bool row_is(const forest_t &f, uintlen_t i,
                   std::vector<uintlen_t> want) {
  std::sort(want.begin(), want.end());
  return sorted_row(f, i) == want;
}

inline bool row_is_empty(const forest_t &f, uintlen_t i) {
  return f.get_toes_of(i).empty();
}

// =====================================================================
// loop.hpp face 1:
//   calculate_natural_loops_with_header_given_dominance_intervals
//
// Inputs discovered from the header: two index ranges holding the begin/end
// of a dominator-tree Euler interval per node (interval containment ==
// dominance, cf. is_superset_interval_of_fn in base.hpp), a predecessors
// forest, and a bool "emit_the_empty_loop_for_non_header_block".
// =====================================================================
inline void drive_loop_discovery(ux_log_t &log) {
  // CFG A:  0->1 ; 1->{2,4} ; 2->3 ; 3->{1,4} ; 4->5 ; 5 = exit.
  // Back edge 3->1.  Natural loop of header 1 = {1,2,3}.
  const std::vector<std::vector<uintlen_t>> preds = {
      {},     // preds of 0
      {0, 3}, // preds of 1   (3->1 is the back edge)
      {1},    // preds of 2
      {2},    // preds of 3
      {1, 3}, // preds of 4
      {4},    // preds of 5
  };
  // dominator tree: 0->{1}, 1->{2,4}, 2->{3}, 4->{5};
  // hand-computed Euler (pre-entry / post-exit) numbering of that tree:
  const std::vector<uintlen_t> dom_begin = {1, 2, 3, 4, 7, 8};
  const std::vector<uintlen_t> dom_end = {12, 11, 6, 5, 10, 9};
  const auto preds_forest = make_forest(preds);

  // First call spelled with the literal version value (the verbose way):
  const auto loops = mjz::graph_ns::
      calculate_natural_loops_with_header_given_dominance_intervals<
          mjz::graph_ns::version_t{}>(dom_begin, dom_end, preds_forest, true);

  ux_check(log, loops.node_count() == 6,
           "emit_empty=true: one row per node (6 rows for 6 nodes)");
  ux_check(log, row_is(loops, 1, {1, 2, 3}),
           "natural loop of header 1 = {1,2,3} (incl. back-edge pred 3)");
  ux_check(log,
           !loops.get_toes_of(1).empty() && *loops.get_toes_of(1).begin() == 1,
           "a loop row starts with its header (row 1 starts with 1)");
  ux_check(log,
           row_is_empty(loops, 0) && row_is_empty(loops, 2) &&
               row_is_empty(loops, 3) && row_is_empty(loops, 4) &&
               row_is_empty(loops, 5),
           "non-header nodes 0,2,3,4,5 have empty loop rows");

  const auto loops_no_empty = mjz::graph_ns::
      calculate_natural_loops_with_header_given_dominance_intervals<ux_v>(
          dom_begin, dom_end, preds_forest, false);
  ux_check(log, loops_no_empty.node_count() == 1,
           "emit_empty=false: rows only for loop headers (1 row)");
  ux_check(log,
           row_is(loops_no_empty, 0, {1, 2, 3}) &&
               !loops_no_empty.get_toes_of(0).empty() &&
               *loops_no_empty.get_toes_of(0).begin() == 1,
           "emit_empty=false: row 0 = {1,2,3}, header 1 first");
}

// ---- degenerate shapes for loop.hpp face 1 ----
inline void drive_loop_degenerates(ux_log_t &log) {
  { // empty graph
    const std::vector<std::vector<uintlen_t>> no_preds = {};
    const std::vector<uintlen_t> no_begin = {};
    const std::vector<uintlen_t> no_end = {};
    const auto loops = mjz::graph_ns::
        calculate_natural_loops_with_header_given_dominance_intervals<ux_v>(
            no_begin, no_end, make_forest(no_preds), true);
    ux_check(log, loops.node_count() == 0,
             "empty graph: zero loop rows, no crash");
  }
  { // lone node, no edges
    const std::vector<std::vector<uintlen_t>> preds = {{}};
    const std::vector<uintlen_t> dom_begin = {1};
    const std::vector<uintlen_t> dom_end = {2};
    const auto loops = mjz::graph_ns::
        calculate_natural_loops_with_header_given_dominance_intervals<ux_v>(
            dom_begin, dom_end, make_forest(preds), true);
    ux_check(log, loops.node_count() == 1 && row_is_empty(loops, 0),
             "lone node: one empty loop row, no crash");
  }
  { // single node with a self-loop
    const std::vector<std::vector<uintlen_t>> preds = {{0}};
    const std::vector<uintlen_t> dom_begin = {1};
    const std::vector<uintlen_t> dom_end = {2};
    const auto loops = mjz::graph_ns::
        calculate_natural_loops_with_header_given_dominance_intervals<ux_v>(
            dom_begin, dom_end, make_forest(preds), true);
    ux_check(log, row_is(loops, 0, {0}),
             "self-loop: natural loop of header 0 = {0}");
  }
}

// =====================================================================
// loop.hpp face 2: calculate_nesting_of_natural_loop_headers
// Out-params discovered from the header: inner_most_loops (per block),
// outer_most_loop_of_loop and uninit_nest_of_loop (per loop row).
// =====================================================================
inline void drive_loop_nesting(ux_log_t &log) {
  // CFG B (double loop):
  //   0->1 ; 1->{2,7} ; 2->3 ; 3->{4,6} ; 4->5 ; 5->3 ; 6->1 ; 7 = exit.
  // Outer loop header 1 = {1..6}; inner loop header 3 = {3,4,5}.
  const std::vector<std::vector<uintlen_t>> preds = {
      {},     // preds of 0
      {0, 6}, // preds of 1  (6->1 back edge)
      {1},    // preds of 2
      {2, 5}, // preds of 3  (5->3 back edge)
      {3},    // preds of 4
      {4},    // preds of 5
      {3},    // preds of 6
      {1},    // preds of 7
  };
  // dominator tree: 0->{1}, 1->{2,7}, 2->{3}, 3->{4,6}, 4->{5};
  // hand-computed Euler numbering:
  const std::vector<uintlen_t> dom_begin = {1, 2, 3, 4, 5, 6, 9, 13};
  const std::vector<uintlen_t> dom_end = {16, 15, 12, 11, 8, 7, 10, 14};
  const auto preds_forest = make_forest(preds);
  const auto loops = mjz::graph_ns::
      calculate_natural_loops_with_header_given_dominance_intervals<ux_v>(
          dom_begin, dom_end, preds_forest, true);

  ux_check(log, row_is(loops, 1, {1, 2, 3, 4, 5, 6}),
           "nested loops: outer loop of header 1 = {1,2,3,4,5,6}");
  ux_check(log, row_is(loops, 3, {3, 4, 5}),
           "nested loops: inner loop of header 3 = {3,4,5}");
  bool only_headers = loops.node_count() == 8;
  for (uintlen_t i = 0; i < loops.node_count(); ++i) {
    if (i != 1 && i != 3) {
      only_headers = only_headers && row_is_empty(loops, i);
    }
  }
  ux_check(log, only_headers,
           "nested loops: only headers 1,3 have non-empty rows (8 nodes)");

  std::vector<uintlen_t> inner_most(8, 0);
  std::vector<uintlen_t> outer_most(8, 0);
  std::vector<uintlen_t> nest(8, 0);
  mjz::graph_ns::calculate_nesting_of_natural_loop_headers<ux_v>(
      loops, inner_most, outer_most, nest);

  const std::vector<uintlen_t> want_inner = {uintlen_t(-1), 1, 1, 3, 3, 3, 1,
                                             uintlen_t(-1)};
  ux_check(log, inner_most == want_inner,
           "nesting: innermost loop per block = [-1,1,1,3,3,3,1,-1]");
  ux_check(log,
           nest[1] == 0 && nest[3] == 1 && nest[0] == 0 && nest[2] == 0 &&
               nest[4] == 0 && nest[5] == 0 && nest[6] == 0 && nest[7] == 0,
           "nesting: depth of outer loop = 0, inner loop = 1");
  bool outer_ok = outer_most[3] == 1 && outer_most[1] == 1;
  for (uintlen_t i = 0; i < 8; ++i) {
    if (i != 3) {
      outer_ok = outer_ok && outer_most[i] == i;
    }
  }
  ux_check(log, outer_ok,
           "nesting: outermost of inner loop = loop of header 1; all others "
           "are their own outermost");
}

// The same nesting face driven on the emit_empty=false forest: loop indices
// are then ROW indices (0..loop_count-1), not node indices -- an easy trap.
inline void drive_loop_nesting_compact(ux_log_t &log) {
  const std::vector<std::vector<uintlen_t>> preds = {
      {}, {0, 6}, {1}, {2, 5}, {3}, {4}, {3}, {1},
  };
  const std::vector<uintlen_t> dom_begin = {1, 2, 3, 4, 5, 6, 9, 13};
  const std::vector<uintlen_t> dom_end = {16, 15, 12, 11, 8, 7, 10, 14};
  const auto loops = mjz::graph_ns::
      calculate_natural_loops_with_header_given_dominance_intervals<ux_v>(
          dom_begin, dom_end, make_forest(preds), false);
  ux_check(log, loops.node_count() == 2,
           "emit_empty=false forest has 2 loop rows (outer, inner)");

  std::vector<uintlen_t> inner_most(8, 0);
  std::vector<uintlen_t> outer_most(2, 0);
  std::vector<uintlen_t> nest(2, 0);
  mjz::graph_ns::calculate_nesting_of_natural_loop_headers<ux_v>(
      loops, inner_most, outer_most, nest);

  const std::vector<uintlen_t> want_inner = {uintlen_t(-1), 0, 0, 1, 1, 1, 0,
                                             uintlen_t(-1)};
  ux_check(log, inner_most == want_inner,
           "nesting on header-only rows: innermost per block uses ROW "
           "indices [-1,0,0,1,1,1,0,-1]");
  ux_check(log, nest[0] == 0 && nest[1] == 1 && outer_most[1] == 0,
           "nesting on header-only rows: inner row's outermost is row 0");
}

// =====================================================================
// cd.hpp face 1: make_control_dependence_forest
// Inputs discovered from the header: immediate post-dominators (index range;
// uintlen_t(-1) means "no entry" per the cryptic header comment) and a
// successors forest.  Result rows hold, per block, its CONTROLLERS.
// =====================================================================
inline forest_t make_diamond_cd_forest() {
  // Diamond:  0->1 ; 1->{2,3} ; 2->4 ; 3->4 ; 4 = exit.
  const std::vector<std::vector<uintlen_t>> succs = {
      {1}, {2, 3}, {4}, {4}, {},
  };
  // hand-computed immediate post-dominators (exit 4 is the pdom-tree root):
  const std::vector<uintlen_t> ipdom = {1, 4, 4, 4, 4};
  return mjz::graph_ns::make_control_dependence_forest<ux_v>(
      ipdom, make_forest(succs));
}

inline forest_t make_g2_cd_forest() {
  // G2 (if inside a loop):
  //   0->1 ; 1->{2,6} ; 2->{3,4} ; 3->5 ; 4->5 ; 5->{1,6} ; 6 = exit.
  const std::vector<std::vector<uintlen_t>> succs = {
      {1}, {2, 6}, {3, 4}, {5}, {5}, {1, 6}, {},
  };
  // hand-computed immediate post-dominators:
  const std::vector<uintlen_t> ipdom = {1, 6, 5, 5, 5, 6, 6};
  return mjz::graph_ns::make_control_dependence_forest<ux_v>(
      ipdom, make_forest(succs));
}

inline void drive_control_dependence(ux_log_t &log) {
  const auto cd = make_diamond_cd_forest();
  ux_check(log, cd.node_count() == 5,
           "cd forest: one row per block (5 rows for 5 blocks)");
  ux_check(log, row_is(cd, 2, {1}),
           "diamond: block 2 is control-dependent on 1 (row 2 = {1})");
  ux_check(log, row_is(cd, 3, {1}),
           "diamond: block 3 is control-dependent on 1 (row 3 = {1})");
  ux_check(log,
           row_is_empty(cd, 0) && row_is_empty(cd, 1) && row_is_empty(cd, 4),
           "diamond: entry 0, branch 1 and exit 4 have no controllers");

  // ipdom == uintlen_t(-1) semantics: such a dependent's control edges are
  // dropped (the -1 entry itself never reaches the keep-predicate as a
  // controller).
  const std::vector<std::vector<uintlen_t>> succs = {
      {1}, {2, 3}, {4}, {4}, {},
  };
  const std::vector<uintlen_t> ipdom_v2 = {1, 4, uintlen_t(-1), 4, 4};
  const auto cd_v2 = mjz::graph_ns::make_control_dependence_forest<ux_v>(
      ipdom_v2, make_forest(succs));
  ux_check(log, row_is_empty(cd_v2, 2) && row_is(cd_v2, 3, {1}),
           "ipdom==-1: dependent 2 dropped, block 3 still dependent on 1");
}

inline void drive_control_dependence_loop(ux_log_t &log) {
  const auto cd = make_g2_cd_forest();
  ux_check(log, row_is(cd, 1, {5}),
           "if-in-loop: loop header 1 is controlled by loop-exit branch 5");
  ux_check(log, row_is(cd, 2, {1}) && row_is(cd, 5, {1}),
           "if-in-loop: blocks 2 and 5 are controlled by 1");
  ux_check(log, row_is(cd, 3, {2}) && row_is(cd, 4, {2}),
           "if-in-loop: then/else blocks 3,4 are controlled by 2");
  ux_check(log, row_is_empty(cd, 0) && row_is_empty(cd, 6),
           "if-in-loop: entry 0 and exit 6 have no controllers");
}

// ---- degenerate shapes for cd.hpp face 1 ----
inline void drive_cd_degenerates(ux_log_t &log) {
  { // empty graph
    const std::vector<std::vector<uintlen_t>> no_succs = {};
    const std::vector<uintlen_t> no_ipdom = {};
    const auto cd = mjz::graph_ns::make_control_dependence_forest<ux_v>(
        no_ipdom, make_forest(no_succs));
    ux_check(log, cd.node_count() == 0,
             "cd: empty graph -> zero rows, no crash");
  }
  { // lone node (entry == exit)
    const std::vector<std::vector<uintlen_t>> succs = {{}};
    const std::vector<uintlen_t> ipdom = {0};
    const auto cd = mjz::graph_ns::make_control_dependence_forest<ux_v>(
        ipdom, make_forest(succs));
    ux_check(log, cd.node_count() == 1 && row_is_empty(cd, 0),
             "cd: lone node -> one empty row, no crash");
  }
}

// =====================================================================
// cd.hpp face 2: calculate_live_control_dependences
// Inputs discovered from the header: the cd forest (rows = controllers per
// block) and an `is_observable(block)` predicate (noexcept -> bool).
// Result: the transitive controllers of the observable blocks.
// =====================================================================
inline void drive_live_control_dependence(ux_log_t &log) {
  const auto cd = make_g2_cd_forest();
  { // observable = {3}
    bool obs[7] = {};
    obs[3] = true;
    const auto live = mjz::graph_ns::calculate_live_control_dependences<ux_v>(
        cd, [&obs](uintlen_t b) noexcept -> bool { return obs[b]; });
    const std::vector<uintlen_t> want = {1, 2, 5};
    ux_check(log, live == want,
             "live CD: observable {3} -> transitive controllers {1,2,5}");
  }
  { // observable = {2}
    bool obs[7] = {};
    obs[2] = true;
    const auto live = mjz::graph_ns::calculate_live_control_dependences<ux_v>(
        cd, [&obs](uintlen_t b) noexcept -> bool { return obs[b]; });
    const std::vector<uintlen_t> want = {1, 5};
    ux_check(log, live == want, "live CD: observable {2} -> {1,5}");
  }
  { // observable = {6} (the exit)
    bool obs[7] = {};
    obs[6] = true;
    const auto live = mjz::graph_ns::calculate_live_control_dependences<ux_v>(
        cd, [&obs](uintlen_t b) noexcept -> bool { return obs[b]; });
    ux_check(log, live.empty(), "live CD: observable exit {6} -> empty");
  }
  { // nothing observable
    bool obs[7] = {};
    const auto live = mjz::graph_ns::calculate_live_control_dependences<ux_v>(
        cd, [&obs](uintlen_t b) noexcept -> bool { return obs[b]; });
    ux_check(log, live.empty(), "live CD: nothing observable -> empty");
  }
  { // diamond, observable = {2}
    bool obs[5] = {};
    obs[2] = true;
    const auto live = mjz::graph_ns::calculate_live_control_dependences<ux_v>(
        make_diamond_cd_forest(),
        [&obs](uintlen_t b) noexcept -> bool { return obs[b]; });
    const std::vector<uintlen_t> want = {1};
    ux_check(log, live == want, "live CD (diamond): observable {2} -> {1}");
  }
}

inline int ux_loops() {
  ux_log_t log{};
  drive_loop_discovery(log);
  drive_loop_degenerates(log);
  drive_loop_nesting(log);
  drive_loop_nesting_compact(log);
  drive_control_dependence(log);
  drive_control_dependence_loop(log);
  drive_cd_degenerates(log);
  drive_live_control_dependence(log);
  const unsigned total = log.passed + log.failed;
  std::printf("ux_loops: %u/%u checks passed, %u failed\n", log.passed, total,
              log.failed);
  return int(log.failed);
}

} // namespace ux_loops_ns

using ux_loops_ns::ux_loops;

#endif // MJZ_UX_LOOPS_USAGE_FILE_
