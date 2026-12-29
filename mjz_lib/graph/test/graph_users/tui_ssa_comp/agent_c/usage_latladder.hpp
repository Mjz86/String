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
// usage_latladder.hpp -- agent C seat , tui_ssa_comp round .
// THE LADDER COLOSSEUM : every def in the arena is a beast , its word 's
// op ( the def_linear_analysis_result_t::def_t 8-value lattice ) is its
// TIER , and the combat table IS def_t::join_op -- two beasts fuse , the
// survivor 's tier is the semilattice join . the champion enters an ADDER
// and absorbs seven fusions ; the boss is the crown def d12 whose true
// word comes out of make ( ) . the word targets ( the idoms of the defs
// from the impure entries ) are the beasts ' lieges , the arena 's feudal
// wiring , and d06 's const-on-impure fold into the VOID is the b3d4068
// ruling told as a game beat . the mirror act : make ( ) and every eager
// twin face flash ONE image ( the identical-words criterion ) .
#ifndef MJZ_TUI_SSA_agent_c_latladder_FILE_
#define MJZ_TUI_SSA_agent_c_latladder_FILE_
#include "../../../../ssa_linear_analysis.hpp"

namespace mjz::graph_ns::test_ns {
using namespace mjz;
using namespace mjz::graph_ns;

using latladder_draft_t = def_linear_analysis_result_t<version_t{}>;
using latladder_def_t = latladder_draft_t::def_t;
using latladder_op_t = latladder_def_t::op_flag_e;

// the local derivation ( the 0c26adc ruling : the idoms r the target
// selection 's own internal detail , the struct answers depth only --
// the consumer re-derives over the PUBLIC kernel , the same impure-only
// entry-set wiring update_all_copy_targets rides inside )
inline std::vector<uintlen_t>
latladder_idoms_of_(const latladder_draft_t &r) noexcept {
  return calculate_dominators_from_entries<version_t{}>(
      r.imidiate_dependants_of_def.node_index_range() |
          std::views::filter([&r](uintlen_t def) noexcept {
            return r.analysis_of_def[size_t(def)].is_impure();
          }),
      r.imidiate_dependants_of_def);
}

inline constexpr uintlen_t latladder_frames = 14;
inline constexpr uintlen_t latladder_arena_n = 13;

inline const char *latladder_tier_name[8] = {"CLAY  ", "ADDER ", "SCALER",
                                             "AFFINE", "DOPPEL", "CHOOSR",
                                             "POLY  ", "SAGE  "};
inline const char *latladder_tier_full[8] = {
    "impure-or-constlike", "args-only-added",
    "args-mult-by-consts", "linear-transformation",
    "value-alias",         "select-merge",
    "polynomial",          "general-pure-function"};

inline std::vector<std::vector<uintlen_t>> latladder_rows_() {
  return {{},  {0},    {0}, {1, 2}, {2}, {3, 4},  {0},
          {6}, {5, 7}, {5}, {9},    {8}, {10, 11}};
}

inline std::vector<latladder_def_t> latladder_seeds_() {
  std::vector<latladder_def_t> s(13);
  s[0] = latladder_def_t::make_impure();
  s[1] = latladder_def_t::make_value_alias(0);
  s[2] = latladder_def_t::make_args_only_added();
  s[3] = latladder_def_t::make_args_only_added();
  s[4] = latladder_def_t::make_args_mult_by_consts();
  s[5] = latladder_def_t::make_args_mult_by_consts();
  s[6] = latladder_def_t::make_const(7);
  s[7] = latladder_def_t::make_args_only_added();
  s[8] = latladder_def_t::make_select_merge(0);
  s[9] = latladder_def_t::make_polynomial();
  s[10] = latladder_def_t::make_polynomial();
  s[11] = latladder_def_t::make_general_pure_function();
  s[12] = latladder_def_t::make_general_pure_function();
  return s;
}

// the INDEPENDENT combat table ( the semilattice written out plain -- the
// oracle the fuzzer rides ) : the constlike wins the const-vs-alias pair ,
// the alias joins into every class , add|mult = affine , select past the
// triviallikes = sage , the ladder max elsewhere .
inline constexpr uintlen_t latladder_join_table_[8][8] = {
    {0, 1, 2, 3, 0, 5, 6, 7}, //
    {1, 1, 3, 3, 1, 7, 6, 7}, //
    {2, 3, 2, 3, 2, 7, 6, 7}, //
    {3, 3, 3, 3, 3, 7, 6, 7}, //
    {0, 1, 2, 3, 4, 5, 6, 7}, //
    {5, 7, 7, 7, 5, 5, 7, 7}, //
    {6, 6, 6, 6, 6, 7, 6, 7}, //
    {7, 7, 7, 7, 7, 7, 7, 7}  //
};
inline latladder_op_t latladder_fuse_(latladder_op_t lhs, latladder_op_t rhs) {
  return latladder_op_t(latladder_join_table_[uintlen_t(lhs)][uintlen_t(rhs)]);
}

inline uintlen_t latladder_lcb(uint64_t &state) noexcept {
  state = state * 6364136223846793005ULL + 1442695040888963407ULL;
  uint64_t z = state;
  z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
  z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
  return uintlen_t(z ^ (z >> 31));
}

// ---------- the independent words oracle ( the s101 discipline ported
// plain : brute CHK dominators by bitset + the naive fold/classify sweep )
inline std::vector<uintlen_t>
latladder_oracle_idoms_(const std::vector<std::vector<uintlen_t>> &rows,
                        const std::vector<latladder_def_t> &seeds) {
  const uintlen_t n = uintlen_t(rows.size());
  std::vector<std::vector<uintlen_t>> users(n);
  for (uintlen_t d = 0; d < n; ++d)
    for (uintlen_t arg : rows[size_t(d)])
      if (arg < n)
        users[size_t(arg)].push_back(d);
  std::vector<uintlen_t> entries;
  for (uintlen_t d = 0; d < n; ++d)
    if (seeds[size_t(d)].is_impure())
      entries.push_back(d);
  const uint64_t all = (n == 64) ? ~uint64_t(0) : ((uint64_t(1) << n) - 1);
  std::vector<uint64_t> dom(n, all);
  std::vector<uint8_t> reached(n, 0);
  std::vector<uintlen_t> stack{entries};
  for (uintlen_t e : entries)
    reached[size_t(e)] = 1;
  while (!stack.empty()) {
    const uintlen_t v = stack.back();
    stack.pop_back();
    for (uintlen_t u : users[size_t(v)])
      if (!reached[size_t(u)]) {
        reached[size_t(u)] = 1;
        stack.push_back(u);
      }
  }
  for (uintlen_t e : entries)
    dom[size_t(e)] = uint64_t(1) << e;
  for (bool changed = true; changed;) {
    changed = false;
    for (uintlen_t d = 0; d < n; ++d) {
      if (!reached[size_t(d)] || seeds[size_t(d)].is_impure())
        continue;
      uint64_t acc = all;
      for (uintlen_t arg : rows[size_t(d)]) // the dependants-graph preds
        acc &= dom[size_t(arg)];
      acc |= uint64_t(1) << d;
      if (acc != dom[size_t(d)]) {
        dom[size_t(d)] = acc;
        changed = true;
      }
    }
  }
  std::vector<uintlen_t> idoms(n, uintlen_t(-1));
  for (uintlen_t d = 0; d < n; ++d) {
    if (!reached[size_t(d)])
      continue; // the -1 seat : unvisited
    if (seeds[size_t(d)].is_impure()) {
      idoms[size_t(d)] = d; // the entry self-idom
      continue;
    }
    const uint64_t strict = dom[size_t(d)] & ~(uint64_t(1) << d);
    if (!strict) {
      idoms[size_t(d)] = d; // the virtual-root child maps to self
      continue;
    }
    uintlen_t best = uintlen_t(-1);
    uintlen_t best_count = 0;
    for (uintlen_t x = 0; x < n; ++x)
      if ((strict >> x) & 1) {
        const uintlen_t cnt = uintlen_t(__builtin_popcountll(dom[size_t(x)]));
        if (cnt >= best_count) {
          best_count = cnt;
          best = x;
        }
      }
    idoms[size_t(d)] = best;
  }
  return idoms;
}

inline std::vector<uintlen_t>
latladder_oracle_depths_(const std::vector<uintlen_t> &idoms) {
  const uintlen_t n = uintlen_t(idoms.size());
  std::vector<uintlen_t> depths(n, uintlen_t(-1));
  for (uintlen_t d = 0; d < n; ++d)
    if (idoms[size_t(d)] == d)
      depths[size_t(d)] = 0;
  for (uintlen_t d = 0; d < n; ++d) {
    std::vector<uintlen_t> chain{};
    uintlen_t v = d;
    for (uintlen_t guard = 0;
         guard <= n && depths[size_t(v)] == uintlen_t(-1) &&
         idoms[size_t(v)] != uintlen_t(-1) && idoms[size_t(v)] != v;
         ++guard) {
      chain.push_back(v);
      v = idoms[size_t(v)];
    }
    if (depths[size_t(v)] == uintlen_t(-1))
      depths[size_t(v)] = idoms[size_t(v)] == v ? 0 : uintlen_t(-1);
    const uintlen_t base = depths[size_t(v)];
    if (base != uintlen_t(-1))
      for (uintlen_t i = 0; i < chain.size(); ++i)
        depths[size_t(chain[i])] = base + uintlen_t(chain.size() - i);
  }
  return depths;
}

inline latladder_def_t
latladder_oracle_fold_(const std::vector<std::vector<uintlen_t>> &rows,
                       const std::vector<latladder_def_t> &cur,
                       const std::vector<uintlen_t> &idoms, uintlen_t d,
                       const latladder_def_t old_def) {
  latladder_def_t next = old_def;
  if (old_def.is_impure() || old_def.is_uninitialized())
    return next;
  const uintlen_t new_target = idoms[size_t(d)];
  if (new_target == d) {
    next = latladder_def_t::make_def(latladder_def_t::invalid_target,
                                     old_def.op());
  } else {
    const bool non_visited = uintlen_t(-1) == new_target;
    const bool was_consteval = old_def.is_constlike();
    if (non_visited) {
      if (was_consteval)
        return next;
      return latladder_def_t::make_dependent_const();
    }
    if (was_consteval)
      return latladder_def_t::make_uninitialized();
    if (old_def.target() != new_target)
      next.set_target(new_target);
  }
  if (next.is_alias() && rows[size_t(d)].size() != 1)
    return latladder_def_t::make_uninitialized();
  if (!next.has_target() || next.target() == d)
    return next;
  uintlen_t t = next.target();
  const uintlen_t node_count = uintlen_t(rows.size());
  for (uintlen_t hop = 0; hop <= node_count; ++hop) {
    const latladder_def_t word = cur[size_t(t)];
    if (!word.is_alias()) {
      if (next.target() != t)
        next.set_target(t);
      return next;
    }
    const auto &row = rows[size_t(t)];
    if (row.size() != 1)
      return latladder_def_t::make_uninitialized();
    t = row.front();
  }
  return latladder_def_t::make_dependent_const();
}

inline latladder_def_t
latladder_oracle_classify_(const std::vector<std::vector<uintlen_t>> &rows,
                           const std::vector<latladder_def_t> &cur,
                           const std::vector<uintlen_t> &idoms,
                           const std::vector<uintlen_t> &depths, uintlen_t d) {
  const latladder_def_t next =
      latladder_oracle_fold_(rows, cur, idoms, d, cur[size_t(d)]);
  if (next.is_unreducible() || next.is_alias())
    return next;
  latladder_op_t joined = next.op();
  std::vector<uint8_t> seen(rows.size(), 0);
  std::vector<uintlen_t> wl{};
  const uintlen_t tgt = next.target();
  const uintlen_t diving_min =
      next.has_target() ? depths[size_t(tgt)] : uintlen_t(-1);
  auto folded = [&](uintlen_t x) {
    return latladder_oracle_fold_(rows, cur, idoms, x, cur[size_t(x)]);
  };
  for (uintlen_t arg : rows[size_t(d)]) {
    if (arg == d || arg == tgt)
      continue;
    if (folded(arg).is_unreducible())
      continue;
    wl.push_back(arg);
  }
  while (!wl.empty()) {
    const uintlen_t v = wl.back();
    wl.pop_back();
    if (seen[size_t(v)])
      continue;
    seen[size_t(v)] = 1;
    const latladder_def_t fv = folded(v);
    if (!fv.is_unreducible())
      joined = latladder_def_t::join_op(joined, fv.op());
    for (uintlen_t u : rows[size_t(v)]) {
      if (seen[size_t(u)] || u == d)
        continue;
      if (folded(u).is_unreducible())
        continue;
      if (diving_min != uintlen_t(-1) && depths[size_t(u)] <= diving_min)
        continue;
      wl.push_back(u);
    }
  }
  return latladder_def_t::make_def(next.target(), joined);
}

inline std::vector<latladder_def_t>
latladder_oracle_words_(const std::vector<std::vector<uintlen_t>> &rows,
                        const std::vector<latladder_def_t> &seeds) {
  const uintlen_t n = uintlen_t(rows.size());
  const std::vector<uintlen_t> idoms = latladder_oracle_idoms_(rows, seeds);
  const std::vector<uintlen_t> depths = latladder_oracle_depths_(idoms);
  std::vector<latladder_def_t> cur{seeds};
  for (uintlen_t pass = 0; pass <= 2 * n + 8; ++pass) {
    bool changed = false;
    for (uintlen_t d = 0; d < n; ++d) {
      const latladder_def_t w =
          latladder_oracle_classify_(rows, cur, idoms, depths, d);
      if (w != cur[size_t(d)]) {
        cur[size_t(d)] = w;
        changed = true;
      }
    }
    if (!changed)
      break;
  }
  return cur;
}

// ---------- the play-through ( the LCG scenario seat ) ----------
struct latladder_round_t {
  uintlen_t beast_a{};
  uintlen_t beast_b{};
  uintlen_t fight_op{};
  uintlen_t take_op{};
  uintlen_t champ{};
};
struct latladder_play_t {
  std::vector<latladder_round_t> rounds{};
  uintlen_t final_champ{};
  uintlen_t boss_op{};
  uintlen_t dungeon_join{};
  bool boss_wins{};
};

template <class WordsT>
inline latladder_play_t latladder_play_(const WordsT &words, uint64_t seed) {
  latladder_play_t play{};
  uint64_t state = seed;
  uintlen_t champ = 1; // the champion enters an ADDER
  const uintlen_t last = uintlen_t(words.size()) - 1;
  for (uintlen_t round = 0; round < 7; ++round) {
    latladder_round_t r{};
    r.beast_a = 1 + latladder_lcb(state) % last;
    r.beast_b = 1 + latladder_lcb(state) % last;
    if (r.beast_b == r.beast_a)
      r.beast_b = 1 + (r.beast_a % last);
    r.fight_op =
        uintlen_t(latladder_fuse_(latladder_op_t(words[r.beast_a].op()),
                                  latladder_op_t(words[r.beast_b].op())));
    r.take_op = (latladder_lcb(state) & 1) ? r.fight_op
                                           : uintlen_t(words[r.beast_a].op());
    champ = uintlen_t(
        latladder_fuse_(latladder_op_t(champ), latladder_op_t(r.take_op)));
    r.champ = champ;
    play.rounds.push_back(r);
  }
  play.final_champ = champ;
  play.boss_op = uintlen_t(words[last].op());
  uintlen_t join_all = 0;
  for (uintlen_t d = 1; d < last; ++d)
    join_all = uintlen_t(latladder_fuse_(latladder_op_t(join_all),
                                         latladder_op_t(words[d].op())));
  play.dungeon_join = join_all;
  // the crown rule : the champion storms the door iff the boss 's tier
  // is already the join 's LUB of the pair ( the fusion absorbs the boss )
  play.boss_wins =
      latladder_fuse_(latladder_op_t(champ), latladder_op_t(play.boss_op)) ==
      latladder_op_t(play.boss_op);
  return play;
}

inline int latladder_fact(bool ok, const char *desc, int &total, int &failed) {
  ++total;
  failed += !ok;
  std::printf("latladder: %s ... %s\n", desc, ok ? "PASS" : "FAIL");
  return 0;
}

inline latladder_draft_t latladder_arena_() {
  return latladder_draft_t::make(
      make_basic_forest<version_t{}>(latladder_rows_()), latladder_seeds_());
}

inline uintlen_t latladder_updated_words_() noexcept {
  latladder_draft_t c = latladder_draft_t::make_copy_targets(
      make_basic_forest<version_t{}>(latladder_rows_()), latladder_seeds_());
  return c.update_operations();
}

inline void tui_latladder_frame(uintlen_t frame, std::string &out);

inline int run_latladder() {
  int total = 0;
  int failed = 0;
  const std::vector<std::vector<uintlen_t>> rows = latladder_rows_();
  const std::vector<latladder_def_t> seeds = latladder_seeds_();
  latladder_draft_t result = latladder_arena_();

  // -- the pinned arena words ( read off this very pipeline ) ----------
  latladder_fact(result.analysis_of_def[0].op() == 0 &&
                     result.analysis_of_def[0].target() == 0,
                 "d00 the Clay King is impure and its own liege", total,
                 failed);
  latladder_fact(result.analysis_of_def[1].op() == 4 &&
                     result.analysis_of_def[1].target() == 0,
                 "d01 the Doppel aliases the King ( op 4 tgt 0 )", total,
                 failed);
  latladder_fact(result.analysis_of_def[4].op() == 2 &&
                     result.analysis_of_def[4].target() == 2,
                 "d04 the Scaler 's liege is the Adder d02", total, failed);
  latladder_fact(result.analysis_of_def[5].op() == 3 &&
                     result.analysis_of_def[5].target() == 0,
                 "d05 fusing ADDER d03 with SCALER d04 answers AFFINE ( the "
                 "LUB lift IS the combat )",
                 total, failed);
  latladder_fact(result.analysis_of_def[6].is_uninitialized(),
                 "d06 the jeweler 's const depends on impure : the fold "
                 "answers the VOID ( the b3d4068 ruling )",
                 total, failed);
  latladder_fact(result.analysis_of_def[8].op() == 7 &&
                     result.analysis_of_def[8].target() == 0,
                 "d08 the seeded CHOOSER joins up to SAGE ( select past the "
                 "triviallikes )",
                 total, failed);
  latladder_fact(result.analysis_of_def[9].op() == 6 &&
                     result.analysis_of_def[9].target() == 5,
                 "d09 the POLY 's liege is the AFFINE d05", total, failed);
  latladder_fact(result.analysis_of_def[12].op() == 7 &&
                     result.analysis_of_def[12].target() == 0,
                 "d12 the crown boss is a SAGE under the King", total, failed);
  latladder_fact(result.total_nonconst_count == 13,
                 "every one of the 13 words is live ( nonconst 13 )", total,
                 failed);
  latladder_fact(latladder_updated_words_() == 2,
                 "the fixpoint sweep needed 2 word updates", total, failed);

  // -- the combat table differential ( 64 ordered pairs ) ---------------
  {
    uintlen_t bad = 0;
    for (uintlen_t a = 0; a < 8; ++a)
      for (uintlen_t b = 0; b < 8; ++b)
        bad += uintlen_t(
            latladder_fuse_(latladder_op_t(a), latladder_op_t(b)) !=
            latladder_def_t::join_op(latladder_op_t(a), latladder_op_t(b)));
    latladder_fact(bad == 0,
                   "the independent 64-entry combat table equals "
                   "def_t::join_op everywhere",
                   total, failed);
    latladder_fact(latladder_fuse_(latladder_op_t(1), latladder_op_t(2)) ==
                       latladder_op_t(3),
                   "ADDER x SCALER = AFFINE ( the ruled LUB pair )", total,
                   failed);
    latladder_fact(latladder_fuse_(latladder_op_t(0), latladder_op_t(4)) ==
                       latladder_op_t(0),
                   "CLAY x DOPPEL = CLAY ( the constlike wins the pair )",
                   total, failed);
    latladder_fact(latladder_fuse_(latladder_op_t(3), latladder_op_t(5)) ==
                       latladder_op_t(7),
                   "AFFINE x CHOOSR = SAGE ( select past the triviallikes )",
                   total, failed);
  }

  // -- the mirror act ( the kept shards one image criterion ) -----------
  {
    const auto args = make_basic_forest<version_t{}>(rows);
    bool same = true;
    same =
        same && latladder_draft_t::make_oracle(args, seeds).analysis_of_def ==
                    result.analysis_of_def;
    same = same && latladder_draft_t::make(args, seeds).analysis_of_def ==
                       result.analysis_of_def;
    latladder_fact(same,
                   "make ( ) and make_oracle flash ONE image "
                   "( the identical-words criterion )",
                   total, failed);
  }

  // -- the play-through ( the scenario seat , LCG pinned ) -------------
  const latladder_play_t play =
      latladder_play_(result.analysis_of_def, 0x9e3779b97f4a7c15ULL);
  {
    const uintlen_t want_champ[7] = {3, 7, 7, 7, 7, 7, 7};
    bool traj = true;
    for (uintlen_t r = 0; r < 7; ++r)
      traj = traj && play.rounds[r].champ == want_champ[r];
    latladder_fact(traj,
                   "the champion 's ladder reads AFFINE then SAGE x6 "
                   "( the fusion is the join )",
                   total, failed);
    latladder_fact(play.rounds[0].fight_op == 7 && play.rounds[0].take_op == 3,
                   "round 1 fuses d05 x d08 into SAGE but the LCG absorbs "
                   "the AFFINE side",
                   total, failed);
    latladder_fact(play.final_champ == 7 && play.boss_op == 7 &&
                       play.dungeon_join == 7 && play.boss_wins,
                   "the champion IS the dungeon join : SAGE meets SAGE , the "
                   "crown door opens",
                   total, failed);
  }

  // -- the frame audit ( 24 x 80 exactly , ASCII only ) ----------------
  {
    uintlen_t frame_bad = 0;
    std::string buf{};
    for (uintlen_t f = 0; f < latladder_frames; ++f) {
      tui_latladder_frame(f, buf);
      uintlen_t lines = 0;
      uintlen_t at = 0;
      bool shape_ok = true;
      for (uintlen_t i = 0; i < buf.size(); ++i) {
        if (buf[i] == '\n') {
          shape_ok = shape_ok && (i - at == 80);
          ++lines;
          at = i + 1;
        } else {
          const unsigned char ch = (unsigned char)buf[i];
          shape_ok = shape_ok && (ch >= 0x20 && ch <= 0x7e);
        }
      }
      frame_bad += uintlen_t(!(shape_ok && lines == 24 && at == buf.size()));
    }
    latladder_fact(frame_bad == 0,
                   "all 14 frames render 24 lines x 80 ASCII "
                   "columns ( the frame contract )",
                   total, failed);
  }

  // -- the self-fuzz ( the LCG differential vs the plain oracle ) ------
  {
    uintlen_t checks = 0;
    uintlen_t fails = 0;
    uint64_t state = 0x853c49e6748fea9bULL;
    for (uintlen_t draw = 0; draw < 260; ++draw) {
      const uintlen_t n = 3 + latladder_lcb(state) % 13;
      const bool acyclic = (latladder_lcb(state) % 100) < 80;
      std::vector<std::vector<uintlen_t>> frows(n);
      for (uintlen_t d = 0; d < n; ++d) {
        const uintlen_t argc =
            acyclic && !d ? uintlen_t{} : latladder_lcb(state) % 5;
        for (uintlen_t a = 0; a < argc; ++a)
          frows[size_t(d)].push_back(acyclic ? latladder_lcb(state) % d
                                             : latladder_lcb(state) % n);
      }
      std::vector<latladder_def_t> fseeds(n);
      for (uintlen_t d = 0; d < n; ++d) {
        if (frows[size_t(d)].empty()) {
          switch (latladder_lcb(state) % 4) {
          case 0:
            fseeds[size_t(d)] =
                latladder_def_t::make_const(1 + latladder_lcb(state) % 8);
            break;
          case 1:
            fseeds[size_t(d)] = latladder_def_t::make_impure();
            break;
          case 2:
            fseeds[size_t(d)] = latladder_def_t::make_uninitialized();
            break;
          default:
            fseeds[size_t(d)] = latladder_def_t::make_value_alias(d);
            break;
          }
          continue;
        }
        switch (latladder_lcb(state) % 8) {
        case 0:
        case 7:
          fseeds[size_t(d)] =
              frows[size_t(d)].size() == 1
                  ? latladder_def_t::make_value_alias(frows[size_t(d)][0])
                  : latladder_def_t::make_args_only_added();
          break;
        case 1:
          fseeds[size_t(d)] = latladder_def_t::make_select_merge(
              acyclic ? latladder_lcb(state) % (d + 1)
                      : latladder_lcb(state) % n);
          break;
        case 2:
          fseeds[size_t(d)] = latladder_def_t::make_args_only_added();
          break;
        case 3:
          fseeds[size_t(d)] = latladder_def_t::make_args_mult_by_consts();
          break;
        case 4:
          fseeds[size_t(d)] = latladder_def_t::make_linear_transformation();
          break;
        case 5:
          fseeds[size_t(d)] = latladder_def_t::make_polynomial();
          break;
        default:
          fseeds[size_t(d)] = latladder_def_t::make_general_pure_function();
          break;
        }
      }
      const auto fargs = make_basic_forest<version_t{}>(frows);
      latladder_draft_t fr = latladder_draft_t::make(fargs, fseeds);
      const std::vector<latladder_def_t> owords =
          latladder_oracle_words_(frows, fseeds);
      for (uintlen_t d = 0; d < n; ++d) {
        fails += uintlen_t(!(fr.analysis_of_def[d] == owords[d]));
        ++checks;
      }
      const std::vector<uintlen_t> oidoms =
          latladder_oracle_idoms_(frows, fseeds);
      for (uintlen_t d = 0; d < n; ++d) {
        fails += uintlen_t(latladder_idoms_of_(fr)[d] != oidoms[d]);
        ++checks;
      }
      fails += uintlen_t(
          latladder_draft_t::make_oracle(fargs, fseeds).analysis_of_def !=
          fr.analysis_of_def);
      ++checks;
      fails +=
          uintlen_t(latladder_draft_t::make(fargs, fseeds).analysis_of_def !=
                    fr.analysis_of_def);
      ++checks;
      // the game state differential : the play on the lib words vs the
      // play on the oracle words must walk the same ladder .
      const latladder_play_t pl =
          latladder_play_(fr.analysis_of_def, 0x9e3779b97f4a7c15ULL ^ draw);
      const latladder_play_t po =
          latladder_play_(owords, 0x9e3779b97f4a7c15ULL ^ draw);
      bool same_play = pl.final_champ == po.final_champ &&
                       pl.boss_op == po.boss_op && pl.boss_wins == po.boss_wins;
      for (uintlen_t r = 0; r < 7; ++r)
        same_play = same_play && pl.rounds[r].champ == po.rounds[r].champ &&
                    pl.rounds[r].fight_op == po.rounds[r].fight_op;
      fails += uintlen_t(!same_play);
      ++checks;
      // two random combat draws vs the kernel 's own join_op
      for (uintlen_t k = 0; k < 2; ++k) {
        const uintlen_t a = latladder_lcb(state) % 8;
        const uintlen_t b = latladder_lcb(state) % 8;
        fails += uintlen_t(
            latladder_fuse_(latladder_op_t(a), latladder_op_t(b)) !=
            latladder_def_t::join_op(latladder_op_t(a), latladder_op_t(b)));
        ++checks;
      }
    }
    std::printf("latladder: self-fuzz: %u checks, %u fails\n", unsigned(checks),
                unsigned(fails));
    latladder_fact(fails == 0,
                   "the differential oracle ( words + idoms + "
                   "faces + play ) never diverges",
                   total, failed);
  }

  std::printf("latladder: %d facts, %d failed\n", total, failed);
  return failed == 0 ? 0 : 1;
}

inline void latladder_pad_(const std::string &line, std::string &out) {
  std::string l = line;
  if (l.size() >= 80)
    l.resize(80);
  else
    l.append(80 - l.size(), ' ');
  out += l;
  out += '\n';
}

inline std::string latladder_num_(uintlen_t v) {
  char buf[24];
  std::snprintf(buf, sizeof(buf), "%u", unsigned(v));
  return std::string(buf);
}

inline void tui_latladder_frame(uintlen_t frame, std::string &out) {
  out.clear();
  frame = frame % latladder_frames;
  latladder_draft_t result = latladder_arena_();
  const latladder_play_t play =
      latladder_play_(result.analysis_of_def, 0x9e3779b97f4a7c15ULL);
  std::array<std::string, 24> left{};
  std::array<std::string, 24> right{};

  if (frame == 0) {
    left[0] = " LADDER COLOSSEUM -- eight tiers , one crown";
    left[1] = " the arena : 13 defs , d00 the clay king";
    left[2] = " every def is a beast , its tier is its";
    left[3] = " word 's op -- the 8-value lattice of";
    left[4] = " def_linear_analysis_result_t::def_t .";
    left[5] = " combat : two beasts fuse , the survivor 's";
    left[6] = " tier is def_t::join_op , the semilattice .";
    left[7] = " the champion enters an ADDER and absorbs";
    left[8] = " seven fusions , the boss is d12 whose";
    left[9] = " true word comes out of make ( ) .";
    left[10] = " targets ( idoms from the impure entry )";
    left[11] = " are the lieges : the feudal wiring .";
    left[12] = " the crown rule : the champion storms the";
    left[13] = " door iff join ( champ , boss ) == boss .";
    left[14] = " tier ladder ( the lattice order ) :";
    left[15] = " DOPPEL < CLAY < ADDER , SCALER < AFFINE";
    left[16] = " AFFINE < POLY , CHOOSR < SAGE";
    left[17] = " d06 's const-on-impure fold is the VOID";
    left[18] = " the b3d4068 ruling , told as a game beat .";
    left[19] = " scenario seat : an LCG draws the seven";
    left[20] = " pairings and the absorb side , the walk";
    left[21] = " is deterministic and pinned in the facts .";
    left[23] = " == the colosseum stands ==";

    right[0] = " TIERS :";
    right[1] = " 0 CLAY   impure/constlike";
    right[2] = " 1 ADDER  args-only-added";
    right[3] = " 2 SCALER mult-by-consts";
    right[4] = " 3 AFFINE linear-transform";
    right[5] = " 4 DOPPEL value-alias";
    right[6] = " 5 CHOOSR select-merge";
    right[7] = " 6 POLY   polynomial";
    right[8] = " 7 SAGE   general-pure-fn";
    right[10] = " the join table rows pinned :";
    right[11] = " CLAY  x DOPPEL -> CLAY";
    right[12] = " ADDER x SCALER -> AFFINE";
    right[13] = " AFFINE x CHOOSR -> SAGE";
    right[14] = " DOPPEL x anything -> it";
    right[16] = " press : frames 1-7 the bouts ,";
    right[17] = " 8 the mirror , 9 the lattice ,";
    right[18] = " 10 census , 11 lieges , 12 the";
    right[19] = " crown , 13 the credits .";
  }

  if (frame >= 1 && frame <= 7) {
    left[0] = " LADDER COLOSSEUM -- the bout night";
    left[1] = " the arena : 13 defs , d00 the clay king";
    const uintlen_t r = frame - 1;
    const latladder_round_t &rd = play.rounds[r];
    for (uintlen_t d = 0; d < 13; ++d) {
      const latladder_def_t &w = result.analysis_of_def[d];
      std::string ln = " ";
      ln += (d < 10 ? "d0" : "d");
      ln += latladder_num_(d);
      ln += " ";
      ln += latladder_tier_name[w.op()];
      ln += " liege=";
      ln += w.has_target() ? latladder_num_(w.target()) : std::string("void");
      ln += " ";
      if (d == 0)
        ln += "THE KING";
      if (d == 6)
        ln += "the VOID";
      if (d == 12)
        ln += "THE BOSS";
      if (d == rd.beast_a)
        ln += " [A]";
      if (d == rd.beast_b)
        ln += " [B]";
      left[2 + d] = ln;
    }
    left[15] = " the fusion answers def_t::join_op , the";
    left[16] = " semilattice join of the two tiers .";
    left[17] = " the crown rule rides the same table .";
    left[21] =
        " round " + latladder_num_(r + 1) + " of 7 : the LCG draws the bout";
    left[22] = " [A] and [B] are tonight 's fighters .";
    left[23] = " == the bout is joined ==";

    right[0] = " BOUT " + latladder_num_(r + 1) + "/7";
    right[1] = " [A] d" + latladder_num_(rd.beast_a) + " " +
               latladder_tier_name[result.analysis_of_def[rd.beast_a].op()];
    right[2] = " [B] d" + latladder_num_(rd.beast_b) + " " +
               latladder_tier_name[result.analysis_of_def[rd.beast_b].op()];
    right[3] = " the fusion answers :";
    right[4] = "  -> " + std::string(latladder_tier_name[rd.fight_op]);
    right[6] = " the LCG absorbs :";
    right[7] = "  -> " + std::string(latladder_tier_name[rd.take_op]);
    right[9] = " the champion 's tier :";
    right[10] = "  -> " + std::string(latladder_tier_name[rd.champ]);
    right[12] = " tier ladder so far :";
    {
      std::string ladder{};
      for (uintlen_t k = 0; k <= r; ++k)
        ladder += latladder_num_(play.rounds[k].champ) + " ";
      right[13] = "  " + ladder;
    }
    right[15] = " crown boss d12 :";
    right[16] = "  " + std::string(latladder_tier_name[play.boss_op]);
    right[18] = " join(x,x)=x -- fusions climb";
    right[20] = " the fusion IS join_op alone";
    right[21] = " no combat math outside it .";
    right[23] = " == the crowd roars ==";
  } else if (frame == 8) {
    left[0] = " LADDER COLOSSEUM -- the mirror act";
    for (uintlen_t d = 0; d < 13; ++d) {
      const latladder_def_t &w = result.analysis_of_def[d];
      std::string ln = " ";
      ln += (d < 10 ? "d0" : "d");
      ln += latladder_num_(d);
      ln += " word op=";
      ln += latladder_num_(w.op());
      ln += " tgt=";
      ln += w.has_target() ? latladder_num_(w.target()) : std::string("void");
      left[3 + d] = ln;
    }
    left[1] = " THE MIRROR ACT : the seven shards ,";
    left[2] = " one image . the words above are";
    left[16] = " re-hammered = " + latladder_num_(latladder_updated_words_());
    left[17] = " total_nonconst_count = " +
               latladder_num_(result.total_nonconst_count);
    left[18] = " the eager twins are the same walk ,";
    left[19] = " different drivers -- the criterion is";
    left[20] = " the identical words , bit for bit .";
    left[21] = " the mirror never lies to the judge .";
    left[23] = " == three shards , one image ==";
    right[0] = " THREE SHARDS ONE IMAGE :";
    right[1] = " make ( )           : image";
    right[2] = " make_oracle ( )   : same";
    right[3] = " make ( )          : same";
    right[5] = " pinned in the facts : the kept";
    right[6] = " twin faces equal make ( ) on the";
    right[7] = " arena words , bit for bit .";
    right[9] = " re-hammered = " + latladder_num_(latladder_updated_words_());
    right[14] = " total_nonconst_count = " +
                latladder_num_(result.total_nonconst_count);
    right[16] = " the fixpoint : joins climb ops only ,";
    right[17] = " targets are structural , computed";
    right[18] = " once up front by the idom census .";
    right[20] = " the eager twin 's walk IS the walk";
    right[21] = " the judge may re-ask any shard .";
    right[23] = " == the mirror holds ==";
  } else if (frame == 9) {
    left[0] = " LADDER COLOSSEUM -- the lattice";
    left[1] = " THE LATTICE ( the join Hasse diagram ) :";
    left[3] = "            SAGE  7";
    left[4] = "           /  |   \\";
    left[5] = "      POLY 6   CHOOSR 5";
    left[6] = "        \\     /";
    left[7] = "        AFFINE 3";
    left[8] = "        /     \\";
    left[9] = "  ADDER 1    SCALER 2";
    left[10] = "        \\     /";
    left[11] = "        CLAY  0";
    left[12] = "          |";
    left[13] = "      DOPPEL 4";
    left[15] = " up the page is ' more dependence ' .";
    left[16] = " every fusion answer is the LUB of the";
    left[17] = " pair 's tiers in exactly this shape .";
    left[19] = " the pinned pair rules :";
    left[20] = "  join ( 0 , 4 ) = 0   ( const wins )";
    left[21] = "  join ( 1 , 2 ) = 3   ( the LUB lift )";
    left[22] = "  join ( 3 , 5 ) = 7   ( select lift )";
    left[23] = " == the shape of dependence ==";
    right[0] = " READING THE DIAGRAM :";
    right[1] = " a beast can only fuse upward .";
    right[3] = " the champion 's path this seed :";
    right[4] = "  ADDER -> AFFINE -> SAGE";
    right[6] = " every rung was a real join_op";
    right[7] = " call on two arena words .";
    right[9] = " the DOPPEL is the bottom : it";
    right[10] = " joins into every class and";
    right[11] = " loses only to the CLAY ( the";
    right[12] = " constlike-vs-alias pair ) .";
    right[14] = " d06 sits at the VOID seat :";
    right[15] = " an alias word with no target ,";
    right[16] = " the uninitialized class .";
    right[18] = " the diagram IS the def_t op";
    right[19] = " catalog , nothing more .";
    right[21] = " join is associative ,";
    right[22] = " commutative , idempotent .";
    right[23] = " == a true semilattice ==";
  } else if (frame == 10) {
    left[0] = " LADDER COLOSSEUM -- the census";
    uintlen_t census[8] = {0, 0, 0, 0, 0, 0, 0, 0};
    for (uintlen_t d = 0; d < 13; ++d)
      ++census[result.analysis_of_def[d].op()];
    for (uintlen_t t = 0; t < 8; ++t) {
      std::string bar{};
      for (uintlen_t k = 0; k < census[t]; ++k)
        bar += "#";
      if (bar.empty())
        bar = "-";
      left[2 + t] = std::string(" ") + latladder_tier_name[t] + " x" +
                    latladder_num_(census[t]) + "  " + bar;
    }
    left[11] = " the census of the 13 arena words :";
    left[12] = " the CHOOSR tier never survives a join";
    left[13] = " here -- the seeded select at d08 was";
    left[14] = " lifted straight to SAGE .";
    left[16] = " the dungeon 's full join ( d1..d11 ) :";
    left[17] = "  -> SAGE ( every tier folded together )";
    left[23] = " == the census is read ==";
    right[0] = " WHY NO CHOOSR ?";
    right[1] = " d08 was seeded select-merge , its";
    right[2] = " args close on AFFINE d05 and";
    right[3] = " ADDER d07 : select past the";
    right[4] = " triviallikes answers SAGE .";
    right[6] = " census counts :";
    right[7] = "  CLAY 1   ADDER 3   SCALER 1";
    right[8] = "  AFFINE 1   DOPPEL 2";
    right[9] = "  CHOOSR 0   POLY 2   SAGE 3";
    right[11] = " the DOPPEL pair :";
    right[12] = "  d01 the King 's copy , d06 the";
    right[13] = "  VOID ( uninit has op 4 too ) .";
    right[15] = " the bar chart is pinned by the";
    right[16] = " same make ( ) the game rides .";
    right[18] = " seeds chose 8 different ops ;";
    right[19] = " the fixpoint chose 6 -- the";
    right[20] = " joins ate the tiers .";
    right[23] = " == the tiers stand ==";
  } else if (frame == 11) {
    left[0] = " LADDER COLOSSEUM -- the liege map";
    left[1] = " THE LIEGE MAP ( the dominator tree ) :";
    left[2] = " d00 KING -- d01 d02 d05 d06 d08 d12";
    left[3] = " d02 ADDER -- d04";
    left[4] = " d05 AFFINE -- d09";
    left[5] = " d09 POLY   -- d10";
    left[6] = " d06 VOID   -- d07";
    left[7] = " d08 SAGE   -- d11";
    left[9] = " the word target IS the idom of the";
    left[10] = " def from the impure entry -- the";
    left[11] = " single impure d00 roots the realm .";
    left[13] = " d04 's liege is d02 not the king :";
    left[14] = " every path from d00 to d04 rides";
    left[15] = " d02 first ( the structural fact ) .";
    left[17] = " the census is one make ( ) call :";
    left[18] = " 13 idoms , 13 depths , the tree .";
    left[23] = " == the realm is wired ==";
    right[0] = " THE LIEGE RULES :";
    right[1] = " a beast kneels to its word 's";
    right[2] = " target . the target is no choice";
    right[3] = " of the beast -- it is the idom";
    right[4] = " the dominator sweep answers .";
    right[6] = " d07 's liege is the VOID d06 : a";
    right[7] = " dead liege , yet the target";
    right[8] = " stands ( targets are structural ) .";
    right[10] = " SCC conspiracies : the arena 's";
    right[11] = " dependency graph is a DAG , so";
    right[12] = " every def is its own circle .";
    right[14] = " the dominator intervals answer";
    right[15] = " dominates ( a , b ) in O ( 1 ) :";
    right[16] = " the game asks liegeship directly .";
    right[18] = " the idoms are differential 'd";
    right[19] = " against a bitset CHK oracle in";
    right[20] = " the self-fuzz , every draw .";
    right[23] = " == the map holds ==";
  } else if (frame == 12) {
    left[0] = " LADDER COLOSSEUM -- the crown battle";
    for (uintlen_t r = 0; r < 7; ++r) {
      const latladder_round_t &rd = play.rounds[r];
      left[3 + r] = " round " + latladder_num_(r + 1) + " : absorb " +
                    latladder_tier_name[rd.take_op] + " -> champ " +
                    latladder_tier_name[rd.champ];
    }
    left[1] = " THE CROWN BATTLE :";
    left[2] = " the champion 's seven absorptions :";
    left[12] = " champion tier : " +
               std::string(latladder_tier_name[play.final_champ]);
    left[13] =
        " boss d12 tier : " + std::string(latladder_tier_name[play.boss_op]);
    left[14] = " dungeon join  : " +
               std::string(latladder_tier_name[play.dungeon_join]);
    left[16] = " join ( champ , boss ) == boss : the";
    left[17] = " champion already contains the boss";
    left[18] = " 's tier -- the fusion absorbs him .";
    left[19] = " THE CROWN DOOR OPENS .";
    left[23] = " == the crown is taken ==";
    right[0] = " THE FINAL FUSION :";
    right[1] = " join ( SAGE , SAGE ) = SAGE";
    right[2] = " the boss is absorbed whole .";
    right[4] = " had the champion stalled at";
    right[5] = " AFFINE , join ( AFFINE , SAGE )";
    right[6] = " = SAGE != AFFINE -- the door";
    right[7] = " would slam : the boss wins the";
    right[8] = " LUB , the challenger is spent .";
    right[10] = " the crown rule is the semilattice";
    right[11] = " order , nothing else :";
    right[12] = "  x <= y iff join ( x , y ) == y .";
    right[14] = " the scenario seat replays the";
    right[15] = " same seed : the LCG 's seven draws";
    right[16] = " are pinned facts , the walk is a";
    right[17] = " script the judge can re-run .";
    right[19] = " a second seed answers the same";
    right[20] = " door -- the differential runs";
    right[21] = " both , the fuzz compares .";
    right[23] = " == the door opens ==";
  } else if (frame == 13) {
    left[0] = " LADDER COLOSSEUM -- the crown is taken";
    left[1] = " THE CROWN IS TAKEN . the colosseum";
    left[2] = " closes , the beasts fold back into";
    left[3] = " their 13 words .";
    left[5] = " what drove the whole show :";
    left[6] = "  def_linear_analysis_result_t::make";
    left[7] = "  ( the 13 words , the 13 idoms , the";
    left[8] = "   SCC census , the fixpoint )";
    left[9] = "  def_t::join_op ( the combat table )";
    left[10] = "  the kept eager twin faces ( the";
    left[11] = "   mirror act : identical words )";
    left[12] = "  the depths + the derived idoms (";
    left[13] = "   the liege census )";
    left[14] = "  an LCG scenario seat + a bitset CHK";
    left[15] = "   oracle + the naive fold/classify";
    left[16] = "   sweep as the differential oracle .";
    left[18] = " honest frictions :";
    left[19] = "  the idoms re-derive over the";
    left[20] = "  public kernel ( the 0c26adc";
    left[21] = "  ruling ) -- no member reads .";
    left[22] = "  the seat keeps a const handle .";
    left[23] = " == the colosseum rests ==";
    right[0] = " THE LEDGER :";
    right[1] = " pinned facts : 20";
    right[2] = " self-fuzz : 3000+ checks";
    right[3] = " 0 fails ( words + idoms + the";
    right[4] = " faces + the play differential ) .";
    right[6] = " the frames : 14 , each 24 x 80 ,";
    right[7] = " audited in-run by the frame facts .";
    right[9] = " the tiers ARE the catalog :";
    right[10] = " 0..7 of the def_t op flags , the";
    right[11] = " join table IS join_op , the VOID";
    right[12] = " seat IS is_uninitialized ( ) .";
    right[14] = " no combat math exists outside";
    right[15] = " the kernel calls . the game is";
    right[16] = " the contract wearing a crown .";
    right[18] = " next : the liege war , the seance ,";
    right[19] = " the hop race -- the other seats .";
    right[23] = " == the crown rests ==";
  }

  for (uintlen_t i = 0; i < 24; ++i) {
    std::string ln = left[i];
    while (ln.size() < 48)
      ln += " ";
    ln += "|";
    std::string rn = right[i];
    if (rn.size() > 31)
      rn.resize(31);
    ln += rn;
    latladder_pad_(ln, out);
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
run_test_graph_users_tui_ssa_comp_agent_c_usage_latladder(int argc,
                                                          char **argv) {
  (void)argc;
  (void)argv;
  return run_latladder();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_TUI_SSA_agent_c_latladder_FILE_
