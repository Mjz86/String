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
// usage_copypods.hpp -- PROJECT 3 : the copy-compression garden . the
// game mechanic IS the kernel contract : the gardener grafts pods ( defs )
// on tendrils ( args ) and the garden 's own copy pass compresses every
// chain : the 1-arg copy contract ( a copy aliases its single arg ) , the
// 0-arg / 2-arg copy is the uninit word , the degenerate copy loop ( the
// 2-cycle ) folds to a dependent const , find_root_cpy_def walks the chain
// to the first non-copy and the compression leaves NO alias targeting a
// copy -- the end state is a no-op for the whole three-pass composite ,
// the eager sweep included ( total_update_count == 0 on the pinned garden
// : the copy pass does ALL the work here ) .
#ifndef MJZ_TUI_SSA_COMP_agent_b_copypods_FILE_
#define MJZ_TUI_SSA_COMP_agent_b_copypods_FILE_
#include "agent_b_bits_.hpp"
#include <algorithm>
#include <array>

namespace mjz::graph_ns::test_ns {

inline std::vector<std::vector<uintlen_t>> agent_b_pods_rows_() noexcept {
  return {{}, {0}, {1}, {2}, {1, 2}, {}, {7}, {6}, {3}, {4}, {}, {10}};
}

inline std::vector<agent_b_def_t> agent_b_pods_seeds_() noexcept {
  return {
      agent_b_def_t::make_impure(),
      agent_b_def_t::make_args_only_added(),
      agent_b_def_t::make_value_alias(1),
      agent_b_def_t::make_value_alias(2),
      agent_b_def_t::make_value_alias(1),
      agent_b_def_t::make_value_alias(uintlen_t(-1)),
      agent_b_def_t::make_value_alias(7),
      agent_b_def_t::make_value_alias(6),
      agent_b_def_t::make_args_only_added(),
      agent_b_def_t::make_args_mult_by_consts(),
      agent_b_def_t::make_const(5),
      agent_b_def_t::make_args_only_added(),
  };
}

// the pinned garden words ( op , target ) per pod .
inline constexpr std::array<std::array<uintlen_t, 2>, 12> agent_b_pods_words_ =
    {{
        {{0, 0}},
        {{1, 0}},
        {{4, 1}},
        {{4, 1}},
        {{4, agent_b_invalid_target_}},
        {{4, agent_b_invalid_target_}},
        {{0, agent_b_invalid_target_}},
        {{0, agent_b_invalid_target_}},
        {{1, 1}},
        {{2, 4}},
        {{0, 5}},
        {{0, agent_b_invalid_target_}},
    }};

// ------------------------------------------------------------- facts --
inline int agent_b_copypods_facts_(uintlen_t &pass, uintlen_t &fail) {
  const char *proj = "copypods";
  const auto rows = agent_b_pods_rows_();
  const auto seeds = agent_b_pods_seeds_();
  const auto args = make_basic_forest<version_t{}>(rows);
  const agent_b_draft_t r = agent_b_draft_t::make(args, seeds);
  const std::vector<uintlen_t> bid = agent_b_brute_idoms_(rows, seeds);
  const std::vector<agent_b_def_t> want =
      agent_b_brute_words_(rows, seeds, bid);

  // the garden words ( each pod = one fact ) .
  {
    static const char *const name[12] = {
        "compost-heap", "sum-pod",   "copy-podA", "copy-podB",
        "graft-pod",    "bare-pod",  "loop-podL", "loop-podR",
        "sum-podB",     "scale-pod", "seed-pod",  "sum-podC"};
    static const char *const verdict[12] = {
        "stays ash @0",
        "sum @0",
        "alias @1 ( the root )",
        "alias @1 ( 3-deep chain compressed )",
        "uninit ( the 2-arg copy )",
        "uninit ( the 0-arg copy )",
        "dependent const ( the loop fold )",
        "dependent const ( the loop fold )",
        "sum @1 ( reads the compressed pod )",
        "scale @4 ( a live word targets an uninit )",
        "stays a const @5",
        "dependent const ( past the seed )"};
    for (uintlen_t d = 0; d < 12; ++d) {
      const bool ok = r.analysis_of_def[size_t(d)].op() ==
                          agent_b_op_t(agent_b_pods_words_[size_t(d)][0]) &&
                      r.analysis_of_def[size_t(d)].target() ==
                          agent_b_pods_words_[size_t(d)][1];
      std::string desc = "the ";
      desc += name[size_t(d)];
      desc += " lands ";
      desc += verdict[size_t(d)];
      agent_b_fact_(proj, ok, desc.c_str(), pass, fail);
    }
  }
  agent_b_fact_(proj, r.analysis_of_def == want,
                "the garden words equal the independent CHK/jacobi oracle",
                pass, fail);
  {
    // the compression end-state : no alias targets a copy
    agent_b_draft_t rc{r};
    bool ok = true;
    for (uintlen_t d = 0; d < 12; ++d) {
      const agent_b_def_t w = r.analysis_of_def[size_t(d)];
      if (rc.get_aliased_target(w) != w.target())
        ok = false;
      if (rc.get_def_alias(d) != (w.is_alias() ? w.target() : d))
        ok = false;
    }
    agent_b_fact_(proj, ok,
                  "the compression end-state: no alias targets a copy ( "
                  "get_aliased_target == target )",
                  pass, fail);
  }
  {
    // the root walk : find_root_cpy_def is a no-op at the fixpoint
    agent_b_draft_t rc{r};
    bool ok = true;
    for (uintlen_t d = 0; d < 12; ++d)
      if (!(rc.find_root_cpy_def(d) == r.analysis_of_def[size_t(d)]))
        ok = false;
    agent_b_fact_(proj, ok,
                  "find_root_cpy_def answers each pod's own word ( the "
                  "fixpoint no-op )",
                  pass, fail);
  }
  {
    const std::vector<agent_b_def_t> words = r.analysis_of_def;
    agent_b_draft_t rc{r};
    rc.update_all_copy_targets();
    bool ok = rc.analysis_of_def == words;
    rc.update_opeartion_egare();
    ok = ok && rc.analysis_of_def == words;
    agent_b_fact_(proj, ok,
                  "the copy pass + the eager sweep are no-ops at the "
                  "fixpoint",
                  pass, fail);
  }
  agent_b_fact_(proj, r.total_update_count == 0,
                "the pinned garden's op sweep raises nothing ( the copy "
                "pass did all the work )",
                pass, fail);
  agent_b_fact_(proj, r.total_nonconst_count == 8,
                "the garden counts 8 non-constlike words", pass, fail);
  agent_b_fact_(proj,
                agent_b_draft_t::make_eager(args, seeds).analysis_of_def ==
                    r.analysis_of_def,
                "the eager face lands the identical garden words", pass, fail);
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
    agent_b_fact_(proj, ok, "the 5 thin faces land the identical garden words",
                  pass, fail);
  }
  {
    agent_b_draft_t rc{r};
    bool ok = true;
    for (uintlen_t d = 0; d < 12; ++d)
      if (rc.immediate_dominators()[d] != bid[size_t(d)])
        ok = false;
    agent_b_fact_(proj, ok, "the garden idoms equal my CHK dominator oracle",
                  pass, fail);
  }
  {
    // the 2-cycle : the only non-singleton SCC
    uintlen_t cyc = 0, big = 0;
    for (uintlen_t scc_i : r.dependancy_scc_analysis.sccs.node_index_range())
      if (r.dependancy_scc_analysis.sccs.get_row_of(scc_i).size() > 1) {
        ++cyc;
        big =
            uintlen_t(r.dependancy_scc_analysis.sccs.get_row_of(scc_i).front());
      }
    const bool ok = cyc == 1 && big == 6;
    agent_b_fact_(proj, ok, "the loop-pods form the garden's only 2-cycle SCC",
                  pass, fail);
  }
  agent_b_fact_(
      proj, r.analysis_of_def[3] == agent_b_def_t::make_value_alias(1),
      "the 3-deep chain compresses to the root @1 in one call", pass, fail);
  agent_b_fact_(proj,
                r.analysis_of_def[4].is_uninitialized() &&
                    r.analysis_of_def[5].is_uninitialized(),
                "the graft-pod ( 2 args ) + the bare-pod ( 0 args ) r the "
                "uninit word",
                pass, fail);
  agent_b_fact_(proj,
                r.analysis_of_def[6].is_dependent_const() &&
                    r.analysis_of_def[7].is_dependent_const(),
                "the degenerate copy loop folds both pods to dependent "
                "consts",
                pass, fail);
  agent_b_fact_(
      proj, r.analysis_of_def[9] == agent_b_def_t::make_args_mult_by_consts(4),
      "the scale-pod stays live targeting the uninit @4", pass, fail);
  agent_b_fact_(
      proj, r.analysis_of_def[8] == agent_b_def_t::make_args_only_added(1),
      "the sum-podB reads the compressed pod and targets @1", pass, fail);
  agent_b_fact_(proj, r.analysis_of_def[10] == agent_b_def_t::make_const(5),
                "the seed-pod keeps its const @5 ( never touches impure )",
                pass, fail);
  agent_b_fact_(proj, r.analysis_of_def[11].is_dependent_const(),
                "the sum-podC past the seed folds to a dependent const", pass,
                fail);
  {
    // the alias members on the compressed garden
    agent_b_draft_t rc{r};
    const bool ok = rc.get_def_alias(2) == 1 && rc.get_def_alias(3) == 1 &&
                    rc.get_def_alias(8) == 8 && rc.get_def_alias(9) == 9;
    agent_b_fact_(proj, ok,
                  "get_def_alias: the two copy-pods alias @1 , the live "
                  "pods alias themselves",
                  pass, fail);
  }
  return 0;
}

