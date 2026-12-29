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
// usage_antmarch.hpp -- PROJECT 1 : the ant column . the ants march on the
// LEAPFROG LADDER ( every ant smells the ant ahead AND the ant three back )
// so the column 's idom ladder shortcut-cuts : the fourth ant rides depth 4 ,
// every ant past it rides depth 3 ( the scout rope beats the chain ) , and
// the pheromone lattice joins through the band -- the dead scouts ( the
// uninit barriers ) freeze the band at the join ceiling , the live rope
// carries the scent onward to SAGE .
#include "../../../../ssa_linear_analysis.hpp"

#ifndef MJZ_GUARD_test_graph_users_tui_wonder_comp_agent_g_usage_antmarch_FILE_
#define MJZ_GUARD_test_graph_users_tui_wonder_comp_agent_g_usage_antmarch_FILE_

namespace mjz::graph_ns::test_ns {

using am_draft_t = def_linear_analysis_result_t<version_t{}>;
using am_def_t = am_draft_t::def_t;
using am_op_t = am_def_t::op_flag_e;
using am_forest_t = traversal_result_t<version_t{}>;

inline constexpr uintlen_t am_ants = 12;

// the column : a0 the queen ( impure ) , ant i smells i-1 and ( i >= 4 ) the
// scout rope i-3 .
inline std::vector<std::vector<uintlen_t>> am_rows() {
  std::vector<std::vector<uintlen_t>> rows(am_ants);
  for (uintlen_t i = 1; i < am_ants; ++i) {
    rows[size_t(i)].push_back(i - 1);
    if (i >= 4)
      rows[size_t(i)].push_back(i - 3);
  }
  return rows;
}

inline std::vector<am_def_t> am_seeds() {
  std::vector<am_def_t> seeds(am_ants);
  seeds[0] = am_def_t::make_impure();
  const am_op_t dyes[6] = {
      am_op_t::args_only_added_op,       am_op_t::args_mult_by_consts_op,
      am_op_t::linear_transformation_op, am_op_t::value_alias_op,
      am_op_t::select_merge_op,          am_op_t::mul_by_nonconst_op};
  for (uintlen_t i = 1; i < am_ants; ++i)
    seeds[size_t(i)] =
        am_def_t::make_def(am_def_t::invalid_target, dyes[size_t((i - 1) % 6)]);
  return seeds;
}

inline am_forest_t am_forest() {
  return make_basic_forest<version_t{}>(am_rows());
}

inline am_draft_t am_march() {
  return am_draft_t::make(am_forest(), am_seeds());
}

inline int am_fact(bool ok, const char *desc, int &total, int &failed) {
  ++total;
  if (!ok) {
    ++failed;
    std::printf("antmarch: %s ... FAIL\n", desc);
  } else {
    std::printf("antmarch: %s ... PASS\n", desc);
  }
  return ok ? 0 : 1;
}

// the ground oracle : the set-based dominators + the copy-target twin ,
// re-derived with the textbook fixpoint ( dom(v) = {v} U INT dom(args) )
struct am_ground_t {
  std::vector<std::vector<uintlen_t>> rows{};
  std::vector<am_def_t> seeds{};
  std::vector<uintlen_t> depth{};
  std::vector<am_def_t> words{};

