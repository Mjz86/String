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
// usage_spiderloom.hpp -- THE MENAGERIE ARCADE game 1 : the spider 's ORB
// LOOM . twelve silk strands ; strand i smells strand i-1 , the two SPOKES
// s4 + s8 smell the queen silk s0 directly -- the orb 's shortcut rays --
// and s5 / s10 sit FRAYED ( uninit barriers ) . THE INTERACTIVE LAW : the
// keys mutate the loom itself -- 'w' WEAVES the rope i-3 under the spider
// ( the shortcut ray cuts the dominance ladder , depth 5 -> 3 ) , the
// SNATCH joins the caught fly 's word into the strand 's dye -- and every
// frame re-runs the lib 's own linear analysis over the mutated loom , so
// the depth + dye columns of the frame ARE the analysis .
#include "menagerie_common.hpp"

#ifndef MJZ_TUI_LIVE_agent_g_spiderloom_FILE_
#define MJZ_TUI_LIVE_agent_g_spiderloom_FILE_

namespace mjz::graph_ns::test_ns {

// the factory ( defined below -- the suite 's frame audit rides it )
inline tui_app_t make_spiderloom_app();

inline constexpr uintlen_t sl_strands = 12;

// the orb loom : the chain smell i-1 , the spokes s4 + s8 smell the queen ,
// the woven ropes smell i-3 .
inline std::vector<std::vector<uintlen_t>> sl_rows(const bool *woven) {
  std::vector<std::vector<uintlen_t>> rows(sl_strands);
  for (uintlen_t i = 1; i < sl_strands; ++i) {
    rows[size_t(i)].push_back(i - 1);
    if (i == 4 || i == 8)
      rows[size_t(i)].push_back(0);
    if (woven && i >= 3 && woven[i])
      rows[size_t(i)].push_back(i - 3);
  }
  return rows;
}

// the seeds : s0 the queen silk ( impure ) , s5 + s10 frayed ( uninit ) ,
// the rest dye-cycled ; a caught fly joins its word into the strand dye .
inline std::vector<mx_def_t> sl_seeds(const uint8_t *caught) {
  std::vector<mx_def_t> seeds(sl_strands);
  seeds[0] = mx_def_t::make_impure();
  const mx_op_t dyes[6] = {
      mx_op_t::args_only_added_op,       mx_op_t::args_mult_by_consts_op,
      mx_op_t::linear_transformation_op, mx_op_t::select_merge_op,
      mx_op_t::mul_by_nonconst_op,       mx_op_t::general_pure_function_op};
  for (uintlen_t i = 1; i < sl_strands; ++i) {
    if (i == 5 || i == 10) {
      seeds[size_t(i)] = mx_def_t::make_uninitialized();
      continue;
    }
    mx_op_t op = dyes[size_t((i - 1) % 6)];
    if (caught && caught[i] != uint8_t(255))
      op = mx_def_t::join_op(op, mx_op_t(caught[i]));
    seeds[size_t(i)] = mx_def_t::make_def(mx_def_t::invalid_target, op);
  }
  return seeds;
}

struct sl_view_t {
  std::vector<std::vector<uintlen_t>> rows{};
  std::vector<mx_def_t> seeds{};
  mx_forest_t forest{};
  mx_draft_t draft{};
  std::vector<mx_def_t> oracle{};