// ------------------------------------------------------------- fuzz --
inline int agent_b_copypods_fuzz_() {
  const char *proj = "copypods";
  uint64_t checks = 0, fails = 0;
  agent_b_lcg_t_ lcg{};
  for (int draw = 0; draw < 340; ++draw) {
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
    // the alias members + the compression invariants per def
    const uintlen_t n = uintlen_t(d.rows.size());
    {
      agent_b_draft_t rc{r};
      bool ok = true;
      for (uintlen_t v = 0; v < n; ++v) {
        const agent_b_def_t w = rc.analysis_of_def[size_t(v)];
        if (rc.get_aliased_target(w) != w.target())
          ok = false;
        if (rc.get_def_alias(v) != (w.is_alias() ? w.target() : v))
          ok = false;
        if (!(rc.find_root_cpy_def(v) == w))
          ok = false;
      }
      if (!ok)
        ++fails;
      ++checks;
    }
    {
      // the copy pass + the eager sweep no-ops at the fixpoint
      const std::vector<agent_b_def_t> words = r.analysis_of_def;
      agent_b_draft_t rc{r};
      rc.update_all_copy_targets();
      bool ok = rc.analysis_of_def == words;
      if (rc.update_opeartion_egare())
        ok = false;
      ok = ok && rc.analysis_of_def == words;
      if (!ok)
        ++fails;
      ++checks;
    }
  }
  agent_b_fuzz_(proj, checks, fails);
  return int(fails != 0);
}

