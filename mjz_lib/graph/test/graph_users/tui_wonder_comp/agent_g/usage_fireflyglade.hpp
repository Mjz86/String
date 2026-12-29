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
// usage_fireflyglade.hpp -- PROJECT 2 : the flash bush . the fireflies sit
// on a BINARY BUSH ( the lantern , twins , twigs , then the fork merges )
// and the flash climbs the dominance floors : the twins ride 2 , the twigs
// ride 3 , but THE CROWN JUNCTION RIDES 2 ( the fork merge 's idom is the
// lantern itself ) . the sync : every flash class is the running join of
// the band beneath ( the eager walk ) , the dark fireflies ( uninit
// barriers ) block their seats , and the SEL merges crown SAGE . the
// frames watch the wave climb : depth 1 lights first , then 2 , then 3 ,
// then the glade holds ONE flash .
#include "../../../../ssa_linear_analysis.hpp"

#ifndef MJZ_GUARD_test_graph_users_tui_wonder_comp_agent_g_usage_fireflyglade_FILE_
#define MJZ_GUARD_test_graph_users_tui_wonder_comp_agent_g_usage_fireflyglade_FILE_

namespace mjz::graph_ns::test_ns {

using fg_draft_t = def_linear_analysis_result_t<version_t{}>;
using fg_def_t = fg_draft_t::def_t;
using fg_op_t = fg_def_t::op_flag_e;
using fg_forest_t = traversal_result_t<version_t{}>;

inline constexpr uintlen_t fg_flies = 12;

// the bush : f0 the lantern , f1/f2 the twins , f3..f6 the twigs , f7/f8
// the fork merges , f9 the crown junction , f10/f11 the crown pair .
inline std::vector<std::vector<uintlen_t>> fg_rows() {
  std::vector<std::vector<uintlen_t>> rows(fg_flies);
  rows[1] = {0};
  rows[2] = {0};
  rows[3] = {1};
  rows[4] = {1};
  rows[5] = {2};
  rows[6] = {2};
  rows[7] = {3, 4};
  rows[8] = {5, 6};
  rows[9] = {7, 8};
  rows[10] = {9};
  rows[11] = {9};
  return rows;
}

inline std::vector<fg_def_t> fg_seeds() {
  std::vector<fg_def_t> seeds(fg_flies);
  seeds[0] = fg_def_t::make_impure();
  const fg_op_t dyes[8] = {
      fg_op_t::args_only_added_op,       fg_op_t::args_mult_by_consts_op,
      fg_op_t::linear_transformation_op, fg_op_t::value_alias_op,
      fg_op_t::select_merge_op,          fg_op_t::mul_by_nonconst_op,
      fg_op_t::general_pure_function_op, fg_op_t::impure_or_constlike_op};
  for (uintlen_t f = 1; f < fg_flies; ++f)
    seeds[size_t(f)] = fg_def_t::make_def(fg_def_t::invalid_target,
                                          dyes[size_t((f * 7 + 3) % 8)]);
  return seeds;
}

inline fg_forest_t fg_forest() {
  return make_basic_forest<version_t{}>(fg_rows());
}

inline fg_draft_t fg_glen() {
  return fg_draft_t::make(fg_forest(), fg_seeds());
}

inline int fg_fact(bool ok, const char *desc, int &total, int &failed) {
  ++total;
  if (!ok) {
    ++failed;
    std::printf("fireflyglade: %s ... FAIL\n", desc);
  } else {
    std::printf("fireflyglade: %s ... PASS\n", desc);
  }
  return ok ? 0 : 1;
}

inline int run_fireflyglade() {
  int total = 0;
  int failed = 0;
  const fg_draft_t r = fg_glen();
  const auto args = fg_forest();
  const auto seeds = fg_seeds();

  // THE CRITERION : the glade flashes ONE image
  fg_fact(
      fg_draft_t::make_oracle(args, seeds).analysis_of_def == r.analysis_of_def,
      "THE CRITERION : sweep == oracle over the whole glade", total, failed);

  // the bush 's seats : the twins ride 2 , the twigs ride 3
  fg_fact(r.dominance_depth()[1] == 2 && r.dominance_depth()[2] == 2,
          "the twins f1/f2 ride depth 2 ( the lantern 's first floor )", total,
          failed);
  bool twigs = true;
  for (uintlen_t f = 3; f <= 8; ++f)
    twigs = twigs && r.dominance_depth()[size_t(f)] == 3;
  fg_fact(twigs, "the twigs f3..f8 ride depth 3 ( the woven floor )", total,
          failed);
  fg_fact(r.dominance_depth()[9] == 2,
          "THE CROWN JUNCTION RIDES 2 : f9 's idom is the lantern itself ( "
          "the fork merge shortcuts the bush )",
          total, failed);
  fg_fact(r.dominance_depth()[10] == 3 && r.dominance_depth()[11] == 3,
          "the crown pair rides 3 ( beneath the junction )", total, failed);
  fg_fact(r.dominance_max_depth == 3, "the glade 's max depth is 3", total,
          failed);
  fg_fact(r.analysis_of_def[9].target() == 0,
          "f9 smells the lantern directly ( target 0 )", total, failed);

  // the flash classes : the twins keep their dyes
  fg_fact(r.analysis_of_def[1].op() == fg_op_t::linear_transformation_op &&
              r.analysis_of_def[2].op() == fg_op_t::args_mult_by_consts_op,
          "the twins keep LIN and MUL ( the first floor holds )", total,
          failed);
  // the ember : the visited const dies to the uninit barrier
  fg_fact(r.analysis_of_def[4].op() == fg_op_t::value_alias_op &&
              !r.analysis_of_def[4].has_target(),
          "the ember f4 ( a visited const ) DIES to the UNINIT barrier", total,
          failed);
  fg_fact(r.analysis_of_def[8].op() == fg_op_t::value_alias_op,
          "the dark firefly f8 keeps its barrier seat", total, failed);
  fg_fact(r.analysis_of_def[7].op() == fg_op_t::general_pure_function_op,
          "f7 's SEL merge crowns SAGE ( join over the dead ember 's twin )",
          total, failed);
  fg_fact(r.analysis_of_def[9].op() == fg_op_t::general_pure_function_op,
          "the crown f9 syncs to SAGE ( the running join of the band )", total,
          failed);
  fg_fact(r.analysis_of_def[10].op() == fg_op_t::args_mult_by_consts_op &&
              r.analysis_of_def[11].op() == fg_op_t::args_only_added_op,
          "the crown pair keeps MUL and SUM ( the chain above the junction )",
          total, failed);

  // the collision cell RESOLVED : the author 's e16175c fold seed ( the
  // value_alias identity start ) heals the singleton {CPY} -- the
  // make_lattice/join_lattice round-trip now HOLDS there ( join_lattice
  // (0b00010000) == CPY ) . the old pin recorded the impure-seed break ,
  // the author 's answer is the fix .
  fg_fact(fg_def_t::join_lattice(fg_def_t::make_lattice(
              fg_op_t::value_alias_op)) == fg_op_t::value_alias_op,
          "the collision cell healed : the singleton {CPY} lattice folds to "
          "CPY ( join_lattice(0b00010000) == CPY ) -- the make_lattice/"
          "join_lattice round-trip HOLDS ( the author 's e16175c fix , "
          "re-pinned )",
          total, failed);

  // the count + the valves
  {
    fg_draft_t staged = fg_draft_t::make_copy_targets(args, seeds);
    const std::vector<fg_def_t> pre = staged.analysis_of_def;
    const uintlen_t sc = staged.update_operations();
    fg_draft_t oc = fg_draft_t::make_copy_targets(args, seeds);
    const uintlen_t occ = oc.update_operation_oracle();
    uintlen_t diff{};
    for (uintlen_t f = 0; f < fg_flies; ++f)
      diff += uintlen_t(staged.analysis_of_def[size_t(f)].op() !=
                        pre[size_t(f)].op());
    fg_fact(sc == occ && sc == diff && sc == 2,
            "the count : 2 flashes re-dyed ( the SEL + the crown ) , sweep == "
            "oracle == diff",
            total, failed);
  }
  {
    fg_draft_t again = r;
    fg_fact(!again.update_operations() && !again.update_operation_oracle(),
            "the valves : a second flash over the synced glade moves nothing",
            total, failed);
  }

  // the dark crown : kill f7 's SEL -- nothing climbs to SAGE
  {
    std::vector<fg_def_t> dark = seeds;
    dark[7] = fg_def_t::make_uninitialized();
    const fg_draft_t cut = fg_draft_t::make(args, dark);
    fg_fact(cut.analysis_of_def[9].op() == fg_op_t::linear_transformation_op,
            "the darkened crown : f9 keeps its own LIN ( nothing climbs to "
            "SAGE -- both lower fireflies sit dark )",
            total, failed);
    {
      fg_draft_t staged = fg_draft_t::make_copy_targets(args, dark);
      const std::vector<fg_def_t> pre = staged.analysis_of_def;
      const uintlen_t sc = staged.update_operations();
      uintlen_t diff{};
      for (uintlen_t f = 0; f < fg_flies; ++f)
        diff += uintlen_t(staged.analysis_of_def[size_t(f)].op() !=
                          pre[size_t(f)].op());
      fg_fact(sc == 0 && diff == 0,
              "the dark crown 's count : 0 flashes re-dyed", total, failed);
    }
    fg_fact(fg_draft_t::make_oracle(args, dark).analysis_of_def ==
                cut.analysis_of_def,
            "the oracle walks the same dark glade ( ONE image )", total,
            failed);
  }

  // the self-fuzz : LCG glades -- the criterion + the count + the valves +
  // the join laws + the depth law on every draw
  {
    uintlen_t checks = 0;
    uintlen_t fails = 0;
    uint64_t state = 33313331ull;
    const auto next = [&state]() noexcept {
      state = state * 6364136223846793005ull + 1442695040888963407ull;
      return state >> 33;
    };
    for (uintlen_t round{}; round < 300; ++round) {
      // the join laws : commutativity + associativity + idempotence + the
      // packed-lattice table + the CPY identity , over foldable dyes
      const uintlen_t a = uintlen_t(next() % 8);
      const uintlen_t b = uintlen_t(next() % 8);
      const uintlen_t c = uintlen_t(next() % 8);
      ++checks;
      if (fg_def_t::join_op(fg_op_t(a), fg_op_t(b)) !=
          fg_def_t::join_op(fg_op_t(b), fg_op_t(a)))
        ++fails;
      ++checks;
      if (fg_def_t::join_op(fg_def_t::join_op(fg_op_t(a), fg_op_t(b)),
                            fg_op_t(c)) !=
          fg_def_t::join_op(fg_op_t(a),
                            fg_def_t::join_op(fg_op_t(b), fg_op_t(c))))
        ++fails;
      ++checks;
      if (fg_def_t::join_op(fg_op_t(a), fg_op_t(a)) != fg_op_t(a))
        ++fails;
      ++checks;
      // the lattice-table law holds on every pair save the pinned collision
      // cell ( a == b == CPY )
      if (!(a == b && fg_op_t(a) == fg_op_t::value_alias_op) &&
          fg_def_t::join_lattice(uint8_t((1u << a) | (1u << b))) !=
              fg_def_t::join_op(fg_op_t(a), fg_op_t(b)))
        ++fails;
      ++checks;
      if (fg_def_t::join_op(fg_op_t(a), fg_op_t::value_alias_op) != fg_op_t(a))
        ++fails;
      // the glade
      const uintlen_t n = 4 + uintlen_t(next() % 11);
      std::vector<std::vector<uintlen_t>> frows(n);
      std::vector<fg_def_t> fseeds(n);
      fseeds[0] = fg_def_t::make_impure();
      for (uintlen_t f = 1; f < n; ++f) {
        const uintlen_t argc = uintlen_t(next() % 2) + 1;
        for (uintlen_t k{}; k < argc; ++k)
          frows[size_t(f)].push_back(uintlen_t(next() % f));
        fseeds[size_t(f)] =
            fg_def_t::make_def(fg_def_t::invalid_target, fg_op_t(next() % 8));
      }
      const auto fargs = make_basic_forest<version_t{}>(frows);
      const fg_draft_t sweep = fg_draft_t::make(fargs, fseeds);
      const fg_draft_t oracle = fg_draft_t::make_oracle(fargs, fseeds);
      ++checks;
      if (sweep.analysis_of_def != oracle.analysis_of_def)
        ++fails;
      fg_draft_t staged = fg_draft_t::make_copy_targets(fargs, fseeds);
      const std::vector<fg_def_t> pre = staged.analysis_of_def;
      const uintlen_t sc = staged.update_operations();
      fg_draft_t oc = fg_draft_t::make_copy_targets(fargs, fseeds);
      const uintlen_t occ = oc.update_operation_oracle();
      uintlen_t diff{};
      for (uintlen_t f = 0; f < n; ++f)
        diff += uintlen_t(staged.analysis_of_def[size_t(f)].op() !=
                          pre[size_t(f)].op());
      ++checks;
      if (sc != occ || sc != diff)
        ++fails;
      ++checks;
      {
        fg_draft_t settled = sweep;
        if (settled.update_operations() || settled.update_operation_oracle())
          ++fails;
      }
      // the depth law : every foldable word 's depth rides its idom 's + 1
      ++checks;
      for (uintlen_t f = 0; f < n; ++f) {
        const fg_def_t w = sweep.analysis_of_def[size_t(f)];
        if (!w.has_target() || w.is_unreducible_or_alias())
          continue;
        if (sweep.dominance_depth()[size_t(f)] !=
            sweep.dominance_depth()[size_t(w.target())] + 1)
          ++fails;
      }
    }
    std::printf("fireflyglade self-fuzz: %u checks, %u fails\n",
                unsigned(checks), unsigned(fails));
    if (fails)
      ++failed;
  }

  std::printf("fireflyglade: %d facts, %d failed\n", total, failed);
  return failed == 0 ? 0 : 1;
}

// the frames : the wave climbing the bush , then the synced glade .
inline void fg_pane(const std::string &left, const std::string &right,
                    std::string &out) {
  std::string l = left.substr(0, 48);
  std::string r = right.substr(0, 29);
  while (l.size() < 48)
    l += ' ';
  while (r.size() < 29)
    r += ' ';
  out += "|" + l + "|" + r + "|\n";
}

inline constexpr uintlen_t fg_frames = 12;

inline const char *fg_dye_name(fg_op_t o) {
  switch (o) {
  case fg_op_t::impure_or_constlike_op:
    return "ASH ";
  case fg_op_t::args_only_added_op:
    return "SUM ";
  case fg_op_t::args_mult_by_consts_op:
    return "MUL ";
  case fg_op_t::linear_transformation_op:
    return "LIN ";
  case fg_op_t::value_alias_op:
    return "CPY ";
  case fg_op_t::select_merge_op:
    return "SEL ";
  case fg_op_t::mul_by_nonconst_op:
    return "POL ";
  case fg_op_t::general_pure_function_op:
    return "SAGE";
  }
  return "????";
}

inline void tui_fireflyglade_frame(uintlen_t frame, std::string &out) {
  out.clear();
  frame = frame % fg_frames;
  const fg_draft_t r = fg_glen();
  const uintlen_t wave = frame < 6 ? frame : uintlen_t(3);
  fg_pane("FIREFLYGLADE -- the flash bush",
          "the wave: level " + std::to_string(unsigned(wave)), out);
  fg_pane("the lantern lights the floors upward", "the sync: ONE image", out);
  fg_pane("", "", out);
  // the bush , lit by the wave : depth <= wave flashes ( * ) , else dark ( . )
  {
    char tok[12][8];
    for (uintlen_t f = 0; f < fg_flies; ++f)
      std::snprintf(tok[size_t(f)], sizeof(tok[0]), "f%02u%c", unsigned(f),
                    r.dominance_depth()[size_t(f)] <= wave ? '*' : '.');
    char line[64];
    std::snprintf(line, sizeof(line), "     %s   %s   <- the crown pair",
                  tok[10], tok[11]);
    fg_pane(line, "depth 1: the lantern", out);
    fg_pane("       \\  /", "depth 2: twins + crown", out);
    std::snprintf(line, sizeof(line), "      %s     <- the crown junction",
                  tok[9]);
    fg_pane(line, "depth 3: the twigs", out);
    fg_pane("     /    \\     ( the crown rides 2 )", "* = flashing", out);
    std::snprintf(line, sizeof(line), "   %s     %s", tok[7], tok[8]);
    fg_pane(line, ". = still dark", out);
    fg_pane("  / |  \\    /  \\", "the ember dies (CPY)", out);
    std::snprintf(line, sizeof(line), "%s %s  %s %s", tok[3], tok[4], tok[5],
                  tok[6]);
    fg_pane(line, "the dark keeps (CPY)", out);
    fg_pane("   \\ /      \\ /", "SEL merges crown SAGE", out);
    std::snprintf(line, sizeof(line), "    %s     %s", tok[1], tok[2]);
    fg_pane(line, "count: 2 re-dyed", out);
    fg_pane("      \\    /", "valves: 0 moves", out);
    std::snprintf(line, sizeof(line), "      %s  the lantern", tok[0]);
    fg_pane(line, "criterion: sweep == oracle", out);
  }
  fg_pane("", "", out);
  // the flash table
  for (uintlen_t f = 0; f < 8; ++f) {
    char left[64];
    char right[48];
    const uintlen_t fly = (frame + f) % 12;
    std::snprintf(left, sizeof(left), "%sf%02u depth %u %s",
                  f == frame % 8 ? ">" : " ", unsigned(fly),
                  unsigned(r.dominance_depth()[size_t(fly)]),
                  fg_dye_name(r.analysis_of_def[size_t(fly)].op()));
    std::snprintf(right, sizeof(right), "target %u",
                  unsigned(r.analysis_of_def[size_t(fly)].target()));
    fg_pane(left, right, out);
  }
  {
    // the sync meter
    std::string meter = "sync ";
    for (uintlen_t k = 0; k < 12; ++k)
      meter += (k <= frame) ? '#' : '-';
    fg_pane(meter + " frame " + std::to_string(unsigned(frame)) + "/12",
            "criterion: sweep == oracle", out);
  }
  {
    uintlen_t lines{};
    for (char c : out)
      lines += uintlen_t(c == '\n');
    while (lines < 24) {
      fg_pane("", "", out);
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
run_test_graph_users_tui_wonder_comp_agent_g_usage_fireflyglade(int argc,
                                                                char **argv) {
  (void)argc;
  (void)argv;
  return run_fireflyglade();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_GUARD_test_graph_users_tui_wonder_comp_agent_g_usage_fireflyglade_FILE_
