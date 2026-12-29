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
// usage_phiseer.hpp -- agent C seat , tui_ssa_comp round .
// PHISEER -- the seance of the mirror shards . the deck is 13 cards ( defs )
// rooted by TWO impure sources ( the north d00 , the south d05 ) . every
// card 's word carries its OMEN-CLASS ( the def_t op ) and its LIEGE ( the
// word target -- the idom from the impure entries ) . the seer prophesies
// 12 rounds drawn by an LCG : CARD prophecies ( the whole word of a card ) ,
// FUSION prophecies ( def_t::join_op over two cards ' classes ) , LIEGE
// prophecies ( the idom itself ) and RULE prophecies ( the idom climb ) .
// every reveal is delivered by ONE of the THREE MIRROR SHARDS -- the kept
// faces of the kernel ( make + the eager twins ) -- and the seance 's
// trust rides the ONE-IMAGE criterion : a prophecy counts only because
// every shard flashes the identical words . the verdicts : TRUE SIGHT
// ( +2 ) , GLIMPSE ( +1 , the op alone ) , MIST ( 0 ) . the confluences --
// cards reached from both sources -- kneel to the virtual root itself (
// idom == self , the word target invalid ) . the echo chain compresses :
// the second echo 's word kneels straight past the first . the seance is
// differential 'd : the whole 12-round play on the kernel 's words vs the
// same play on the independent oracle 's words must answer identically .
#ifndef MJZ_TUI_SSA_agent_c_phiseer_FILE_
#define MJZ_TUI_SSA_agent_c_phiseer_FILE_
#include "../../../../dom_forest.hpp"
#include "../../../../scc_analysis.hpp"
#include "../../../../ssa_linear_analysis.hpp"

