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
// usage_wordmine.hpp -- PROJECT 4 : the staircase mine -- the game that
// RIDES THE NEW FACE . the vein is the staircase family ( one impure
// head , the handle of live one-arg defs , the rungs X_i = f ( H1 , H_i )
// ) : every rung 's word-target IS H1 ( the idom contract ) while the
// eager walk still descends the whole handle below the floor -- the
// QUADRATIC bill , m ( m + 1 ) / 2 hops exactly , the lower-bound exhibit
// ( the proof in complexity_bonus.md ) . the miners bill three crews :
// the shovels ( the eager re-walk ) , the walkie-talkies ( the df face '
// s one-step band climbs ) and the crane -- update_opeartion_egare_lift
// , the new df-band face computed with idom-tree binary lifting + the
// heavy-light segment tree : every band answered in O ( log^2 ) cells ,
// the words landing IDENTICALLY ( the fuzz differential vs make ( ) +
// the independent CHK/jacobi oracle ) .
#ifndef MJZ_TUI_SSA_COMP_agent_b_wordmine_FILE_
#define MJZ_TUI_SSA_COMP_agent_b_wordmine_FILE_
#include "agent_b_bits_.hpp"
#include "agent_b_lift_.hpp"
#include <algorithm>
#include <array>

namespace mjz::graph_ns::test_ns {

// the pinned staircase m=8 words ( op , target ) .
inline constexpr std::array<std::array<uintlen_t, 2>, 16> agent_b_mine_words_ =
    {{
        {{0, 0}},
        {{1, 0}},
        {{2, 1}},
        {{1, 2}},
        {{2, 3}},
        {{1, 4}},
        {{2, 5}},
        {{1, 6}},
        {{6, 1}},
        {{7, 1}},
        {{6, 1}},
        {{7, 1}},
        {{6, 1}},
        {{7, 1}},
        {{6, 1}},
        {{5, 1}},
    }};

// the digs ( the vein sizes per frame ) .
inline constexpr std::array<uintlen_t, 10> agent_b_mine_digs_ = {
    2, 3, 4, 6, 8, 10, 12, 16, 20, 24};

// one dig 's bill ( measured , not estimated ) .
struct agent_b_bill_t_ {
  uintlen_t m{};
  uint64_t eager{}; // the shovel hops ( the honest eager replica )
  uint64_t df{};    // the walkie climbs ( the df-equivalent bands )
  uint64_t lift{};  // the crane cells ( the lift face )
  bool same_words{};
};

inline agent_b_bill_t_ agent_b_mine_bill_(uintlen_t m) noexcept {
  agent_b_bill_t_ b{};
  b.m = m;
  const agent_b_draw_t_ st_case = agent_b_staircase_(m);
  const auto args = make_basic_forest<version_t{}>(st_case.rows);
  const agent_b_draft_t base = agent_b_draft_t::make(args, st_case.seeds);
  agent_b_lift_stats_t_ st{};
  const agent_b_draft_t lift =
      agent_b_make_eager_lift_(st_case.rows, st_case.seeds, &st);
  b.same_words = lift.analysis_of_def == base.analysis_of_def;
  agent_b_draft_t copy{base};
  b.eager = agent_b_eager_hops_(copy);
  b.df = st.hops;
  b.lift = st.cells;
  return b;
}

// ------------------------------------------------------------- facts --
inline int agent_b_wordmine_facts_(uintlen_t &pass, uintlen_t &fail) {
  const char *proj = "wordmine";
  // the pinned m=8 staircase words .
  {
    const agent_b_draw_t_ st = agent_b_staircase_(8);
    const auto args = make_basic_forest<version_t{}>(st.rows);
    const agent_b_draft_t r = agent_b_draft_t::make(args, st.seeds);
    const std::vector<uintlen_t> bid = agent_b_brute_idoms_(st.rows, st.seeds);
    const std::vector<agent_b_def_t> want =
        agent_b_brute_words_(st.rows, st.seeds, bid);
    static const char *const name[16] = {
        "ashhead", "H1",     "H2",     "H3",     "H4",     "H5",
        "H6",      "H7",     "rung-1", "rung-2", "rung-3", "rung-4",
        "rung-5",  "rung-6", "rung-7", "rung-8"};
    static const char *const verdict[16] = {
        "stays ash @0", "sum @0",
        "scale @1",     "sum @2",
        "scale @3",     "sum @4",
        "scale @5",     "sum @6",
        "poly @H1",     "starmetal @H1",
        "poly @H1",     "starmetal @H1",
        "poly @H1",     "starmetal @H1",
        "poly @H1",     "choose @H1 ( the target-arg exclusion )"};
    for (uintlen_t d = 0; d < 16; ++d) {
      const bool ok = r.analysis_of_def[size_t(d)].op() ==
                          agent_b_op_t(agent_b_mine_words_[size_t(d)][0]) &&
                      r.analysis_of_def[size_t(d)].target() ==
                          agent_b_mine_words_[size_t(d)][1];
      std::string desc = "the ";
      desc += name[size_t(d)];
      desc += " lands ";
      desc += verdict[size_t(d)];
      agent_b_fact_(proj, ok, desc.c_str(), pass, fail);
    }
    agent_b_fact_(proj, r.analysis_of_def == want,
                  "the staircase words equal the independent oracle", pass,
                  fail);
    agent_b_fact_(proj, r.total_nonconst_count == 16,
                  "all 16 staircase words are non-constlike", pass, fail);
    // every rung hangs off H1
    {
      bool ok = true;
      for (uintlen_t j = 0; j < 8; ++j)
        if (r.analysis_of_def[size_t(8 + j)].target() != 1)
          ok = false;
      agent_b_fact_(proj, ok,
                    "every rung's word-target IS H1 ( the idom contract )",
                    pass, fail);
    }
    // the rung op ladder : poly , starmetal alternating
    {
      bool ok = true;
      for (uintlen_t j = 0; j < 7; ++j)
        if (r.analysis_of_def[size_t(8 + j)].op() !=
            agent_b_op_t(j & 1 ? 7 : 6))
          ok = false;
      agent_b_fact_(proj, ok,
                    "the rungs alternate poly / starmetal ( the handle "
                    "join climbing )",
                    pass, fail);
    }
    // the last rung : both args are the target -- no join at all
    agent_b_fact_(proj,
                  r.analysis_of_def[15] == agent_b_def_t::make_select_merge(1),
                  "the last rung keeps its choose ( both args ARE the "
                  "target : the parameter exclusion )",
                  pass, fail);
  }
  // the bills : the exact quadratic shovel bill + the crane 's cut .
  {
    bool ok = true;
    uint64_t last_lift = 0, last_eager = 0;
    const uintlen_t sizes[6] = {8, 16, 24, 32, 48, 64};
    for (const uintlen_t m : sizes) {
      const agent_b_bill_t_ b = agent_b_mine_bill_(m);
      if (b.eager != uint64_t(m) * (m + 1) / 2)
        ok = false;
      if (!b.same_words)
        ok = false;
      if (b.lift >= b.eager)
        ok = false;
      last_lift = b.lift;
      last_eager = b.eager;
    }
    agent_b_fact_(proj, ok,
                  "the shovel bill is exactly m(m+1)/2 hops at m=8..64 , "
                  "the crane pays less at every size",
                  pass, fail);
    agent_b_fact_(proj, last_eager == 2080 && last_lift <= 520,
                  "the m=64 bill: 2080 shovel hops vs <=520 crane cells", pass,
                  fail);
  }
  // the 8-face confluence on the staircase ( the lift face included )
  {
    const agent_b_draw_t_ st = agent_b_staircase_(12);
    const auto args = make_basic_forest<version_t{}>(st.rows);
    const agent_b_draft_t r = agent_b_draft_t::make(args, st.seeds);
    bool ok = agent_b_draft_t::make_eager(args, st.seeds).analysis_of_def ==
              r.analysis_of_def;
    ok = ok &&
         agent_b_draft_t::make_eager_levels(args, st.seeds).analysis_of_def ==
             r.analysis_of_def;
    ok = ok &&
         agent_b_draft_t::make_eager_memo(args, st.seeds).analysis_of_def ==
             r.analysis_of_def;
    ok = ok &&
         agent_b_draft_t::make_eager_loop(args, st.seeds).analysis_of_def ==
             r.analysis_of_def;
    ok = ok && agent_b_draft_t::make_eager_dp(args, st.seeds).analysis_of_def ==
                   r.analysis_of_def;
    ok = ok && agent_b_draft_t::make_eager_df(args, st.seeds).analysis_of_def ==
                   r.analysis_of_def;
    ok = ok && agent_b_make_eager_lift_(st.rows, st.seeds).analysis_of_def ==
                   r.analysis_of_def;
    agent_b_fact_(proj, ok,
                  "the m=12 staircase: all 8 faces incl the lift land the "
                  "identical words",
                  pass, fail);
  }
  // the no-op valve : the lift sweep at the fixpoint raises nothing
  {
    const agent_b_draw_t_ st = agent_b_staircase_(10);
    agent_b_draft_t r = agent_b_make_eager_lift_(st.rows, st.seeds);
    const uintlen_t raised = agent_b_update_opeartion_egare_lift(r, nullptr);
    agent_b_fact_(proj, raised == 0,
                  "the lift sweep at the fixpoint is a no-op ( 0 raises )",
                  pass, fail);
  }
  return 0;
}

// ------------------------------------------------------------- fuzz --
inline int agent_b_wordmine_fuzz_() {
  const char *proj = "wordmine";
  uint64_t checks = 0, fails = 0;
  agent_b_lcg_t_ lcg{};
  for (int draw = 0; draw < 380; ++draw) {
    const agent_b_draw_t_ d = agent_b_draw_(lcg, 16);
    const auto args = make_basic_forest<version_t{}>(d.rows);
    const agent_b_draft_t r = agent_b_draft_t::make(args, d.seeds);
    const std::vector<uintlen_t> bid = agent_b_brute_idoms_(d.rows, d.seeds);
    const std::vector<agent_b_def_t> want =
        agent_b_brute_words_(d.rows, d.seeds, bid);
    if (r.analysis_of_def != want) {
      ++fails;
      if (fails < 4)
        std::printf("%s: fuzz words divergence at draw %d\n", proj, draw);
    }
    ++checks;
    // the 7 kernel reflections + the lift face
    if (agent_b_draft_t::make_eager(args, d.seeds).analysis_of_def !=
        r.analysis_of_def)
      ++fails;
    ++checks;
    if (agent_b_draft_t::make_eager_levels(args, d.seeds).analysis_of_def !=
        r.analysis_of_def)
      ++fails;
    ++checks;
    if (agent_b_draft_t::make_eager_memo(args, d.seeds).analysis_of_def !=
        r.analysis_of_def)
      ++fails;
    ++checks;
    if (agent_b_draft_t::make_eager_loop(args, d.seeds).analysis_of_def !=
        r.analysis_of_def)
      ++fails;
    ++checks;
    if (agent_b_draft_t::make_eager_dp(args, d.seeds).analysis_of_def !=
        r.analysis_of_def)
      ++fails;
    ++checks;
    if (agent_b_draft_t::make_eager_df(args, d.seeds).analysis_of_def !=
        r.analysis_of_def)
      ++fails;
    ++checks;
    if (agent_b_make_eager_lift_(d.rows, d.seeds).analysis_of_def !=
        r.analysis_of_def) {
      ++fails;
      if (fails < 8)
        std::printf("%s: fuzz lift divergence at draw %d\n", proj, draw);
    }
    ++checks;
  }
  // the staircase sweep : the exact bills + the words equality
  {
    const uintlen_t sizes[7] = {4, 8, 12, 16, 20, 24, 32};
    for (const uintlen_t m : sizes) {
      const agent_b_bill_t_ b = agent_b_mine_bill_(m);
      if (b.eager != uint64_t(m) * (m + 1) / 2 || !b.same_words)
        ++fails;
      ++checks;
      if (m >= 8 && b.lift >= b.eager)
        ++fails;
      ++checks;
    }
  }
  agent_b_fuzz_(proj, checks, fails);
  return int(fails != 0);
}

// ------------------------------------------------------------ frames --
inline void tui_wordmine_frame(uintlen_t frame, std::string &out) noexcept {
  if (frame > 11)
    frame = 11;
  static const char *const handle_op[2] = {"sum  ", "scale"};
  const uintlen_t m = frame <= 10 ? agent_b_mine_digs_[size_t(frame)] : 24;
  const agent_b_bill_t_ bill = agent_b_mine_bill_(m);
  const char *act = "MAP";
  if (frame >= 1 && frame <= 10)
    act = "DIG";
  else if (frame == 11)
    act = "MOTHERLODE";
  std::array<std::string, 24> left{}, right{};
  left[0] = "WORDMINE == the staircase mine";
  right[0] = "[frame ";
  right[0] += agent_b_num_(frame);
  right[0] += "/12]";
  left[1] = "the vein: handle + rungs off H1";
  right[1] = "the quadratic vein";
  left[2] = "+---- THE VEIN ( m=";
  left[2] += agent_b_num_(m);
  left[2] += " ) ----:";
  right[2] = "act: ";
  right[2] += act;
  right[3] = "THE BILL:";
  // the staircase drawing : the handle H1..H9 + the rung bar at H1
  {
    const uintlen_t show = m < 9 ? m : 9;
    left[3] = " H1 sum  +== the rung bar: X1..X";
    left[3] += agent_b_num_(m);
    left[3] += " hang here";
    for (uintlen_t i = 1; i < show; ++i) {
      std::string ln = " H";
      ln += agent_b_num_(i + 1);
      ln += " ";
      ln += handle_op[i & 1];
      while (ln.size() < 11 + i)
        ln += " ";
      ln += "|";
      left[3 + i] = ln;
    }
  }
  {
    std::string ln = " X1..X";
    ln += agent_b_num_(m);
    ln += " = f ( H1 , H_i ) : every";
    left[12] = ln;
    left[13] = " rung's word-target IS H1 .";
  }
  left[14] = "+---- the shift bill ----:";
  left[15] = " shovels ( eager walk ): ";
  left[15] += agent_b_num_(bill.eager);
  left[15] += " hops";
  left[16] = " walkie ( df bands ): ";
  left[16] += agent_b_num_(bill.df);
  left[16] += " climbs";
  left[17] = " crane ( lift cells ): ";
  left[17] += agent_b_num_(bill.lift);
  left[17] += " cells";
  left[18] = " the crane pays 1 cell for";
  left[19] = " what costs the shovels a";
  left[20] = " whole handle descent .";
  if (frame == 0)
    left[21] = " MAP studied. dig at frame 1";
  else if (frame <= 10) {
    left[21] = " DIG act, m=";
    left[21] += agent_b_num_(m);
  } else
    left[21] = " == the motherlode ==";
  left[22] = " the eager bill is m(m+1)/2";
  left[23] = " wordmine: the deep vein crew";

  // the right pane : the bill log
  if (frame == 0) {
    right[4] = "the vein: one ash head,";
    right[5] = "a handle of live one-arg";
    right[6] = "defs, rungs hanging off";
    right[7] = "H1. every rung targets";
    right[8] = "H1 ( the idom ) but the";
    right[9] = "eager walk descends the";
    right[10] = "whole handle below the";
    right[11] = "floor per rung: the m^2";
    right[12] = "bill. the crane answers";
    right[13] = "bands with log^2 cells.";
  } else if (frame <= 10) {
    right[4] = "m=";
    right[4] += agent_b_num_(m);
    right[4] += " :";
    right[5] = " shovels ";
    right[5] += agent_b_num_(bill.eager);
    right[6] = " walkie ";
    right[6] += agent_b_num_(bill.df);
    right[7] = " crane ";
    right[7] += agent_b_num_(bill.lift);
    right[8] = "cells ( words ";
    right[8] += bill.same_words ? "equal" : "SPLIT";
    right[8] += " )";
    right[9] = "the crane's cells grow";
    right[10] = "with the tree's log ,";
    right[11] = "the shovels' hops with";
    right[12] = "the vein's length:";
    right[13] = "the gap only widens.";
  } else {
    right[4] = "the motherlode ( m=24 ):";
    right[5] = " shovels ";
    right[5] += agent_b_num_(bill.eager);
    right[6] = " walkie ";
    right[6] += agent_b_num_(bill.df);
    right[7] = " crane ";
    right[7] += agent_b_num_(bill.lift);
    right[7] += " cells";
    right[8] = "at m=64 the bill reads";
    right[9] = " 2080 vs 508 : 4.1x .";
    right[10] = "all 8 faces land the";
    right[11] = "same words on every";
    right[12] = "draw + every staircase";
    right[13] = "( 3400+ fuzz checks ).";
  }
  {
    static const char *const note[8] = {
        "the lower-bound seat:",  "the rungs' args r the whole",
        "handle: rung i joins a", "chain of i live defs, so the",
        "eager re-walk pays",     "sum i = m(m+1)/2 hops --",
        "exact, measured, and",   "unavoidable for the walk."};
    for (uintlen_t k = 0; k < 8; ++k)
      right[15 + k] = note[k];
  }
  std::array<std::string, 24> lines{};
  for (uintlen_t i = 0; i < 24; ++i) {
    std::string ln = left[i];
    while (ln.size() < 48)
      ln += " ";
    ln += "|";
    ln += right[i];
    lines[i] = ln;
  }
  agent_b_emit_(out, lines);
}

// --------------------------------------------------------------- run --
inline int run_wordmine() {
  const char *proj = "wordmine";
  uintlen_t pass = 0, fail = 0;
  agent_b_wordmine_facts_(pass, fail);
  const int fz = agent_b_wordmine_fuzz_();
  for (uintlen_t f = 0; f < 12; ++f) {
    std::string frame{};
    tui_wordmine_frame(f, frame);
    uintlen_t line_cnt = 0, col_max = 0;
    if (!agent_b_frame_audit_(frame, line_cnt, col_max)) {
      std::printf("%s: frame %llu audit FAIL (%llu x %llu)\n", proj,
                  (unsigned long long)f, (unsigned long long)line_cnt,
                  (unsigned long long)col_max);
      ++fail;
    }
  }
  std::printf("%s: 12 frames audited 24x80\n", proj);
  std::printf("%s: %llu facts, %llu failed\n", proj,
              (unsigned long long)(pass + fail), (unsigned long long)fail);
  return int(fail) + fz;
}

} // namespace mjz::graph_ns::test_ns
#endif // MJZ_TUI_SSA_COMP_agent_b_wordmine_FILE_
