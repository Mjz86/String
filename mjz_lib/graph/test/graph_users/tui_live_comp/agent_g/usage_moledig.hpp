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
// usage_moledig.hpp -- THE MENAGERIE ARCADE game 4 : MOLEDIG , the mole
// vs the worm over the repo 's own dijkstra kernel . a 4x4 burrow starts
// as the REFERENCE SPIRAL DIG ( the tunnel 0-1-2-3-7-11-15-14-13-9-8 plus
// the dark corner pocket 4-5 ) ; the mole DIGS with h/j/k/l -- every dig
// mutates the tunnel graph , so the worm 's flee route ( the shortest
// path to the escape hole , recomputed EVERY tick with the lib 's
// calculate_shortest_positive_path_distanced ) visibly re-routes . THE
// INTERACTIVE LAW : the dig keys mutate the graph ; the graph re-prices
// both maps ( the dijkstra distances + the lattice sweep 's depths and
// dyes ) ; the frame carries both .
#include "../../../../dijkstra_shortest_path.hpp"
#include "menagerie_common.hpp"

#ifndef MJZ_TUI_LIVE_agent_g_moledig_FILE_
#define MJZ_TUI_LIVE_agent_g_moledig_FILE_

namespace mjz::graph_ns::test_ns {

// the factory ( defined below )
inline tui_app_t make_moledig_app();

inline constexpr uintlen_t md_cells = 16; // the 4x4 burrow
inline constexpr uintlen_t md_hole = 0;   // the escape hole ( top-left )

// the reference spiral dig ( + the dark corner pocket 4-5 )
inline std::vector<std::vector<uintlen_t>> md_ref_dig() {
  std::vector<std::vector<uintlen_t>> dig(md_cells);
  const auto edge = [&dig](uintlen_t a, uintlen_t b) {
    dig[size_t(a)].push_back(b);
    dig[size_t(b)].push_back(a);
  };
  for (uintlen_t c = 0; c < 3; ++c)
    edge(c, c + 1); // 0-1 1-2 2-3
  edge(3, 7);
  edge(7, 11);
  edge(11, 15);
  edge(15, 14);
  edge(14, 13);
  edge(13, 9);
  edge(9, 8);
  edge(5, 4); // the isolated pocket
  return dig;
}

inline std::vector<mx_def_t>
md_seeds(const std::vector<std::vector<uintlen_t>> &dig) {
  std::vector<mx_def_t> seeds(md_cells);
  seeds[md_hole] = mx_def_t::make_impure(); // the escape hole
  const mx_op_t dyes[6] = {
      mx_op_t::args_only_added_op,       mx_op_t::args_mult_by_consts_op,
      mx_op_t::linear_transformation_op, mx_op_t::select_merge_op,
      mx_op_t::mul_by_nonconst_op,       mx_op_t::general_pure_function_op};
  for (uintlen_t i = 1; i < md_cells; ++i)
    seeds[size_t(i)] =
        dig[size_t(i)].empty()
            ? mx_def_t::make_uninitialized()
            : mx_def_t::make_def(mx_def_t::invalid_target, dyes[size_t(i % 6)]);
  return seeds;
}

// the dijkstra face : the distances + the parents from the hole
inline std::pair<std::vector<uintlen_t>, std::vector<uintlen_t>>
md_dijkstra(const std::vector<std::vector<uintlen_t>> &dig, uintlen_t hole) {
  const auto forest = make_basic_forest<version_t{}>(dig);
  auto [par, dist] = calculate_shortest_positive_path_distanced<version_t{}>(
      hole, forest, std::vector<uintlen_t>(forest.edge_count(), 1));
  std::vector<uintlen_t> d(dist.begin(),
                           dist.begin() + std::ptrdiff_t(md_cells));
  std::vector<uintlen_t> p(par.begin(), par.begin() + std::ptrdiff_t(md_cells));
  return {d, p};
}

// the Bellman-Ford brute ( the self-fuzz differential )
inline std::vector<uintlen_t>
md_bellman(const std::vector<std::vector<uintlen_t>> &dig, uintlen_t hole) {
  const uintlen_t inf = uintlen_t(-1);
  std::vector<uintlen_t> d(dig.size(), inf);
  d[size_t(hole)] = 0;
  bool changed = true;
  while (changed) {
    changed = false;
    for (uintlen_t u = 0; u < dig.size(); ++u) {
      if (d[size_t(u)] == inf)
        continue;
      for (const uintlen_t v : dig[size_t(u)])
        if (d[size_t(u)] + 1 < d[size_t(v)]) {
          d[size_t(v)] = d[size_t(u)] + 1;
          changed = true;
        }
    }
  }
  return d;
}

inline int run_moledig() {
  int total = 0;
  int failed = 0;
  constexpr const char *G = "moledig";
  const auto dig = md_ref_dig();
  const auto seeds = md_seeds(dig);
  const auto forest = make_basic_forest<version_t{}>(dig);
  const mx_draft_t r = mx_draft_t::make(forest, seeds);
  const mx_draft_t orc = mx_draft_t::make_oracle(forest, seeds);
  const auto [dist, par] = md_dijkstra(dig, md_hole);

  // THE CRITERION over the reference dig
  mx_fact(orc.analysis_of_def == r.analysis_of_def, G,
          "THE CRITERION : sweep == oracle over the reference spiral dig",
          total, failed);

  // the spiral ladder : the depths pinned ( the tunnel is the idom chain )
  {
    const uintlen_t want[md_cells] = {1,  2,  3, 4, 0, 0, 0, 5,
                                      11, 10, 0, 6, 0, 9, 8, 7};
    bool ok = r.dominance_max_depth == 11;
    for (uintlen_t i = 0; i < md_cells; ++i)
      ok = ok && r.dominance_depth()[size_t(i)] == want[i];
    mx_fact(ok, G,
            "the spiral ladder : depths 1 2 3 4 0 0 0 5 11 10 0 6 0 9 8 7 "
            "( max 11 )",
            total, failed);
  }
  // the dark corner : the words pinned
  {
    const uint8_t want[md_cells] = {uint8_t(mx_op_t::impure_or_constlike_op),
                                    uint8_t(mx_op_t(7)),
                                    uint8_t(mx_op_t(7)),
                                    uint8_t(mx_op_t(7)),
                                    uint8_t(mx_op_t(0)),
                                    uint8_t(mx_op_t(0)),
                                    uint8_t(mx_op_t(4)),
                                    uint8_t(mx_op_t(7)),
                                    uint8_t(mx_op_t::linear_transformation_op),
                                    uint8_t(mx_op_t(7)),
                                    uint8_t(mx_op_t(4)),
                                    uint8_t(mx_op_t(7)),
                                    uint8_t(mx_op_t(4)),
                                    uint8_t(mx_op_t(7)),
                                    uint8_t(mx_op_t(7)),
                                    uint8_t(mx_op_t(7))};
    bool ok = true;
    for (uintlen_t i = 0; i < md_cells; ++i)
      ok = ok && uint8_t(r.analysis_of_def[size_t(i)].op()) == want[i];
    ok = ok && r.analysis_of_def[6].is_uninitialized() &&
         r.analysis_of_def[8].op() == mx_op_t::linear_transformation_op;
    mx_fact(ok, G,
            "the dark corner : c4+c5 sit dep-const ASH , the dark c6/c10/"
            "c12 hold the uninit barriers , c8 keeps its LIN dye",
            total, failed);
  }
  // the flee distances : the dijkstra column pinned
  {
    const uintlen_t inf = uintlen_t(-1);
    const uintlen_t want[md_cells] = {0,  1, 2,   3, inf, inf, inf, 4,
                                      10, 9, inf, 5, inf, 8,   7,   6};
    bool ok = true;
    for (uintlen_t i = 0; i < md_cells; ++i)
      ok = ok && dist[size_t(i)] == want[i];
    mx_fact(ok, G,
            "the flee distances : 0 1 2 3 - - - 4 10 9 - 5 - 8 7 6 ( the "
            "dark cells unreachable )",
            total, failed);
  }
  // the flee path : the parent chain from c8 ( the worm 's route )
  {
    const uintlen_t wantpar[md_cells] = {
        uintlen_t(-1), 0,  1,  2,  uintlen_t(-1), uintlen_t(-1),
        uintlen_t(-1), 3,  9,  13, uintlen_t(-1), 7,
        uintlen_t(-1), 14, 15, 11};
    bool ok = true;
    for (uintlen_t i = 0; i < md_cells; ++i)
      ok = ok && par[size_t(i)] == wantpar[i];
    mx_fact(ok, G,
            "the flee path : the worm at c8 rides 8>9>13>14>15>11>7>3>2>1>0 "
            "( 10 digs )",
            total, failed);
  }
  // the Bellman-Ford brute pins the dijkstra distances
  mx_fact(dist == md_bellman(dig, md_hole), G,
          "the flee brute : Bellman-Ford pins the dijkstra distances", total,
          failed);

  // THE DIG : digging c0-c4 lights the dark corner
  {
    std::vector<std::vector<uintlen_t>> dig2 = dig;
    dig2[0].push_back(4);
    dig2[4].push_back(0);
    const auto seeds2 = md_seeds(dig2);
    const auto forest2 = make_basic_forest<version_t{}>(dig2);
    const mx_draft_t w = mx_draft_t::make(forest2, seeds2);
    const auto [d2, p2] = md_dijkstra(dig2, md_hole);
    mx_fact(d2[4] == 1 && d2[5] == 2 && p2[4] == 0 && p2[5] == 4 &&
                w.dominance_depth()[4] == 2 && w.dominance_depth()[5] == 3 &&
                w.analysis_of_def[4].op() == mx_op_t(7) &&
                w.analysis_of_def[5].op() == mx_op_t(7),
            G,
            "THE DIG : the cut c0-c4 lights the corner -- d(4)=1 d(5)=2 , "
            "depths 0->2 / 0->3 , the words break to SAGE",
            total, failed);
    mx_fact(md_bellman(dig2, md_hole) == d2, G,
            "the dig brute : Bellman-Ford re-prices the cut tunnel", total,
            failed);
  }
  // the count + the valves
  {
    mx_draft_t staged = mx_draft_t::make_copy_targets(forest, seeds);
    const std::vector<mx_def_t> pre = staged.analysis_of_def;
    const uintlen_t sc = staged.update_operations();
    mx_draft_t oc = mx_draft_t::make_copy_targets(forest, seeds);
    const uintlen_t occ = oc.update_operation_oracle();
    uintlen_t diff{};
    for (uintlen_t i = 0; i < md_cells; ++i)
      diff += uintlen_t(staged.analysis_of_def[size_t(i)].op() !=
                        pre[size_t(i)].op());
    mx_fact(sc == occ && sc == diff && sc == 8, G,
            "the count : 8 cells re-dyed , sweep == oracle == diff", total,
            failed);
    mx_draft_t settled = r;
    mx_fact(!settled.update_operations() && !settled.update_operation_oracle(),
            G,
            "the valves : a second sweep over the settled burrow moves nothing",
            total, failed);
  }
  // the ground oracle pins the twin
  {
    mx_ground_t br{};
    br.rows = dig;
    br.seeds = seeds;
    br.run();
    const mx_draft_t twin = mx_draft_t::make_copy_targets(forest, seeds);
    bool ok = br.words == twin.analysis_of_def;
    for (uintlen_t i = 0; i < md_cells; ++i)
      ok = ok && br.depth[size_t(i)] == twin.dominance_depth()[size_t(i)];
    mx_fact(ok, G,
            "the ground oracle : the textbook dominator fixpoint pins the "
            "burrow twin",
            total, failed);
  }

  // the frame audit
  mx_frame_audit(
      G, [] { return make_moledig_app(); }, "lklh jljh k", "jlkh kljl h", total,
      failed);

  // the self-fuzz : LCG burrows -- dijkstra vs Bellman-Ford + the lattice
  // trio + the ground twin
  {
    uintlen_t checks = 0;
    uintlen_t fails = 0;
    mx_lcg_t rng(0xD16D16D16D1ull);
    for (uintlen_t round{}; round < 300; ++round) {
      const uintlen_t n = 4 + rng.next() % 13;
      std::vector<std::vector<uintlen_t>> g(n);
      const uintlen_t hole = rng.next() % n;
      const uintlen_t edges = rng.next() % (2 * n);
      for (uintlen_t e{}; e < edges; ++e) {
        const uintlen_t a = rng.next() % n;
        const uintlen_t b = rng.next() % n;
        if (a == b)
          continue;
        g[size_t(a)].push_back(b);
        g[size_t(b)].push_back(a);
      }
      // the dijkstra vs the brute
      const auto frt = make_basic_forest<version_t{}>(g);
      auto [par2, dist2] =
          calculate_shortest_positive_path_distanced<version_t{}>(
              hole, frt, std::vector<uintlen_t>(frt.edge_count(), 1));
      std::vector<uintlen_t> d2(dist2.begin(),
                                dist2.begin() + std::ptrdiff_t(n));
      ++checks;
      if (d2 != md_bellman(g, hole))
        ++fails;
      // the lattice star over the fuzz burrow
      std::vector<mx_def_t> fseeds(n);
      fseeds[size_t(hole)] = mx_def_t::make_impure();
      for (uintlen_t i = 0; i < n; ++i) {
        if (i == hole)
          continue;
        fseeds[size_t(i)] = g[size_t(i)].empty()
                                ? mx_def_t::make_uninitialized()
                                : mx_def_t::make_def(mx_def_t::invalid_target,
                                                     mx_op_t(rng.next() % 8));
      }
      const mx_draft_t sweep = mx_draft_t::make(frt, fseeds);
      const mx_draft_t oracle = mx_draft_t::make_oracle(frt, fseeds);
      ++checks;
      if (sweep.analysis_of_def != oracle.analysis_of_def)
        ++fails;
      mx_draft_t staged = mx_draft_t::make_copy_targets(frt, fseeds);
      const std::vector<mx_def_t> pre = staged.analysis_of_def;
      const uintlen_t sc = staged.update_operations();
      mx_draft_t oc = mx_draft_t::make_copy_targets(frt, fseeds);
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
      br.rows = g;
      br.seeds = fseeds;
      br.run();
      const mx_draft_t twin = mx_draft_t::make_copy_targets(frt, fseeds);
      bool ok = br.words == twin.analysis_of_def;
      for (uintlen_t i = 0; i < n; ++i)
        ok = ok && br.depth[size_t(i)] == twin.dominance_depth()[size_t(i)];
      ++checks;
      if (!ok)
        ++fails;
    }
    std::printf("moledig self-fuzz: %u checks, %u fails\n", unsigned(checks),
                unsigned(fails));
    if (fails)
      ++failed;
  }

  std::printf("moledig: %d facts, %d failed\n", total, failed);
  return failed == 0 ? 0 : 1;
}

// ---------------------------------------------------------------------
// THE GAME ( the interactive face )
struct md_game_t {
  uintlen_t mole = md_hole;
  uintlen_t worm = 8;
  uintlen_t worm_age = 0;
  uintlen_t score = 0;
  uintlen_t escapes = 0;
  uintlen_t whiffs = 0;
  uintlen_t digs = 0;
  uintlen_t tick = 0;
  bool quit = false;
  std::vector<std::vector<uintlen_t>> dig{};
  mx_lcg_t rng;