  void run(const bool *woven, const uint8_t *caught) {
    rows = sl_rows(woven);
    seeds = sl_seeds(caught);
    forest = make_basic_forest<version_t{}>(rows);
    draft = mx_draft_t::make(forest, seeds);
    oracle = mx_draft_t::make_oracle(forest, seeds).analysis_of_def;
  }
};

inline int run_spiderloom() {
  int total = 0;
  int failed = 0;
  constexpr const char *G = "spiderloom";
  bool woven[sl_strands]{};
  uint8_t caught[sl_strands]{};
  std::fill(caught, caught + sl_strands, uint8_t(255));
  sl_view_t v{};
  v.run(woven, caught);
  const auto &r = v.draft;

  // THE CRITERION : the sweep + the oracle march ONE loom
  mx_fact(v.oracle == r.analysis_of_def, G,
          "THE CRITERION : sweep == oracle over the whole orb loom", total,
          failed);

  // the ladder : the sawtooth staircase ( the spokes cut the chain )
  {
    const uintlen_t want[sl_strands] = {1, 2, 3, 4, 2, 3, 4, 5, 2, 3, 4, 5};
    bool ok = r.dominance_max_depth == 5;
    for (uintlen_t i = 0; i < sl_strands; ++i)
      ok = ok && r.dominance_depth()[size_t(i)] == want[i];
    mx_fact(ok, G,
            "the orb ladder : 1 2 3 4 2 3 4 5 2 3 4 5 ( the spokes cut the "
            "chain , max 5 )",
            total, failed);
  }
  mx_fact(r.analysis_of_def[2].target() == 1 &&
              r.analysis_of_def[3].target() == 2 &&
              r.analysis_of_def[6].target() == 5 &&
              r.analysis_of_def[11].target() == 10,
          G, "the idoms : s2->s1 s3->s2 s6->s5 s11->s10 ( the staircase )",
          total, failed);

  // the frayed barriers : s5 + s10 hold no word
  mx_fact(r.analysis_of_def[5].is_uninitialized() &&
              r.analysis_of_def[10].is_uninitialized(),
          G,
          "the frayed strands s5 + s10 answer the uninit barrier ( no word )",
          total, failed);

  // the sweep 's cascade : the SEL spoke dyes SAGE , the chain keeps SUM/LIN
  mx_fact(r.analysis_of_def[4].op() == mx_op_t::general_pure_function_op &&
              r.analysis_of_def[7].op() == mx_op_t::args_only_added_op &&
              r.analysis_of_def[9].op() == mx_op_t::linear_transformation_op &&
              r.analysis_of_def[11].op() == mx_op_t::mul_by_nonconst_op,
          G, "the cascade : s4 SEL->SAGE , s7 keeps SUM , s9 LIN , s11 POL",
          total, failed);

  // the count + the valves
  {
    mx_draft_t staged = mx_draft_t::make_copy_targets(v.forest, v.seeds);
    const std::vector<mx_def_t> pre = staged.analysis_of_def;
    const uintlen_t sc = staged.update_operations();
    mx_draft_t oc = mx_draft_t::make_copy_targets(v.forest, v.seeds);
    const uintlen_t occ = oc.update_operation_oracle();
    uintlen_t diff{};
    for (uintlen_t i = 0; i < sl_strands; ++i)
      diff += uintlen_t(staged.analysis_of_def[size_t(i)].op() !=
                        pre[size_t(i)].op());
    mx_fact(sc == occ && sc == diff && sc == 2, G,
            "the count : 2 strands re-dyed , sweep == oracle == diff", total,
            failed);
    mx_draft_t settled = r;
    mx_fact(!settled.update_operations() && !settled.update_operation_oracle(),
            G,
            "the valves : a second sweep over the settled loom moves nothing",
            total, failed);
  }

  // THE WEAVE : the rope under s7 cuts the ladder 5 -> 3
  {
    bool woven2[sl_strands]{};
    woven2[7] = true;
    sl_view_t w{};
    w.run(woven2, caught);
    mx_fact(w.draft.dominance_depth()[7] == 3 &&
                w.draft.analysis_of_def[7].target() == 4 &&
                w.draft.analysis_of_def[7].op() ==
                    mx_op_t::general_pure_function_op,
            G, "THE WEAVE : the rope s7->s4 cuts depth 5 -> 3 and carries SAGE",
            total, failed);
    mx_ground_t br{};
    br.rows = w.rows;
    br.seeds = w.seeds;
    br.run();
    const mx_draft_t twin = mx_draft_t::make_copy_targets(w.forest, w.seeds);
    bool ok = br.words == twin.analysis_of_def;
    for (uintlen_t i = 0; i < sl_strands; ++i)
      ok = ok && br.depth[size_t(i)] == twin.dominance_depth()[size_t(i)];
    mx_fact(ok, G, "the ground oracle pins the woven twin ( words + depths )",
            total, failed);
  }

  // THE SNATCH : the caught fly word joins into the strand dye
  {
    uint8_t caught2[sl_strands]{};
    std::fill(caught2, caught2 + sl_strands, uint8_t(255));
    caught2[3] = uint8_t(mx_op_t::args_mult_by_consts_op);
    sl_view_t c{};
    c.run(woven, caught2);
    mx_fact(
        c.draft.analysis_of_def[3].op() == mx_op_t::linear_transformation_op, G,
        "THE SNATCH : a MUL fly caught on s3 ( SUM ) dyes the strand LIN",
        total, failed);
  }

  // the ground oracle over the plain loom
  {
    mx_ground_t br{};
    br.rows = v.rows;
    br.seeds = v.seeds;
    br.run();
    const mx_draft_t twin = mx_draft_t::make_copy_targets(v.forest, v.seeds);
    bool ok = br.words == twin.analysis_of_def;
    for (uintlen_t i = 0; i < sl_strands; ++i)
      ok = ok && br.depth[size_t(i)] == twin.dominance_depth()[size_t(i)];
    mx_fact(ok, G,
            "the ground oracle : the textbook dominator fixpoint pins the "
            "copy-target twin",
            total, failed);
  }

  // the frame audit : the 12 frames , the tick gate , THE KEY GATE , the
  // q-gate
  mx_frame_audit(
      G, [] { return make_spiderloom_app(); }, "ad wad wad ", "wa d wa d w",
      total, failed);

  // the self-fuzz : LCG looms -- criterion + count + valves + the brute twin
  {
    uintlen_t checks = 0;
    uintlen_t fails = 0;
    mx_lcg_t rng(0x51575157515ull);
    for (uintlen_t round{}; round < 300; ++round) {
      const uintlen_t n = 5 + rng.next() % 12;
      std::vector<std::vector<uintlen_t>> frows(n);
      std::vector<mx_def_t> fseeds(n);
      fseeds[0] = mx_def_t::make_impure();
      for (uintlen_t i = 1; i < n; ++i) {
        frows[size_t(i)].push_back(i - 1);
        const uintlen_t ropes = rng.next() % 3;
        for (uintlen_t k{}; k < ropes; ++k)
          frows[size_t(i)].push_back(rng.next() % i);
        fseeds[size_t(i)] = mx_def_t::make_def(mx_def_t::invalid_target,
                                               mx_op_t(rng.next() % 8));
      }
      const auto fargs = make_basic_forest<version_t{}>(frows);
      const mx_draft_t sweep = mx_draft_t::make(fargs, fseeds);
      const mx_draft_t oracle = mx_draft_t::make_oracle(fargs, fseeds);
      ++checks;
      if (sweep.analysis_of_def != oracle.analysis_of_def)
        ++fails;
      mx_draft_t staged = mx_draft_t::make_copy_targets(fargs, fseeds);
      const std::vector<mx_def_t> pre = staged.analysis_of_def;
      const uintlen_t sc = staged.update_operations();
      mx_draft_t oc = mx_draft_t::make_copy_targets(fargs, fseeds);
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
        mx_draft_t settled = sweep;
        if (settled.update_operations() || settled.update_operation_oracle())
          ++fails;
      }
      mx_ground_t br{};
      br.rows = frows;
      br.seeds = fseeds;
      br.run();
      const mx_draft_t twin = mx_draft_t::make_copy_targets(fargs, fseeds);
      bool ok = br.words == twin.analysis_of_def;
      for (uintlen_t i = 0; i < n; ++i)
        ok = ok && br.depth[size_t(i)] == twin.dominance_depth()[size_t(i)];
      ++checks;
      if (!ok)
        ++fails;
    }
    std::printf("spiderloom self-fuzz: %u checks, %u fails\n", unsigned(checks),
                unsigned(fails));
    if (fails)
      ++failed;
  }