  void run() {
    const uintlen_t n = uintlen_t(rows.size());
    std::vector<std::vector<uintlen_t>> users(n);
    for (uintlen_t v = 0; v < n; ++v)
      for (uintlen_t a : rows[size_t(v)])
        users[size_t(a)].push_back(v);
    std::vector<uint8_t> reach(n, 0);
    std::vector<uintlen_t> roots{};
    for (uintlen_t e = 0; e < n; ++e)
      if (seeds[size_t(e)].is_impure())
        roots.push_back(e);
    {
      std::vector<uintlen_t> q = roots;
      for (auto r : roots)
        reach[size_t(r)] = 1;
      for (uintlen_t h{}; h < q.size(); ++h)
        for (uintlen_t w : users[size_t(q[size_t(h)])])
          if (!reach[size_t(w)]) {
            reach[size_t(w)] = 1;
            q.push_back(w);
          }
    }
    std::vector<std::vector<uint8_t>> dom(n, std::vector<uint8_t>(n, 0));
    const std::vector<uint8_t> full(n, 1);
    for (auto r : roots)
      dom[size_t(r)][size_t(r)] = 1;
    for (uintlen_t v = 0; v < n; ++v) {
      if (std::ranges::find(roots, v) != std::ranges::end(roots))
        continue;
      if (reach[size_t(v)])
        dom[size_t(v)] = full;
    }
    bool changed = true;
    while (changed) {
      changed = false;
      for (uintlen_t v = 0; v < n; ++v) {
        if (!reach[size_t(v)] ||
            std::ranges::find(roots, v) != std::ranges::end(roots))
          continue;
        std::vector<uint8_t> acc(n, 1);
        bool first = true;
        for (uintlen_t p : rows[size_t(v)]) {
          if (!reach[size_t(p)])
            continue;
          const std::vector<uint8_t> &pd = dom[size_t(p)];
          for (uintlen_t k = 0; k < n; ++k)
            acc[size_t(k)] =
                uint8_t(first ? pd[size_t(k)]
                              : uint8_t(acc[size_t(k)] & pd[size_t(k)]));
          first = false;
        }
        acc[size_t(v)] = 1;
        if (acc != dom[size_t(v)]) {
          dom[size_t(v)] = acc;
          changed = true;
        }
      }
    }
    std::vector<uintlen_t> idom(n, uintlen_t(-1));
    depth.assign(n, 0);
    for (uintlen_t v = 0; v < n; ++v) {
      if (!reach[size_t(v)])
        continue;
      if (std::ranges::find(roots, v) != std::ranges::end(roots)) {
        depth[size_t(v)] = 1;
        continue;
      }
      uintlen_t best = uintlen_t(-1);
      uintlen_t bestsz = 0;
      for (uintlen_t u = 0; u < n; ++u) {
        if (u == v || !dom[size_t(v)][size_t(u)])
          continue;
        uintlen_t sz{};
        for (uintlen_t k = 0; k < n; ++k)
          sz += uintlen_t(dom[size_t(u)][size_t(k)]);
        if (sz > bestsz) {
          bestsz = sz;
          best = u;
        }
      }
      idom[size_t(v)] = best;
      depth[size_t(v)] = depth[size_t(best)] + 1;
    }
    words = seeds;
    for (uintlen_t v = 0; v < n; ++v) {
      const am_def_t old = seeds[size_t(v)];
      if (old.is_impure() || old.is_uninitialized())
        continue;
      const uintlen_t t = idom[size_t(v)];
      if (t == uintlen_t(-1)) {
        if (old.is_constlike())
          continue;
        words[size_t(v)] = am_def_t::make_dependent_const();
        continue;
      }
      if (old.is_constlike()) {
        words[size_t(v)] = am_def_t::make_uninitialized();
        continue;
      }
      words[size_t(v)] = am_def_t::make_def(t, old.op());
    }
  }
};

// the flash oracle : the eager band walk re-derived ( the oracle 's own
// semantics , walked by a plain queue )
inline std::vector<am_def_t>
am_eager_ops(const std::vector<std::vector<uintlen_t>> &rows,
             const std::vector<am_def_t> &after_copy,
             const std::vector<uintlen_t> &depths) {
  std::vector<am_def_t> words = after_copy;
  const uintlen_t n = uintlen_t(rows.size());
  uintlen_t nonconst{};
  for (const auto &w : words)
    nonconst += uintlen_t(!w.is_constlike());
  if (!nonconst)
    return words;
  for (uintlen_t v = 0; v < n; ++v) {
    am_def_t cur = words[size_t(v)];
    if (cur.is_unreducible_or_alias())
      continue;
    uintlen_t diving_min{};
    if (cur.has_target())
      diving_min = depths[size_t(cur.target())];
    std::vector<uint8_t> seen(n, 0);
    std::vector<uintlen_t> q{v};
    seen[size_t(v)] = 1;
    for (uintlen_t h{}; h < q.size(); ++h) {
      const uintlen_t u = q[size_t(h)];
      if (!(u == v || (cur.has_target() && u == cur.target()))) {
        const am_def_t arg = words[size_t(u)];
        if (!arg.is_unreducible())
          cur.set_op(am_def_t::join_op(cur.op(), arg.op()));
      }
      for (uintlen_t dep : rows[size_t(u)]) {
        if (words[size_t(dep)].is_unreducible() ||
            depths[size_t(dep)] <= diving_min)
          continue;
        if (!seen[size_t(dep)]) {
          seen[size_t(dep)] = 1;
          q.push_back(dep);
        }
      }
    }
    words[size_t(v)] = cur;
  }
  return words;
}

inline int run_antmarch() {
  int total = 0;
  int failed = 0;
  const am_draft_t r = am_march();
  const auto args = am_forest();
  const auto rows = am_rows();
  const auto seeds = am_seeds();

  // THE CRITERION : the sweep + the oracle march ONE column
  am_fact(
      am_draft_t::make_oracle(args, seeds).analysis_of_def == r.analysis_of_def,
      "THE CRITERION : sweep == oracle over the whole column", total, failed);

  // the ladder : the queen rides 1 , the scout rope cuts the staircase
  am_fact(r.dominance_depth()[1] == 2 && r.dominance_depth()[3] == 4,
          "the ladder : a1 rides 2 , a3 the deep link rides 4 ( the tip )",
          total, failed);
  bool band = true;
  for (uintlen_t i = 4; i < am_ants; ++i)
    band = band && r.dominance_depth()[size_t(i)] == 3;
  am_fact(band,
          "the leapfrog : every ant past a3 rides depth 3 ( the rope "
          "beats the chain )",
          total, failed);
  am_fact(r.dominance_max_depth == 4, "the column 's max depth is 4", total,
          failed);

  // the idom shortcut : the rope makes a5 's idom the scout a1
  am_fact(r.analysis_of_def[5].target() == 1,
          "a5 's target is the scout a1 ( the i-3 rope , not the i-1 chain )",
          total, failed);
  am_fact(
      r.analysis_of_def[1].target() == 0 && r.analysis_of_def[2].target() == 1,
      "a1 smells the queen , a2 smells a1 ( the chain tip )", total, failed);

  // the pheromone climb : the chain keeps its own dye
  am_fact(r.analysis_of_def[1].op() == am_op_t::args_only_added_op &&
              r.analysis_of_def[2].op() == am_op_t::args_mult_by_consts_op &&
              r.analysis_of_def[3].op() == am_op_t::linear_transformation_op,
          "the chain climb keeps its dye ( SUM , MUL , LIN stay )", total,
          failed);

  // the band over the barrier : the dead scouts ( uninit ) block their seats
  am_fact(r.analysis_of_def[4].op() == am_op_t::value_alias_op &&
              !r.analysis_of_def[4].has_target(),
          "a4 the dead scout answers the UNINIT barrier ( no target )", total,
          failed);
  am_fact(r.analysis_of_def[10].op() == am_op_t::value_alias_op,
          "a10 the second dead scout keeps the barrier", total, failed);
  bool sage = true;
  for (uintlen_t i : {5u, 6u, 7u, 8u, 9u, 11u})
    sage = sage && r.analysis_of_def[size_t(i)].op() ==
                       am_op_t::general_pure_function_op;
  am_fact(sage,
          "the live rope carries SAGE over both barriers ( a5..a9 , "
          "a11 )",
          total, failed);

  // the count : both faces + the diff agree
  {
    am_draft_t staged = am_draft_t::make_copy_targets(args, seeds);
    const std::vector<am_def_t> pre = staged.analysis_of_def;
    const uintlen_t sc = staged.update_operations();
    am_draft_t oc = am_draft_t::make_copy_targets(args, seeds);
    const uintlen_t occ = oc.update_operation_oracle();
    uintlen_t diff{};
    for (uintlen_t i = 0; i < am_ants; ++i)
      diff += uintlen_t(staged.analysis_of_def[size_t(i)].op() !=
                        pre[size_t(i)].op());
    am_fact(sc == occ && sc == diff && sc == 6,
            "the count : 6 ants re-dyed , sweep == oracle == diff", total,
            failed);
  }
  {
    am_draft_t again = r;
    am_fact(!again.update_operations() && !again.update_operation_oracle(),
            "the valves : a second march over the settled column moves nothing",
            total, failed);
  }

  // the flow-around cut : kill a5 -- the band freezes at the join ceiling
  {
    std::vector<am_def_t> cut_seeds = seeds;
    cut_seeds[5] = am_def_t::make_uninitialized();
    const am_draft_t cut = am_draft_t::make(args, cut_seeds);
    bool frozen = true;
    for (uintlen_t i : {6u, 7u, 8u, 9u})
      frozen = frozen && cut.analysis_of_def[size_t(i)].op() ==
                             am_op_t::mul_by_nonconst_op;
    am_fact(frozen,
            "the dead a5 splits the band : a6..a9 freeze at POL ( the join "
            "ceiling rides the sibling arg )",
            total, failed);
    am_fact(cut.analysis_of_def[11].op() == am_op_t::general_pure_function_op,
            "a11 still breaks to SAGE ( the SEL x POL join )", total, failed);
    am_fact(am_draft_t::make_oracle(args, cut_seeds).analysis_of_def ==
                cut.analysis_of_def,
            "the oracle walks the same cut ( ONE image on the split column )",
            total, failed);
  }

  // the ground oracle : the set-based dominators pin the copy-target twin
  {
    am_ground_t br{};
    br.rows = rows;
    br.seeds = seeds;
    br.run();
    const am_draft_t copyt = am_draft_t::make_copy_targets(args, seeds);
    bool words_ok = br.words == copyt.analysis_of_def;
    bool depth_ok = true;
    for (uintlen_t i = 0; i < am_ants; ++i)
      depth_ok =
          depth_ok && br.depth[size_t(i)] == copyt.dominance_depth()[size_t(i)];
    am_fact(words_ok && depth_ok,
            "the ground oracle : the textbook dominator fixpoint pins the "
            "copy-target twin ( words + depths )",
            total, failed);
    const std::vector<am_def_t> eager = am_eager_ops(rows, br.words, br.depth);
    am_fact(eager == r.analysis_of_def,
            "the flash oracle : the eager band walk pins the final words",
            total, failed);
  }

  // the self-fuzz : LCG columns -- the criterion + the count + the valves +
  // both oracles on every draw
  {
    uintlen_t checks = 0;
    uintlen_t fails = 0;
    uint64_t state = 12261226ull;
    const auto next = [&state]() noexcept {
      state = state * 6364136223846793005ull + 1442695040888963407ull;
      return state >> 33;
    };
    for (uintlen_t round{}; round < 300; ++round) {
      const uintlen_t n = 4 + uintlen_t(next() % 13);
      std::vector<std::vector<uintlen_t>> frows(n);
      std::vector<am_def_t> fseeds(n);
      fseeds[0] = am_def_t::make_impure();
      for (uintlen_t i = 1; i < n; ++i) {
        frows[size_t(i)].push_back(i - 1);
        const uintlen_t ropes = uintlen_t(next() % 3);
        for (uintlen_t k{}; k < ropes; ++k)
          frows[size_t(i)].push_back(uintlen_t(next() % i));
        fseeds[size_t(i)] =
            am_def_t::make_def(am_def_t::invalid_target, am_op_t(next() % 8));
      }
      const auto fargs = make_basic_forest<version_t{}>(frows);
      const am_draft_t sweep = am_draft_t::make(fargs, fseeds);
      const am_draft_t oracle = am_draft_t::make_oracle(fargs, fseeds);
      ++checks;
      if (sweep.analysis_of_def != oracle.analysis_of_def)
        ++fails;
      am_draft_t staged = am_draft_t::make_copy_targets(fargs, fseeds);
      const std::vector<am_def_t> pre = staged.analysis_of_def;
      const uintlen_t sc = staged.update_operations();
      am_draft_t oc = am_draft_t::make_copy_targets(fargs, fseeds);
      const uintlen_t occ = oc.update_operation_oracle();
      uintlen_t diff{};
      for (uintlen_t i = 0; i < n; ++i)
        diff += uintlen_t(staged.analysis_of_def[size_t(i)].op() !=
                          pre[size_t(i)].op());
      ++checks;
      if (sc != occ || sc != diff)
        ++fails;
      ++checks;
      {
        am_draft_t settled = sweep;
        if (settled.update_operations() || settled.update_operation_oracle())
          ++fails;
      }
      am_ground_t br{};
      br.rows = frows;
      br.seeds = fseeds;
      br.run();
      const am_draft_t copyt = am_draft_t::make_copy_targets(fargs, fseeds);
      bool words_ok = br.words == copyt.analysis_of_def;
      bool depth_ok = true;
      for (uintlen_t i = 0; i < n; ++i)
        depth_ok = depth_ok &&
                   br.depth[size_t(i)] == copyt.dominance_depth()[size_t(i)];
      ++checks;
      if (!(words_ok && depth_ok))
        ++fails;
      ++checks;
      if (am_eager_ops(frows, br.words, br.depth) != oracle.analysis_of_def)
        ++fails;
    }
    std::printf("antmarch self-fuzz: %u checks, %u fails\n", unsigned(checks),
                unsigned(fails));
    if (fails)
      ++failed;
  }

  std::printf("antmarch: %d facts, %d failed\n", total, failed);
  return failed == 0 ? 0 : 1;
}

// the frames : the column marching , frame by frame .
inline void am_pane(const std::string &left, const std::string &right,
                    std::string &out) {
  std::string l = left.substr(0, 48);
  std::string r = right.substr(0, 29);
  while (l.size() < 48)
    l += ' ';
  while (r.size() < 29)
    r += ' ';
  out += "|" + l + "|" + r + "|\n";
}

inline constexpr uintlen_t am_frames = 12;

inline const char *am_dye_name(am_op_t o) {
  switch (o) {
  case am_op_t::impure_or_constlike_op:
    return "ASH ";
  case am_op_t::args_only_added_op:
    return "SUM ";
  case am_op_t::args_mult_by_consts_op:
    return "MUL ";
  case am_op_t::linear_transformation_op:
    return "LIN ";
  case am_op_t::value_alias_op:
    return "CPY ";
  case am_op_t::select_merge_op:
    return "SEL ";
  case am_op_t::mul_by_nonconst_op:
    return "POL ";
  case am_op_t::general_pure_function_op:
    return "SAGE";
  }
  return "????";
}

inline void tui_antmarch_frame(uintlen_t frame, std::string &out) {
  out.clear();
  frame = frame % am_frames;
  const am_draft_t r = am_march();
  am_pane("ANTMARCH -- the leapfrog ladder", "the column:", out);
  am_pane("every ant smells i-1 + the rope i-3", "the band joins to SAGE", out);
  am_pane("", "", out);
  for (uintlen_t i = 0; i < 12; ++i) {
    char left[64];
    char right[48];
    const char *dye = "queen";
    if (i) {
      dye = i % 6 == 1   ? "SUM  "
            : i % 6 == 2 ? "MUL  "
            : i % 6 == 3 ? "LIN  "
            : i % 6 == 4 ? "dead "
            : i % 6 == 5 ? "SEL  "
                         : "POL  ";
    }
    std::snprintf(left, sizeof(left), "%sa%02u %s ant", i == frame ? ">" : " ",
                  unsigned(i), dye);
    std::snprintf(right, sizeof(right), "depth %u %s",
                  unsigned(r.dominance_depth()[size_t(i)]),
                  am_dye_name(r.analysis_of_def[size_t(i)].op()));
    am_pane(left, right, out);
  }
  am_pane("", "", out);
  {
    // the marching trail : the column slides with the frame
    std::string trail;
    for (uintlen_t k = 0; k < 8; ++k) {
      const uintlen_t ant = (frame + k) % 12;
      char tok[16];
      std::snprintf(tok, sizeof(tok), "a%02u>", unsigned(ant));
      trail += tok;
    }
    am_pane("the march: " + trail.substr(0, 34),
            "frame " + std::to_string(unsigned(frame)) + "/12", out);
  }
  am_pane("criterion: sweep == oracle", "count: 6 re-dyed", out);
  am_pane("valves: 0 moves", "max depth: 4", out);
  am_pane("the dead scouts freeze the band", "the rope carries SAGE", out);
  am_pane("the ground oracle pins the twin", "the flash oracle pins the words",
          out);
  {
    uintlen_t lines{};
    for (char c : out)
      lines += uintlen_t(c == '\n');
    while (lines < 24) {
      am_pane("", "", out);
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
run_test_graph_users_tui_wonder_comp_agent_g_usage_antmarch(int argc,
                                                            char **argv) {
  (void)argc;
  (void)argv;
  return run_antmarch();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_GUARD_test_graph_users_tui_wonder_comp_agent_g_usage_antmarch_FILE_