  md_game_t() noexcept : rng(0xD16D16D16D1ull ^ 0x9E7Bull) {
    dig = md_ref_dig();
  }
};

inline bool md_has_edge(const md_game_t &g, uintlen_t a, uintlen_t b) {
  for (const uintlen_t v : g.dig[size_t(a)])
    if (v == b)
      return true;
  return false;
}

inline void md_move(md_game_t &g, uintlen_t to) {
  if (!md_has_edge(g, g.mole, to)) {
    g.dig[size_t(g.mole)].push_back(to);
    g.dig[size_t(to)].push_back(g.mole);
    ++g.digs;
  }
  g.mole = to;
  if (g.mole == g.worm) {
    // the catch
    ++g.score;
    g.worm = uintlen_t(-1);
  }
}

inline void md_key(md_game_t &g, char c) {
  const uintlen_t r = g.mole / 4;
  const uintlen_t col = g.mole % 4;
  switch (c) {
  case 'h':
    if (col)
      md_move(g, g.mole - 1);
    break;
  case 'l':
    if (col < 3)
      md_move(g, g.mole + 1);
    break;
  case 'k':
    if (r)
      md_move(g, g.mole - 4);
    break;
  case 'j':
    if (r < 3)
      md_move(g, g.mole + 4);
    break;
  case ' ':
    if (g.worm != uintlen_t(-1) && g.worm == g.mole) {
      ++g.score;
      g.worm = uintlen_t(-1);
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

inline void md_respawn(md_game_t &g) {
  const auto [dist, par] = md_dijkstra(g.dig, md_hole);
  (void)par;
  const uintlen_t inf = uintlen_t(-1);
  std::vector<uintlen_t> dark{};
  for (uintlen_t i = 0; i < md_cells; ++i)
    if (dist[size_t(i)] == inf)
      dark.push_back(i);
  if (dark.empty()) {
    uintlen_t best = md_hole;
    uintlen_t bestd{};
    for (uintlen_t i = 0; i < md_cells; ++i)
      if (dist[size_t(i)] < inf && dist[size_t(i)] > bestd) {
        bestd = dist[size_t(i)];
        best = i;
      }
    g.worm = best;
  } else {
    g.worm = dark[size_t(g.rng.next() % dark.size())];
  }
  g.worm_age = 0;
}

inline void md_tick(md_game_t &g) {
  ++g.tick;
  if (g.worm == uintlen_t(-1)) {
    md_respawn(g);
    return;
  }
  ++g.worm_age;
  if (g.worm_age % 2)
    return;
  const auto [dist, par] = md_dijkstra(g.dig, md_hole);
  // the worm steps along its shortest flee route
  uintlen_t best = uintlen_t(-1);
  for (const uintlen_t v : g.dig[size_t(g.worm)])
    if (best == uintlen_t(-1) || dist[size_t(v)] < dist[size_t(best)])
      best = v;
  if (best != uintlen_t(-1))
    g.worm = best;
  if (g.worm == md_hole) {
    ++g.escapes;
    g.worm = uintlen_t(-1);
  }
  (void)par;
}

inline void md_render(const md_game_t &g, std::string &io) {
  io += "\x1b[2J";
  const auto [dist, par] = md_dijkstra(g.dig, md_hole);
  const auto seeds = md_seeds(g.dig);
  const auto forest = make_basic_forest<version_t{}>(g.dig);
  const mx_draft_t r = mx_draft_t::make(forest, seeds);
  mx_pane("MOLEDIG -- the mole vs the worm ( 4x4 burrow )",
          "score " + std::to_string(unsigned(g.score)), io);
  mx_pane("keys: h/j/k/l dig+move | space pounce | q quit",
          "escapes " + std::to_string(unsigned(g.escapes)), io);
  mx_blank(io);
  // the grid : dist column + the markers
  for (uintlen_t row = 0; row < 4; ++row) {
    std::string line;
    for (uintlen_t col = 0; col < 4; ++col) {
      const uintlen_t i = row * 4 + col;
      const bool dug = !g.dig[size_t(i)].empty() || i == md_hole;
      const uintlen_t d = dist[size_t(i)];
      char tok[16];
      std::snprintf(tok, sizeof(tok), "%02u%s%s", unsigned(i),
                    i == g.mole   ? "M"
                    : i == g.worm ? "w"
                                  : " ",
                    !dug                 ? "##"
                    : d == uintlen_t(-1) ? "--"
                                         : "");
      std::string t = tok;
      if (dug && d != uintlen_t(-1))
        t += std::to_string(unsigned(d));
      mx_pad(t, 5);
      line += t;
    }
    mx_pane(line.substr(0, 46), "row " + std::to_string(unsigned(row)), io);
  }
  mx_blank(io);
  {
    // the worm 's flee route : the parent chain to the hole
    std::string path;
    uintlen_t at = g.worm;
    uintlen_t steps{};
    for (;;) {
      path += std::to_string(unsigned(at)) + ">";
      if (at == md_hole || steps > 15)
        break;
      const uintlen_t nxt = par[size_t(at)];
      if (nxt == uintlen_t(-1))
        break;
      at = nxt;
      ++steps;
    }
    uintlen_t lens{};
    if (g.worm != uintlen_t(-1) && dist[size_t(g.worm)] != uintlen_t(-1))
      lens = dist[size_t(g.worm)];
    mx_pane("the worm flees: " + path.substr(0, 34),
            "len " + std::to_string(unsigned(lens)), io);
  }
  uintlen_t dug_count{};
  for (uintlen_t i = 0; i < md_cells; ++i)
    dug_count += uintlen_t(!g.dig[size_t(i)].empty());
  mx_pane("dug " + std::to_string(unsigned(dug_count)) + "/16 cells | digs " +
              std::to_string(unsigned(g.digs)),
          "tick " + std::to_string(unsigned(g.tick)), io);
  mx_pane("the lattice sweep ( depths + dyes ) :",
          "whiffs " + std::to_string(unsigned(g.whiffs)), io);
  for (uintlen_t half = 0; half < 2; ++half) {
    std::string l;
    for (uintlen_t k = 0; k < 8; ++k) {
      const uintlen_t i = half * 8 + k;
      char b[24];
      std::snprintf(b, sizeof(b), "%02u d%02u %s ", unsigned(i),
                    unsigned(r.dominance_depth()[size_t(i)]),
                    mx_op_name(r.analysis_of_def[size_t(i)].op()));
      l += b;
    }
    mx_pane(l.substr(0, 46), half ? "the deep half" : "the hole half", io);
  }
  mx_pane("the dig re-prices BOTH maps live", "dist = dijkstra", io);
  mx_close_frame(io);
}

inline tui_app_t make_moledig_app() {
  auto st = std::make_shared<md_game_t>();
  return tui_app_t{[st](std::string &io) -> bool {
    for (const char c : io)
      md_key(*st, c);
    io.clear();
    md_tick(*st);
    md_render(*st, io);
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
run_test_graph_users_tui_live_comp_agent_g_usage_moledig(int argc,
                                                         char **argv) {
  (void)argc;
  (void)argv;
  return run_moledig();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_TUI_LIVE_agent_g_moledig_FILE_
