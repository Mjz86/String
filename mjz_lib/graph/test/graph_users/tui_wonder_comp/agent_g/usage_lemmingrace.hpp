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
// usage_lemmingrace.hpp -- PROJECT 4 : the circling run . the lemmings race
// through a TUNDRA of dens whose run edges CIRCLE : the strongly-connected
// kernels find the CIRCLING PACKS ( the mills {1,3} and {5,6} ) , the
// condensation walks a Kahn line ( the DAG of packs ) , and the DREAD WORDS
// ride the lattice over that line : the dark mill keeps its barrier , the
// junction where the run branches meet joins to SAGE , the cliff pair keeps
// its dyes . the criterion : the sweep and the oracle agree on ONE tundra .
#include "../../../../scc.hpp"
#include "../../../../ssa_linear_analysis.hpp"

#ifndef MJZ_GUARD_test_graph_users_tui_wonder_comp_agent_g_usage_lemmingrace_FILE_
#define MJZ_GUARD_test_graph_users_tui_wonder_comp_agent_g_usage_lemmingrace_FILE_

namespace mjz::graph_ns::test_ns {

using lr_draft_t = def_linear_analysis_result_t<version_t{}>;
using lr_def_t = lr_draft_t::def_t;
using lr_op_t = lr_def_t::op_flag_e;
using lr_forest_t = traversal_result_t<version_t{}>;

inline constexpr uintlen_t lr_dens = 12;

// the tundra : d0 the rock ( the split ) , {d1,d3} the first mill , d2 the
// flank , {d5,d6} the second mill , d4/d7 the shelves , d8 the rejoin , d9
// the last fork , d10/d11 the cliff pair .
inline std::vector<std::vector<uintlen_t>> lr_run() {
  std::vector<std::vector<uintlen_t>> run(lr_dens);
  run[0] = {1, 2};
  run[1] = {3};
  run[2] = {5};
  run[3] = {1, 4};
  run[4] = {8};
  run[5] = {6, 7, 9};
  run[6] = {5};
  run[7] = {8};
  run[8] = {9};
  run[9] = {10, 11};
  return run;
}

// the tundra pipeline : the packs ( SCC ) , the condensation , the Kahn
// line , the dread ladder ( the lattice over the packs )
struct lr_tundra_t {
  std::vector<std::vector<uintlen_t>> run{};
  lr_forest_t packs{};
  std::vector<uintlen_t> pack_of{};
  std::vector<uintlen_t> order{};
  std::vector<std::vector<uintlen_t>> dread{};
  std::vector<lr_def_t> seeds{};
  uintlen_t npacks{};

  void build(const std::vector<std::vector<uintlen_t>> &run_rows) {
    run = run_rows;
    const uintlen_t n = uintlen_t(run.size());
    const auto forest = make_basic_forest<version_t{}>(run);
    auto [sccs, idx] =
        calculate_strongly_connected_components_with_index<version_t{}>(forest);
    packs = sccs;
    pack_of = idx;
    npacks = sccs.node_count();
    // the condensation edges ( dedup )
    std::vector<std::vector<uintlen_t>> cond(npacks);
    for (uintlen_t u = 0; u < n; ++u)
      for (uintlen_t v : run[size_t(u)]) {
        const uintlen_t pu = idx[size_t(u)];
        const uintlen_t pv = idx[size_t(v)];
        if (pu == pv)
          continue;
        if (std::ranges::find(cond[size_t(pu)], pv) ==
            std::ranges::end(cond[size_t(pu)]))
          cond[size_t(pu)].push_back(pv);
      }
    // the Kahn line ( the ready queue rides the pack ids in order )
    std::vector<uintlen_t> indeg(npacks, 0);
    for (const auto &row : cond)
      for (auto w : row)
        ++indeg[size_t(w)];
    std::vector<uintlen_t> ready{};
    for (uintlen_t p = 0; p < npacks; ++p)
      if (!indeg[size_t(p)])
        ready.push_back(p);
    std::vector<uintlen_t> pos(npacks, uintlen_t(-1));
    for (uintlen_t h{}; h < ready.size(); ++h) {
      const uintlen_t p = ready[size_t(h)];
      pos[size_t(p)] = uintlen_t(order.size());
      order.push_back(p);
      for (uintlen_t w : cond[size_t(p)])
        if (--indeg[size_t(w)] == 0)
          ready.push_back(w);
    }
    // the dread ladder : node k ( pack order[k] ) , args = the feeding packs
    dread.assign(npacks, {});
    for (uintlen_t q = 0; q < npacks; ++q)
      for (uintlen_t p = 0; p < npacks; ++p) {
        if (p == q)
          continue;
        if (std::ranges::find(cond[size_t(p)], q) !=
            std::ranges::end(cond[size_t(p)]))
          dread[size_t(pos[size_t(q)])].push_back(pos[size_t(p)]);
      }
    // the dread seeds : the rock 's pack carries the fire
    seeds.assign(npacks, {});
    const uintlen_t root_pack = pack_of[0];
    const lr_op_t dyes[6] = {
        lr_op_t::args_only_added_op,       lr_op_t::args_mult_by_consts_op,
        lr_op_t::linear_transformation_op, lr_op_t::value_alias_op,
        lr_op_t::select_merge_op,          lr_op_t::mul_by_nonconst_op};
    for (uintlen_t k = 0; k < npacks; ++k)
      seeds[size_t(k)] = order[size_t(k)] == root_pack
                             ? lr_def_t::make_impure()
                             : lr_def_t::make_def(lr_def_t::invalid_target,
                                                  dyes[size_t((k - 1) % 6)]);
  }