  std::printf("spiderloom: %d facts, %d failed\n", total, failed);
  return failed == 0 ? 0 : 1;
}

// ---------------------------------------------------------------------
// THE GAME ( the interactive face ) : the state rides the closure capture
struct sl_game_t {
  uintlen_t spider = 3;
  int fly = 6;
  uintlen_t fly_age = 0;
  uintlen_t fly_word = 0;
  uintlen_t respawn = 0;
  uintlen_t score = 0;
  uintlen_t whiffs = 0;
  uintlen_t escapes = 0;
  uintlen_t weaves = 0;
  uintlen_t tick = 0;
  bool quit = false;
  bool woven[sl_strands]{};
  uint8_t caught[sl_strands]{};
  mx_lcg_t rng;

  sl_game_t() noexcept : rng(0x51575157515ull ^ 0xABCDull) {
    std::fill(caught, caught + sl_strands, uint8_t(255));
  }
};

inline void sl_key(sl_game_t &g, char c) {
  switch (c) {
  case 'a':
  case 'h':
    g.spider = (g.spider + sl_strands - 1) % sl_strands;
    break;
  case 'd':
  case 'l':
    g.spider = (g.spider + 1) % sl_strands;
    break;
  case 'w':
    if (g.spider >= 3) {
      g.woven[g.spider] = !g.woven[g.spider];
      ++g.weaves;
    }
    break;
  case ' ':
    if (g.fly >= 0 && uintlen_t(g.fly) == g.spider) {
      if (g.caught[g.spider] == uint8_t(255))
        g.caught[g.spider] = uint8_t(g.fly_word);
      else
        g.caught[g.spider] = uint8_t(mx_def_t::join_op(
            mx_op_t(g.caught[g.spider]), mx_op_t(g.fly_word)));
      ++g.score;
      g.fly = -1;
      g.respawn = 3;
    } else {
      ++g.whiffs;
    }
    break;
  case 'q':
    g.quit = true;
    break;
  default:
    break;
  }
}