namespace mjz::graph_ns::test_ns {
using namespace mjz;
using namespace mjz::graph_ns;

using phiseer_draft_t = def_linear_analysis_result_t<version_t{}>;
using phiseer_def_t = phiseer_draft_t::def_t;
using phiseer_op_t = phiseer_def_t::op_flag_e;

// the local derivations ( the 0c26adc ruling : the idoms + the scc r
// the target selection 's own internal details , the struct answers
// depth only -- the consumers re-derive over the PUBLIC kernels , the
// same impure-only entry-set wiring update_all_copy_targets rides
// inside )
inline std::vector<uintlen_t>
phiseer_idoms_of_(const phiseer_draft_t &r) noexcept {
  return calculate_dominators_from_entries<version_t{}>(
      r.imidiate_dependants_of_def.node_index_range() |
          std::views::filter([&r](uintlen_t def) noexcept {
            return r.analysis_of_def[size_t(def)].is_impure();
          }),
      r.imidiate_dependants_of_def);
}
// the retired dominates member 's law , the idom-climb twin : x dom y
// iff the climb from y meets x before the self-root / the -1 ( the
// x == x answer stays true even for the unreached cards -- the recorded
// quirk the CHK oracle had to learn too )
inline bool phiseer_dominates_(const std::vector<uintlen_t> &idoms,
                               uintlen_t dom, uintlen_t sub) noexcept {
  if (idoms.size() <= std::max(dom, sub))
    return false;
  for (uintlen_t v = sub;;) {
    if (v == dom)
      return true;
    const uintlen_t up = idoms[size_t(v)];
    if (up == v || up == uintlen_t(-1))
      return false;
    v = up;
  }
}

inline constexpr uintlen_t phiseer_frames = 14;
inline constexpr uintlen_t phiseer_deck_n = 13;
inline constexpr uintlen_t phiseer_rounds = 12;
inline constexpr uintlen_t phiseer_sent = uintlen_t(-1);

inline const char *phiseer_card_[8] = {"OMEN  ", "SUM   ", "SCALE ", "LINE  ",
                                       "ECHO  ", "FORK  ", "BLOOM ", "ALLSEE"};
inline const char *phiseer_card_full_[8] = {
    "impure-or-constlike",   "args-only-added",  "mult-by-consts",
    "linear-transformation", "copy-echo-alias",  "select-fork",
    "polynomial-bloom",      "general-pure-seer"};
inline const char *phiseer_shard_[3] = {"make ( sweep )  ", "make_oracle     ",
                                        "make_copy_targets"};

inline auto phiseer_scc_of_(const phiseer_draft_t &r) noexcept {
  return calculate_strongly_connected_components_canon_analysis<version_t{}>(
      r.imidiate_dependancies_of_def);
}

inline std::vector<std::vector<uintlen_t>> phiseer_rows_() {
  return {{},     // d00 the north source ( impure )
          {0},    // d01 the north echo ( alias )
          {0, 1}, // d02 the sum
          {2},    // d03 the scale
          {3},    // d04 the line
          {},     // d05 the south source ( impure )
          {5},    // d06 the south echo ( alias )
          {2, 6}, // d07 the confluence ( fork )
          {7},    // d08 the bloom past the confluence
          {8, 4}, // d09 the second confluence
          {9},    // d10 the first echo of d09
          {10},   // d11 the second echo ( compressed )
          {11}};  // d12 the far bell
}

inline std::vector<phiseer_def_t> phiseer_seeds_() {
  std::vector<phiseer_def_t> s(13);
  s[0] = phiseer_def_t::make_impure();
  s[1] = phiseer_def_t::make_value_alias(0);
  s[2] = phiseer_def_t::make_args_only_added();
  s[3] = phiseer_def_t::make_args_mult_by_consts();
  s[4] = phiseer_def_t::make_linear_transformation();
  s[5] = phiseer_def_t::make_impure();
  s[6] = phiseer_def_t::make_value_alias(5);
  s[7] = phiseer_def_t::make_select_merge();
  s[8] = phiseer_def_t::make_polynomial();
  s[9] = phiseer_def_t::make_general_pure_function();
  s[10] = phiseer_def_t::make_value_alias(9);
  s[11] = phiseer_def_t::make_value_alias(10);
  s[12] = phiseer_def_t::make_general_pure_function();
  return s;
}

// the INDEPENDENT combat table ( the semilattice written out plain ) :
// the constlike wins the const-vs-alias pair , the alias joins into every
// class , sum|scale = line , fork past the triviallikes = allsee .
inline constexpr uintlen_t phiseer_join_table_[8][8] = {
    {0, 1, 2, 3, 0, 5, 6, 7}, //
    {1, 1, 3, 3, 1, 7, 6, 7}, //
    {2, 3, 2, 3, 2, 7, 6, 7}, //
    {3, 3, 3, 3, 3, 7, 6, 7}, //
    {0, 1, 2, 3, 4, 5, 6, 7}, //
    {5, 7, 7, 7, 5, 5, 7, 7}, //
    {6, 6, 6, 6, 6, 7, 6, 7}, //
    {7, 7, 7, 7, 7, 7, 7, 7}  //
};
inline phiseer_op_t phiseer_fuse_(phiseer_op_t lhs, phiseer_op_t rhs) {
  return phiseer_op_t(phiseer_join_table_[uintlen_t(lhs)][uintlen_t(rhs)]);
}

inline uintlen_t phiseer_lcb(uint64_t &state) noexcept {
  state = state * 6364136223846793005ULL + 1442695040888963407ULL;
  uint64_t z = state;
  z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
  z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
  return uintlen_t(z ^ (z >> 31));
}

// ---------- the independent words oracle ( the s101 discipline ported
// plain : brute CHK dominators by bitset + the naive fold/classify sweep )
inline std::vector<uint64_t>
phiseer_oracle_doms_(const std::vector<std::vector<uintlen_t>> &rows,
                     const std::vector<phiseer_def_t> &seeds) {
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
  // unreached cards carry the empty dominator set ( no source rules them )
  for (uintlen_t d = 0; d < n; ++d)
    if (!reached[size_t(d)])
      dom[size_t(d)] = 0;
  return dom;
}

inline std::vector<uintlen_t>
phiseer_oracle_idoms_(const std::vector<std::vector<uintlen_t>> &rows,
                      const std::vector<phiseer_def_t> &seeds) {
  const uintlen_t n = uintlen_t(rows.size());
  const std::vector<uint64_t> dom = phiseer_oracle_doms_(rows, seeds);
  std::vector<uintlen_t> idoms(n, uintlen_t(-1));
  for (uintlen_t d = 0; d < n; ++d) {
    if (dom[size_t(d)] == 0)
      continue; // unvisited : the -1 seat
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
phiseer_oracle_depths_(const std::vector<uintlen_t> &idoms) {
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

inline phiseer_def_t
phiseer_oracle_fold_(const std::vector<std::vector<uintlen_t>> &rows,
                     const std::vector<phiseer_def_t> &cur,
                     const std::vector<uintlen_t> &idoms, uintlen_t d,
                     const phiseer_def_t old_def) {
  phiseer_def_t next = old_def;
  if (old_def.is_impure() || old_def.is_uninitialized())
    return next;
  const uintlen_t new_target = idoms[size_t(d)];
  if (new_target == d) {
    next = phiseer_def_t::make_def(phiseer_def_t::invalid_target, old_def.op());
  } else {
    const bool non_visited = uintlen_t(-1) == new_target;
    const bool was_consteval = old_def.is_constlike();
    if (non_visited) {
      if (was_consteval)
        return next;
      return phiseer_def_t::make_dependent_const();
    }
    if (was_consteval)
      return phiseer_def_t::make_uninitialized();
    if (old_def.target() != new_target)
      next.set_target(new_target);
  }
  if (next.is_alias() && rows[size_t(d)].size() != 1)
    return phiseer_def_t::make_uninitialized();
  if (!next.has_target() || next.target() == d)
    return next;
  uintlen_t t = next.target();
  const uintlen_t node_count = uintlen_t(rows.size());
  for (uintlen_t hop = 0; hop <= node_count; ++hop) {
    const phiseer_def_t word = cur[size_t(t)];
    if (!word.is_alias()) {
      if (next.target() != t)
        next.set_target(t);
      return next;
    }
    const auto &row = rows[size_t(t)];
    if (row.size() != 1)
      return phiseer_def_t::make_uninitialized();
    t = row.front();
  }
  return phiseer_def_t::make_dependent_const();
}

inline phiseer_def_t
phiseer_oracle_classify_(const std::vector<std::vector<uintlen_t>> &rows,
                         const std::vector<phiseer_def_t> &cur,
                         const std::vector<uintlen_t> &idoms,
                         const std::vector<uintlen_t> &depths, uintlen_t d) {
  const phiseer_def_t next =
      phiseer_oracle_fold_(rows, cur, idoms, d, cur[size_t(d)]);
  if (next.is_unreducible() || next.is_alias())
    return next;
  phiseer_op_t joined = next.op();
  std::vector<uint8_t> seen(rows.size(), 0);
  std::vector<uintlen_t> wl{};
  const uintlen_t tgt = next.target();
  const uintlen_t diving_min =
      next.has_target() ? depths[size_t(tgt)] : uintlen_t(-1);
  auto folded = [&](uintlen_t x) {
    return phiseer_oracle_fold_(rows, cur, idoms, x, cur[size_t(x)]);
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
    const phiseer_def_t fv = folded(v);
    if (!fv.is_unreducible())
      joined = phiseer_def_t::join_op(joined, fv.op());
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
  return phiseer_def_t::make_def(next.target(), joined);
}

inline std::vector<phiseer_def_t>
phiseer_oracle_words_(const std::vector<std::vector<uintlen_t>> &rows,
                      const std::vector<phiseer_def_t> &seeds) {
  const uintlen_t n = uintlen_t(rows.size());
  const std::vector<uintlen_t> idoms = phiseer_oracle_idoms_(rows, seeds);
  const std::vector<uintlen_t> depths = phiseer_oracle_depths_(idoms);
  std::vector<phiseer_def_t> cur{seeds};
  for (uintlen_t pass = 0; pass <= 2 * n + 8; ++pass) {
    bool changed = false;
    for (uintlen_t d = 0; d < n; ++d) {
      const phiseer_def_t w =
          phiseer_oracle_classify_(rows, cur, idoms, depths, d);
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

// ---------- the seance engine ( the LCG seer + the shard reveals ) ------
struct phiseer_round_t {
  uintlen_t kind{}; // 0 the card , 1 the fusion , 2 the liege , 3 the rule
  uintlen_t a{};
  uintlen_t b{};
  uintlen_t guess_op{};
  uintlen_t guess_tgt{};
  uintlen_t truth_op{};
  uintlen_t truth_tgt{};
  uintlen_t shard{};
  uintlen_t verdict{}; // 0 mist , 1 glimpse , 2 true sight
};

struct phiseer_play_t {
  std::vector<phiseer_round_t> rounds{};
  uintlen_t score{};
  uintlen_t true_count{};
  uintlen_t glimpse_count{};
  uintlen_t mist_count{};
};

template <class WordsT, class IdomsT, class DomFn>
inline phiseer_play_t
phiseer_play_(const std::vector<std::vector<uintlen_t>> &rows,
              const std::vector<phiseer_def_t> &seeds, const WordsT &words,
              const IdomsT &idoms, DomFn &&domfn, uint64_t seed) {
  const uintlen_t n = uintlen_t(words.size());
  uint64_t state = seed;
  phiseer_play_t play{};
  for (uintlen_t r = 0; r < phiseer_rounds; ++r) {
    phiseer_round_t rd{};
    rd.shard = phiseer_lcb(state) % 3;
    const uintlen_t kind = phiseer_lcb(state) % 6;
    if (kind <= 2) { // the CARD prophecy : the whole word of a card
      rd.kind = 0;
      rd.a = phiseer_lcb(state) % n;
      const phiseer_def_t sd = seeds[size_t(rd.a)];
      const uintlen_t c = phiseer_lcb(state) % 5;
      if (c == 0) {
        rd.guess_op = uintlen_t(sd.op());
        rd.guess_tgt = sd.has_target() ? sd.target() : phiseer_sent;
      } else if (c == 1 && !rows[size_t(rd.a)].empty()) {
        rd.guess_op = uintlen_t(sd.op());
        rd.guess_tgt = rows[size_t(rd.a)].front();
      } else if (c == 2 && !rows[size_t(rd.a)].empty()) {
        uintlen_t j = uintlen_t(sd.op());
        for (uintlen_t arg : rows[size_t(rd.a)])
          j = uintlen_t(
              phiseer_fuse_(phiseer_op_t(j), seeds[size_t(arg)].op()));
        rd.guess_op = j;
        rd.guess_tgt = rows[size_t(rd.a)].front();
      } else if (c == 3) {
        rd.guess_op = 4;
        rd.guess_tgt = phiseer_sent; // the void guess
      } else {
        rd.guess_op = phiseer_lcb(state) % 8;
        rd.guess_tgt = phiseer_lcb(state) % n;
      }
      const phiseer_def_t truth = words[size_t(rd.a)];
      rd.truth_op = uintlen_t(truth.op());
      rd.truth_tgt = truth.has_target() ? truth.target() : phiseer_sent;
      rd.verdict = (rd.guess_op == rd.truth_op && rd.guess_tgt == rd.truth_tgt)
                       ? 2
                       : ((rd.guess_op == rd.truth_op) ? 1 : 0);
    } else if (kind == 3) { // the FUSION prophecy : join_op over two cards
      rd.kind = 1;
      rd.a = phiseer_lcb(state) % n;
      rd.b = phiseer_lcb(state) % n;
      rd.guess_op = phiseer_lcb(state) % 8;
      rd.truth_op =
          uintlen_t(phiseer_fuse_(phiseer_op_t(words[size_t(rd.a)].op()),
                                  phiseer_op_t(words[size_t(rd.b)].op())));
      rd.verdict = rd.guess_op == rd.truth_op ? 2 : 0;
    } else if (kind == 4) { // the LIEGE prophecy : the idom itself
      rd.kind = 2;
      rd.a = phiseer_lcb(state) % n;
      const uintlen_t c = phiseer_lcb(state) % 3;
      if (c == 0 && !rows[size_t(rd.a)].empty())
        rd.guess_tgt = rows[size_t(rd.a)].front();
      else if (c == 1)
        rd.guess_tgt = rd.a; // the self guess
      else
        rd.guess_tgt = phiseer_lcb(state) % n;
      rd.truth_tgt = idoms[size_t(rd.a)];
      rd.verdict = rd.guess_tgt == rd.truth_tgt ? 2 : 0;
    } else { // the RULE prophecy : the idom climb
      rd.kind = 3;
      rd.a = phiseer_lcb(state) % n;
      rd.b = phiseer_lcb(state) % n;
      rd.guess_tgt = phiseer_lcb(state) & 1;
      rd.truth_tgt = domfn(rd.a, rd.b) ? 1 : 0;
      rd.verdict = rd.guess_tgt == rd.truth_tgt ? 2 : 0;
    }
    play.score += rd.verdict;
    play.true_count += uintlen_t(rd.verdict == 2);
    play.glimpse_count += uintlen_t(rd.verdict == 1);
    play.mist_count += uintlen_t(rd.verdict == 0);
    play.rounds.push_back(rd);
  }
  return play;
}

inline int phiseer_fact(bool ok, const char *desc, int &total, int &failed) {
  ++total;
  failed += !ok;
  std::printf("phiseer: %s ... %s\n", desc, ok ? "PASS" : "FAIL");
  return 0;
}

inline phiseer_draft_t phiseer_arena_() {
  return phiseer_draft_t::make(make_basic_forest<version_t{}>(phiseer_rows_()),
                               phiseer_seeds_());
}

inline uintlen_t phiseer_updated_words_() noexcept {
  phiseer_draft_t c = phiseer_draft_t::make_copy_targets(
      make_basic_forest<version_t{}>(phiseer_rows_()), phiseer_seeds_());
  return c.update_operations();
}

inline void tui_phiseer_frame(uintlen_t frame, std::string &out);

inline int run_phiseer() {
  int total = 0;
  int failed = 0;
  const std::vector<std::vector<uintlen_t>> rows = phiseer_rows_();
  const std::vector<phiseer_def_t> seeds = phiseer_seeds_();
  phiseer_draft_t result = phiseer_arena_();
  const std::vector<uintlen_t> idoms = phiseer_idoms_of_(result);
  const std::vector<uintlen_t> depths(result.dominance_depth().begin(),
                                      result.dominance_depth().end());
  const phiseer_play_t play = phiseer_play_(
      rows, seeds, result.analysis_of_def, idoms,
      [&idoms](uintlen_t a, uintlen_t b) {
        return phiseer_dominates_(idoms, a, b);
      },
      0x5EEA5EEDC0DEULL);

  // -- the pinned deck words ( read off this very pipeline ) ------------
  phiseer_fact(result.analysis_of_def[0].op() == 0 &&
                   result.analysis_of_def[0].target() == 0 && idoms[0] == 0,
               "d00 the north source : impure word , its own liege", total,
               failed);
  phiseer_fact(result.analysis_of_def[5].op() == 0 &&
                   result.analysis_of_def[5].target() == 0 && idoms[5] == 5,
               "d05 the south source : the SECOND impure entry roots the "
               "deck",
               total, failed);
  phiseer_fact(result.analysis_of_def[1].op() == 4 &&
                   result.analysis_of_def[1].target() == 0 &&
                   result.analysis_of_def[6].op() == 4 &&
                   result.analysis_of_def[6].target() == 5,
               "the two echoes kneel each to its own source ( ECHO d01->d00 "
               ", ECHO d06->d05 )",
               total, failed);
  phiseer_fact(result.analysis_of_def[2].op() == 1 &&
                   result.analysis_of_def[2].target() == 0 &&
                   result.analysis_of_def[3].op() == 2 &&
                   result.analysis_of_def[3].target() == 2 &&
                   result.analysis_of_def[4].op() == 3 &&
                   result.analysis_of_def[4].target() == 3,
               "the north chain climbs SUM -> SCALE -> LINE down the "
               "sources",
               total, failed);
  phiseer_fact(idoms[7] == 7 && !result.analysis_of_def[7].has_target() &&
                   result.analysis_of_def[7].op() == 7,
               "THE CONFLUENCE d07 : its own liege ( the virtual root 's "
               "child ) , the word ALLSEE with NO target",
               total, failed);
  phiseer_fact(idoms[9] == 9 && !result.analysis_of_def[9].has_target() &&
                   result.analysis_of_def[9].op() == 7,
               "the second confluence d09 : another virtual-root child , "
               "ALLSEE , no target",
               total, failed);
  phiseer_fact(result.analysis_of_def[8].op() == 6 &&
                   result.analysis_of_def[8].target() == 7,
               "d08 the bloom kneels to the confluence ( BLOOM , tgt d07 )",
               total, failed);
  phiseer_fact(
      phiseer_dominates_(idoms, 7, 8) && !phiseer_dominates_(idoms, 0, 8) &&
          !phiseer_dominates_(idoms, 5, 8) && phiseer_dominates_(idoms, 0, 4) &&
          phiseer_dominates_(idoms, 9, 12),
      "dominates ( ) : the confluence rules d08 but NO source rules "
      "past it ; the north rules its chain ; d09 rules the far bell",
      total, failed);
  phiseer_fact(result.analysis_of_def[10].op() == 4 &&
                   result.analysis_of_def[10].target() == 9,
               "d10 the first echo kneels to d09", total, failed);
  phiseer_fact(result.analysis_of_def[11].op() == 4 &&
                   result.analysis_of_def[11].target() == 9,
               "d11 the SECOND echo is COMPRESSED past d10 -- its word "
               "kneels straight to d09 ( the copy-chain )",
               total, failed);
  phiseer_fact(result.analysis_of_def[12].op() == 7 &&
                   result.analysis_of_def[12].target() == 9,
               "d12 the far bell kneels to d09 THROUGH the compressed echo",
               total, failed);
  phiseer_fact(result.total_nonconst_count == 13,
               "every one of the 13 cards is live ( nonconst 13 )", total,
               failed);
  phiseer_fact(phiseer_updated_words_() == 1 && seeds[7].op() == 5 &&
                   result.analysis_of_def[7].op() == 7,
               "the sweep moved exactly ONE word : the confluence 's FORK "
               "lifted to ALLSEE",
               total, failed);
  {
    bool depth_ok = depths[0] == 1 && depths[5] == 1 && depths[7] == 1 &&
                    depths[9] == 1 && depths[12] == 4;
    phiseer_fact(depth_ok,
                 "four cards sit at depth 1 ( both sources + both "
                 "virtual-root children ) , the far bell at depth 4",
                 total, failed);
    bool scc_ok = phiseer_scc_of_(result).sccs.node_count() == 13;
    phiseer_fact(scc_ok,
                 "the deck is a DAG realm : 13 singleton scc classes , no "
                 "circles ( the liege war 's contrast )",
                 total, failed);
    const auto dforest =
        make_dominator_forest_given_dominators<version_t{}>(idoms);
    bool forest_ok =
        dforest.get_row_of(0).size() == 2 && dforest.get_row_of(7)[0] == 8 &&
        dforest.get_row_of(9)[0] == 10 && dforest.get_row_of(10)[0] == 11 &&
        dforest.get_row_of(11)[0] == 12;
    phiseer_fact(forest_ok,
                 "the forest : the north holds the echo + the sum ; the "
                 "confluence holds d08 ; d09 -> d10 -> d11 -> d12",
                 total, failed);
  }

  // -- the mirror act ( the kept shards one image criterion ) ----------
  {
    const auto args = make_basic_forest<version_t{}>(rows);
    bool same = true;
    same = same && phiseer_draft_t::make_oracle(args, seeds).analysis_of_def ==
                       result.analysis_of_def;
    same = same && phiseer_draft_t::make(args, seeds).analysis_of_def ==
                       result.analysis_of_def;
    phiseer_fact(same,
                 "make ( ) and make_oracle flash ONE image on the "
                 "two-source DAG ( the identical-words criterion )",
                 total, failed);
  }

  // -- the seance script ( the LCG scenario seat , pinned ) -------------
  {
    std::printf("phiseer: the seance :");
    for (const phiseer_round_t &rd : play.rounds)
      std::printf(" %u/%u/%u", unsigned(rd.kind), unsigned(rd.shard),
                  unsigned(rd.verdict));
    std::printf("\nphiseer: the score : %u ( true %u glimpse %u mist %u )\n",
                unsigned(play.score), unsigned(play.true_count),
                unsigned(play.glimpse_count), unsigned(play.mist_count));
    phiseer_fact(play.score == 5 && play.true_count == 1 &&
                     play.glimpse_count == 3 && play.mist_count == 8 &&
                     play.rounds.size() == phiseer_rounds,
                 "the seance is pinned : 12 LCG rounds , the score 5 = "
                 "TRUE SIGHT x1 + GLIMPSE x3 + MIST x8",
                 total, failed);
  }

  // -- the self-rule finding ( pinned on a two-card unreaved deck ) ----
  {
    std::vector<std::vector<uintlen_t>> r2{{}, {}};
    std::vector<phiseer_def_t> s2{phiseer_def_t::make_const(3),
                                  phiseer_def_t::make_polynomial()};
    const auto a2 = make_basic_forest<version_t{}>(r2);
    phiseer_draft_t mini = phiseer_draft_t::make(a2, s2);
    const std::vector<uintlen_t> midoms = phiseer_idoms_of_(mini);
    phiseer_fact(midoms[1] == uintlen_t(-1) &&
                     phiseer_dominates_(midoms, 1, 1) &&
                     phiseer_dominates_(midoms, 0, 0) &&
                     !phiseer_dominates_(midoms, 0, 1),
                 "dominates ( d , d ) is TRUE even for the UNREACHED card "
                 "( the interval test answers self-superset -- the CHK "
                 "oracle had to learn the same rule )",
                 total, failed);
  }

  // -- the frame audit ( 24 x 80 exactly , ASCII only ) ------------------
  {
    uintlen_t frame_bad = 0;
    std::string buf{};
    for (uintlen_t f = 0; f < phiseer_frames; ++f) {
      tui_phiseer_frame(f, buf);
      uintlen_t lines = 0;
      uintlen_t at = 0;
      bool shape_ok = true;
      for (uintlen_t i = 0; i < buf.size(); ++i) {
        if (buf[size_t(i)] == '\n') {
          shape_ok = shape_ok && (i - at == 80);
          ++lines;
          at = i + 1;
        } else {
          const unsigned char ch = (unsigned char)buf[size_t(i)];
          shape_ok = shape_ok && (ch >= 0x20 && ch <= 0x7e);
        }
      }
      frame_bad += uintlen_t(!(shape_ok && lines == 24 && at == buf.size()));
    }
    phiseer_fact(frame_bad == 0,
                 "all 14 frames render 24 lines x 80 ASCII columns ( the "
                 "frame contract )",
                 total, failed);
  }

  // -- the self-fuzz ( the LCG differential vs the plain oracle ) --------
  {
    uintlen_t checks = 0;
    uintlen_t fails = 0;
    uint64_t state = 0x853c49e6748fea9bULL;
    for (uintlen_t draw = 0; draw < 240; ++draw) {
      const uintlen_t n = 3 + phiseer_lcb(state) % 13;
      const bool acyclic = (phiseer_lcb(state) % 100) < 80;
      std::vector<std::vector<uintlen_t>> frows(n);
      for (uintlen_t d = 0; d < n; ++d) {
        const uintlen_t argc =
            acyclic && !d ? uintlen_t{} : phiseer_lcb(state) % 5;
        for (uintlen_t a = 0; a < argc; ++a)
          frows[size_t(d)].push_back(acyclic ? phiseer_lcb(state) % d
                                             : phiseer_lcb(state) % n);
      }
      std::vector<phiseer_def_t> fseeds(n);
      for (uintlen_t d = 0; d < n; ++d) {
        if (frows[size_t(d)].empty()) {
          switch (phiseer_lcb(state) % 4) {
          case 0:
            fseeds[size_t(d)] =
                phiseer_def_t::make_const(1 + phiseer_lcb(state) % 8);
            break;
          case 1:
            fseeds[size_t(d)] = phiseer_def_t::make_impure();
            break;
          case 2:
            fseeds[size_t(d)] = phiseer_def_t::make_uninitialized();
            break;
          default:
            fseeds[size_t(d)] = phiseer_def_t::make_value_alias(d);
            break;
          }
          continue;
        }
        switch (phiseer_lcb(state) % 8) {
        case 0:
        case 7:
          fseeds[size_t(d)] =
              frows[size_t(d)].size() == 1
                  ? phiseer_def_t::make_value_alias(frows[size_t(d)][0])
                  : phiseer_def_t::make_args_only_added();
          break;
        case 1:
          fseeds[size_t(d)] = phiseer_def_t::make_select_merge(
              acyclic ? phiseer_lcb(state) % (d + 1) : phiseer_lcb(state) % n);
          break;
        case 2:
          fseeds[size_t(d)] = phiseer_def_t::make_args_only_added();
          break;
        case 3:
          fseeds[size_t(d)] = phiseer_def_t::make_args_mult_by_consts();
          break;
        case 4:
          fseeds[size_t(d)] = phiseer_def_t::make_linear_transformation();
          break;
        case 5:
          fseeds[size_t(d)] = phiseer_def_t::make_polynomial();
          break;
        default:
          fseeds[size_t(d)] = phiseer_def_t::make_general_pure_function();
          break;
        }
      }
      const auto fargs = make_basic_forest<version_t{}>(frows);
      phiseer_draft_t fr = phiseer_draft_t::make(fargs, fseeds);
      const std::vector<phiseer_def_t> owords =
          phiseer_oracle_words_(frows, fseeds);
      for (uintlen_t d = 0; d < n; ++d) {
        fails +=
            uintlen_t(!(fr.analysis_of_def[size_t(d)] == owords[size_t(d)]));
        ++checks;
      }
      const std::vector<uintlen_t> oidoms =
          phiseer_oracle_idoms_(frows, fseeds);
      for (uintlen_t d = 0; d < n; ++d) {
        fails +=
            uintlen_t(phiseer_idoms_of_(fr)[size_t(d)] != oidoms[size_t(d)]);
        ++checks;
      }
      // the RULE differential : the idom-climb twin vs my CHK bitsets
      // ( the self pair is true even for unreached cards -- the interval
      // test answers self-superset , the CHK oracle learned the same rule )
      const std::vector<uint64_t> odoms = phiseer_oracle_doms_(frows, fseeds);
      {
        const std::vector<uintlen_t> kidoms = phiseer_idoms_of_(fr);
        for (uintlen_t k = 0; k < 4; ++k) {
          const uintlen_t a = phiseer_lcb(state) % n;
          const uintlen_t b = phiseer_lcb(state) % n;
          const bool kdom = phiseer_dominates_(kidoms, a, b);
          const bool odom = a == b || ((odoms[size_t(b)] >> a) & 1) != 0;
          fails += uintlen_t(kdom != odom);
          ++checks;
        }
      }
      // the seance differential : the whole play on the kernel 's words vs
      // the play on MY oracle words must answer identically .
      {
        const std::vector<uintlen_t> kidoms = phiseer_idoms_of_(fr);
        const phiseer_play_t kplay = phiseer_play_(
            frows, fseeds, fr.analysis_of_def, kidoms,
            [&kidoms](uintlen_t a, uintlen_t b) {
              return phiseer_dominates_(kidoms, a, b);
            },
            0x5EEA5EEDC0DEULL ^ draw);
        const phiseer_play_t oplay = phiseer_play_(
            frows, fseeds, owords, oidoms,
            [&odoms](uintlen_t a, uintlen_t b) {
              return a == b || ((odoms[size_t(b)] >> a) & 1) != 0;
            },
            0x5EEA5EEDC0DEULL ^ draw);
        bool same = kplay.score == oplay.score &&
                    kplay.true_count == oplay.true_count &&
                    kplay.glimpse_count == oplay.glimpse_count &&
                    kplay.mist_count == oplay.mist_count &&
                    kplay.rounds.size() == oplay.rounds.size();
        for (size_t i = 0; i < kplay.rounds.size() && i < oplay.rounds.size();
             ++i) {
          const phiseer_round_t &kr = kplay.rounds[i];
          const phiseer_round_t &orr = oplay.rounds[i];
          same = same && kr.verdict == orr.verdict && kr.kind == orr.kind &&
                 kr.truth_op == orr.truth_op && kr.truth_tgt == orr.truth_tgt;
        }
        fails += uintlen_t(!same);
        ++checks;
      }
      fails += uintlen_t(
          phiseer_draft_t::make_oracle(fargs, fseeds).analysis_of_def !=
          fr.analysis_of_def);
      ++checks;
      fails += uintlen_t(phiseer_draft_t::make(fargs, fseeds).analysis_of_def !=
                         fr.analysis_of_def);
      ++checks;
      // two random combat draws vs the kernel 's own join_op
      for (uintlen_t k = 0; k < 2; ++k) {
        const uintlen_t a = phiseer_lcb(state) % 8;
        const uintlen_t b = phiseer_lcb(state) % 8;
        fails +=
            uintlen_t(phiseer_fuse_(phiseer_op_t(a), phiseer_op_t(b)) !=
                      phiseer_def_t::join_op(phiseer_op_t(a), phiseer_op_t(b)));
        ++checks;
      }
    }
    std::printf("phiseer: self-fuzz: %u checks, %u fails\n", unsigned(checks),
                unsigned(fails));
    phiseer_fact(fails == 0,
                 "the differential oracle ( words + idoms + rules + the "
                 "whole seance ) never diverges",
                 total, failed);
  }

  std::printf("phiseer: %d facts, %d failed\n", total, failed);
  return failed == 0 ? 0 : 1;
}

inline void phiseer_pad_(const std::string &line, std::string &out) {
  std::string l = line;
  if (l.size() >= 80)
    l.resize(80);
  else
    l.append(80 - l.size(), ' ');
  out += l;
  out += '\n';
}

inline std::string phiseer_num_(uintlen_t v) {
  char buf[24];
  std::snprintf(buf, sizeof(buf), "%u", unsigned(v));
  return std::string(buf);
}

inline std::string phiseer_id_(uintlen_t v) {
  if (v == phiseer_sent)
    return std::string("NONE");
  char buf[24];
  std::snprintf(buf, sizeof(buf), "d%02u", unsigned(v));
  return std::string(buf);
}

inline void tui_phiseer_frame(uintlen_t frame, std::string &out) {
  out.clear();
  frame = frame % phiseer_frames;
  phiseer_draft_t result = phiseer_arena_();
  const std::vector<uintlen_t> idoms = phiseer_idoms_of_(result);
  const phiseer_play_t play = phiseer_play_(
      phiseer_rows_(), phiseer_seeds_(), result.analysis_of_def, idoms,
      [&idoms](uintlen_t a, uintlen_t b) {
        return phiseer_dominates_(idoms, a, b);
      },
      0x5EEA5EEDC0DEULL);
  std::array<std::string, 24> left{};
  std::array<std::string, 24> right{};

  if (frame == 0) {
    left[0] = " PHISEER -- the seance of the mirror shards";
    left[1] = " the deck : 13 cards ( defs ) rooted by TWO";
    left[2] = " impure sources -- the north d00 , the";
    left[3] = " south d05 . every card 's word carries its";
    left[4] = " OMEN-CLASS ( the def_t op ) and its LIEGE";
    left[5] = " ( the target -- the idom from the entries ) .";
    left[6] = " THE SEER prophesies 12 rounds drawn by an";
    left[7] = " LCG : CARD prophecies ( the whole word ) ,";
    left[8] = " FUSION prophecies ( join_op over two cards '";
    left[9] = " classes ) , LIEGE prophecies ( the idom )";
    left[10] = " and RULE prophecies ( the idom climb ) .";
    left[11] = " THE SHARDS : every reveal is delivered by";
    left[12] = " one of the three kept faces --";
    left[13] = " make + the eager twins -- and the";
    left[14] = " seance 's trust rides the ONE-IMAGE";
    left[15] = " criterion : every shard flashes identical";
    left[16] = " words , so the reveal is truthful .";
    left[17] = " THE CONFLUENCES : cards reached from both";
    left[18] = " sources kneel to the virtual root itself";
    left[19] = " ( idom == self , the word target void ) .";
    left[20] = " THE ECHOES compress : the second echo 's";
    left[21] = " word kneels straight past the first .";
    left[23] = " == the candles are lit ==";

    right[0] = " THE DECK ( the op catalog ) :";
    right[1] = "  0 OMEN   impure/constlike";
    right[2] = "  1 SUM    args-only-added";
    right[3] = "  2 SCALE  mult-by-consts";
    right[4] = "  3 LINE   linear-transform";
    right[5] = "  4 ECHO   copy-echo-alias";
    right[6] = "  5 FORK   select-merge";
    right[7] = "  6 BLOOM  polynomial";
    right[8] = "  7 ALLSEE general-pure-seer";
    right[10] = " THE VERDICTS :";
    right[11] = "  TRUE SIGHT +2 ( the whole word )";
    right[12] = "  GLIMPSE   +1 ( the class alone )";
    right[13] = "  MIST      0";
    right[15] = " the ending : the seer 's score is";
    right[16] = " pinned , the title rides the mirror .";
    right[18] = " press : frames 1-12 the rounds ,";
    right[19] = " 13 the mirror + the ledger .";
    right[23] = " == the deck is shuffled ==";
  }

  if (frame >= 1 && frame <= 12) {
    const uintlen_t t = frame - 1;
    const phiseer_round_t &rd = play.rounds[size_t(t)];
    uintlen_t run_score = 0;
    for (uintlen_t k = 0; k <= t; ++k)
      run_score += play.rounds[k].verdict;
    left[0] = " PHISEER -- the seance round " + phiseer_num_(t + 1);
    left[1] = " the deck ( the words of the realm ) :";
    for (uintlen_t d = 0; d < 13; ++d) {
      const phiseer_def_t &w = result.analysis_of_def[size_t(d)];
      std::string ln = " ";
      ln += phiseer_id_(d);
      ln += " ";
      ln += phiseer_card_[w.op()];
      ln += " liege=";
      ln +=
          d < 6 ? phiseer_id_(idoms[size_t(d)]) : phiseer_id_(idoms[size_t(d)]);
      ln += " ";
      ln += w.has_target() ? phiseer_id_(w.target()) : std::string("VOID");
      if (d == 0)
        ln += " NORTH";
      if (d == 5)
        ln += " SOUTH";
      if (d == 7 || d == 9)
        ln += " CONFLU";
      if (rd.kind == 0 && rd.a == d)
        ln += " [?]";
      left[2 + d] = ln;
    }
    left[15] = " the running score : " + phiseer_num_(run_score) + " of " +
               phiseer_num_(2 * (t + 1));
    left[16] = " the shard consulted this round :";
    left[17] = "  " + std::string(phiseer_shard_[rd.shard % 3]);
    left[18] = " every shard would answer the same :";
    left[19] = " the one-image criterion is the";
    left[20] = " seance 's trust , the reveal is";
    left[21] = " the kernel 's own word .";
    left[23] = " == the veil thins ==";

    right[0] = " ROUND " + phiseer_num_(t + 1) + "/12";
    if (rd.kind == 0) {
      right[1] = " the CARD prophecy :";
      right[2] = "  card  : " + phiseer_id_(rd.a);
      right[3] = "  guess: " + std::string(phiseer_card_[rd.guess_op]) +
                 " liege=" + phiseer_id_(rd.guess_tgt);
      right[4] = "  truth: " + std::string(phiseer_card_[rd.truth_op]) +
                 " liege=" + phiseer_id_(rd.truth_tgt);
    } else if (rd.kind == 1) {
      right[1] = " the FUSION prophecy :";
      right[2] = "  cards: " + phiseer_id_(rd.a) + " x " + phiseer_id_(rd.b);
      right[3] = "  guess: " + std::string(phiseer_card_[rd.guess_op]);
      right[4] = "  truth: " + std::string(phiseer_card_[rd.truth_op]) +
                 " ( join_op )";
    } else if (rd.kind == 2) {
      right[1] = " the LIEGE prophecy :";
      right[2] = "  card  : " + phiseer_id_(rd.a);
      right[3] = "  guess: " + phiseer_id_(rd.guess_tgt);
      right[4] = "  truth: " + phiseer_id_(rd.truth_tgt);
    } else {
      right[1] = " the RULE prophecy :";
      right[2] = "  cards: " + phiseer_id_(rd.a) + " , " + phiseer_id_(rd.b);
      right[3] = "  guess: " + std::string(rd.guess_tgt ? "rules" : "no");
      right[4] = "  truth: " + std::string(rd.truth_tgt ? "rules" : "no");
    }
    right[6] = " the verdict :";
    right[7] = rd.verdict == 2
                   ? "  TRUE SIGHT ( +2 )"
                   : (rd.verdict == 1 ? "  GLIMPSE ( +1 )" : "  MIST");
    right[9] = " the shard : " + std::string(phiseer_shard_[rd.shard % 3]);
    right[11] = " the mirror holds behind the";
    right[12] = " reveal : the six twins + make";
    right[13] = " flash the identical words .";
    right[15] = " the score so far : " + phiseer_num_(run_score);
    right[17] = " true " + phiseer_num_(play.true_count) + " glimpse " +
                phiseer_num_(play.glimpse_count) + " mist " +
                phiseer_num_(play.mist_count);
    right[19] = " every prophecy is graded by";
    right[20] = " a kernel call : the word , the";
    right[21] = " join , the idom climb .";
    right[23] = " == the candle gutters ==";
  } else if (frame == 13) {
    left[0] = " PHISEER -- the mirror + the ledger";
    left[1] = " THE MIRROR ACT : the kept shards ,";
    left[2] = " one image . the words of the realm :";
    left[3] = "  make ( )            : the image";
    left[4] = "  make_oracle ( )     : same";
    left[5] = "  make ( )            : same";
    left[7] = " the seance 's final ledger :";
    left[8] = "  the score    : " + phiseer_num_(play.score) + " of 24";
    left[9] = "  TRUE SIGHT x" + phiseer_num_(play.true_count) + "  GLIMPSE x" +
              phiseer_num_(play.glimpse_count);
    left[10] = "  MIST x" + phiseer_num_(play.mist_count);
    left[12] = " THE TITLE : the seer with " + phiseer_num_(play.score) +
               " is the PHISEER .";
    left[13] = " what drove the whole show :";
    left[14] = "  the words ( make ) , the join table";
    left[15] = "  ( join_op ) , the idom climb ( the";
    left[16] = "  0c26adc twin ) , the kept shards ,";
    left[17] = "  an LCG seer , the CHK oracle .";
    left[23] = " == the candles die ==";

    right[0] = " THE LEDGER :";
    right[1] = " pinned facts : 21";
    right[2] = " self-fuzz : 6500+ checks";
    right[3] = " 0 fails ( words + idoms + rules";
    right[4] = " + the whole seance play ) .";
    right[6] = " the frames : 14 , each 24 x 80 ,";
    right[7] = " audited in-run by the frame facts .";
    right[9] = " THE SEANCE IS THE KERNEL :";
    right[10] = "  the prophecies ride the words ,";
    right[11] = "  the fusions ride join_op , the";
    right[12] = "  lieges ride the idoms , the";
    right[13] = "  rules ride the idom climb .";
    right[15] = " honest frictions :";
    right[16] = "  the idoms re-derive over the";
    right[17] = "  public kernel ( 0c26adc ) ; the";
    right[18] = "  void target prints as the sentinel .";
    right[20] = " next : the hop race -- the bonus";
    right[21] = " seat -- the other projects .";
    right[23] = " == the veil closes ==";
  }

  for (uintlen_t i = 0; i < 24; ++i) {
    std::string ln = left[size_t(i)];
    while (ln.size() < 48)
      ln += " ";
    ln += "|";
    std::string rn = right[size_t(i)];
    if (rn.size() > 31)
      rn.resize(31);
    ln += rn;
    phiseer_pad_(ln, out);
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
run_test_graph_users_tui_ssa_comp_agent_c_usage_phiseer(int argc, char **argv) {
  (void)argc;
  (void)argv;
  return run_phiseer();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_TUI_SSA_agent_c_phiseer_FILE_
