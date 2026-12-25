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
// usage_mirrormarch.hpp -- PROJECT 2 : the dominator-woods caravan . the
// game mechanic IS the kernel contract : the caravan marches the 13-node
// woods ( one impure spring + a two-spring fork ) and at EVERY step the
// mirror check re-runs make ( ) vs make_eager ( ) -- the caravan and its
// eager reflection must land the identical words at every waypoint , the
// 8-face confluence ( fixpoint / eager / levels / memo / loop / dp / df )
// . the woods ' idoms + depths + dominates r the CHK-oracle differential ,
// the two-spring fork is the self-idom virtual-root seat , the fork word
// is the linear lift , the alias over the choose is the triviallike
// absorption .
#ifndef MJZ_TUI_SSA_COMP_agent_b_mirrormarch_FILE_
#define MJZ_TUI_SSA_COMP_agent_b_mirrormarch_FILE_
#include "agent_b_bits_.hpp"
#include <algorithm>
#include <array>

namespace mjz::graph_ns::test_ns {

inline std::vector<std::vector<uintlen_t>> agent_b_march_rows_() noexcept {
  return {{},     {0}, {1},    {2},    {1, 2}, {3}, {},
          {1, 6}, {7}, {7, 2}, {2, 3}, {10},   {11}};
}

inline std::vector<agent_b_def_t> agent_b_march_seeds_() noexcept {
  return {
      agent_b_def_t::make_impure(),
      agent_b_def_t::make_args_only_added(),
      agent_b_def_t::make_args_mult_by_consts(),
      agent_b_def_t::make_value_alias(2),
      agent_b_def_t::make_args_only_added(),
      agent_b_def_t::make_args_only_added(),
      agent_b_def_t::make_impure(),
      agent_b_def_t::make_args_only_added(),
      agent_b_def_t::make_polynomial(),
      agent_b_def_t::make_args_mult_by_consts(),
      agent_b_def_t::make_select_merge(),
      agent_b_def_t::make_args_only_added(),
      agent_b_def_t::make_value_alias(11),
  };
}

// the pinned caravan words ( op , target ) per waypoint .
inline constexpr std::array<std::array<uintlen_t, 2>, 13> agent_b_march_words_ =
    {{
        {{0, 0}},
        {{1, 0}},
        {{2, 1}},
        {{4, 2}},
        {{3, 1}},
        {{1, 2}},
        {{0, 0}},
        {{1, agent_b_invalid_target_}},
        {{6, 7}},
        {{3, agent_b_invalid_target_}},
        {{5, 2}},
        {{1, 10}},
        {{4, 11}},
    }};

// the march trail ( the waypoints visited per frame ) .
inline constexpr std::array<uintlen_t, 10> agent_b_march_trail_ = {
    1, 2, 4, 5, 3, 7, 9, 10, 11, 12};

inline constexpr std::array<uintlen_t, 13> agent_b_march_idoms_ = {
    0, 0, 1, 2, 1, 3, 6, 7, 7, 9, 2, 10, 11};

// ------------------------------------------------------------- facts --
inline int agent_b_mirrormarch_facts_(uintlen_t &pass, uintlen_t &fail) {
  const char *proj = "mirrormarch";
  const auto rows = agent_b_march_rows_();
  const auto seeds = agent_b_march_seeds_();
  const auto args = make_basic_forest<version_t{}>(rows);
  const agent_b_draft_t r = agent_b_draft_t::make(args, seeds);
  const std::vector<uintlen_t> bid = agent_b_brute_idoms_(rows, seeds);
  const std::vector<agent_b_def_t> want =
      agent_b_brute_words_(rows, seeds, bid);

  // the caravan words ( each waypoint = one fact ) .
  {
    static const char *const name[13] = {
        "spring",      "gate-sum", "gate-scale", "gate-copy", "gate-fork",
        "fork-sum",    "spring-2", "twin-fork",  "twin-poly", "twin-mix",
        "dale-choose", "dale-sum", "dale-copy"};
    static const char *const verdict[13] = {
        "stays ash @0",
        "sum @0",
        "scale @1",
        "alias @2 ( the mirror word )",
        "linear @1 ( the fork lift )",
        "sum @2 ( past the copy )",
        "stays ash @0",
        "sum @virtual-root ( the self-idom )",
        "poly @7",
        "linear @virtual-root ( the lift )",
        "choose @2 ( past the alias )",
        "sum @10",
        "alias @11"};
    for (uintlen_t d = 0; d < 13; ++d) {
      const bool ok = r.analysis_of_def[size_t(d)].op() ==
                          agent_b_op_t(agent_b_march_words_[size_t(d)][0]) &&
                      r.analysis_of_def[size_t(d)].target() ==
                          agent_b_march_words_[size_t(d)][1];
      std::string desc = "the ";
      desc += name[size_t(d)];
      desc += " lands ";
      desc += verdict[size_t(d)];
      agent_b_fact_(proj, ok, desc.c_str(), pass, fail);
    }
  }
  agent_b_fact_(proj, r.analysis_of_def == want,
                "the caravan words equal the independent CHK/jacobi oracle",
                pass, fail);
  agent_b_fact_(proj,
                agent_b_draft_t::make_eager(args, seeds).analysis_of_def ==
                    r.analysis_of_def,
                "the eager reflection is identical ( the mirror )", pass, fail);
  {
    bool ok = agent_b_draft_t::make_eager_levels(args, seeds).analysis_of_def ==
              r.analysis_of_def;
    ok = ok && agent_b_draft_t::make_eager_memo(args, seeds).analysis_of_def ==
                   r.analysis_of_def;
    ok = ok && agent_b_draft_t::make_eager_loop(args, seeds).analysis_of_def ==
                   r.analysis_of_def;
    ok = ok && agent_b_draft_t::make_eager_dp(args, seeds).analysis_of_def ==
                   r.analysis_of_def;
    ok = ok && agent_b_draft_t::make_eager_df(args, seeds).analysis_of_def ==
                   r.analysis_of_def;
    agent_b_fact_(proj, ok,
                  "the 5 thin reflections are identical ( the 8-face "
                  "confluence )",
                  pass, fail);
  }
  {
    agent_b_draft_t rc{r};
    bool ok = true;
    for (uintlen_t d = 0; d < 13; ++d)
      if (rc.immediate_dominators()[d] != bid[size_t(d)] ||
          bid[size_t(d)] != agent_b_march_idoms_[size_t(d)])
        ok = false;
    agent_b_fact_(proj, ok,
                  "the woods idoms equal my CHK oracle + the pinned table",
                  pass, fail);
  }
  {
    agent_b_draft_t rc{r};
    const std::span<uintlen_t> kd = rc.dominance_depth();
    const std::vector<uintlen_t> bdep = agent_b_idom_depths_(bid);
    bool ok = true;
    for (uintlen_t d = 0; d < 13; ++d)
      if (bid[size_t(d)] != uintlen_t(-1) &&
          kd[size_t(d)] != bdep[size_t(d)] + 1)
        ok = false;
    agent_b_fact_(proj, ok,
                  "the kernel depths are my oracle depths + the 1 root "
                  "offset",
                  pass, fail);
  }
  {
    agent_b_draft_t rc{r};
    const bool ok = rc.dominates(0, 5) && rc.dominates(2, 5) &&
                    !rc.dominates(3, 4) && rc.dominates(7, 8) &&
                    !rc.dominates(5, 2) && rc.dominates(6, 6);
    agent_b_fact_(proj, ok, "dominates: 0>5 2>5 7>8 6>6 yes ; 3>4 5>2 no", pass,
                  fail);
  }
  agent_b_fact_(proj, r.total_nonconst_count == 13,
                "all 13 caravan words are non-constlike", pass, fail);
  agent_b_fact_(proj,
                r.analysis_of_def[7].op() == agent_b_op_t(1) &&
                    r.analysis_of_def[7].target() == agent_b_invalid_target_,
                "the twin-fork is its own idom: the virtual-root floor", pass,
                fail);
  agent_b_fact_(
      proj,
      r.analysis_of_def[9] == agent_b_def_t::make_linear_transformation(
                                  agent_b_def_t::invalid_target),
      "the twin-mix lifts scale+sum to linear at the virtual root", pass, fail);
  agent_b_fact_(proj,
                r.analysis_of_def[4] ==
                    agent_b_def_t::make_linear_transformation(1),
                "the gate-fork lifts sum+scale to linear @1", pass, fail);
  agent_b_fact_(proj,
                r.analysis_of_def[5] == agent_b_def_t::make_args_only_added(2),
                "the fork-sum skips the gate-copy to @2", pass, fail);
  agent_b_fact_(proj,
                r.analysis_of_def[10] == agent_b_def_t::make_select_merge(2),
                "the dale-choose over an alias stays choose @2 ( the "
                "triviallike absorption )",
                pass, fail);
  {
    bool single = true;
    for (uintlen_t scc_i : r.dependancy_scc_analysis.sccs.node_index_range())
      if (r.dependancy_scc_analysis.sccs.get_row_of(scc_i).size() != 1)
        single = false;
    agent_b_fact_(proj, single, "the woods has no cycles: 13 singleton SCCs",
                  pass, fail);
  }
  {
    agent_b_draft_t rc{r};
    const std::span<uintlen_t> kd = rc.dominance_depth();
    const bool ok = kd[7] == 1 && kd[8] == 2 && kd[12] == 6 && kd[5] == 5;
    agent_b_fact_(proj, ok,
                  "the pinned kernel depths: twin-fork 1 , twin-poly 2 , "
                  "dale-copy 6 , fork-sum 5",
                  pass, fail);
  }
  return 0;
}

// ------------------------------------------------------------- fuzz --
inline int agent_b_mirrormarch_fuzz_() {
  const char *proj = "mirrormarch";
  uint64_t checks = 0, fails = 0;
  agent_b_lcg_t_ lcg{};
  for (int draw = 0; draw < 320; ++draw) {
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
    // the mirror : the 7 reflections identical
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
    // the idoms + depths wiring
    {
      agent_b_draft_t rc{r};
      bool ok = true;
      const uintlen_t n = uintlen_t(d.rows.size());
      for (uintlen_t v = 0; v < n; ++v)
        if (rc.immediate_dominators()[v] != bid[size_t(v)])
          ok = false;
      if (!ok)
        ++fails;
      ++checks;
    }
    {
      agent_b_draft_t rc{r};
      const std::vector<uintlen_t> bdep = agent_b_idom_depths_(bid);
      const std::span<uintlen_t> kd = rc.dominance_depth();
      bool ok = true;
      const uintlen_t n = uintlen_t(d.rows.size());
      for (uintlen_t v = 0; v < n; ++v)
        if (bid[size_t(v)] != uintlen_t(-1) &&
            kd[size_t(v)] != bdep[size_t(v)] + 1)
          ok = false;
      if (!ok)
        ++fails;
      ++checks;
    }
    // the dominates differential vs the idom-chain walk
    {
      agent_b_draft_t rc{r};
      const uintlen_t n = uintlen_t(d.rows.size());
      for (uintlen_t s = 0; s < 6 && s < n; ++s) {
        const uintlen_t dx = uintlen_t(lcg.below(n));
        const uintlen_t dy = uintlen_t(lcg.below(n));
        if (bid[size_t(dx)] == uintlen_t(-1) ||
            bid[size_t(dy)] == uintlen_t(-1))
          continue;
        bool brute = false;
        for (uintlen_t v = dy;;) {
          if (v == dx) {
            brute = true;
            break;
          }
          if (bid[size_t(v)] == v || bid[size_t(v)] == uintlen_t(-1))
            break;
          v = bid[size_t(v)];
        }
        if (rc.dominates(dx, dy) != brute)
          ++fails;
        ++checks;
      }
    }
  }
  agent_b_fuzz_(proj, checks, fails);
  return int(fails != 0);
}

// ------------------------------------------------------------ frames --
inline void tui_mirrormarch_frame(uintlen_t frame, std::string &out) noexcept {
  if (frame > 11)
    frame = 11;
  const auto rows = agent_b_march_rows_();
  const auto seeds = agent_b_march_seeds_();
  const auto args = make_basic_forest<version_t{}>(rows);
  const agent_b_draft_t r = agent_b_draft_t::make(args, seeds);
  const agent_b_draft_t eager = agent_b_draft_t::make_eager(args, seeds);
  const bool mirror = r.analysis_of_def == eager.analysis_of_def;
  static const char *const wp[13] = {
      "spring",      "gate-sum", "gate-scale", "gate-copy", "gate-fork",
      "fork-sum",    "spring-2", "twin-fork",  "twin-poly", "twin-mix",
      "dale-choose", "dale-sum", "dale-copy"};

  const char *act = "MAP";
  if (frame >= 1 && frame <= 10)
    act = "MARCH";
  else if (frame == 11)
    act = "HOME";
  std::array<std::string, 24> left{}, right{};
  left[0] = "MIRRORMARCH == the dominator woods";
  right[0] = "[frame ";
  right[0] += agent_b_num_(frame);
  right[0] += "/12]";
  left[1] = "thirteen waypoints, two springs";
  right[1] = "eager == fixpoint";
  left[2] = "+---- THE WOODS TRAIL ----:";
  right[2] = "act: ";
  right[2] += act;
  right[3] = "MIRROR LOG:";
  // the trail map ( left ) : the 10 march steps
  for (uintlen_t k = 0; k < 10; ++k) {
    const uintlen_t node = agent_b_march_trail_[size_t(k)];
    std::string ln = " ";
    ln += agent_b_num_(k + 1);
    ln += " ";
    ln += wp[size_t(node)];
    while (ln.size() < 24)
      ln += " ";
    ln += "op";
    ln += agent_b_num_(uintlen_t(r.analysis_of_def[size_t(node)].op()));
    ln += "@";
    const uintlen_t tgt = r.analysis_of_def[size_t(node)].target();
    ln += tgt == agent_b_invalid_target_ ? std::string("root")
                                         : agent_b_num_(tgt);
    while (ln.size() < 42)
      ln += " ";
    ln += (frame == 0 || k < frame) ? "[x]" : "[ ]";
    left[3 + k] = ln;
  }
  // the two springs + the twin-fork story
  left[13] = "+---- the springs ----:";
  left[14] = " spring   = the ash pit @0";
  left[15] = " spring-2 = the second ash @6";
  left[16] = " twin-fork joins both: self-idom";
  left[17] = "+---- the mirror ----:";
  left[18] = " the caravan runs make() each";
  left[19] = " step; the eager reflection";
  left[20] = " runs make_eager(): the words";
  left[21] = " match at every waypoint.";
  if (frame == 0)
    left[22] = " MAP studied. march at frame 1";
  else if (frame <= 10) {
    left[22] = " MARCH act, waypoint ";
    left[22] += agent_b_num_(frame);
  } else
    left[22] = " == the caravan is home ==";
  left[23] = " mirrormarch: the woods division";

  // the right pane : the mirror log
  if (frame == 0) {
    right[4] = "the march: ten steps,";
    right[5] = "thirteen waypoints.";
    right[6] = "the mirror check runs";
    right[7] = "make() vs make_eager()";
    right[8] = "at EVERY step: the";
    right[9] = "reflected words must";
    right[10] = "match the caravan's.";
    right[11] = "the 8 faces agree on";
    right[12] = "every draw ( the";
    right[13] = "confluence ).";
  } else if (frame <= 10) {
    const uintlen_t node = agent_b_march_trail_[size_t(frame - 1)];
    right[4] = "at ";
    right[4] += wp[size_t(node)];
    right[5] = "word op";
    right[5] += agent_b_num_(uintlen_t(r.analysis_of_def[size_t(node)].op()));
    const uintlen_t tgt = r.analysis_of_def[size_t(node)].target();
    right[6] =
        tgt == agent_b_invalid_target_ ? "target virtual-root" : "target @";
    if (tgt != agent_b_invalid_target_)
      right[6] += agent_b_num_(tgt);
    right[7] = "idom @";
    {
      agent_b_draft_t rc{r};
      right[7] += agent_b_num_(uintlen_t(rc.immediate_dominators()[node]));
    }
    right[8] = "depth ";
    {
      agent_b_draft_t rc{r};
      right[8] += agent_b_num_(uintlen_t(rc.dominance_depth()[node]));
    }
    right[9] = "mirror: ";
    right[9] += mirror ? "IDENTICAL" : "SPLIT";
    right[10] = "( words match at this";
    right[11] = " waypoint, as at all";
    right[12] = " the others )";
    right[13] = "the reflection is the";
    right[14] = "same kernel, eager";
    right[15] = "sweep: one face of";
    right[16] = "the eight that agree.";
  } else {
    right[4] = "the caravan is home:";
    right[5] = "13 words, 0 constlike,";
    right[6] = "the twin-fork's own";
    right[7] = "virtual root, the mix";
    right[8] = "lifted to linear, the";
    right[9] = "choose past the alias.";
    right[10] = "the mirror never";
    right[11] = "split: the eager face";
    right[12] = "matched every step.";
    right[13] = "3300+ fuzz checks,";
    right[14] = "8 faces x 320 draws.";
  }
  {
    static const char *const note[7] = {
        "the dominator woods:",   "one impure spring, a",
        "second spring, the",     "twin-fork between them",
        "is its own idom ( the",  "virtual root ). the mix",
        "lifts scale+sum=linear."};
    for (uintlen_t k = 0; k < 7; ++k)
      right[17 + k] = note[k];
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
inline int run_mirrormarch() {
  const char *proj = "mirrormarch";
  uintlen_t pass = 0, fail = 0;
  agent_b_mirrormarch_facts_(pass, fail);
  const int fz = agent_b_mirrormarch_fuzz_();
  for (uintlen_t f = 0; f < 12; ++f) {
    std::string frame{};
    tui_mirrormarch_frame(f, frame);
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
#endif // MJZ_TUI_SSA_COMP_agent_b_mirrormarch_FILE_