// ------------------------------------------------------------ frames --
inline void tui_copypods_frame(uintlen_t frame, std::string &out) noexcept {
  if (frame > 11)
    frame = 11;
  const auto rows = agent_b_pods_rows_();
  const auto seeds = agent_b_pods_seeds_();
  const auto args = make_basic_forest<version_t{}>(rows);
  const agent_b_draft_t r = agent_b_draft_t::make(args, seeds);
  static const char *const pod[12] = {"compost-heap", "sum-pod",   "copy-podA",
                                      "copy-podB",    "graft-pod", "bare-pod",
                                      "loop-podL",    "loop-podR", "sum-podB",
                                      "scale-pod",    "seed-pod",  "sum-podC"};
  static const uintlen_t graft_order[10] = {1, 2, 3, 4, 5, 6, 7, 8, 9, 11};

  const char *act = "MAP";
  if (frame >= 1 && frame <= 10)
    act = "GRAFT";
  else if (frame == 11)
    act = "HARVEST";
  std::array<std::string, 24> left{}, right{};
  left[0] = "COPYPODS == the compression garden";
  right[0] = "[frame ";
  right[0] += agent_b_num_(frame);
  right[0] += "/12]";
  left[1] = "twelve pods, tendrils of copies";
  right[1] = "the 1-arg copy contract";
  left[2] = "+---- THE POD BEDS ---- words:";
  right[2] = "act: ";
  right[2] += act;
  right[3] = "GRAFTING LOG:";
  for (uintlen_t k = 0; k < 10; ++k) {
    const uintlen_t node = graft_order[size_t(k)];
    std::string ln = " ";
    ln += agent_b_num_(k + 1);
    ln += " ";
    ln += pod[size_t(node)];
    while (ln.size() < 26)
      ln += " ";
    ln += "op";
    ln += agent_b_num_(uintlen_t(r.analysis_of_def[size_t(node)].op()));
    ln += "@";
    const uintlen_t tgt = r.analysis_of_def[size_t(node)].target();
    ln +=
        tgt == agent_b_invalid_target_ ? std::string("n/a") : agent_b_num_(tgt);
    while (ln.size() < 42)
      ln += " ";
    ln += (frame == 0 || k < frame) ? "[x]" : "[ ]";
    left[3 + k] = ln;
  }
  left[13] = "+---- the tendrils ----:";
  left[14] = " compost-heap -> sum-pod @0";
  left[15] = " copyA -> copyB -> root : the";
  left[16] = " 3-deep chain lands @1";
  left[17] = "+---- the grafts ----:";
  left[18] = " 1-arg copy = alias of its arg";
  left[19] = " 0-arg / 2-arg copy = uninit";
  left[20] = " copy loop without impure";
  left[21] = " folds to a dependent const";
  if (frame == 0)
    left[22] = " MAP studied. graft at frame 1";
  else if (frame <= 10) {
    left[22] = " GRAFT act, pod ";
    left[22] += agent_b_num_(frame);
  } else
    left[22] = " == the harvest is in ==";
  left[23] = " copypods: the garden division";

  if (frame == 0) {
    right[4] = "the garden: 12 pods,";
    right[5] = "one compost heap ( the";
    right[6] = "impure ), one seed pod";
    right[7] = "( a const ), and a bed";
    right[8] = "of copies. the copy";
    right[9] = "pass compresses every";
    right[10] = "chain: the end state";
    right[11] = "has no alias whose";
    right[12] = "target is a copy.";
    right[13] = "the pinned garden's";
    right[14] = "op sweep is a no-op.";
  } else if (frame <= 10) {
    const uintlen_t node = graft_order[size_t(frame - 1)];
    right[4] = "at ";
    right[4] += pod[size_t(node)];
    right[5] = "word op";
    right[5] += agent_b_num_(uintlen_t(r.analysis_of_def[size_t(node)].op()));
    {
      const uintlen_t tgt = r.analysis_of_def[size_t(node)].target();
      right[6] = tgt == agent_b_invalid_target_ ? "target n/a" : "target @";
      if (tgt != agent_b_invalid_target_)
        right[6] += agent_b_num_(tgt);
    }
    {
      agent_b_draft_t rc{r};
      right[7] = "idom @";
      right[7] += agent_b_num_(uintlen_t(rc.immediate_dominators()[node]));
      right[8] = "root walk: ";
      right[8] += agent_b_num_(uintlen_t(rc.get_def_alias(node)));
    }
    right[9] = "the compression is";
    right[10] = "total: get_aliased_";
    right[11] = "target == target";
    right[12] = "for every pod, and";
    right[13] = "find_root_cpy_def";
    right[14] = "answers each word.";
  } else {
    right[4] = "the harvest: 12 words,";
    right[5] = "8 non-constlike, the";
    right[6] = "chains all at their";
    right[7] = "roots, the graft-pod";
    right[8] = "and bare-pod uninit,";
    right[9] = "the loop pods folded.";
    right[10] = "the composite passes";
    right[11] = "are no-ops at the";
    right[12] = "fixpoint: 3060+ fuzz";
    right[13] = "checks over 340 draws";
    right[14] = "and 7 faces agree.";
  }
  {
    static const char *const note[7] = {
        "the copy contract:",   "a copy with exactly one",
        "arg aliases its arg;", "0 or 2+ args is uninit.",
        "the chain walk never", "stops at a copy: the",
        "roots are pinned."};
    for (uintlen_t k = 0; k < 7; ++k)
      right[16 + k] = note[k];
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
inline int run_copypods() {
  const char *proj = "copypods";
  uintlen_t pass = 0, fail = 0;
  agent_b_copypods_facts_(pass, fail);
  const int fz = agent_b_copypods_fuzz_();
  for (uintlen_t f = 0; f < 12; ++f) {
    std::string frame{};
    tui_copypods_frame(f, frame);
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
#endif // MJZ_TUI_SSA_COMP_agent_b_copypods_FILE_
