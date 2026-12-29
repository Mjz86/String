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
// usage_froghop.hpp -- THE MENAGERIE ARCADE game 2 : FROGHOP , the pond of
// the op semilattice . the eight LILY PADS are the eight lattice words (
// ASH SUM MUL LIN CPY SEL POL SAGE ) ; the frog starts on ASH and its
// WORD is the running join : every fly it tongues JOINS the fly 's word
// into the frog 's word , so the climb rides the lib 's own join_op
// physics -- catch { SUM , MUL , SEL } in ANY order and the word snaps to
// SAGE ( associativity + commutativity as gameplay ) . THE INTERACTIVE
// LAW : the tongue key mutates the frog 's word ( and the pond 's croak
// chain seeds ) , the frame re-runs the join + the lattice sweep .
#include "menagerie_common.hpp"

#ifndef MJZ_TUI_LIVE_agent_g_froghop_FILE_
#define MJZ_TUI_LIVE_agent_g_froghop_FILE_

namespace mjz::graph_ns::test_ns {

// the factory ( defined below )
inline tui_app_t make_froghop_app();

inline constexpr uintlen_t fh_pads = 8;  // the op semilattice pond
inline constexpr uintlen_t fh_chain = 9; // the croak chain p0..p8

// the join physics , the hand-derived semilattice table ( the brute )
inline constexpr uint8_t fh_brute[8][8] = {
    // join(row , col) -- ASH SUM MUL LIN CPY SEL POL SAGE
    {0, 1, 2, 3, 0, 5, 6, 7}, // ASH
    {1, 1, 3, 3, 1, 7, 6, 7}, // SUM
    {2, 3, 2, 3, 2, 7, 6, 7}, // MUL
    {3, 3, 3, 3, 3, 7, 6, 7}, // LIN
    {0, 1, 2, 3, 4, 5, 6, 7}, // CPY
    {5, 7, 7, 7, 5, 5, 7, 7}, // SEL
    {6, 6, 6, 6, 6, 7, 6, 7}, // POL
    {7, 7, 7, 7, 7, 7, 7, 7}, // SAGE
};

inline uint8_t fh_join(uint8_t a, uint8_t b) {
  return fh_brute[size_t(a)][size_t(b)];
}

// the croak chain : p0 the lily root ( impure ) , p1..p8 the croak ladder .
inline std::vector<std::vector<uintlen_t>> fh_rows() {
  std::vector<std::vector<uintlen_t>> rows(fh_chain);
  for (uintlen_t i = 1; i < fh_chain; ++i)
    rows[size_t(i)].push_back(i - 1);
  return rows;
}

inline std::vector<mx_def_t> fh_seeds(const uint8_t *caught) {
  std::vector<mx_def_t> seeds(fh_chain);
  seeds[0] = mx_def_t::make_impure();
  const uint8_t dyes[8] = {uint8_t(mx_op_t::value_alias_op),
                           uint8_t(mx_op_t::args_only_added_op),
                           uint8_t(mx_op_t::args_mult_by_consts_op),
                           uint8_t(mx_op_t::linear_transformation_op),
                           uint8_t(mx_op_t::select_merge_op),
                           uint8_t(mx_op_t::mul_by_nonconst_op),
                           uint8_t(mx_op_t::general_pure_function_op),
                           uint8_t(mx_op_t::impure_or_constlike_op)};
  for (uintlen_t i = 1; i < fh_chain; ++i) {
    uint8_t op = dyes[size_t((i - 1) % 8)];
    if (caught && caught[i] != uint8_t(255))
      op = fh_join(op, caught[i]);
    seeds[size_t(i)] =
        mx_def_t::make_def(mx_def_t::invalid_target, mx_op_t(op));
  }
  return seeds;
}

inline int run_froghop() {
  int total = 0;
  int failed = 0;
  constexpr const char *G = "froghop";
  const auto rows = fh_rows();
  const auto seeds = fh_seeds(nullptr);
  const auto forest = make_basic_forest<version_t{}>(rows);
  const mx_draft_t r = mx_draft_t::make(forest, seeds);
  const mx_draft_t orc = mx_draft_t::make_oracle(forest, seeds);

  // THE CRITERION over the croak chain
  mx_fact(orc.analysis_of_def == r.analysis_of_def, G,
          "THE CRITERION : sweep == oracle over the croak chain", total,
          failed);

  // the croak ladder : the pure chain rides 1..9
  {
    bool ok = r.dominance_max_depth == fh_chain;
    for (uintlen_t i = 0; i < fh_chain; ++i)
      ok = ok && r.dominance_depth()[size_t(i)] == i + 1;
    mx_fact(ok, G, "the croak ladder : depths 1..9 , max 9 ( the pure chain )",
            total, failed);
  }
  // the croak words : the barrier at p8 ( dep-const -> uninit )
  {
    const uint8_t want[9] = {uint8_t(mx_op_t::impure_or_constlike_op),
                             uint8_t(mx_op_t::value_alias_op),
                             uint8_t(mx_op_t::args_only_added_op),
                             uint8_t(mx_op_t::args_mult_by_consts_op),
                             uint8_t(mx_op_t::linear_transformation_op),
                             uint8_t(mx_op_t::select_merge_op),
                             uint8_t(mx_op_t::mul_by_nonconst_op),
                             uint8_t(mx_op_t::general_pure_function_op),
                             uint8_t(mx_op_t::value_alias_op)};
    bool ok = true;
    for (uintlen_t i = 0; i < fh_chain; ++i)
      ok = ok && uint8_t(r.analysis_of_def[size_t(i)].op()) == want[i];
    mx_fact(ok, G,
            "the croak words : ASH CPY SUM MUL LIN SEL POL SAGE , the "
            "dep-const at p8 breaks to the uninit barrier",
            total, failed);
  }
  // the count + the valves
  {
    mx_draft_t staged = mx_draft_t::make_copy_targets(forest, seeds);
    const std::vector<mx_def_t> pre = staged.analysis_of_def;
    const uintlen_t sc = staged.update_operations();
    mx_draft_t oc = mx_draft_t::make_copy_targets(forest, seeds);
    const uintlen_t occ = oc.update_operation_oracle();
    uintlen_t diff{};
    for (uintlen_t i = 0; i < fh_chain; ++i)
      diff += uintlen_t(staged.analysis_of_def[size_t(i)].op() !=
                        pre[size_t(i)].op());
    mx_fact(sc == occ && sc == diff, G,
            "the count : sweep == oracle == diff over the croak chain", total,
            failed);
    mx_draft_t settled = r;
    mx_fact(!settled.update_operations() && !settled.update_operation_oracle(),
            G,
            "the valves : a second sweep over the settled pond moves nothing",
            total, failed);
  }
  // the SEL wedge : the SEL chain keeps SEL , the CPY wedge stays local
  {
    std::vector<mx_def_t> ss(fh_chain);
    ss[0] = mx_def_t::make_impure();
    for (uintlen_t i = 1; i < fh_chain; ++i)
      ss[size_t(i)] = mx_def_t::make_def(mx_def_t::invalid_target,
                                         mx_op_t::select_merge_op);
    ss[4] =
        mx_def_t::make_def(mx_def_t::invalid_target, mx_op_t::value_alias_op);
    const mx_draft_t sa = mx_draft_t::make(forest, ss);
    const uint8_t want[9] = {
        uint8_t(mx_op_t::impure_or_constlike_op), 5, 5, 5, 4, 5, 5, 5, 5};
    bool ok = true;
    for (uintlen_t i = 0; i < fh_chain; ++i)
      ok = ok && uint8_t(sa.analysis_of_def[size_t(i)].op()) == want[i];
    mx_fact(ok, G,
            "the SEL wedge : the SEL chain rides SEL , the CPY wedge at p4 "
            "stays local",
            total, failed);
  }

  // the join laws ( the pond 's physics , pinned against the brute )
  {
    bool table = true;
    for (uintlen_t a = 0; a < fh_pads; ++a)
      for (uintlen_t b = 0; b < fh_pads; ++b)
        table = table && uint8_t(mx_def_t::join_op(mx_op_t(a), mx_op_t(b))) ==
                             fh_brute[size_t(a)][size_t(b)];
    mx_fact(table, G,
            "the join table : join_op == the brute table ( 64 cells )", total,
            failed);

    bool sym = true;
    for (uintlen_t a = 0; a < fh_pads; ++a)
      for (uintlen_t b = 0; b < fh_pads; ++b)
        sym = sym && mx_def_t::join_op(mx_op_t(a), mx_op_t(b)) ==
                         mx_def_t::join_op(mx_op_t(b), mx_op_t(a));
    mx_fact(sym, G, "commutativity : join(a,b) == join(b,a) ( 64 cells )",
            total, failed);

    bool idem = true;
    for (uintlen_t a = 0; a < fh_pads; ++a)
      idem = idem && mx_def_t::join_op(mx_op_t(a), mx_op_t(a)) == mx_op_t(a);
    mx_fact(idem, G, "idempotence : join(a,a) == a ( 8 cells )", total, failed);

    bool top = true;
    for (uintlen_t a = 0; a < fh_pads; ++a)
      top = top && mx_def_t::join_op(mx_op_t(a), mx_op_t(7)) == mx_op_t(7) &&
            mx_def_t::join_op(mx_op_t(7), mx_op_t(a)) == mx_op_t(7);
    mx_fact(top, G,
            "SAGE the absorbing top : join(a,SAGE) == SAGE ( 16 cells )", total,
            failed);

    bool ident = true;
    for (uintlen_t a = 0; a < fh_pads; ++a) {
      ident = ident && mx_def_t::join_op(mx_op_t(a), mx_op_t(4)) == mx_op_t(a);
      if (a != uint32_t(mx_op_t::value_alias_op))
        ident =
            ident && mx_def_t::join_op(mx_op_t(a), mx_op_t(0)) == mx_op_t(a);
    }
    ident = ident && mx_def_t::join_op(mx_op_t(0), mx_op_t(4)) == mx_op_t(0) &&
            mx_def_t::join_op(mx_op_t(4), mx_op_t(0)) == mx_op_t(0);
    mx_fact(ident, G,
            "the identity seats : CPY the two-sided identity , ASH the "
            "identity that collides with CPY ( the known root , pinned )",
            total, failed);

    bool assoc = true;
    for (uintlen_t a = 0; a < fh_pads; ++a)
      for (uintlen_t b = 0; b < fh_pads; ++b)
        for (uintlen_t c = 0; c < fh_pads; ++c)
          assoc =
              assoc &&
              mx_def_t::join_op(mx_op_t(a),
                                mx_def_t::join_op(mx_op_t(b), mx_op_t(c))) ==
                  mx_def_t::join_op(mx_def_t::join_op(mx_op_t(a), mx_op_t(b)),
                                    mx_op_t(c));
    mx_fact(assoc, G,
            "associativity : join(a,join(b,c)) == join(join(a,b),c) ( 512 "
            "triples )",
            total, failed);

    // the diet : { SUM , MUL , SEL } folds to SAGE in ANY order
    {
      const uint8_t diet[3] = {1, 2, 5};
      bool diet_ok = true;
      for (uintlen_t rot = 0; rot < 3; ++rot) {
        uint8_t w = 0;
        for (uintlen_t k = 0; k < 3; ++k)
          w = fh_join(w, diet[(rot + k) % 3]);
        diet_ok = diet_ok && w == uint8_t(mx_op_t(7));
      }
      uint8_t w = 0;
      w = fh_join(w, uint8_t(5));
      w = fh_join(w, uint8_t(2));
      w = fh_join(w, uint8_t(1));
      diet_ok = diet_ok && w == uint8_t(mx_op_t(7));
      mx_fact(diet_ok, G,
              "the diet : eating { SUM , MUL , SEL } in any order snaps the "
              "word to SAGE",
              total, failed);
    }

    // the round-one bug : the packed singleton round-trip is HEALED upstream
    bool rt = true;
    for (uintlen_t a = 0; a < fh_pads; ++a)
      rt = rt && mx_def_t::join_lattice(mx_def_t::make_lattice(mx_op_t(a))) ==
                     mx_op_t(a);
    mx_fact(rt, G,
            "the round-one singleton bug healed : "
            "join_lattice(make_lattice(o)) == o for ALL 8 words",
            total, failed);
  }

  // the caught word joins into the croak chain 's pad dye
  {
    uint8_t caught2[fh_chain]{};
    std::fill(caught2, caught2 + fh_chain, uint8_t(255));
    caught2[2] = uint8_t(mx_op_t::args_mult_by_consts_op); // p2 SUM + MUL
    const auto seeds2 = fh_seeds(caught2);
    const mx_draft_t c = mx_draft_t::make(forest, seeds2);
    mx_fact(c.analysis_of_def[2].op() == mx_op_t::linear_transformation_op, G,
            "the caught fly : a MUL fly caught on p2 ( SUM ) dyes the croak "
            "word LIN",
            total, failed);
  }

  // the frame audit
  mx_frame_audit(
      G, [] { return make_froghop_app(); }, "ad wad wad ", "wa d wa d w", total,
      failed);

  // the self-fuzz : LCG pairs + triples + chains
  {
    uintlen_t checks = 0;
    uintlen_t fails = 0;
    mx_lcg_t rng(0xF109F109F10ull);
    for (uintlen_t round{}; round < 300; ++round) {
      // the pair + triple laws on random words
      const uint8_t a = uint8_t(rng.next() % 8);
      const uint8_t b = uint8_t(rng.next() % 8);
      const uint8_t c = uint8_t(rng.next() % 8);
      ++checks;
      if (uint8_t(mx_def_t::join_op(mx_op_t(a), mx_op_t(b))) != fh_join(a, b))
        ++fails;
      ++checks;
      if (fh_join(fh_join(a, b), c) != fh_join(a, fh_join(b, c)))
        ++fails;
      ++checks;
      if (mx_def_t::join_op(mx_op_t(a), mx_op_t(b)) !=
          mx_def_t::join_op(mx_op_t(b), mx_op_t(a)))
        ++fails;
      // the random croak chain : criterion + count + valves
      const uintlen_t n = 4 + rng.next() % 10;
      std::vector<std::vector<uintlen_t>> frows(n);
      std::vector<mx_def_t> fseeds(n);
      fseeds[0] = mx_def_t::make_impure();
      for (uintlen_t i = 1; i < n; ++i) {
        frows[size_t(i)].push_back(i - 1);
        if (rng.next() % 4 == 0)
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
    }
    std::printf("froghop self-fuzz: %u checks, %u fails\n", unsigned(checks),
                unsigned(fails));
    if (fails)
      ++failed;
  }

  std::printf("froghop: %d facts, %d failed\n", total, failed);
  return failed == 0 ? 0 : 1;
}

// ---------------------------------------------------------------------
// THE GAME ( the interactive face )
struct fh_game_t {
  uintlen_t frog = 0;     // the pad 0..7 ( ASH..SAGE )
  uintlen_t word = 0;     // the frog 's word ( the running join )
  uintlen_t fly = 3;      // the pad the fly sits on
  uintlen_t fly_word = 1; // the fly 's word
  uintlen_t fly_age = 0;
  uintlen_t respawn = 0;
  uintlen_t score = 0;
  uintlen_t climbs = 0;
  uintlen_t whiffs = 0;
  uintlen_t misses = 0;
  uintlen_t tick = 0;
  bool quit = false;
  uint8_t caught[fh_chain]{};
  mx_lcg_t rng;

  fh_game_t() noexcept : rng(0xF109F109F10ull ^ 0x5EEDull) {
    std::fill(caught, caught + fh_chain, uint8_t(255));
  }
};

inline void fh_key(fh_game_t &g, char c) {
  switch (c) {
  case 'a':
  case 'h':
    g.frog = (g.frog + fh_pads - 1) % fh_pads;
    break;
  case 'd':
  case 'l':
    g.frog = (g.frog + 1) % fh_pads;
    break;
  case ' ':
    if (g.fly == g.frog) {
      g.word =
          uintlen_t(mx_def_t::join_op(mx_op_t(g.word), mx_op_t(g.fly_word)));
      if (g.frog + 1 < fh_chain && g.caught[g.frog + 1] != uint8_t(255))
        g.caught[g.frog + 1] =
            fh_join(g.caught[g.frog + 1], uint8_t(g.fly_word));
      else if (g.frog + 1 < fh_chain)
        g.caught[g.frog + 1] = uint8_t(g.fly_word);
      ++g.score;
      if (g.word == uint32_t(mx_op_t::general_pure_function_op)) {
        ++g.climbs;
        g.word = 0;
      }
      g.fly = uintlen_t(-1);
      g.respawn = 2;
    } else {
      ++g.whiffs;
    }
    break;
  case 'r':
    g.word = 0;
    break;
  case 'q':
    g.quit = true;
    break;
  default:
    break;
  }
}

inline void fh_tick(fh_game_t &g) {
  ++g.tick;
  if (g.fly != uintlen_t(-1)) {
    ++g.fly_age;
    if (g.fly_age % 2 == 0) {
      const uintlen_t hop = g.rng.next() & 1 ? 1 : fh_pads - 1;
      g.fly = (g.fly + hop) % fh_pads;
    }
    if (g.fly_age > 12) {
      g.fly = uintlen_t(-1);
      ++g.misses;
      g.respawn = 2;
    }
  } else if (g.respawn) {
    --g.respawn;
    if (!g.respawn) {
      g.fly = g.rng.next() % fh_pads;
      g.fly_word = g.rng.next() % 8;
      g.fly_age = 0;
    }
  }
}

inline void fh_render(const fh_game_t &g, std::string &io) {
  io += "\x1b[2J";
  const auto rows = fh_rows();
  const auto seeds = fh_seeds(g.caught);
  const auto forest = make_basic_forest<version_t{}>(rows);
  const mx_draft_t r = mx_draft_t::make(forest, seeds);
  mx_pane("FROGHOP -- the pond of the op semilattice",
          "score " + std::to_string(unsigned(g.score)), io);
  mx_pane("keys: a/d hop | space tongue | r reset word | q quit",
          "climbs " + std::to_string(unsigned(g.climbs)), io);
  mx_blank(io);
  // the pads : each shows the word + what catching here would join to
  for (uintlen_t p = 0; p < fh_pads; ++p) {
    char mark = ' ';
    if (p == g.frog)
      mark = '@';
    else if (g.fly == p)
      mark = 'o';
    char left[80];
    std::snprintf(left, sizeof(left), "pad %u %c %s", unsigned(p), mark,
                  mx_op_name(mx_op_t(p)));
    const uintlen_t after =
        uintlen_t(mx_def_t::join_op(mx_op_t(g.word), mx_op_t(p)));
    std::string right = std::string("join(") + mx_op_name(mx_op_t(g.word)) +
                        "," + mx_op_name(mx_op_t(p)) +
                        ")=" + mx_op_name(mx_op_t(after));
    mx_pane(left, right, io);
  }
  mx_blank(io);
  mx_pane(std::string("the frog 's word: ") + mx_op_name(mx_op_t(g.word)),
          "the fly: " + (g.fly == uintlen_t(-1)
                             ? std::string("--")
                             : std::string(mx_op_name(mx_op_t(g.fly_word)))),
          io);
  {
    // the frog 's join row : the physics of the next tongue
    std::string row;
    for (uintlen_t b = 0; b < fh_pads; ++b)
      row += std::string(
                 mx_op_name(mx_def_t::join_op(mx_op_t(g.word), mx_op_t(b)))) +
             ",";
    mx_pane("the join row of the frog 's word", row.substr(0, 31), io);
  }
  mx_blank(io);
  mx_pane("the croak chain ( the lattice sweep ) :",
          "tick " + std::to_string(unsigned(g.tick)), io);
  for (uintlen_t i = 0; i + 4 < fh_chain; i += 4) {
    std::string l, rt;
    for (uintlen_t k = 0; k < 4 && i + k < fh_chain; ++k) {
      char b[48];
      std::snprintf(b, sizeof(b), "p%u d%02u %s ", unsigned(i + k),
                    unsigned(r.dominance_depth()[size_t(i + k)]),
                    mx_op_name(r.analysis_of_def[size_t(i + k)].op()));
      l += b;
    }
    mx_pane(l, "swept live", io);
  }
  mx_blank(io);
  mx_pane("whiffs " + std::to_string(unsigned(g.whiffs)) + " | misses " +
              std::to_string(unsigned(g.misses)),
          "laws: sym assoc idem", io);
  mx_close_frame(io);
}

inline tui_app_t make_froghop_app() {
  auto st = std::make_shared<fh_game_t>();
  return tui_app_t{[st](std::string &io) -> bool {
    for (const char c : io)
      fh_key(*st, c);
    io.clear();
    fh_tick(*st);
    fh_render(*st, io);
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
run_test_graph_users_tui_live_comp_agent_g_usage_froghop(int argc,
                                                         char **argv) {
  (void)argc;
  (void)argv;
  return run_froghop();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_TUI_LIVE_agent_g_froghop_FILE_