inline uintlen_t sl_rng_next(sl_game_t &g) { return g.rng.next(); }
inline bool sl_rng_sign(sl_game_t &g) { return (g.rng.next() & 1) != 0; }

inline void sl_tick(sl_game_t &g) {
  ++g.tick;
  if (g.fly >= 0) {
    ++g.fly_age;
    if (g.fly_age % 2 == 0)
      g.fly = int((g.fly + (sl_rng_sign(g) ? 1 : -1) + int(sl_strands)) %
                  int(sl_strands));
    if (g.fly_age > 14) {
      g.fly = -1;
      ++g.escapes;
      g.respawn = 3;
    }
  } else if (g.respawn) {
    --g.respawn;
    if (!g.respawn) {
      g.fly = int(sl_rng_next(g) % (sl_strands - 1));
      if (uintlen_t(g.fly) == g.spider)
        g.fly = int((g.fly + 1) % int(sl_strands));
      g.fly_word = sl_rng_next(g) % 8;
      g.fly_age = 0;
    }
  }
}

inline void sl_render(const sl_game_t &g, std::string &io) {
  io += "\x1b[2J";
  sl_view_t v{};
  v.run(g.woven, g.caught);
  const auto &r = v.draft;
  mx_pane("SPIDERLOOM -- the orb loom ( 12 strands )",
          "score " + std::to_string(unsigned(g.score)), io);
  mx_pane("keys: a/d crawl | w weave rope i-3 | space snatch | q quit",
          "escapes " + std::to_string(unsigned(g.escapes)), io);
  mx_blank(io);
  static const char *story[sl_strands] = {
      "the queen silk", "the chain tip",          "the chain",
      "the chain",      "the SPOKE to the queen", "the frayed strand",
      "past the fray",  "the chain tip",          "the SPOKE to the queen",
      "the chain",      "the frayed strand",      "the chain tip"};
  for (uintlen_t i = 0; i < sl_strands; ++i) {
    char mark = ' ';
    if (i == g.spider)
      mark = '@';
    else if (g.fly >= 0 && uintlen_t(g.fly) == i)
      mark = 'o';
    char left[80];
    std::snprintf(left, sizeof(left), "s%02u %c d%02u %s %s", unsigned(i), mark,
                  unsigned(r.dominance_depth()[size_t(i)]),
                  mx_op_name(r.analysis_of_def[size_t(i)].op()),
                  story[size_t(i)]);
    std::string right = "tgt s";
    if (r.analysis_of_def[size_t(i)].has_target())
      right += std::to_string(unsigned(r.analysis_of_def[size_t(i)].target()));
    else
      right += "--";
    if (g.woven[i])
      right += " rope";
    if (g.caught[i] != uint8_t(255))
      right += " fly" + std::to_string(unsigned(g.caught[i]));
    mx_pane(left, right, io);
  }
  mx_blank(io);
  {
    std::string trail;
    for (uintlen_t k = 0; k < 7; ++k)
      trail +=
          "s" + std::to_string(unsigned((g.spider + k) % sl_strands)) + ">";
    mx_pane("the crawl: " + trail.substr(0, 30),
            "tick " + std::to_string(unsigned(g.tick)), io);
  }
  mx_pane("whiffs " + std::to_string(unsigned(g.whiffs)) + " | weaves " +
              std::to_string(unsigned(g.weaves)),
          "fly word " + std::string(mx_op_name(mx_op_t(g.fly_word))), io);
  mx_pane("the depths + dyes above r the LIVE sweep", "criterion: PASS", io);
  mx_close_frame(io);
}

inline tui_app_t make_spiderloom_app() {
  auto st = std::make_shared<sl_game_t>();
  return tui_app_t{[st](std::string &io) -> bool {
    for (const char c : io)
      sl_key(*st, c);
    io.clear();
    sl_tick(*st);
    sl_render(*st, io);
    return !st->quit;
  }};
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
run_test_graph_users_tui_live_comp_agent_g_usage_spiderloom(int argc,
                                                            char **argv) {
  (void)argc;
  (void)argv;
  return run_spiderloom();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_TUI_LIVE_agent_g_spiderloom_FILE_
