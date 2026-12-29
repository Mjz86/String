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
// usage_flywaygate.hpp -- PROJECT 3 : the migration gates . the flocks ride
// a DELTA of wetlands ( the nursery , three prongs , the merging gates ,
// the winter ground ) : the WAVE rides the breadth-first legs ( the
// front takes six legs , the lost lakes never see a flock ) while the WIND
// WORDS ride the dominance ladder ( the idom depths -- a different map of
// the same flyway ) . the gates merge their winds to SAGE , the fog gates
// ( the uninit barriers ) hold their seats , and the criterion says the
// sweep and the oracle agree on ONE sky .
#include "../../../../search_breadth_first.hpp"
#include "../../../../ssa_linear_analysis.hpp"

#ifndef MJZ_GUARD_test_graph_users_tui_wonder_comp_agent_g_usage_flywaygate_FILE_
#define MJZ_GUARD_test_graph_users_tui_wonder_comp_agent_g_usage_flywaygate_FILE_

namespace mjz::graph_ns::test_ns {

using fw_draft_t = def_linear_analysis_result_t<version_t{}>;
using fw_def_t = fw_draft_t::def_t;
using fw_op_t = fw_def_t::op_flag_e;
using fw_forest_t = traversal_result_t<version_t{}>;

inline constexpr uintlen_t fw_lakes = 14;

// the flyway : w0 the nursery , w1..w3 the prongs , w4/w5 the first gates ,
// w6/w7 the shelves , w8 the second gate , w9/w10 the third , w11 the
// winter ground , w12/w13 the lost lakes ( nobody lands there ) .
inline std::vector<std::vector<uintlen_t>> fw_rows() {
  std::vector<std::vector<uintlen_t>> rows(fw_lakes);
  rows[1] = {0};
  rows[2] = {0};
  rows[3] = {0};
  rows[4] = {1, 2};
  rows[5] = {2, 3};
  rows[6] = {4};
  rows[7] = {5};
  rows[8] = {4, 5};
  rows[9] = {6, 7};
  rows[10] = {8, 9};
  rows[11] = {10};
  return rows;
}

inline std::vector<std::vector<uintlen_t>> fw_legs() {
  std::vector<std::vector<uintlen_t>> legs(fw_lakes);
  legs[0] = {1, 2, 3};
  legs[1] = {4};
  legs[2] = {4, 5};
  legs[3] = {5};
  legs[4] = {6, 8};
  legs[5] = {7, 8};
  legs[6] = {9};
  legs[7] = {9};
  legs[8] = {10};
  legs[9] = {10};
  legs[10] = {11};
  return legs;
}

inline std::vector<fw_def_t> fw_seeds() {
  std::vector<fw_def_t> seeds(fw_lakes);
  seeds[0] = fw_def_t::make_impure();
  const fw_op_t winds[6] = {
      fw_op_t::value_alias_op,         fw_op_t::select_merge_op,
      fw_op_t::mul_by_nonconst_op,     fw_op_t::args_only_added_op,
      fw_op_t::args_mult_by_consts_op, fw_op_t::linear_transformation_op};
  for (uintlen_t w = 1; w < 12; ++w)
    seeds[size_t(w)] = fw_def_t::make_def(fw_def_t::invalid_target,
                                          winds[size_t((w - 1) % 6)]);
  seeds[12] =
      fw_def_t::make_def(fw_def_t::invalid_target, fw_op_t::args_only_added_op);
  seeds[13] =
      fw_def_t::make_def(fw_def_t::invalid_target, fw_op_t::select_merge_op);
  return seeds;
}

inline fw_forest_t fw_upstream() {
  return make_basic_forest<version_t{}>(fw_rows());
}

inline fw_forest_t fw_downstream() {
  return make_basic_forest<version_t{}>(fw_legs());
}

inline fw_draft_t fw_sky() {
  return fw_draft_t::make(fw_upstream(), fw_seeds());
}

// the wave : the breadth-first legs from the nursery
inline std::pair<std::vector<uintlen_t>, uintlen_t> fw_wave() {
  std::vector<uintlen_t> level(fw_lakes, 0);
  const auto legs = fw_downstream();
  const auto [maxlvl, seen] =
      calculate_breadth_first_levels_no_parent<version_t{}>(
          std::span<uintlen_t>(level), std::vector<uintlen_t>(fw_lakes), legs,
          std::views::iota(uintlen_t(0), uintlen_t(1)),
          [](uintlen_t, uintlen_t) noexcept {},
          [](edge_id_t<version_t{}>) noexcept {},
          [](edge_id_t<version_t{}>) noexcept {});
  return {level, uintlen_t(maxlvl * 100 + seen)};
}

inline int fw_fact(bool ok, const char *desc, int &total, int &failed) {
  ++total;
  if (!ok) {
    ++failed;
    std::printf("flywaygate: %s ... FAIL\n", desc);
  } else {
    std::printf("flywaygate: %s ... PASS\n", desc);
  }
  return ok ? 0 : 1;
}

inline int run_flywaygate() {
  int total = 0;
  int failed = 0;
  const fw_draft_t r = fw_sky();
  const auto args = fw_upstream();
  const auto seeds = fw_seeds();
  const auto [level, packed] = fw_wave();
  const uintlen_t maxlvl = packed / 100;
  const uintlen_t seen = packed % 100;

  // THE CRITERION : one sky over the flyway
  fw_fact(
      fw_draft_t::make_oracle(args, seeds).analysis_of_def == r.analysis_of_def,
      "THE CRITERION : sweep == oracle over the whole flyway", total, failed);

  // the wave : six legs , twelve lakes seen
  fw_fact(maxlvl == 6 && seen == 12,
          "the wave : the front takes 6 legs and sees the 12 live lakes", total,
          failed);
  bool leg2 = true;
  for (uintlen_t w = 1; w <= 3; ++w)
    leg2 = leg2 && level[size_t(w)] == 2;
  fw_fact(leg2, "the prongs w1..w3 ride leg 2 ( the nursery 's daughters )",
          total, failed);
  fw_fact(level[11] == 6, "the winter ground w11 rides leg 6 ( the last stop )",
          total, failed);
  {
    // the lost lakes : the wave never lands there
    uintlen_t misses = 0;
    std::vector<uintlen_t> missed{};
    const auto legs = fw_downstream();
    misses = for_each_unreachable_block<version_t{}>(
        legs, std::views::iota(uintlen_t(0), uintlen_t(1)),
        [&missed](uintlen_t n) noexcept { missed.push_back(n); });
    fw_fact(misses == 2 && missed.size() == 2 && missed[0] == 12 &&
                missed[1] == 13,
            "for_each_unreachable_block : the wave misses the two lost lakes "
            "w12 + w13",
            total, failed);
  }
  fw_fact(r.analysis_of_def[12].op() == fw_op_t::impure_or_constlike_op &&
              !r.analysis_of_def[12].has_target(),
          "the lost lakes sit const in the fog ( the dependent-const word )",
          total, failed);
  fw_fact(r.dominance_depth()[12] == 0 && r.dominance_depth()[13] == 0,
          "the lost lakes ride depth 0 ( nobody 's idom )", total, failed);

  // the wind words : the fog gates hold , the merges sync to SAGE
  fw_fact(r.analysis_of_def[1].op() == fw_op_t::value_alias_op &&
              !r.analysis_of_def[1].has_target(),
          "w1 the fog gate answers the UNINIT barrier ( no target )", total,
          failed);
  fw_fact(r.analysis_of_def[7].op() == fw_op_t::value_alias_op,
          "w7 the second fog gate keeps its barrier", total, failed);
  bool sage = true;
  for (uintlen_t w : {4u, 5u, 8u, 9u, 10u})
    sage = sage && r.analysis_of_def[size_t(w)].op() ==
                       fw_op_t::general_pure_function_op;
  fw_fact(sage, "the merge gates w4/w5/w8/w9/w10 sync their winds to SAGE",
          total, failed);
  fw_fact(r.analysis_of_def[2].op() == fw_op_t::select_merge_op &&
              r.analysis_of_def[3].op() == fw_op_t::mul_by_nonconst_op,
          "the prong winds keep SEL and POL ( the unmerged prongs )", total,
          failed);
  fw_fact(r.analysis_of_def[6].op() == fw_op_t::linear_transformation_op &&
              r.analysis_of_def[6].target() == 4,
          "w6 's LIN keeps and its idom is the gate w4 ( the ladder )", total,
          failed);
  fw_fact(r.analysis_of_def[11].op() == fw_op_t::args_mult_by_consts_op &&
              r.analysis_of_def[11].target() == 10,
          "the winter ground keeps MUL with its idom at w10", total, failed);

  // the duality : the wave ( BFS legs ) and the ladder ( idom depths ) are
  // two different maps of the same flyway
  fw_fact(level[6] == 4 && r.dominance_depth()[6] == 3,
          "the duality : w6 rides leg 4 on the wave but depth 3 on the ladder",
          total, failed);
  fw_fact(r.dominance_max_depth == 3 && maxlvl == 6,
          "the ladder tops at 3 , the wave at 6 ( two maps , one flyway )",
          total, failed);
  fw_fact(r.total_nonconst_count == 12,
          "the nonconst wave counts 12 ( the const lakes do not ride )", total,
          failed);

  // the count + the valves
  {
    fw_draft_t staged = fw_draft_t::make_copy_targets(args, seeds);
    const std::vector<fw_def_t> pre = staged.analysis_of_def;
    const uintlen_t sc = staged.update_operations();
    fw_draft_t oc = fw_draft_t::make_copy_targets(args, seeds);
    const uintlen_t occ = oc.update_operation_oracle();
    uintlen_t diff{};
    for (uintlen_t w = 0; w < fw_lakes; ++w)
      diff += uintlen_t(staged.analysis_of_def[size_t(w)].op() !=
                        pre[size_t(w)].op());
    fw_fact(sc == occ && sc == diff && sc == 5,
            "the count : 5 winds re-dyed , sweep == oracle == diff", total,
            failed);
  }
  {
    fw_draft_t again = r;
    fw_fact(!again.update_operations() && !again.update_operation_oracle(),
            "the valves : a second flight over the settled sky moves nothing",
            total, failed);
  }

  // the self-fuzz : LCG deltas -- the criterion + the count + the valves +
  // the breadth-first brute + the unreachable brute on every draw
  {
    uintlen_t checks = 0;
    uintlen_t fails = 0;
    uint64_t state = 77733311ull;
    const auto next = [&state]() noexcept {
      state = state * 6364136223846793005ull + 1442695040888963407ull;
      return state >> 33;
    };
    for (uintlen_t round{}; round < 300; ++round) {
      const uintlen_t n = 4 + uintlen_t(next() % 12);
      // the legs : each lake flies to 0..3 lakes ahead ( some isolated )
      std::vector<std::vector<uintlen_t>> legs(n);
      for (uintlen_t w = 0; w < n; ++w) {
        if (w + 1 >= n)
          continue; // the last lake : a winter ground
        if (next() % 8 == 0)
          continue; // the lost lake seat
        const uintlen_t outc = uintlen_t(next() % 3);
        for (uintlen_t k{}; k < outc; ++k) {
          const uintlen_t v = w + 1 + uintlen_t(next() % (n - w - 1));
          if (std::ranges::find(legs[size_t(w)], v) ==
              std::ranges::end(legs[size_t(w)]))
            legs[size_t(w)].push_back(v);
        }
      }
      // the transpose : the upstream rows
      std::vector<std::vector<uintlen_t>> rows(n);
      for (uintlen_t w = 0; w < n; ++w)
        for (uintlen_t v : legs[size_t(w)])
          rows[size_t(v)].push_back(w);
      std::vector<fw_def_t> fseeds(n);
      fseeds[0] = fw_def_t::make_impure();
      for (uintlen_t w = 1; w < n; ++w)
        fseeds[size_t(w)] =
            fw_def_t::make_def(fw_def_t::invalid_target, fw_op_t(next() % 8));
      const auto fargs = make_basic_forest<version_t{}>(rows);
      const fw_draft_t sweep = fw_draft_t::make(fargs, fseeds);
      const fw_draft_t oracle = fw_draft_t::make_oracle(fargs, fseeds);
      ++checks;
      if (sweep.analysis_of_def != oracle.analysis_of_def)
        ++fails;
      fw_draft_t staged = fw_draft_t::make_copy_targets(fargs, fseeds);
      const std::vector<fw_def_t> pre = staged.analysis_of_def;
      const uintlen_t sc = staged.update_operations();
      fw_draft_t oc = fw_draft_t::make_copy_targets(fargs, fseeds);
      const uintlen_t occ = oc.update_operation_oracle();
      uintlen_t diff{};
      for (uintlen_t w = 0; w < n; ++w)
        diff += uintlen_t(staged.analysis_of_def[size_t(w)].op() !=
                          pre[size_t(w)].op());
      ++checks;
      if (sc != occ || sc != diff)
        ++fails;
      ++checks;
      {
        fw_draft_t settled = sweep;
        if (settled.update_operations() || settled.update_operation_oracle())
          ++fails;
      }
      // the wave brute : a plain queue BFS vs the kernel 's callback walk
      const auto fledges = make_basic_forest<version_t{}>(legs);
      std::vector<uintlen_t> klevel(n, 0);
      const auto [kmax, kseen] =
          calculate_breadth_first_levels_no_parent<version_t{}>(
              std::span<uintlen_t>(klevel), std::vector<uintlen_t>(n), fledges,
              std::views::iota(uintlen_t(0), uintlen_t(1)),
              [](uintlen_t, uintlen_t) noexcept {},
              [](edge_id_t<version_t{}>) noexcept {},
              [](edge_id_t<version_t{}>) noexcept {});
      std::vector<uintlen_t> blevel(n, 0);
      std::vector<uintlen_t> q{0};
      blevel[0] = 1;
      uintlen_t bmax = 1;
      for (uintlen_t h{}; h < q.size(); ++h) {
        const uintlen_t u = q[size_t(h)];
        for (uintlen_t v : legs[size_t(u)]) {
          if (blevel[size_t(v)])
            continue;
          blevel[size_t(v)] = blevel[size_t(u)] + 1;
          bmax = std::max(bmax, blevel[size_t(v)]);
          q.push_back(v);
        }
      }
      ++checks;
      if (klevel != blevel || kmax != bmax || kseen != q.size())
        ++fails;
      // the unreachable brute : the set difference
      uintlen_t kmiss{};
      const auto miss_cb = [&kmiss](uintlen_t) noexcept { ++kmiss; };
      kmiss = for_each_unreachable_block<version_t{}>(
          fledges, std::views::iota(uintlen_t(0), uintlen_t(1)), miss_cb);
      uintlen_t bmiss{};
      for (uintlen_t w = 0; w < n; ++w)
        bmiss += uintlen_t(!blevel[size_t(w)]);
      ++checks;
      if (kmiss != bmiss)
        ++fails;
    }
    std::printf("flywaygate self-fuzz: %u checks, %u fails\n", unsigned(checks),
                unsigned(fails));
    if (fails)
      ++failed;
  }

  std::printf("flywaygate: %d facts, %d failed\n", total, failed);
  return failed == 0 ? 0 : 1;
}

// the frames : the migration front sweeping the delta , leg by leg .
inline void fw_pane(const std::string &left, const std::string &right,
                    std::string &out) {
  std::string l = left.substr(0, 48);
  std::string r = right.substr(0, 29);
  while (l.size() < 48)
    l += ' ';
  while (r.size() < 29)
    r += ' ';
  out += "|" + l + "|" + r + "|\n";
}

inline constexpr uintlen_t fw_frames = 12;

inline const char *fw_wind_name(fw_op_t o) {
  switch (o) {
  case fw_op_t::impure_or_constlike_op:
    return "ASH ";
  case fw_op_t::args_only_added_op:
    return "SUM ";
  case fw_op_t::args_mult_by_consts_op:
    return "MUL ";
  case fw_op_t::linear_transformation_op:
    return "LIN ";
  case fw_op_t::value_alias_op:
    return "CPY ";
  case fw_op_t::select_merge_op:
    return "SEL ";
  case fw_op_t::mul_by_nonconst_op:
    return "POL ";
  case fw_op_t::general_pure_function_op:
    return "SAGE";
  }
  return "????";
}

inline void tui_flywaygate_frame(uintlen_t frame, std::string &out) {
  out.clear();
  frame = frame % fw_frames;
  const fw_draft_t r = fw_sky();
  const auto [level, packed] = fw_wave();
  const uintlen_t front = frame / 2 + 1;
  fw_pane("FLYWAYGATE -- the migration gates",
          "the front: leg " + std::to_string(unsigned(front)), out);
  fw_pane("the wave rides the BFS legs", "the winds ride the ladder", out);
  fw_pane("", "", out);
  // the delta map , the front sweeping leg by leg
  {
    char tok[14][8];
    for (uintlen_t w = 0; w < fw_lakes; ++w)
      std::snprintf(tok[size_t(w)], sizeof(tok[0]), "%c%02u%c",
                    w == 0 ? 'N' : 'w', unsigned(w),
                    (w < 12 && level[size_t(w)] <= front) ? '~' : ' ');
    char line[64];
    std::snprintf(line, sizeof(line), "        %s  the nursery", tok[0]);
    fw_pane(line, "wave: 6 legs, 12 lakes", out);
    fw_pane("      /    |    \\", "2 lost lakes", out);
    std::snprintf(line, sizeof(line), "    %s  %s  %s  ( the prongs )", tok[1],
                  tok[2], tok[3]);
    fw_pane(line, "the fog gate w1 (CPY)", out);
    fw_pane("      \\   /  \\  /", "the gates merge to SAGE", out);
    std::snprintf(line, sizeof(line), "       %s    %s", tok[4], tok[5]);
    fw_pane(line, "the shelves keep LIN/CPY", out);
    fw_pane("      /  \\    /  \\", "w6 's idom is w4", out);
    std::snprintf(line, sizeof(line), "     %s  %s  %s", tok[6], tok[8],
                  tok[7]);
    fw_pane(line, "the duality: leg vs depth", out);
    fw_pane("       \\  /  \\  /", "the winter w11 ( leg 6 )", out);
    std::snprintf(line, sizeof(line), "        %s   %s", tok[9], tok[10]);
    fw_pane(line, "the ladder tops at 3", out);
    fw_pane("          \\  /", "the wave tops at 6", out);
    std::snprintf(line, sizeof(line), "        %s  the winter ground", tok[11]);
    fw_pane(line, "criterion: sweep == oracle", out);
    std::snprintf(line, sizeof(line),
                  "   %s %s  the lost lakes ( never reached )", tok[12],
                  tok[13]);
    fw_pane(line, "count: 5 winds re-dyed", out);
  }
  fw_pane("", "", out);
  // the lake table ( the front 's birds circle the current leg )
  for (uintlen_t k = 0; k < 7; ++k) {
    char left[64];
    char right[48];
    const uintlen_t w = (frame + k) % 12;
    std::snprintf(left, sizeof(left), "%sw%02u leg %u depth %u %s",
                  level[size_t(w)] == front ? ">" : " ", unsigned(w),
                  unsigned(level[size_t(w)]),
                  unsigned(r.dominance_depth()[size_t(w)]),
                  fw_wind_name(r.analysis_of_def[size_t(w)].op()));
    std::snprintf(right, sizeof(right), "target %u",
                  unsigned(r.analysis_of_def[size_t(w)].target()));
    fw_pane(left, right, out);
  }
  {
    // the migration meter
    std::string meter = "fly  ";
    for (uintlen_t k = 0; k < 12; ++k)
      meter += (k <= frame) ? '~' : '-';
    fw_pane(meter + " frame " + std::to_string(unsigned(frame)) + "/12",
            "valves: 0 moves", out);
  }
  {
    uintlen_t lines{};
    for (char c : out)
      lines += uintlen_t(c == '\n');
    while (lines < 24) {
      fw_pane("", "", out);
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
run_test_graph_users_tui_wonder_comp_agent_g_usage_flywaygate(int argc,
                                                              char **argv) {
  (void)argc;
  (void)argv;
  return run_flywaygate();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_GUARD_test_graph_users_tui_wonder_comp_agent_g_usage_flywaygate_FILE_
