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
// usage_batcave.hpp -- THE MENAGERIE ARCADE game 3 : the BATCAVE , the
// echolocation ring . fourteen cave seats on a FLIGHT RING ( both
// directions + three chord shortcuts ) -- the bat 's PING rides the repo
// 's own breadth-first kernel , so the lit cone IS the BFS level column ,
// recomputed from the bat 's seat EVERY frame ( move the bat and the whole
// cave relights ) . the CAVE 's second map is the DRIP CHAIN : the
// stalactite ladder the lattice sweep rides ( c7 the DARK seat is the
// uninit barrier that freezes the dye cascade ) . THE INTERACTIVE LAW :
// a/d move the roost ( the BFS root ) ; catching a moth joins its word
// into the chain seat 's dye -- the SAGE cascade visibly stops at the
// barrier and the frame re-runs the sweep .
#include "../../../../search_breadth_first.hpp"
#include "menagerie_common.hpp"

#ifndef MJZ_TUI_LIVE_agent_g_batcave_FILE_
#define MJZ_TUI_LIVE_agent_g_batcave_FILE_

namespace mjz::graph_ns::test_ns {

// the factory ( defined below )
inline tui_app_t make_batcave_app();

inline constexpr uintlen_t bc_seats = 14;

// the flight ring : seat i smells i+1 and i-1 ( mod 14 ) + the three chords
inline std::vector<std::vector<uintlen_t>> bc_rows() {
  std::vector<std::vector<uintlen_t>> rows(bc_seats);
  for (uintlen_t i = 0; i < bc_seats; ++i) {
    rows[size_t(i)].push_back((i + 1) % bc_seats);
    rows[size_t(i)].push_back((i + bc_seats - 1) % bc_seats);
  }
  rows[1].push_back(6);
  rows[2].push_back(9);
  rows[8].push_back(13);
  return rows;
}

// the drip chain : the stalactite ladder ( the lattice map ) , c7 the dark
inline std::vector<std::vector<uintlen_t>> bc_chain() {
  std::vector<std::vector<uintlen_t>> rows(bc_seats);
  for (uintlen_t i = 1; i < bc_seats; ++i)
    rows[size_t(i)].push_back(i - 1);
  return rows;
}

inline std::vector<mx_def_t> bc_seeds(const uint8_t *caught) {
  std::vector<mx_def_t> seeds(bc_seats);
  seeds[0] = mx_def_t::make_impure(); // the roost
  const mx_op_t dyes[6] = {
      mx_op_t::args_only_added_op,       mx_op_t::args_mult_by_consts_op,
      mx_op_t::linear_transformation_op, mx_op_t::select_merge_op,
      mx_op_t::mul_by_nonconst_op,       mx_op_t::general_pure_function_op};
  for (uintlen_t i = 1; i < bc_seats; ++i) {
    mx_op_t op = dyes[size_t((i - 1) % 6)];
    if (caught && caught[i] != uint8_t(255))
      op = mx_def_t::join_op(op, mx_op_t(caught[i]));
    seeds[size_t(i)] = mx_def_t::make_def(mx_def_t::invalid_target, op);
  }
  seeds[7] = mx_def_t::make_uninitialized(); // the dark seat
  return seeds;
}

// the ping : BFS levels from a seat ( the lib 's callback walk )
inline std::pair<std::vector<uintlen_t>, uintlen_t>
bc_ping(const std::vector<std::vector<uintlen_t>> &rows, uintlen_t root) {
  const auto forest = make_basic_forest<version_t{}>(rows);
  std::vector<uintlen_t> level(bc_seats, 0);
  const auto [mx, seen] = calculate_breadth_first_levels_no_parent<version_t{}>(
      std::span<uintlen_t>(level), std::vector<uintlen_t>(bc_seats), forest,
      std::views::iota(root, root + 1), [](uintlen_t, uintlen_t) noexcept {},
      [](edge_id_t<version_t{}>) noexcept {},
      [](edge_id_t<version_t{}>) noexcept {});
  (void)mx;
  return {level, seen};
}

// the queue-BFS brute ( the self-fuzz differential )
inline std::vector<uintlen_t>
bc_queue_bfs(const std::vector<std::vector<uintlen_t>> &rows, uintlen_t root) {
  std::vector<uintlen_t> level(rows.size(), 0);
  std::vector<uintlen_t> q{root};
  level[size_t(root)] = 1;
  for (uintlen_t h{}; h < q.size(); ++h) {
    const uintlen_t u = q[size_t(h)];
    for (const uintlen_t v : rows[size_t(u)])
      if (!level[size_t(v)]) {
        level[size_t(v)] = level[size_t(u)] + 1;
        q.push_back(v);
      }
  }
  return level;
}

inline int run_batcave() {
  int total = 0;
  int failed = 0;
  constexpr const char *G = "batcave";
  const auto ring = bc_rows();
  const auto chain = bc_chain();
  const auto seeds = bc_seeds(nullptr);
  const auto forest = make_basic_forest<version_t{}>(chain);
  const mx_draft_t r = mx_draft_t::make(forest, seeds);
  const mx_draft_t orc = mx_draft_t::make_oracle(forest, seeds);

  // THE CRITERION over the drip chain
  mx_fact(orc.analysis_of_def == r.analysis_of_def, G,
          "THE CRITERION : sweep == oracle over the drip chain", total, failed);

  // the drip ladder : the stalactite staircase 1..14
  {
    bool ok = r.dominance_max_depth == bc_seats;
    for (uintlen_t i = 0; i < bc_seats; ++i)
      ok = ok && r.dominance_depth()[size_t(i)] == i + 1;
    mx_fact(ok, G,
            "the drip ladder : depths 1..14 , max 14 ( the stalactites )",
            total, failed);
  }
  // the dark seat : the barrier freezes the cascade past c7
  {
    const uint8_t want[14] = {uint8_t(mx_op_t::impure_or_constlike_op),
                              uint8_t(mx_op_t::args_only_added_op),
                              uint8_t(mx_op_t::args_mult_by_consts_op),
                              uint8_t(mx_op_t::linear_transformation_op),
                              uint8_t(mx_op_t::select_merge_op),
                              uint8_t(mx_op_t::mul_by_nonconst_op),
                              uint8_t(mx_op_t::general_pure_function_op),
                              uint8_t(mx_op_t::value_alias_op),
                              uint8_t(mx_op_t::args_mult_by_consts_op),
                              uint8_t(mx_op_t::linear_transformation_op),
                              uint8_t(mx_op_t::select_merge_op),
                              uint8_t(mx_op_t::mul_by_nonconst_op),
                              uint8_t(mx_op_t::general_pure_function_op),
                              uint8_t(mx_op_t::args_only_added_op)};
    bool ok = true;
    for (uintlen_t i = 0; i < bc_seats; ++i)
      ok = ok && uint8_t(r.analysis_of_def[size_t(i)].op()) == want[i];
    ok = ok && r.analysis_of_def[7].is_uninitialized() &&
         r.analysis_of_def[8].target() == 7 &&
         r.analysis_of_def[13].target() == 12;
    mx_fact(ok, G,
            "the dark seat : c7 holds the uninit barrier , the cascade "
            "freezes past it ( c8 MUL .. c13 SUM keep their dyes )",
            total, failed);
  }
  // the count + the valves ( the settled chain moves nothing )
  {
    mx_draft_t staged = mx_draft_t::make_copy_targets(forest, seeds);
    const std::vector<mx_def_t> pre = staged.analysis_of_def;
    const uintlen_t sc = staged.update_operations();
    mx_draft_t oc = mx_draft_t::make_copy_targets(forest, seeds);
    const uintlen_t occ = oc.update_operation_oracle();
    uintlen_t diff{};
    for (uintlen_t i = 0; i < bc_seats; ++i)
      diff += uintlen_t(staged.analysis_of_def[size_t(i)].op() !=
                        pre[size_t(i)].op());
    mx_fact(sc == occ && sc == diff && sc == 0, G,
            "the count : 0 seats re-dyed on the settled drip chain ( the "
            "ladder keeps its dyes )",
            total, failed);
    mx_draft_t settled = r;
    mx_fact(!settled.update_operations() && !settled.update_operation_oracle(),
            G,
            "the valves : a second sweep over the settled cave moves nothing",
            total, failed);
  }
  // the ping from the roost c0 : the wave pinned ( the ring map )
  {
    const auto [level, seen] = bc_ping(ring, 0);
    const uintlen_t want[bc_seats] = {1, 2, 3, 4, 5, 4, 3, 4, 5, 4, 5, 4, 3, 2};
    bool ok = seen == bc_seats;
    for (uintlen_t i = 0; i < bc_seats; ++i)
      ok = ok && level[size_t(i)] == want[i];
    uintlen_t mxl{};
    for (const uintlen_t l : level)
      mxl = l > mxl ? l : mxl;
    ok = ok && mxl == 5;
    mx_fact(ok, G,
            "the ping from the roost : levels 1 2 3 4 5 4 3 4 5 4 5 4 3 2 , "
            "max 5 , all 14 lit",
            total, failed);
    mx_fact(level == bc_queue_bfs(ring, 0), G,
            "the wave brute : the queue-BFS pins the kernel 's levels ( c0 )",
            total, failed);
  }
  // the ping from c5 : the root moves , the wave changes
  {
    const auto [level, seen] = bc_ping(ring, 5);
    const uintlen_t want[bc_seats] = {6, 5, 4, 3, 2, 1, 2, 3, 4, 5, 6, 7, 6, 5};
    bool ok = seen == bc_seats;
    for (uintlen_t i = 0; i < bc_seats; ++i)
      ok = ok && level[size_t(i)] == want[i];
    mx_fact(ok, G,
            "the ping from c5 : the root moves the wave ( max 7 through the "
            "chords )",
            total, failed);
    const auto [level0, seen0] = bc_ping(ring, 0);
    mx_fact(seen == seen0 && level != level0, G,
            "THE SEAT GATE : the same cave , a different root -> a "
            "different level column",
            total, failed);
  }
  // the catch : the moth 's word joins into the chain seat 's dye
  {
    uint8_t caught[bc_seats]{};
    std::fill(caught, caught + bc_seats, uint8_t(255));
    caught[4] = uint8_t(mx_op_t::args_mult_by_consts_op); // c4 SEL + MUL
    const auto seeds2 = bc_seeds(caught);
    const mx_draft_t c = mx_draft_t::make(forest, seeds2);
    mx_fact(c.analysis_of_def[4].op() == mx_op_t::general_pure_function_op, G,
            "the catch : a MUL moth caught on c4 ( SEL ) dyes the seat "
            "SAGE ( join(SEL,MUL) )",
            total, failed);
  }
  // the ground oracle pins the twin
  {
    mx_ground_t br{};
    br.rows = chain;
    br.seeds = seeds;
    br.run();
    const mx_draft_t twin = mx_draft_t::make_copy_targets(forest, seeds);
    bool ok = br.words == twin.analysis_of_def;
    for (uintlen_t i = 0; i < bc_seats; ++i)
      ok = ok && br.depth[size_t(i)] == twin.dominance_depth()[size_t(i)];
    mx_fact(ok, G,
            "the ground oracle : the textbook dominator fixpoint pins the "
            "cave twin",
            total, failed);
  }

  // the frame audit
  mx_frame_audit(
      G, [] { return make_batcave_app(); }, "ad dad dad ", "da ada ada ", total,
      failed);

  // the self-fuzz : LCG rings ( the BFS brute + the unreachable brute )
  // + LCG chains ( the lattice criterion + count + valves + the twin )
  {
    uintlen_t checks = 0;
    uintlen_t fails = 0;
    mx_lcg_t rng(0xBADC0FFEE0Bull);
    for (uintlen_t round{}; round < 300; ++round) {
      const uintlen_t n = 5 + rng.next() % 10;
      std::vector<std::vector<uintlen_t>> ring2(n);
      for (uintlen_t i = 0; i < n; ++i) {
        ring2[size_t(i)].push_back((i + 1) % n);
        ring2[size_t(i)].push_back((i + n - 1) % n);
        if (rng.next() % 3 == 0)
          ring2[size_t(i)].push_back(rng.next() % n);
      }
      const uintlen_t root = rng.next() % n;
      // the kernel 's levels vs the queue brute
      const auto frt = make_basic_forest<version_t{}>(ring2);
      std::vector<uintlen_t> klevel(n, 0);
      std::ignore = calculate_breadth_first_levels_no_parent<version_t{}>(
          std::span<uintlen_t>(klevel), std::vector<uintlen_t>(n), frt,
          std::views::iota(root, root + 1),
          [](uintlen_t, uintlen_t) noexcept {},
          [](edge_id_t<version_t{}>) noexcept {},
          [](edge_id_t<version_t{}>) noexcept {});
      ++checks;
      if (klevel != bc_queue_bfs(ring2, root))
        ++fails;
      // the unreachable brute
      std::vector<uintlen_t> missed{};
      for (uintlen_t i = 0; i < n; ++i)
        if (!klevel[size_t(i)])
          missed.push_back(i);
      std::vector<uintlen_t> kmissed{};
      std::ignore = for_each_unreachable_block<version_t{}>(
          frt, std::views::iota(root, root + 1),
          [&kmissed](uintlen_t m) noexcept { kmissed.push_back(m); });
      ++checks;
      if (missed != kmissed)
        ++fails;
      // the lattice star over the fuzz chain ( the impure root sits at a
      // random index -- the ground order bug fires or not )
      std::vector<std::vector<uintlen_t>> fchain(n);
      for (uintlen_t i = 1; i < n; ++i)
        fchain[size_t(i)].push_back(i - 1);
      std::vector<mx_def_t> fseeds(n);
      fseeds[size_t(root)] = mx_def_t::make_impure();
      for (uintlen_t i = 0; i < n; ++i) {
        if (i == root)
          continue;
        fseeds[size_t(i)] = mx_def_t::make_def(mx_def_t::invalid_target,
                                               mx_op_t(rng.next() % 8));
      }
      const auto fargs = make_basic_forest<version_t{}>(fchain);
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
      br.rows = fchain;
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
    std::printf("batcave self-fuzz: %u checks, %u fails\n", unsigned(checks),
                unsigned(fails));
    if (fails)
      ++failed;
  }

  std::printf("batcave: %d facts, %d failed\n", total, failed);
  return failed == 0 ? 0 : 1;
}

// ---------------------------------------------------------------------
// THE GAME ( the interactive face )
struct bc_game_t {
  uintlen_t bat = 0;
  uintlen_t moth = 5;
  uintlen_t moth_age = 0;
  uintlen_t moth_word = 2;
  uintlen_t respawn = 0;
  uintlen_t score = 0;
  uintlen_t misses = 0;
  uintlen_t pings = 0;
  uintlen_t ping_flash = 0;
  uintlen_t tick = 0;
  bool quit = false;
  uint8_t caught[bc_seats]{};
  mx_lcg_t rng;

  bc_game_t() noexcept : rng(0xBADC0FFEE0Bull ^ 0xB07ull) {
    std::fill(caught, caught + bc_seats, uint8_t(255));
  }
};

inline void bc_key(bc_game_t &g, char c) {
  switch (c) {
  case 'a':
  case 'h':
    g.bat = (g.bat + bc_seats - 1) % bc_seats;
    break;
  case 'd':
  case 'l':
    g.bat = (g.bat + 1) % bc_seats;
    break;
  case ' ':
    ++g.pings;
    g.ping_flash = 3;
    break;
  case 'q':
    g.quit = true;
    break;
  default:
    break;
  }
}

inline void bc_tick(bc_game_t &g) {
  ++g.tick;
  if (g.ping_flash)
    --g.ping_flash;
  if (g.moth != uintlen_t(-1)) {
    ++g.moth_age;
    if (g.moth_age % 2 == 0) {
      const uintlen_t hop = (g.rng.next() & 1) ? 1 : bc_seats - 1;
      g.moth = (g.moth + hop) % bc_seats;
    }
    if (g.moth_age > 12) {
      g.moth = uintlen_t(-1);
      ++g.misses;
      g.respawn = 3;
    }
    if (g.moth == g.bat && g.moth != uintlen_t(-1)) {
      // the catch : the moth 's word joins into the seat dye
      if (g.caught[g.bat] == uint8_t(255))
        g.caught[g.bat] = uint8_t(g.moth_word);
      else
        g.caught[g.bat] = uint8_t(
            mx_def_t::join_op(mx_op_t(g.caught[g.bat]), mx_op_t(g.moth_word)));
      ++g.score;
      g.moth = uintlen_t(-1);
      g.respawn = 3;
    }
  } else if (g.respawn) {
    --g.respawn;
    if (!g.respawn) {
      g.moth = g.rng.next() % bc_seats;
      if (g.moth == g.bat)
        g.moth = (g.moth + 1) % bc_seats;
      g.moth_word = g.rng.next() % 8;
      g.moth_age = 0;
    }
  }
}

inline void bc_render(const bc_game_t &g, std::string &io) {
  io += "\x1b[2J";
  const auto ring = bc_rows();
  const auto [level, seen] = bc_ping(ring, g.bat);
  const auto chain = bc_chain();
  const auto seeds = bc_seeds(g.caught);
  const auto forest = make_basic_forest<version_t{}>(chain);
  const mx_draft_t r = mx_draft_t::make(forest, seeds);
  uintlen_t mxl{};
  for (const uintlen_t l : level)
    mxl = l > mxl ? l : mxl;
  mx_pane("BATCAVE -- the echolocation ring ( 14 seats )",
          "score " + std::to_string(unsigned(g.score)), io);
  mx_pane("keys: a/d fly | space ping | q quit",
          "misses " + std::to_string(unsigned(g.misses)), io);
  mx_blank(io);
  static const char *story[bc_seats] = {
      "the roost",         "the west wall",   "the chord c2->c9",
      "the low vault",     "the fog gate",    "the moss bank",
      "the east wall",     "the DARK seat",   "the chord c8->c13",
      "the dripping arch", "the second gate", "the high shelf",
      "the boneyard",      "the south crack"};
  for (uintlen_t i = 0; i < bc_seats; ++i) {
    char mark = ' ';
    if (i == g.bat)
      mark = '@';
    else if (g.moth == i)
      mark = 'o';
    char left[80];
    const bool lit = level[size_t(i)] != 0;
    std::snprintf(left, sizeof(left), "c%02u %c %s d%02u %s", unsigned(i), mark,
                  lit ? "LIT " : "dark",
                  unsigned(r.dominance_depth()[size_t(i)]),
                  mx_op_name(r.analysis_of_def[size_t(i)].op()));
    std::string right =
        lit ? "lvl " + std::to_string(unsigned(level[size_t(i)]))
            : std::string("~~");
    if (g.ping_flash && g.moth == i)
      right += " MOTH";
    right += " ";
    right += story[size_t(i)];
    mx_pane(left, right, io);
  }
  mx_blank(io);
  mx_pane("the ping from c" + std::to_string(unsigned(g.bat)) + " : max lvl " +
              std::to_string(unsigned(mxl)) + " , lit " +
              std::to_string(unsigned(seen)) + "/14",
          "pings " + std::to_string(unsigned(g.pings)), io);
  mx_pane("the moth 's word: " +
              (g.moth == uintlen_t(-1)
                   ? std::string("--")
                   : std::string(mx_op_name(mx_op_t(g.moth_word)))),
          "tick " + std::to_string(unsigned(g.tick)), io);
  mx_pane("levels = LIVE BFS , dyes = LIVE sweep", "chords: c1 c2 c8", io);
  mx_close_frame(io);
}

inline tui_app_t make_batcave_app() {
  auto st = std::make_shared<bc_game_t>();
  return tui_app_t{[st](std::string &io) -> bool {
    for (const char c : io)
      bc_key(*st, c);
    io.clear();
    bc_tick(*st);
    bc_render(*st, io);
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
run_test_graph_users_tui_live_comp_agent_g_usage_batcave(int argc,
                                                         char **argv) {
  (void)argc;
  (void)argv;
  return run_batcave();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_TUI_LIVE_agent_g_batcave_FILE_
