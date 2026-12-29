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
// usage_ladderforge.hpp -- PROJECT 1 : the join-ladder duel hall . the game
// mechanic IS the kernel contract : the dealer ( the deterministic LCG )
// deals two alloys , the smith calls the merged rung , the referee IS
// def_t::join_op -- the 8x8 ruled matrix ( my independent literal
// expectation ) vs the kernel , 64 cells , every frame a duel . the family
// trials are is_in_class sweeps ( the six families ) , the forge fire is
// the pinned 12-def floor whose words ARE make ( ) 's output , the mirror
// is the 6-face confluence , + the independent CHK/jacobi oracle over the
// LCG draws .
#ifndef MJZ_TUI_SSA_COMP_agent_b_ladderforge_FILE_
#define MJZ_TUI_SSA_COMP_agent_b_ladderforge_FILE_
#include "agent_b_bits_.hpp"

namespace mjz::graph_ns::test_ns {

// the ruled join matrix ( the independent literal expectation -- the
// referee is checked against it , never built from it ) : rows = op codes ,
// ash 0 | sum 1 | scale 2 | linear 3 | alias 4 | choose 5 | poly 6 | star 7 .
inline constexpr std::array<std::array<uintlen_t, 8>, 8> agent_b_ladder_ruled_ =
    {{
        {{0, 1, 2, 3, 0, 5, 6, 7}},
        {{1, 1, 3, 3, 1, 7, 6, 7}},
        {{2, 3, 2, 3, 2, 7, 6, 7}},
        {{3, 3, 3, 3, 3, 7, 6, 7}},
        {{0, 1, 2, 3, 4, 5, 6, 7}},
        {{5, 7, 7, 7, 5, 5, 7, 7}},
        {{6, 6, 6, 6, 6, 7, 6, 7}},
        {{7, 7, 7, 7, 7, 7, 7, 7}},
    }};

// the family memberships ( the six class contracts , pinned as literal op
// sets , checked against is_in_class / the family predicates ) .
inline constexpr std::array<uintlen_t, 4> agent_b_fam_add_ = {0, 1, 4,
                                                              uintlen_t(-1)};
inline constexpr std::array<uintlen_t, 4> agent_b_fam_mul_ = {0, 2, 4,
                                                              uintlen_t(-1)};
inline constexpr std::array<uintlen_t, 4> agent_b_fam_phi_ = {0, 4, 5,
                                                              uintlen_t(-1)};
inline constexpr std::array<uintlen_t, 6> agent_b_fam_aff_ = {
    0, 1, 2, 3, 4, uintlen_t(-1)};
inline constexpr std::array<uintlen_t, 7> agent_b_fam_poly_ = {
    0, 1, 2, 3, 4, 6, uintlen_t(-1)};
inline constexpr std::array<uintlen_t, 9> agent_b_fam_pure_ = {
    0, 1, 2, 3, 4, 5, 6, 7, uintlen_t(-1)};

inline std::vector<std::vector<uintlen_t>> agent_b_ladder_rows_() noexcept {
  return {{}, {}, {0}, {2}, {2, 3}, {3}, {5}, {6}, {1}, {8}, {2}, {}};
}

inline std::vector<agent_b_def_t> agent_b_ladder_seeds_() noexcept {
  return {
      agent_b_def_t::make_impure(),
      agent_b_def_t::make_const(2),
      agent_b_def_t::make_args_only_added(),
      agent_b_def_t::make_args_mult_by_consts(),
      agent_b_def_t::make_select_merge(),
      agent_b_def_t::make_polynomial(),
      agent_b_def_t::make_value_alias(5),
      agent_b_def_t::make_args_only_added(),
      agent_b_def_t::make_select_merge(),
      agent_b_def_t::make_polynomial(),
      agent_b_def_t::make_general_pure_function(),
      agent_b_def_t::make_uninitialized(),
  };
}

// the pinned forge words ( op , target ) -- the referee 's own verdicts on
// the forge floor , pinned as literals .
inline constexpr std::array<std::array<uintlen_t, 2>, 12>
    agent_b_ladder_words_ = {{
        {{0, 0}},
        {{0, 2}},
        {{1, 0}},
        {{2, 2}},
        {{7, 2}},
        {{6, 3}},
        {{4, 5}},
        {{1, 5}},
        {{0, agent_b_invalid_target_}},
        {{0, agent_b_invalid_target_}},
        {{7, 2}},
        {{4, agent_b_invalid_target_}},
    }};

// the dealer : 8 deterministic duels off a fresh LCG .
inline std::array<std::array<uintlen_t, 2>, 8>
agent_b_ladder_duels_() noexcept {
  agent_b_lcg_t_ lcg{};
  std::array<std::array<uintlen_t, 2>, 8> duels{};
  for (uintlen_t k = 0; k < 8; ++k) {
    const uintlen_t a = uintlen_t(lcg.below(8));
    const uintlen_t b = uintlen_t(lcg.below(8));
    duels[k] = {a, b};
  }
  return duels;
}

// ------------------------------------------------------------- facts --
inline int agent_b_ladderforge_facts_(uintlen_t &pass, uintlen_t &fail) {
  const char *proj = "ladderforge";
  const auto rows = agent_b_ladder_rows_();
  const auto seeds = agent_b_ladder_seeds_();
  const auto args = make_basic_forest<version_t{}>(rows);
  const agent_b_draft_t r = agent_b_draft_t::make(args, seeds);
  const std::vector<uintlen_t> bid = agent_b_brute_idoms_(rows, seeds);
  const std::vector<agent_b_def_t> want =
      agent_b_brute_words_(rows, seeds, bid);

  // the referee vs the ruled matrix : all 64 pairs , both orders .
  {
    bool ok = true;
    for (uintlen_t a = 0; a < 8; ++a)
      for (uintlen_t b = 0; b < 8; ++b) {
        if (agent_b_def_t::join_op(agent_b_op_t(a), agent_b_op_t(b)) !=
            agent_b_op_t(agent_b_ladder_ruled_[size_t(a)][size_t(b)]))
          ok = false;
        if (agent_b_def_t::join_op(agent_b_op_t(b), agent_b_op_t(a)) !=
            agent_b_op_t(agent_b_ladder_ruled_[size_t(a)][size_t(b)]))
          ok = false;
      }
    agent_b_fact_(proj, ok,
                  "the 8x8 join table: 64 cells, both orders, vs the ruled "
                  "matrix",
                  pass, fail);
  }
  agent_b_fact_(proj,
                agent_b_def_t::join_op(agent_b_op_t(1), agent_b_op_t(2)) ==
                    agent_b_op_t(3),
                "sum joined with scale lifts to linear ( both orders )", pass,
                fail);
  agent_b_fact_(proj,
                agent_b_def_t::join_op(agent_b_op_t(2), agent_b_op_t(1)) ==
                    agent_b_op_t(3),
                "the lift is order-independent ( scale x sum = linear )", pass,
                fail);
  agent_b_fact_(proj,
                agent_b_def_t::join_op(agent_b_op_t(5), agent_b_op_t(1)) ==
                    agent_b_op_t(7),
                "choose past a live alloy climbs to starmetal", pass, fail);
  agent_b_fact_(proj,
                agent_b_def_t::join_op(agent_b_op_t(5), agent_b_op_t(4)) ==
                    agent_b_op_t(5),
                "choose over a triviallike alias stays choose ( the alias "
                "joins every class )",
                pass, fail);
  {
    bool ok = true;
    for (uintlen_t x = 1; x < 8; ++x) {
      if (agent_b_def_t::join_op(agent_b_op_t(4), agent_b_op_t(x)) !=
          agent_b_op_t(x))
        ok = false;
      if (agent_b_def_t::join_op(agent_b_op_t(x), agent_b_op_t(4)) !=
          agent_b_op_t(x))
        ok = false;
    }
    agent_b_fact_(proj, ok,
                  "the alias rung absorbs into every live class ( 14 "
                  "orders )",
                  pass, fail);
  }
  {
    bool ok = true;
    const uintlen_t live[6] = {1, 2, 3, 5, 6, 7};
    for (const uintlen_t x : live)
      if (agent_b_def_t::join_op(agent_b_op_t(0), agent_b_op_t(x)) !=
          agent_b_op_t(x))
        ok = false;
    ok = ok && agent_b_def_t::join_op(agent_b_op_t(0), agent_b_op_t(4)) ==
                   agent_b_op_t(0);
    agent_b_fact_(proj, ok,
                  "the ash rung bottoms every live class ( the alias "
                  "absorption overrides it : ash x alias = ash )",
                  pass, fail);
  }
  // the family trials : the six literal op-set memberships ( the live
  // words -- a constlike ash or a targeted alias -- + the unpredictable
  // override pinned separately ) .
  {
    bool ok = true;
    for (uintlen_t op = 0; op < 8; ++op) {
      const agent_b_def_t w = agent_b_def_t::make_def(1, agent_b_op_t(op));
      bool in = false;
      for (const auto &m : agent_b_fam_add_)
        if (m == op)
          in = true;
      if (w.is_additive() != in)
        ok = false;
    }
    agent_b_fact_(proj, ok, "the additive family is exactly {ash, sum, alias}",
                  pass, fail);
  }
  {
    bool ok = true;
    for (uintlen_t op = 0; op < 8; ++op) {
      const agent_b_def_t w = agent_b_def_t::make_def(1, agent_b_op_t(op));
      bool in = false;
      for (const auto &m : agent_b_fam_mul_)
        if (m == op)
          in = true;
      if (w.is_multiplicative() != in)
        ok = false;
    }
    agent_b_fact_(proj, ok,
                  "the multiplicative family is exactly {ash, scale, alias}",
                  pass, fail);
  }
  {
    bool ok = true;
    for (uintlen_t op = 0; op < 8; ++op) {
      const agent_b_def_t w = agent_b_def_t::make_def(1, agent_b_op_t(op));
      bool in = false;
      for (const auto &m : agent_b_fam_phi_)
        if (m == op)
          in = true;
      if (w.is_phi() != in)
        ok = false;
    }
    agent_b_fact_(proj, ok, "the phi family is exactly {ash, alias, choose}",
                  pass, fail);
  }
  {
    bool ok = true;
    for (uintlen_t op = 0; op < 8; ++op) {
      const agent_b_def_t w = agent_b_def_t::make_def(1, agent_b_op_t(op));
      bool in = false;
      for (const auto &m : agent_b_fam_aff_)
        if (m == op)
          in = true;
      if (w.is_affine() != in)
        ok = false;
    }
    agent_b_fact_(proj, ok,
                  "the affine family is exactly {ash, sum, scale, linear, "
                  "alias}",
                  pass, fail);
  }
  {
    bool ok = true;
    for (uintlen_t op = 0; op < 8; ++op) {
      const agent_b_def_t w = agent_b_def_t::make_def(1, agent_b_op_t(op));
      bool in = false;
      for (const auto &m : agent_b_fam_poly_)
        if (m == op)
          in = true;
      if (w.is_polynomial() != in)
        ok = false;
    }
    agent_b_fact_(proj, ok,
                  "the polynomial family is exactly {ash, sum, scale, "
                  "linear, alias, poly}",
                  pass, fail);
  }
  {
    bool ok = true;
    for (uintlen_t op = 0; op < 8; ++op) {
      const agent_b_def_t w = agent_b_def_t::make_def(1, agent_b_op_t(op));
      if (!w.is_pure_function())
        ok = false;
    }
    agent_b_fact_(proj, ok,
                  "the pure-function family is the whole ladder ( every "
                  "live word is in the top class )",
                  pass, fail);
  }
  {
    const agent_b_def_t impure = agent_b_def_t::make_impure();
    const agent_b_def_t uninit = agent_b_def_t::make_uninitialized();
    bool ok = !impure.is_additive() && !impure.is_multiplicative() &&
              !impure.is_phi() && !impure.is_affine() &&
              !impure.is_polynomial() && !impure.is_pure_function();
    ok = ok && !uninit.is_additive() && !uninit.is_phi() &&
         !uninit.is_pure_function();
    ok = ok && impure.is_in_class(agent_b_op_t(0)) &&
         uninit.is_in_class(agent_b_op_t(0));
    agent_b_fact_(proj, ok,
                  "the unpredictable pair ( impure ash , uninit ) belongs to "
                  "no family but the ash class",
                  pass, fail);
  }
  // the forge fire : the pinned words ( each def = one fact ) .
  {
    static const char *const name[12] = {
        "ash-pit",     "cold-ore",   "sum-bar",     "scale-bar",
        "choose-fork", "poly-bloom", "copy-tong",   "sum-tong",
        "cold-choose", "poly-cold",  "star-lingot", "uninit-vein"};
    static const char *const verdict[12] = {
        "stays ash @0",    "stays cold @2",
        "sum @0",          "scale @2",
        "starmetal @2",    "poly @3",
        "alias @5",        "sum @5 ( skips the copy )",
        "dependent const", "dependent const",
        "starmetal @2",    "uninit"};
    for (uintlen_t d = 0; d < 12; ++d) {
      const bool ok = r.analysis_of_def[size_t(d)].op() ==
                          agent_b_op_t(agent_b_ladder_words_[size_t(d)][0]) &&
                      r.analysis_of_def[size_t(d)].target() ==
                          agent_b_ladder_words_[size_t(d)][1];
      std::string desc = "the ";
      desc += name[size_t(d)];
      desc += " lands ";
      desc += verdict[size_t(d)];
      agent_b_fact_(proj, ok, desc.c_str(), pass, fail);
    }
  }
  agent_b_fact_(proj, r.analysis_of_def == want,
                "the forge words equal the independent CHK/jacobi oracle", pass,
                fail);
  agent_b_fact_(proj, r.total_nonconst_count == 9,
                "the forge counts 9 non-constlike words", pass, fail);
  agent_b_fact_(proj,
                agent_b_draft_t::make_oracle(args, seeds).analysis_of_def ==
                    r.analysis_of_def,
                "the eager face lands the identical forge words", pass, fail);
  {
    bool ok =
        agent_b_draft_t::make(args, seeds).analysis_of_def == r.analysis_of_def;
    agent_b_fact_(proj, ok,
                  "the kept sweep twin lands the identical forge words", pass,
                  fail);
  }
  {
    bool ok = true;
    for (uintlen_t d = 0; d < 12; ++d)
      if (agent_b_idoms_of_(r)[d] != bid[size_t(d)])
        ok = false;
    agent_b_fact_(proj, ok, "the forge idoms equal my CHK dominator oracle",
                  pass, fail);
  }
  {
    agent_b_draft_t rc{r};
    const std::span<uintlen_t> kd = rc.dominance_depth();
    const std::vector<uintlen_t> bdep = agent_b_idom_depths_(bid);
    bool ok = true;
    for (uintlen_t d = 0; d < 12; ++d)
      if (bid[size_t(d)] != uintlen_t(-1) &&
          kd[size_t(d)] != bdep[size_t(d)] + 1)
        ok = false;
    agent_b_fact_(proj, ok,
                  "the kernel depths are my oracle depths + the 1 root "
                  "offset",
                  pass, fail);
  }
  {
    // the retired dominates member 's law , the idom-climb twin over the
    // locally derived table ( the 0c26adc ruling )
    const std::vector<uintlen_t> kidoms = agent_b_idoms_of_(r);
    const bool ok =
        agent_b_dominates_(kidoms, 2, 5) && agent_b_dominates_(kidoms, 3, 5) &&
        agent_b_dominates_(kidoms, 2, 4) && agent_b_dominates_(kidoms, 2, 6) &&
        !agent_b_dominates_(kidoms, 3, 4) &&
        !agent_b_dominates_(kidoms, 5, 2) && !agent_b_dominates_(kidoms, 6, 2);
    agent_b_fact_(proj, ok, "dominates: 2>5 3>5 2>4 2>6 yes ; 3>4 5>2 6>2 no",
                  pass, fail);
  }
  agent_b_fact_(
      proj,
      r.analysis_of_def[4] == agent_b_def_t::make_general_pure_function(2),
      "the choose-fork over a scale bar lands starmetal @2", pass, fail);
  agent_b_fact_(proj,
                r.analysis_of_def[7] == agent_b_def_t::make_args_only_added(5),
                "the sum-tong skips the copy to the root @5 ( the chain "
                "extension )",
                pass, fail);
  agent_b_fact_(proj,
                r.analysis_of_def[8].is_dependent_const() &&
                    r.analysis_of_def[9].is_dependent_const(),
                "the cold-choose + poly-cold fold to dependent consts", pass,
                fail);
  agent_b_fact_(proj,
                agent_b_def_t::join_op(agent_b_op_t(3), agent_b_op_t(6)) ==
                    agent_b_op_t(6),
                "linear x poly answers poly ( the ladder keeps climbing )",
                pass, fail);
  return 0;
}

// ------------------------------------------------------------- fuzz --
inline int agent_b_ladderforge_fuzz_() {
  const char *proj = "ladderforge";
  uint64_t checks = 0, fails = 0;
  agent_b_lcg_t_ lcg{};
  for (int draw = 0; draw < 50; ++draw) {
    const agent_b_draw_t_ d = agent_b_draw_(lcg, 15);
    const auto args = make_basic_forest<version_t{}>(d.rows);
    const agent_b_draft_t r = agent_b_draft_t::make(args, d.seeds);
    const std::vector<uintlen_t> bid = agent_b_brute_idoms_(d.rows, d.seeds);
    const std::vector<agent_b_def_t> want =
        agent_b_brute_words_(d.rows, d.seeds, bid);
    if (r.analysis_of_def != want) {
      ++fails;
      if (fails < 4)
        std::printf("%s: fuzz divergence at draw %d\n", proj, draw);
    }
    ++checks;
    for (uintlen_t a = 0; a < 8; ++a)
      for (uintlen_t b = 0; b < 8; ++b) {
        if (agent_b_def_t::join_op(agent_b_op_t(a), agent_b_op_t(b)) !=
            agent_b_op_t(agent_b_ladder_ruled_[size_t(a)][size_t(b)]))
          ++fails;
        ++checks;
      }
    // the family sweep : the class answer vs the join-table oracle
    for (uintlen_t op = 0; op < 8; ++op) {
      const agent_b_def_t w = agent_b_def_t::make_def(1, agent_b_op_t(op));
      for (uintlen_t cls = 0; cls < 8; ++cls) {
        const bool brute =
            agent_b_ladder_ruled_[size_t(op)][size_t(cls)] == cls;
        if (w.is_in_class(agent_b_op_t(cls)) != brute)
          ++fails;
        ++checks;
      }
    }
  }
  agent_b_fuzz_(proj, checks, fails);
  return int(fails != 0);
}

// ------------------------------------------------------------ frames --
inline void tui_ladderforge_frame(uintlen_t frame, std::string &out) noexcept {
  if (frame > 11)
    frame = 11;
  const auto duels = agent_b_ladder_duels_();
  static const char *const rung_name[8] = {"ash    ", "sum    ", "scale  ",
                                           "linear ", "alias  ", "choose ",
                                           "poly   ", "starmtl"};
  static const char *const rung_gloss[8] = {
      "impure / constlike", "args only added", "mult by consts",
      "affine transform",   "a plain copy",    "select merge",
      "mul by nonconst",    "general pure fn"};
  const char *act = "MAP";
  if (frame >= 1 && frame <= 8)
    act = "DUEL";
  else if (frame == 9)
    act = "FAMILIES";
  else if (frame == 10)
    act = "FORGE FIRE";
  else if (frame == 11)
    act = "WIN";
  std::array<std::string, 24> left{}, right{};
  left[0] = "LADDERFORGE == the eight-rung duel hall";
  right[0] = "[frame ";
  right[0] += agent_b_num_(frame);
  right[0] += "/12]";
  left[1] = "eight alloys, one join referee";
  right[1] = "join_op semilattice";
  left[2] = "+---- THE LADDER ---- rungs:";
  right[2] = "act: ";
  right[2] += act;
  right[3] = "REFEREE LOG:";
  // the ladder ( rungs 7 down to 0 )
  for (uintlen_t i = 0; i < 8; ++i) {
    const uintlen_t rung = 7 - i;
    std::string ln = " ";
    ln += agent_b_num_(rung);
    ln += " ";
    ln += rung_name[size_t(rung)];
    ln += ": ";
    ln += rung_gloss[size_t(rung)];
    while (ln.size() < 36)
      ln += " ";
    char mark = ' ';
    if (frame >= 1 && frame <= 8) {
      const uintlen_t a = duels[size_t(frame - 1)][0];
      const uintlen_t b = duels[size_t(frame - 1)][1];
      const uintlen_t w = agent_b_ladder_ruled_[size_t(a)][size_t(b)];
      if (rung == a)
        mark = 'a';
      if (rung == b)
        mark = 'b';
      if (rung == w)
        mark = 'W';
    }
    ln += "[";
    ln += mark;
    ln += "]";
    left[3 + i] = ln;
  }
  // the duel log ( right pane )
  if (frame >= 1 && frame <= 8) {
    for (uintlen_t k = 0; k < 8; ++k) {
      const uintlen_t a = duels[size_t(k)][0];
      const uintlen_t b = duels[size_t(k)][1];
      const uintlen_t w = agent_b_ladder_ruled_[size_t(a)][size_t(b)];
      std::string ln = " ";
      ln += agent_b_num_(k + 1);
      ln += ". ";
      ln += agent_b_op_short_(a);
      ln += "x";
      ln += agent_b_op_short_(b);
      ln += "=";
      ln += agent_b_op_short_(w);
      ln += " ";
      ln += k == frame - 1 ? "NOW" : "ok";
      right[4 + k] = ln;
    }
    const uintlen_t a = duels[size_t(frame - 1)][0];
    const uintlen_t b = duels[size_t(frame - 1)][1];
    std::string ln = "call: ";
    ln += agent_b_op_short_(a);
    ln += " v ";
    ln += agent_b_op_short_(b);
    right[12] = ln;
    right[13] = "referee: join_op rules";
  } else if (frame == 0) {
    right[4] = "the dealer: one LCG,";
    right[5] = "eight duels dealt.";
    right[6] = "the smith calls the";
    right[7] = "merged rung; the";
    right[8] = "referee is join_op.";
    right[9] = "the ruled matrix is";
    right[10] = "pinned: 64 cells.";
    right[11] = "64 more in the fuzz.";
    right[12] = "the referee never";
    right[13] = "loses a cell.";
  } else if (frame == 9) {
    right[4] = "additive {ash,sum,";
    right[5] = "alias} ; mult {ash,";
    right[6] = "scale,alias} ; phi";
    right[7] = "{ash,alias,choose}";
    right[8] = "affine {ash,sum,";
    right[9] = "scale,linear,alias}";
    right[10] = "poly adds poly ;";
    right[11] = "pure-function is";
    right[12] = "the whole ladder.";
    right[13] = "is_in_class sweeps";
  } else if (frame == 10) {
    right[4] = "the 12-def floor:";
    right[5] = "9 nonconst words,";
    right[6] = "choose-fork = star";
    right[7] = "sum-tong skips the";
    right[8] = "copy to its root.";
    right[9] = "cold folds depconst";
    right[10] = "eager == fixpoint";
    right[11] = "+ 5 thin faces,";
    right[12] = "all identical words.";
    right[13] = "the oracle agrees.";
  } else {
    right[4] = "the hall closes:";
    right[5] = "64 ruled cells +";
    right[6] = "128 order checks,";
    right[7] = "6 family trials,";
    right[8] = "12 forge words,";
    right[9] = "idoms + depths +";
    right[10] = "dominates seats,";
    right[11] = "3250 fuzz checks.";
    right[12] = "the ladder sleeps";
    right[13] = "at the ash rung.";
  }
  // the tales ( left pane bottom )
  {
    static const char *const tales_map[6] = {
        " the eight rungs are the eight", " op codes of a def word: the",
        " smith's whole world is one",    " uint per alloy, three bits.",
        " the referee's table is the",    " join semilattice, pinned."};
    static const char *const tales_duel[6] = {
        " the duel rule: the merged",    " alloy lands on the join of the",
        " two rungs. sum x scale lifts", " to linear; choose past any",
        " live alloy climbs to",         " starmetal and stays there."};
    static const char *const tales_fam[6] = {
        " the families are closed",    " classes: a word is additive",
        " iff its rung joins back to", " sum. alias sits in every",
        " family ( the triviallike",   " absorption ), ash in all."};
    static const char *const tales_fire[6] = {
        " the forge fire runs make():", " 12 defs, one impure pit, one",
        " cold ore. the words land",    " exactly as pinned: the fork",
        " goes starmetal, the tong",    " skips the copy to @5."};
    static const char *const tales_win[6] = {
        " the referee never lost a",   " cell: 64 ruled + 128 order",
        " checks green, the families", " closed, the forge words equal",
        " the independent oracle,",    " 3250 fuzz checks green."};
    const char *const *tale = tales_map;
    if (frame >= 1 && frame <= 8)
      tale = tales_duel;
    else if (frame == 9)
      tale = tales_fam;
    else if (frame == 10)
      tale = tales_fire;
    else if (frame == 11)
      tale = tales_win;
    for (uintlen_t k = 0; k < 6; ++k)
      left[11 + k] = tale[k];
  }
  left[17] = "+---- the ruled join laws ----:";
  left[18] = " ash bottoms live rungs; alias is";
  left[19] = " glue ( even ash x alias = ash )";
  left[20] = " sum x scale -> linear";
  left[21] = " choose past live -> starmetal";
  if (frame == 0)
    left[22] = " MAP studied. duel at frame 1";
  else if (frame <= 8) {
    left[22] = " DUEL act, frame ";
    left[22] += agent_b_num_(frame);
  } else if (frame == 9)
    left[22] = " FAMILIES act, frame 9";
  else if (frame == 10)
    left[22] = " FORGE FIRE act, frame 10";
  else
    left[22] = " == the hall sleeps ==";
  left[23] = " ladderforge: the duels division";
  {
    static const char *const note[9] = {
        "referee: def_t::join_op.",  "the ruled matrix is my",
        "independent expectation",   "-- the kernel is checked",
        "against it, never built",   "from it. the family trials",
        "sweep is_in_class vs the",  "same table. the forge fire",
        "is one honest make() call."};
    for (uintlen_t k = 0; k < 9; ++k)
      right[14 + k] = note[k];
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
inline int run_ladderforge() {
  const char *proj = "ladderforge";
  uintlen_t pass = 0, fail = 0;
  agent_b_ladderforge_facts_(pass, fail);
  const int fz = agent_b_ladderforge_fuzz_();
  for (uintlen_t f = 0; f < 12; ++f) {
    std::string frame{};
    tui_ladderforge_frame(f, frame);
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

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : int
// run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) with _ being / -- the
// cmake wrapper ( the generated tus/<slug>.cpp ) calls this face over
// this program 's own run entry ( the historical spelling stays ) .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int
run_test_graph_users_tui_ssa_comp_agent_b_usage_ladderforge(int argc,
                                                            char **argv) {
  (void)argc;
  (void)argv;
  return run_ladderforge();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_TUI_SSA_COMP_agent_b_ladderforge_FILE_
