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
// usage_fuseechain.hpp -- PROJECT 4 of agent_a THE CLOCKWORK ORRERY : the
// fusee . the mainspring 's pull rides a five-link chain onto the spiral
// cone ; the copy-target face of the lattice compresses every link to the
// BARREL ( the compression contract : no alias points at an alias ) , the
// great wheel prices LINEAR in the barrel ( the equalized torque ) , the
// strike train climbs SUM to LIN , the almanac needle rises SEL to SAGE ,
// and THE CRITERION + the count + the valves close the almanac .
#include "../../../../ssa_linear_analysis.hpp"

#ifndef MJZ_GUARD_test_graph_users_tui_wonder_comp_agent_a_usage_fuseechain_FILE_
#define MJZ_GUARD_test_graph_users_tui_wonder_comp_agent_a_usage_fuseechain_FILE_

namespace mjz::graph_ns::test_ns {

using fc_draft_t = def_linear_analysis_result_t<version_t{}>;
using fc_def_t = fc_draft_t::def_t;
using fc_op_t = fc_def_t::op_flag_e;
using fc_forest_t = traversal_result_t<version_t{}>;

inline const char *fc_word(fc_op_t op) noexcept {
  switch (op) {
  case fc_op_t::impure_or_constlike_op:
    return "ash";
  case fc_op_t::args_only_added_op:
    return "sum";
  case fc_op_t::args_mult_by_consts_op:
    return "mul";
  case fc_op_t::linear_transformation_op:
    return "lin";
  case fc_op_t::value_alias_op:
    return "cpy";
  case fc_op_t::select_merge_op:
    return "sel";
  case fc_op_t::mul_by_nonconst_op:
    return "poly";
  default:
    return "sage";
  }
}

// the power plant : the barrel ( the mainspring ) , the five chain links ,
// the great wheel , the strike count , the strike train , the almanac
// needle .
inline std::vector<std::vector<uintlen_t>> fc_rows() {
  return {{},      // d0 the mainspring barrel ( impure )
          {0},     // d1 chain link 1
          {1},     // d2 chain link 2
          {2},     // d3 chain link 3
          {3},     // d4 chain link 4
          {4},     // d5 chain link 5
          {5},     // d6 the great wheel ( linear in the barrel )
          {6},     // d7 the strike count
          {1, 6},  // d8 the strike train ( link + wheel )
          {5, 8}}; // d9 the almanac needle
}

inline std::vector<fc_def_t> fc_seeds() {
  return {fc_def_t::make_impure(),
          fc_def_t::make_value_alias(0),
          fc_def_t::make_value_alias(1),
          fc_def_t::make_value_alias(2),
          fc_def_t::make_value_alias(3),
          fc_def_t::make_value_alias(4),
          fc_def_t::make_linear_transformation(),
          fc_def_t::make_args_only_added(),
          fc_def_t::make_args_only_added(),
          fc_def_t::make_select_merge()};
}

inline fc_forest_t fc_forest() {
  return make_basic_forest<version_t{}>(fc_rows());
}

inline fc_draft_t fc_wind() {
  return fc_draft_t::make(fc_forest(), fc_seeds());
}

// THE INDEPENDENT ROOT ORACLE : the author 's own walk down the seed
// chain -- a link 's pull walks its own single arg until the arg is not a
// link ( no dominators , no flatten pass , the plain chase ) .
inline uintlen_t fc_brute_root(const std::vector<std::vector<uintlen_t>> &rows,
                               const std::vector<fc_def_t> &seeds,
                               uintlen_t link) {
  uintlen_t cur = link;
  while (seeds[size_t(cur)].is_alias() && rows[size_t(cur)].size() == 1)
    cur = rows[size_t(cur)].front();
  return cur;
}

inline int fc_fact(bool ok, const char *desc, int &total, int &failed) {
  ++total;
  if (!ok) {
    ++failed;
    std::printf("fuseechain: %s ... FAIL\n", desc);
  } else {
    std::printf("fuseechain: %s ... PASS\n", desc);
  }
  return ok ? 0 : 1;
}

inline int run_fuseechain() {
  int total = 0;
  int failed = 0;
  const auto rows = fc_rows();
  const auto seeds = fc_seeds();
  const fc_draft_t r = fc_wind();

  // THE COMPRESSION CONTRACT : the five links all price the barrel
  {
    bool links = true;
    for (uintlen_t l = 1; l <= 5; ++l)
      links = links && r.analysis_of_def[l].is_alias() &&
              r.analysis_of_def[l].target() == 0;
    fc_fact(links,
            "THE COMPRESSION : all five chain links price the barrel "
            "( every link is a copy of the barrel )",
            total, failed);
  }
  {
    bool law = true;
    for (uintlen_t d{}; d < 10; ++d)
      if (r.analysis_of_def[d].is_alias())
        law =
            law && !r.analysis_of_def[r.analysis_of_def[d].target()].is_alias();
    fc_fact(law,
            "THE COMPRESSION LAW : no alias points at an alias -- every "
            "chain flattens to its root in ONE hop",
            total, failed);
  }
  fc_fact(r.get_def_alias(5) == 0,
          "get_def_alias(link 5) answers the barrel -- the five-link walk "
          "takes one hop",
          total, failed);
  fc_fact(r.get_def_alias(6) == 6 && r.get_def_alias(8) == 8,
          "the non-links answer themselves ( the wheel + the train )", total,
          failed);
  fc_fact(r.analysis_of_def[6].op() == fc_op_t::linear_transformation_op &&
              r.analysis_of_def[6].target() == 0,
          "the great wheel prices LINEAR in the barrel -- the fusee "
          "equalizes the torque",
          total, failed);
  fc_fact(r.analysis_of_def[7].op() == fc_op_t::args_only_added_op &&
              r.analysis_of_def[7].target() == 6,
          "the strike count keeps SUM on its own arg ( the parameter rule )",
          total, failed);
  fc_fact(r.analysis_of_def[8].op() == fc_op_t::linear_transformation_op &&
              r.analysis_of_def[8].target() == 0,
          "the strike train climbs SUM to LIN ( the count prices linear -- "
          "link + wheel join )",
          total, failed);
  fc_fact(r.analysis_of_def[9].op() == fc_op_t::general_pure_function_op &&
              r.analysis_of_def[9].target() == 0,
          "the almanac needle rises SEL to SAGE ( which page the needle "
          "points at is unpredictable )",
          total, failed);

  // THE CRITERION + THE COUNT + THE VALVES
  fc_fact(fc_draft_t::make_oracle(fc_forest(), fc_seeds()).analysis_of_def ==
              r.analysis_of_def,
          "THE CRITERION : the sweep + the oracle flash ONE image of the "
          "power plant",
          total, failed);
  {
    fc_draft_t staged = fc_draft_t::make_copy_targets(fc_forest(), fc_seeds());
    const std::vector<fc_def_t> pre = staged.analysis_of_def;
    const uintlen_t sweep_count = staged.update_operations();
    fc_draft_t oracle_copy =
        fc_draft_t::make_copy_targets(fc_forest(), fc_seeds());
    const uintlen_t oracle_count = oracle_copy.update_operation_oracle();
    uintlen_t diff{};
    for (uintlen_t d{}; d < 10; ++d)
      diff += uintlen_t(staged.analysis_of_def[d].op() != pre[d].op());
    fc_fact(sweep_count == oracle_count && sweep_count == diff &&
                sweep_count == 2,
            "the count : 2 words re-dyed ( the strike train + the needle ) , "
            "all three faces agree",
            total, failed);
    fc_fact(pre[8].op() == fc_op_t::args_only_added_op &&
                pre[9].op() == fc_op_t::select_merge_op,
            "the copy phase alone leaves the train SUM + the needle SEL ( the "
            "sweep owns the re-dyeing )",
            total, failed);
    fc_fact(!staged.update_operations() && !staged.update_operation_oracle(),
            "the valves : the second sweep + the second oracle price zero",
            total, failed);
  }
  fc_fact(r.total_nonconst_count == 10,
          "all ten words price nonconst ( the barrel counts )", total, failed);

  // THE INDEPENDENT ROOT ORACLE : the author 's own chase
  {
    bool chase = true;
    for (uintlen_t l = 1; l <= 5; ++l)
      chase = chase &&
              fc_brute_root(rows, seeds, l) == r.analysis_of_def[l].target();
    fc_fact(chase,
            "the brute chase : every link 's seed walk lands on the barrel , "
            "the library 's target agrees",
            total, failed);
  }

  // the self-fuzz : the LCG power plants -- random chain trees over impure
  // roots ; THE COMPRESSION LAW + the brute chase + the criterion + the
  // counts + the valves on every draw
  {
    uintlen_t checks = 0;
    uintlen_t fails = 0;
    uint64_t state = 20270225ull;
    const auto next = [&state]() noexcept {
      state = state * 6364136223846793005ull + 1442695040888963407ull;
      return state >> 33;
    };
    for (uintlen_t round{}; round < 350; ++round) {
      const uintlen_t n = 4 + uintlen_t(next() % 11);
      std::vector<std::vector<uintlen_t>> rws(n);
      std::vector<fc_def_t> sds(n);
      for (uintlen_t d{}; d < n; ++d) {
        if (!d) {
          sds[0] = fc_def_t::make_impure();
          continue;
        }
        const bool link = (next() % 3) == 0;
        if (link) {
          const uintlen_t arg = uintlen_t(next() % d);
          rws[size_t(d)].push_back(arg);
          sds[size_t(d)] = fc_def_t::make_value_alias(arg);
          continue;
        }
        const uintlen_t argc = uintlen_t(next() % 3);
        for (uintlen_t a{}; a < argc; ++a) {
          const uintlen_t arg = uintlen_t(next() % d);
          bool have{};
          for (uintlen_t v : rws[size_t(d)])
            have = have || v == arg;
          if (!have)
            rws[size_t(d)].push_back(arg);
        }
        if (!argc)
          sds[size_t(d)] = fc_def_t::make_impure();
        else
          sds[size_t(d)] = fc_def_t::make_def(uintlen_t(next() % (d + 1)),
                                              fc_op_t(next() % 8));
      }
      const auto args = make_basic_forest<version_t{}>(rws);
      const fc_draft_t sweep = fc_draft_t::make(args, sds);
      const fc_draft_t oracle = fc_draft_t::make_oracle(args, sds);
      ++checks;
      if (sweep.analysis_of_def != oracle.analysis_of_def)
        ++fails;
      // THE COMPRESSION LAW over the drawn plant
      ++checks;
      bool law = true;
      for (uintlen_t d{}; d < n; ++d)
        if (sweep.analysis_of_def[size_t(d)].is_alias())
          law =
              law &&
              !sweep.analysis_of_def[sweep.analysis_of_def[size_t(d)].target()]
                   .is_alias();
      if (!law)
        ++fails;
      // the brute chase : every still-link 's target == the seed walk root
      ++checks;
      bool chase = true;
      for (uintlen_t d{}; d < n; ++d)
        if (sweep.analysis_of_def[size_t(d)].is_alias())
          chase = chase && fc_brute_root(rws, sds, d) ==
                               sweep.analysis_of_def[size_t(d)].target();
      if (!chase)
        ++fails;
      fc_draft_t staged = fc_draft_t::make_copy_targets(args, sds);
      const std::vector<fc_def_t> pre = staged.analysis_of_def;
      const uintlen_t sc = staged.update_operations();
      fc_draft_t oracle_copy = fc_draft_t::make_copy_targets(args, sds);
      const uintlen_t oc = oracle_copy.update_operation_oracle();
      uintlen_t diff{};
      for (uintlen_t d{}; d < n; ++d)
        diff += uintlen_t(staged.analysis_of_def[size_t(d)].op() !=
                          pre[size_t(d)].op());
      ++checks;
      if (sc != oc || sc != diff)
        ++fails;
      ++checks;
      if (staged.update_operations() || staged.update_operation_oracle())
        ++fails;
    }
    std::printf("fuseechain self-fuzz: %u checks, %u fails\n", unsigned(checks),
                unsigned(fails));
    if (fails)
      ++failed;
  }

  std::printf("fuseechain: %d facts, %d failed\n", total, failed);
  return failed == 0 ? 0 : 1;
}

// the frames : the fusee at work ( 24 lines x 80 cols ) .
inline void fc_line(std::string &out, const std::string &text) {
  std::string line = text;
  for (char &c : line)
    if (c < 32 || c > 126)
      c = '.';
  if (line.size() > 80)
    line.resize(80);
  line.append(80 - line.size(), ' ');
  out += line;
  out += '\n';
}

inline constexpr uintlen_t fc_frames = 12;

inline void tui_fuseechain_frame(uintlen_t frame, std::string &out) {
  out.clear();
  frame = frame % fc_frames;
  const auto rows = fc_rows();
  const auto seeds = fc_seeds();
  const fc_draft_t r = fc_wind();
  fc_line(out,
          "+----------------------------------------------------------------"
          "----------+");
  fc_line(out, "THE FUSEE -- the mainspring 's chain onto the spiral cone");
  const char *story[12] = {
      "the power plant: the barrel, five links, the cone, the great wheel",
      "the pull rides thread 1 of the cone -- the spring at full wind",
      "the pull rides thread 2 -- the links carry, the chain walks",
      "the pull rides thread 3 -- halfway down the cone",
      "the pull rides thread 4 -- the spring spends",
      "the pull rides thread 5 -- the last thread, the weakest pull",
      "THE COMPRESSION: every link prices the barrel (one hop, no chains)",
      "the great wheel: LINEAR in the barrel -- the torque equalized",
      "the strike train: SUM + LIN + CPY climb to LIN",
      "the almanac needle: SEL rises to SAGE -- the page unpredictable",
      "the copy phase alone: the train stays SUM, the needle stays SEL",
      "the almanac closes: criterion PASS, 2 re-dyed, valves 0"};
  fc_line(out, story[frame]);
  fc_line(out, "");

  // the fusee cone : the threads engage level by level ( the frame rides
  // the pull down the cone ) .
  {
    const uintlen_t level = frame < 6 ? frame : 5;
    const char *cone[8] = {
        "                 .-''-    the spring 's chain rides the cone top",
        "               .'     |",
        "              /  [5]  |    the chain links L1..L5",
        "             |   [4]  |",
        "             |   [3]  |",
        "              \\  [2]  /",
        "               '.[1]_/'",
        "                 '-'      the great wheel turns"};
    std::string art[8];
    for (uintlen_t i{}; i < 8; ++i)
      art[i] = cone[i];
    // the chain 's wrap level : the engaged thread moves down the cone
    for (uintlen_t i{}; i < 8; ++i) {
      std::string &a = art[i];
      while (a.size() < 60)
        a += ' ';
      a += "   ";
      a += (level <= i && i <= level + 1) ? "<<< the pull" : "";
      fc_line(out, a);
    }
  }
  fc_line(out, "");

  const auto word_line = [&](uintlen_t d, const char *what) {
    fc_line(out, std::string("  ") + what + " : op " +
                     fc_word(r.analysis_of_def[d].op()) + " @ target " +
                     std::to_string(r.analysis_of_def[d].target()));
  };

  if (frame <= 5) {
    fc_line(out, " the chain carries the pull: link L5 rides L4 rides L3 "
                 "rides L2 rides L1");
    fc_line(out, " rides the barrel. the cone 's threads equalize the "
                 "torque as the spring spends.");
    fc_line(out, "");
    word_line(1, "link L1");
    word_line(2, "link L2");
    word_line(3, "link L3");
    word_line(4, "link L4");
    word_line(5, "link L5");
    fc_line(out, "");
    fc_line(out, " ( every link prices CPY @ the barrel -- the compression "
                 "contract )");
  } else if (frame == 6) {
    fc_line(out,
            " the copy-target face: make_copy_targets + the flatten pass:");
    fc_line(out, "   L1 <- L2 <- L3 <- L4 <- L5   ( the seed chain )");
    fc_line(out,
            "   L1 -> 0    L2 -> 0    ...    L5 -> 0   ( the flat image )");
    fc_line(out, " no alias points at an alias -- one hop answers the root .");
    fc_line(out, "");
    fc_line(out, " the brute chase ( the seed walk ) agrees: the barrel .");
  } else if (frame == 7) {
    word_line(6, "the great wheel");
    fc_line(out, " the wheel turns LINEAR in the barrel -- the fusee 's own");
    fc_line(out,
            " arithmetic: w' = w * r(thread) , the ratio rides the cone .");
  } else if (frame == 8) {
    word_line(7, "the strike count");
    word_line(8, "the strike train");
    fc_line(out, " join(SUM, CPY, LIN) = LIN -- the count climbs linear:");
    fc_line(out, " the strike count adds wheel turns , the train prices them");
    fc_line(out, " linear in the barrel ( SUM -> LIN , one of the 2 re-dyes )");
  } else if (frame == 9) {
    word_line(9, "the almanac needle");
    fc_line(out, " join(SEL, LIN, CPY) = SAGE -- the needle 's page is");
    fc_line(out,
            " unpredictable ( SEL -> SAGE , the second of the 2 re-dyes )");
  } else if (frame == 10) {
    fc_line(out, " the copy phase alone ( make_copy_targets ):");
    fc_line(out, "   the train stays SUM , the needle stays SEL --");
    fc_line(out, "   the copy phase owns the chain , the sweep owns the dye .");
    fc_line(out, "");
    fc_line(out, " the sweep 's count : 2 re-dyed words ,");
    fc_line(out, " the oracle 's count : 2 -- the faces agree .");
  } else {
    fc_line(out, " the almanac 's ledger:");
    fc_line(out, "   defs        : 10");
    fc_line(out, "   links       : 5 ( all compressed to the barrel )");
    fc_line(out, "   nonconst    : 10");
    fc_line(out, "   re-dyes     : 2 ( SUM->LIN , SEL->SAGE )");
    fc_line(out, "   valves      : 0 / 0");
    fc_line(out, "   criterion   : sweep == oracle");
    fc_line(out, "");
    fc_line(out,
            " the fusee keeps the clock 's pull even -- the almanac closes .");
  }
  // pad to 23 rows then the footer
  {
    std::size_t lines{};
    for (char c : out)
      lines += std::size_t(c == '\n');
    while (lines < 23) {
      fc_line(out, "");
      ++lines;
    }
  }
  fc_line(out, " [the fusee] frame " + std::to_string(frame + 1) +
                   "/12 | agent_a | THE CLOCKWORK ORRERY | project 4/4");
}

} // namespace mjz::graph_ns::test_ns

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : int
// run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) with _ being / -- the
// cmake wrapper ( the generated tus/<slug>.cpp ) calls this face over
// this program 's own run entry ( the historical spelling stays ) .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int
run_test_graph_users_tui_wonder_comp_agent_a_usage_fuseechain(int argc,
                                                              char **argv) {
  (void)argc;
  (void)argv;
  return run_fuseechain();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_GUARD_test_graph_users_tui_wonder_comp_agent_a_usage_fuseechain_FILE_