  lr_draft_t dread_words() const {
    return lr_draft_t::make(make_basic_forest<version_t{}>(dread), seeds);
  }
};

inline lr_tundra_t lr_tundra() {
  lr_tundra_t t{};
  t.build(lr_run());
  return t;
}

inline int lr_fact(bool ok, const char *desc, int &total, int &failed) {
  ++total;
  if (!ok) {
    ++failed;
    std::printf("lemmingrace: %s ... FAIL\n", desc);
  } else {
    std::printf("lemmingrace: %s ... PASS\n", desc);
  }
  return ok ? 0 : 1;
}

// the lemming 's walk : frame steps from the rock , the edge pick rides the
// half-step ( the circling then the dash to the cliff )
inline uintlen_t lr_walk_pos(uintlen_t frame) {
  const auto run = lr_run();
  uintlen_t cur = 0;
  for (uintlen_t step{}; step < frame; ++step) {
    if (run[size_t(cur)].empty())
      break;
    const uintlen_t pick = (step / 2) % run[size_t(cur)].size();
    cur = run[size_t(cur)][size_t(pick)];
  }
  return cur;
}

inline int run_lemmingrace() {
  int total = 0;
  int failed = 0;
  const lr_tundra_t t = lr_tundra();
  const lr_draft_t r = t.dread_words();
  const auto args = make_basic_forest<version_t{}>(t.dread);

  // THE CRITERION : one tundra under the sweep and the oracle
  lr_fact(lr_draft_t::make_oracle(args, t.seeds).analysis_of_def ==
              r.analysis_of_def,
          "THE CRITERION : sweep == oracle over the whole tundra", total,
          failed);

  // the packs : ten , the two mills circle as packs
  lr_fact(t.npacks == 10,
          "the packs : the run collapses into 10 strongly-connected packs",
          total, failed);
  {
    bool mill_a = false;
    bool mill_b = false;
    for (uintlen_t p = 0; p < t.npacks; ++p) {
      const auto row = t.packs.get_row_of(p);
      if (std::ranges::size(row) == 2) {
        const uintlen_t a = *std::ranges::begin(row);
        const uintlen_t b = *(std::ranges::begin(row) + 1);
        mill_a = mill_a || (a == 1 && b == 3);
        mill_b = mill_b || (a == 5 && b == 6);
      }
    }
    lr_fact(mill_a && mill_b,
            "the mills : {d1,d3} and {d5,d6} circle as the two packs", total,
            failed);
  }
  lr_fact(t.pack_of[10] != t.pack_of[11],
          "the cliff pair dens sit in two different packs ( the split )", total,
          failed);
  lr_fact(t.order.size() == t.npacks,
          "the Kahn line completes : the condensation is a DAG ( 10 of 10 )",
          total, failed);

  // the dread ladder : the junction joins , the dark mill holds
  lr_fact(r.analysis_of_def[6].op() == lr_op_t::general_pure_function_op,
          "the junction : dread 6 ( pack d8 -- where the run branches meet ) "
          "joins to SAGE",
          total, failed);
  lr_fact(r.analysis_of_def[7].op() == lr_op_t::general_pure_function_op,
          "the last fork : dread 7 ( pack d9 ) joins to SAGE too", total,
          failed);
  lr_fact(r.analysis_of_def[4].op() == lr_op_t::value_alias_op &&
              !r.analysis_of_def[4].has_target(),
          "the dark mill : dread 4 ( pack {d5,d6} ) answers the UNINIT "
          "barrier ( no target )",
          total, failed);
  lr_fact(r.analysis_of_def[8].op() == lr_op_t::args_mult_by_consts_op &&
              r.analysis_of_def[8].target() == 7,
          "the cliff pair keeps MUL with the idom at the last fork", total,
          failed);
  lr_fact(r.analysis_of_def[9].op() == lr_op_t::linear_transformation_op,
          "the second cliff keeps LIN ( the chain over the fork )", total,
          failed);
  lr_fact(r.dominance_max_depth == 4, "the dread ladder tops at depth 4", total,
          failed);
  {
    bool two_joiners = true;
    for (uintlen_t k = 0; k < t.npacks; ++k)
      if (std::ranges::size(t.dread[size_t(k)]) == 2)
        two_joiners = two_joiners && r.analysis_of_def[size_t(k)].op() ==
                                         lr_op_t::general_pure_function_op;
    lr_fact(two_joiners, "every two-arg dread ( the junctions ) syncs to SAGE",
            total, failed);
  }

  // the count + the valves
  {
    lr_draft_t staged = lr_draft_t::make_copy_targets(args, t.seeds);
    const std::vector<lr_def_t> pre = staged.analysis_of_def;
    const uintlen_t sc = staged.update_operations();
    lr_draft_t oc = lr_draft_t::make_copy_targets(args, t.seeds);
    const uintlen_t occ = oc.update_operation_oracle();
    uintlen_t diff{};
    for (uintlen_t k = 0; k < t.npacks; ++k)
      diff += uintlen_t(staged.analysis_of_def[size_t(k)].op() !=
                        pre[size_t(k)].op());
    lr_fact(sc == occ && sc == diff && sc == 2,
            "the count : 2 dreads re-dyed , sweep == oracle == diff", total,
            failed);
  }
  {
    lr_draft_t again = r;
    lr_fact(!again.update_operations() && !again.update_operation_oracle(),
            "the valves : a second race over the settled tundra moves nothing",
            total, failed);
  }

  // the walk : the lemming circles the first mill then dashes to the cliff
  lr_fact(lr_walk_pos(0) == 0 && lr_walk_pos(1) == 1 && lr_walk_pos(2) == 3,
          "the walk : the lemming enters the first mill ( d0 -> d1 -> d3 )",
          total, failed);
  lr_fact(lr_walk_pos(3) == 4 && lr_walk_pos(4) == 8 && lr_walk_pos(5) == 9,
          "the walk : the dash -- d3 -> d4 -> d8 -> d9 ( the last fork )",
          total, failed);
  lr_fact(lr_walk_pos(6) == 10 && lr_walk_pos(11) == 10,
          "the dive : by frame 6 the lemming sits at the cliff d10 ( the "
          "run ends -- run[10] empty )",
          total, failed);

  // the self-fuzz : LCG tundras -- the SCC brute ( the mutual-reachability
  // classes ) + the condensation acyclicity + the Kahn completeness + the
  // lattice criterion + the count + the valve on every draw
  {
    uintlen_t checks = 0;
    uintlen_t fails = 0;
    uint64_t state = 45454545ull;
    const auto next = [&state]() noexcept {
      state = state * 6364136223846793005ull + 1442695040888963407ull;
      return state >> 33;
    };
    for (uintlen_t round{}; round < 250; ++round) {
      const uintlen_t n = 5 + uintlen_t(next() % 11);
      std::vector<std::vector<uintlen_t>> run(n);
      for (uintlen_t u = 0; u < n; ++u) {
        const uintlen_t outc = uintlen_t(next() % 4);
        for (uintlen_t k{}; k < outc; ++k) {
          const uintlen_t v = uintlen_t(next() % n);
          if (v == u)
            continue;
          if (std::ranges::find(run[size_t(u)], v) ==
              std::ranges::end(run[size_t(u)]))
            run[size_t(u)].push_back(v);
        }
      }
      lr_tundra_t tu{};
      tu.build(run);
      // the SCC brute : the mutual-reachability classes
      {
        std::vector<std::vector<uintlen_t>> reach(n,
                                                  std::vector<uintlen_t>(n, 0));
        for (uintlen_t u = 0; u < n; ++u) {
          reach[size_t(u)][size_t(u)] = 1;
          std::vector<uintlen_t> q{u};
          for (uintlen_t h{}; h < q.size(); ++h)
            for (uintlen_t v : run[size_t(q[size_t(h)])])
              if (!reach[size_t(u)][size_t(v)]) {
                reach[size_t(u)][size_t(v)] = 1;
                q.push_back(v);
              }
        }
        bool part_ok = true;
        for (uintlen_t a = 0; a < n && part_ok; ++a)
          for (uintlen_t b = 0; b < n && part_ok; ++b) {
            const bool same = tu.pack_of[size_t(a)] == tu.pack_of[size_t(b)];
            const bool mutual =
                reach[size_t(a)][size_t(b)] && reach[size_t(b)][size_t(a)];
            if (same != mutual)
              part_ok = false;
          }
        ++checks;
        if (!part_ok)
          ++fails;
      }
      // the condensation is acyclic : on the Kahn line every dread arg
      // sits at an earlier seat ( the DAG invariant )
      {
        bool acyclic = tu.order.size() == tu.npacks;
        for (uintlen_t k = 0; k < tu.npacks && acyclic; ++k)
          for (uintlen_t a : tu.dread[size_t(k)])
            if (a >= k)
              acyclic = false;
        ++checks;
        if (!acyclic)
          ++fails;
      }
      ++checks;
      if (tu.order.size() != tu.npacks)
        ++fails;
      // the lattice on the dread ladder
      {
        const auto fargs = make_basic_forest<version_t{}>(tu.dread);
        const lr_draft_t sweep = lr_draft_t::make(fargs, tu.seeds);
        const lr_draft_t oracle = lr_draft_t::make_oracle(fargs, tu.seeds);
        ++checks;
        if (sweep.analysis_of_def != oracle.analysis_of_def)
          ++fails;
        lr_draft_t staged = lr_draft_t::make_copy_targets(fargs, tu.seeds);
        const std::vector<lr_def_t> pre = staged.analysis_of_def;
        const uintlen_t sc = staged.update_operations();
        lr_draft_t oc = lr_draft_t::make_copy_targets(fargs, tu.seeds);
        const uintlen_t occ = oc.update_operation_oracle();
        uintlen_t diff{};
        for (uintlen_t k = 0; k < tu.npacks; ++k)
          diff += uintlen_t(staged.analysis_of_def[size_t(k)].op() !=
                            pre[size_t(k)].op());
        ++checks;
        if (sc != occ || sc != diff)
          ++fails;
        ++checks;
        {
          lr_draft_t settled = sweep;
          if (settled.update_operations() || settled.update_operation_oracle())
            ++fails;
        }
      }
    }
    std::printf("lemmingrace self-fuzz: %u checks, %u fails\n",
                unsigned(checks), unsigned(fails));
    if (fails)
      ++failed;
  }

  std::printf("lemmingrace: %d facts, %d failed\n", total, failed);
  return failed == 0 ? 0 : 1;
}

// the frames : the lemming racing the tundra , frame by frame .
inline void lr_pane(const std::string &left, const std::string &right,
                    std::string &out) {
  std::string l = left.substr(0, 48);
  std::string r = right.substr(0, 29);
  while (l.size() < 48)
    l += ' ';
  while (r.size() < 29)
    r += ' ';
  out += "|" + l + "|" + r + "|\n";
}

inline constexpr uintlen_t lr_frames = 12;

inline const char *lr_dye_name(lr_op_t o) {
  switch (o) {
  case lr_op_t::impure_or_constlike_op:
    return "ASH ";
  case lr_op_t::args_only_added_op:
    return "SUM ";
  case lr_op_t::args_mult_by_consts_op:
    return "MUL ";
  case lr_op_t::linear_transformation_op:
    return "LIN ";
  case lr_op_t::value_alias_op:
    return "CPY ";
  case lr_op_t::select_merge_op:
    return "SEL ";
  case lr_op_t::mul_by_nonconst_op:
    return "POL ";
  case lr_op_t::general_pure_function_op:
    return "SAGE";
  }
  return "????";
}

inline void tui_lemmingrace_frame(uintlen_t frame, std::string &out) {
  out.clear();
  frame = frame % lr_frames;
  const lr_tundra_t t = lr_tundra();
  const lr_draft_t r = t.dread_words();
  const uintlen_t pos = lr_walk_pos(frame);
  lr_pane("LEMMINGRACE -- the circling run",
          "the lemming rides den " + std::to_string(unsigned(pos)), out);
  lr_pane("the mills circle as the packs", "the dread rides the Kahn line",
          out);
  lr_pane("", "", out);
  // the tundra map : @ the lemming , o the mill dens , . the rest
  {
    char tok[12][8];
    for (uintlen_t d = 0; d < lr_dens; ++d) {
      const bool mill = t.pack_of[1] == t.pack_of[3] &&
                        (t.pack_of[size_t(d)] == t.pack_of[1] ||
                         t.pack_of[size_t(d)] == t.pack_of[5]);
      std::snprintf(tok[size_t(d)], sizeof(tok[0]), "d%02u%c", unsigned(d),
                    d == pos ? '@'
                    : mill   ? 'o'
                             : '.');
    }
    char line[64];
    std::snprintf(line, sizeof(line), "    %s  the rock ( the split )", tok[0]);
    lr_pane(line, "packs: 10 ( 2 mills )", out);
    lr_pane("   /      \\", "mill {d1,d3} circles", out);
    std::snprintf(line, sizeof(line), " %s <--> %s   %s   ( the flank )",
                  tok[1], tok[3], tok[2]);
    lr_pane(line, "mill {d5,d6} circles", out);
    lr_pane("   |         |", "the dark mill ( CPY )", out);
    std::snprintf(line, sizeof(line), "  %s        %s <--> %s  ( the mill )",
                  tok[4], tok[5], tok[6]);
    lr_pane(line, "the junction joins SAGE", out);
    lr_pane("   \\        /   \\", "the cliff pair keeps MUL/LIN", out);
    std::snprintf(line, sizeof(line), "    %s    %s   %s", tok[8], tok[7],
                  tok[9]);
    lr_pane(line, "criterion: sweep == oracle", out);
    lr_pane("     ( the straight run )  |", "count: 2 re-dyed", out);
    std::snprintf(line, sizeof(line), "         %s   %s  ( the cliff pair )",
                  tok[10], tok[11]);
    lr_pane(line, "valves: 0 moves", out);
    lr_pane("the Kahn line: 10 packs in a DAG", "the walk circles then dashes",
            out);
  }
  lr_pane("", "", out);
  // the pack table ( rotating with the frame )
  for (uintlen_t j = 0; j < 7; ++j) {
    char left[64];
    char right[48];
    const uintlen_t k = (frame + j) % t.npacks;
    std::string members;
    for (auto m : t.packs.get_row_of(t.order[size_t(k)]))
      members += std::to_string(unsigned(m)) + " ";
    std::snprintf(left, sizeof(left), "%sdread %u packs { %s}",
                  k == frame % t.npacks ? ">" : " ", unsigned(k),
                  members.c_str());
    std::snprintf(right, sizeof(right), "depth %u %s",
                  unsigned(r.dominance_depth()[size_t(k)]),
                  lr_dye_name(r.analysis_of_def[size_t(k)].op()));
    lr_pane(left, right, out);
  }
  {
    // the run meter
    std::string meter = "run  ";
    for (uintlen_t k = 0; k < 12; ++k)
      meter += (k <= frame) ? '#' : '-';
    lr_pane(meter + " frame " + std::to_string(unsigned(frame)) + "/12",
            "the tundra holds ONE image", out);
  }
  {
    uintlen_t lines{};
    for (char c : out)
      lines += uintlen_t(c == '\n');
    while (lines < 24) {
      lr_pane("", "", out);
      ++lines;
    }
  }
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
run_test_graph_users_tui_wonder_comp_agent_g_usage_lemmingrace(int argc,
                                                               char **argv) {
  (void)argc;
  (void)argv;
  return run_lemmingrace();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_GUARD_test_graph_users_tui_wonder_comp_agent_g_usage_lemmingrace_FILE_
