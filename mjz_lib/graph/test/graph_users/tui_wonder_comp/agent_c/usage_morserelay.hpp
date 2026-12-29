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
// usage_morserelay.hpp -- the telegraph signal office no.1 : the night
// relay cascade . every relay station owns ONE lattice word of
// ssa_linear_analysis ( target << 3 | op ) : STATIC ( the impure noise
// floor ) , DOT ( adds ) , DASH ( mults ) , MIXED ( linear ) , REPEAT (
// the copy relay ) , SWITCH ( the switchboard pick ) , HARMONIC (
// polynomial ) , GARBLE ( general pure function ) . the relay handbook
// IS the join table ( join ( dot , dash ) = mixed , a repeat joins into
// every class , a copy of a const IS the const , the switchboard past
// the trivial classes garbles ) and the message's arrival word IS
// def_linear_analysis_result_t<>::make ( ) , with make_oracle ( ) the
// criterion and my own dom-set + jacobi-sweep oracles the differential .
#ifndef MJZ_TUI_agent_c_morserelay_FILE_
#define MJZ_TUI_agent_c_morserelay_FILE_
#include "../../../../../byte_str/formatting/format.hpp"
#include "../../../../ssa_linear_analysis.hpp"

namespace mjz::graph_ns::test_ns {
using namespace mjz;
using namespace mjz::graph_ns;

inline constexpr uintlen_t morserelay_frames = 12;

using morserelay_lattice_t = def_linear_analysis_result_t<version_t{}>;
using morserelay_word_t = morserelay_lattice_t::def_t;
using morserelay_forest_t = traversal_result_t<version_t{}>;
using morserelay_op_t = morserelay_word_t::op_flag_e;

inline constexpr const char *morserelay_station[12] = {
    "BATT", "KEY",  "DASH", "MIX", "SWBD", "HARM",
    "FAR",  "REP1", "REP2", "TAP", "LONE", "CAGE"};

inline uint64_t morserelay_lcg(uint64_t &state) noexcept {
  constexpr uint64_t mul = 6364136223846793005ULL;
  constexpr uint64_t add = 1442695040888963407ULL;
  state = state * mul + add;
  uint64_t z = state;
  z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
  z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
  z = z ^ (z >> 31);
  return z;
}

inline int morserelay_fact(bool ok, const char *desc, int &total, int &failed) {
  ++total;
  failed += !ok;
  std::printf("morserelay: %s ... %s\n", desc, ok ? "PASS" : "FAIL");
  return 0;
}

inline std::vector<std::vector<uintlen_t>> morserelay_cascade_rows() {
  return std::vector<std::vector<uintlen_t>>{
      {}, {0}, {0}, {1, 2}, {1, 2}, {3}, {4, 5}, {1}, {7}, {7, 8}, {}, {10}};
}

inline std::vector<morserelay_word_t> morserelay_cascade_seeds() {
  return std::vector<morserelay_word_t>{
      morserelay_word_t::make_impure(),
      morserelay_word_t::make_args_only_added(),
      morserelay_word_t::make_args_mult_by_consts(),
      morserelay_word_t::make_linear_transformation(),
      morserelay_word_t::make_select_merge(),
      morserelay_word_t::make_polynomial(),
      morserelay_word_t::make_general_pure_function(),
      morserelay_word_t::make_value_alias(1),
      morserelay_word_t::make_value_alias(7),
      morserelay_word_t::make_args_only_added(),
      morserelay_word_t::make_const(7),
      morserelay_word_t::make_value_alias(10)};
}

// the relay handbook expectation : the noise floor plays const into
// every join , a copy of a const IS the const , a repeat joins into
// every class , dot+dash = the mixed line , the switchboard past the
// trivial classes garbles , the ladder max otherwise
inline morserelay_op_t morserelay_join_expect(morserelay_op_t a,
                                              morserelay_op_t b) noexcept {
  using op_t = morserelay_op_t;
  if (a == b)
    return a;
  const op_t lo = uintlen_t(a) < uintlen_t(b) ? a : b;
  const op_t hi = uintlen_t(a) < uintlen_t(b) ? b : a;
  if (lo == op_t::impure_or_constlike_op && hi == op_t::value_alias_op)
    return lo;
  if (lo == op_t::impure_or_constlike_op)
    return hi;
  if (hi == op_t::value_alias_op)
    return lo;
  if (lo == op_t::value_alias_op)
    return hi;
  if (lo == op_t::select_merge_op || hi == op_t::select_merge_op)
    return op_t::general_pure_function_op;
  if (lo == op_t::args_only_added_op && hi == op_t::args_mult_by_consts_op)
    return op_t::linear_transformation_op;
  return hi;
}

// the users-graph dominator oracle ( the entry set = the impure seeds
// ONLY , the doc's b796e1d wiring ) : the dom-set fixpoint over the
// args-as-preds , the idom = the strict dominator with the largest set ,
// unvisited -> -1 , the entry ( or the no-strict-dominator virtual root
// ) -> the node itself
inline std::vector<uintlen_t>
morserelay_dom_oracle(const morserelay_forest_t &args,
                      const std::vector<morserelay_word_t> &seeds) noexcept {
  const uintlen_t n = args.node_count();
  std::vector<std::vector<uintlen_t>> users(n);
  std::vector<uintlen_t> entries;
  std::vector<char> entry_mark(size_t(n), 0);
  std::vector<char> visited(size_t(n), 0);
  for (uintlen_t d = 0; d < n; ++d)
    for (uintlen_t arg : args.get_row_of(d))
      users[size_t(arg)].push_back(d);
  for (uintlen_t d = 0; d < n; ++d)
    if (seeds[size_t(d)].is_impure()) {
      entries.push_back(d);
      entry_mark[size_t(d)] = 1;
      visited[size_t(d)] = 1;
    }
  std::vector<uintlen_t> stack(entries);
  for (uintlen_t head = 0; head < stack.size(); ++head)
    for (uintlen_t w : users[size_t(stack[head])])
      if (!visited[size_t(w)]) {
        visited[size_t(w)] = 1;
        stack.push_back(w);
      }
  std::vector<std::vector<char>> dom(size_t(n),
                                     std::vector<char>(size_t(n), 1));
  for (uintlen_t e : entries) {
    dom[size_t(e)].assign(size_t(n), 0);
    dom[size_t(e)][size_t(e)] = 1;
  }
  bool changed = true;
  while (changed) {
    changed = false;
    for (uintlen_t d = 0; d < n; ++d) {
      if (!visited[size_t(d)] || entry_mark[size_t(d)])
        continue;
      std::vector<char> next(size_t(n), 1);
      bool has_pred = false;
      for (uintlen_t p : args.get_row_of(d)) {
        if (!visited[size_t(p)])
          continue;
        has_pred = true;
        for (uintlen_t k = 0; k < n; ++k)
          next[size_t(k)] = char(next[size_t(k)] && dom[size_t(p)][size_t(k)]);
      }
      next[size_t(d)] = 1;
      if (!has_pred)
        continue;
      if (next != dom[size_t(d)]) {
        dom[size_t(d)] = next;
        changed = true;
      }
    }
  }
  std::vector<uintlen_t> idoms(size_t(n), uintlen_t(-1));
  for (uintlen_t d = 0; d < n; ++d) {
    if (!visited[size_t(d)])
      continue;
    if (entry_mark[size_t(d)]) {
      idoms[size_t(d)] = d;
      continue;
    }
    uintlen_t best = d;
    uintlen_t best_size = 0;
    for (uintlen_t k = 0; k < n; ++k)
      if (k != d && dom[size_t(d)][size_t(k)]) {
        uintlen_t size = 0;
        for (uintlen_t q = 0; q < n; ++q)
          size += uintlen_t(uint8_t(dom[size_t(k)][size_t(q)]));
        if (size > best_size) {
          best_size = size;
          best = k;
        }
      }
    idoms[size_t(d)] = best;
  }
  return idoms;
}

// the idom-chain depths ( the entry roots at 0 , the unvisited at -1 )
inline std::vector<uintlen_t>
morserelay_depth_of(const std::vector<uintlen_t> &idoms) noexcept {
  const uintlen_t n = uintlen_t(idoms.size());
  std::vector<uintlen_t> depths(size_t(n), uintlen_t(-1));
  for (uintlen_t d = 0; d < n; ++d)
    if (idoms[size_t(d)] == d)
      depths[size_t(d)] = 0;
  for (uintlen_t d = 0; d < n; ++d) {
    std::vector<uintlen_t> chain{};
    uintlen_t v = d;
    while (depths[size_t(v)] == uintlen_t(-1) &&
           idoms[size_t(v)] != uintlen_t(-1) && idoms[size_t(v)] != v) {
      chain.push_back(v);
      v = idoms[size_t(v)];
    }
    if (depths[size_t(v)] == uintlen_t(-1))
      depths[size_t(v)] = idoms[size_t(v)] == v ? 0 : uintlen_t(-1);
    const uintlen_t base = depths[size_t(v)];
    if (base != uintlen_t(-1))
      for (uintlen_t i = 0; i < chain.size(); ++i)
        depths[size_t(chain[i])] = base + (chain.size() - i);
  }
  return depths;
}

// the fold ( the copy-targets stage semantics , written plain ) : the
// idom anchor , the non-visited trio , the const's uninit answer , the
// copy 1-arg contract , the chain walk to the first non-copy
inline morserelay_word_t
morserelay_fold(const morserelay_forest_t &args,
                const std::vector<morserelay_word_t> &cur,
                const std::vector<uintlen_t> &idoms, uintlen_t d,
                const morserelay_word_t old_word) noexcept {
  morserelay_word_t next = old_word;
  if (old_word.is_impure() || old_word.is_uninitialized())
    return next;
  const uintlen_t new_target = idoms[size_t(d)];
  if (new_target == d) {
    next = morserelay_word_t::make_def(morserelay_word_t::invalid_target,
                                       old_word.op());
  } else {
    const bool non_visited = uintlen_t(-1) == new_target;
    const bool was_consteval = old_word.is_constlike();
    if (non_visited) {
      if (was_consteval)
        return next;
      return morserelay_word_t::make_dependent_const();
    }
    if (was_consteval)
      return morserelay_word_t::make_uninitialized();
    if (old_word.target() != new_target)
      next.set_target(new_target);
  }
  if (next.is_alias() && args.get_row_of(d).size() != 1)
    return morserelay_word_t::make_uninitialized();
  if (!next.has_target() || next.target() == d)
    return next;
  uintlen_t t = next.target();
  const uintlen_t n = args.node_count();
  for (uintlen_t hop = 0; hop <= n; ++hop) {
    const morserelay_word_t word = cur[size_t(t)];
    if (!word.is_alias()) {
      if (next.target() != t)
        next.set_target(t);
      return next;
    }
    if (args.get_row_of(t).size() != 1)
      return morserelay_word_t::make_uninitialized();
    t = args.get_row_of(t).front();
  }
  return morserelay_word_t::make_dependent_const();
}

// the classifier ( the op stage semantics , written plain ) : the fold
// then the subgraph walk -- the join of the whole closure strictly
// deeper than the word target , the unreducible barriers , the
// diving_min depth floor , the root's own target arg skipped
inline morserelay_word_t morserelay_classify(
    const morserelay_forest_t &args, const std::vector<morserelay_word_t> &cur,
    const std::vector<uintlen_t> &idoms, const std::vector<uintlen_t> &depths,
    uintlen_t d) noexcept {
  const morserelay_word_t next =
      morserelay_fold(args, cur, idoms, d, cur[size_t(d)]);
  if (next.is_unreducible() || next.is_alias())
    return next;
  morserelay_op_t joined = next.op();
  std::vector<uint8_t> seen(size_t(args.node_count()), 0);
  std::vector<uintlen_t> wl{};
  const uintlen_t tgt = next.target();
  const uintlen_t diving_min =
      next.has_target() ? depths[size_t(tgt)] : uintlen_t(-1);
  auto folded = [&](uintlen_t x) noexcept {
    return morserelay_fold(args, cur, idoms, x, cur[size_t(x)]);
  };
  for (uintlen_t arg : args.get_row_of(d)) {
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
    const morserelay_word_t fv = folded(v);
    if (!fv.is_unreducible())
      joined = morserelay_word_t::join_op(joined, fv.op());
    for (uintlen_t u : args.get_row_of(v)) {
      if (seen[size_t(u)] || u == d)
        continue;
      if (folded(u).is_unreducible())
        continue;
      if (diving_min != uintlen_t(-1) && depths[size_t(u)] <= diving_min)
        continue;
      wl.push_back(u);
    }
  }
  return morserelay_word_t::make_def(next.target(), joined);
}

// the brute words : the naive in-place jacobi sweep to the fixpoint
inline std::vector<morserelay_word_t>
morserelay_brute_words(const morserelay_forest_t &args,
                       const std::vector<morserelay_word_t> &seeds,
                       const std::vector<uintlen_t> &idoms) noexcept {
  const uintlen_t n = args.node_count();
  const std::vector<uintlen_t> depths = morserelay_depth_of(idoms);
  std::vector<morserelay_word_t> cur{seeds};
  for (uintlen_t pass = 0; pass <= 2 * n + 8; ++pass) {
    bool changed = false;
    for (uintlen_t d = 0; d < n; ++d) {
      const morserelay_word_t w =
          morserelay_classify(args, cur, idoms, depths, d);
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

inline int run_morserelay() {
  int total = 0;
  int failed = 0;
  using op_t = morserelay_op_t;
  using word_t = morserelay_word_t;

  { // ( 1 ) the relay handbook
    const bool dot_dash = word_t::join_op(op_t::args_only_added_op,
                                          op_t::args_mult_by_consts_op) ==
                          op_t::linear_transformation_op;
    morserelay_fact(dot_dash,
                    "handbook: join(DOT,DASH) = MIXED -- the two disciplines "
                    "on one line read as one linear distortion",
                    total, failed);
    const bool mixed_ladder = word_t::join_op(op_t::linear_transformation_op,
                                              op_t::args_only_added_op) ==
                                  op_t::linear_transformation_op &&
                              word_t::join_op(op_t::linear_transformation_op,
                                              op_t::args_mult_by_consts_op) ==
                                  op_t::linear_transformation_op;
    morserelay_fact(mixed_ladder,
                    "handbook: the mixed line absorbs the dot and the dash "
                    "(the ladder max)",
                    total, failed);
    const bool repeat_transparent =
        word_t::join_op(op_t::value_alias_op, op_t::args_only_added_op) ==
            op_t::args_only_added_op &&
        word_t::join_op(op_t::general_pure_function_op, op_t::value_alias_op) ==
            op_t::general_pure_function_op;
    morserelay_fact(repeat_transparent,
                    "handbook: join(REPEAT,X) = X both orders -- a repeat "
                    "relay never changes the class it carries",
                    total, failed);
    const bool copy_of_const =
        word_t::join_op(op_t::impure_or_constlike_op, op_t::value_alias_op) ==
        op_t::impure_or_constlike_op;
    morserelay_fact(copy_of_const,
                    "handbook: join(STATIC,REPEAT) = STATIC -- a copy of a "
                    "const IS the const (the noise floor wins)",
                    total, failed);
    const bool garble =
        word_t::join_op(op_t::select_merge_op, op_t::args_only_added_op) ==
            op_t::general_pure_function_op &&
        word_t::join_op(op_t::select_merge_op, op_t::value_alias_op) ==
            op_t::select_merge_op &&
        word_t::join_op(op_t::general_pure_function_op,
                        op_t::select_merge_op) ==
            op_t::general_pure_function_op;
    morserelay_fact(garble,
                    "handbook: join(SWITCH,DOT) = GARBLE but "
                    "join(SWITCH,REPEAT) = SWITCH, and GARBLE absorbs all",
                    total, failed);
    bool semilattice = true;
    for (int a = 0; a < 8; ++a)
      for (int b = 0; b < 8; ++b) {
        semilattice =
            semilattice && word_t::join_op(op_t(a), op_t(b)) ==
                               morserelay_join_expect(op_t(a), op_t(b));
        semilattice = semilattice && word_t::join_op(op_t(a), op_t(b)) ==
                                         word_t::join_op(op_t(b), op_t(a));
        semilattice = semilattice &&
                      (a != b || word_t::join_op(op_t(a), op_t(b)) == op_t(a));
      }
    morserelay_fact(semilattice,
                    "handbook: all 64 joins hit my expectation table, "
                    "commutative and idempotent (a semilattice)",
                    total, failed);
    const bool lattice_fold =
        word_t::join_lattice(uint8_t((1u << 1) | (1u << 2))) ==
            op_t::linear_transformation_op &&
        word_t::join_lattice(uint8_t((1u << 1) | (1u << 2) | (1u << 3))) ==
            op_t::linear_transformation_op &&
        word_t::join_lattice(uint8_t((1u << 5) | (1u << 4))) ==
            op_t::select_merge_op;
    morserelay_fact(lattice_fold,
                    "handbook: the 8-bit lattice fold joins bit 1|2 -> MIXED, "
                    "1|2|3 -> MIXED, 4|5 -> SWITCH (join_lattice == join_op)",
                    total, failed);
    bool round_trip = true;
    for (int oc = 0; oc < 8; ++oc) {
      const word_t w = word_t::make_def(uintlen_t(3), op_t(oc));
      round_trip = round_trip && w.get_lattice() == uint8_t(1u << oc);
      round_trip =
          round_trip && word_t::join_lattice(w.get_lattice()) == op_t(oc);
    }
    morserelay_fact(round_trip,
                    "handbook: make_lattice/get_lattice round-trip every op "
                    "code -- all eight incl the REPEAT bit now ( the author 's "
                    "e16175c alias seed , the impure-start quirk healed )",
                    total, failed);
  }

  { // ( 2 ) the night cascade board
    const auto rows = morserelay_cascade_rows();
    const auto seeds = morserelay_cascade_seeds();
    const auto args = make_basic_forest<version_t{}>(rows);
    const morserelay_lattice_t board = morserelay_lattice_t::make(args, seeds);
    const std::vector<morserelay_word_t> &w = board.analysis_of_def;
    morserelay_fact(args.node_count() == 12 && args.edge_count() == 14,
                    "the cascade: 12 stations, 14 cords (one entry per arg)",
                    total, failed);
    morserelay_fact(w[0] == word_t::make_impure(),
                    "BATT keeps the STATIC word -- the noise floor never "
                    "moves (the terminal word)",
                    total, failed);
    morserelay_fact(w[1] == word_t::make_args_only_added(0) &&
                        w[2] == word_t::make_args_mult_by_consts(0),
                    "KEY = DOT(BATT), DASH = DASH(BATT): both disciplines "
                    "ride the battery's current",
                    total, failed);
    morserelay_fact(w[3] == word_t::make_linear_transformation(0),
                    "MIX = MIXED(BATT): the line that carries both the dot "
                    "and the dash reads as one linear distortion",
                    total, failed);
    morserelay_fact(w[4] == word_t::make_general_pure_function(0),
                    "SWBD = GARBLE(BATT): the switchboard pick past the "
                    "trivial classes garbles the message",
                    total, failed);
    morserelay_fact(w[5] == word_t::make_polynomial(3),
                    "HARM = HARMONIC(MIX): the harmonic distortion rides the "
                    "mixed line (its provider is MIX)",
                    total, failed);
    morserelay_fact(w[6] == word_t::make_general_pure_function(0),
                    "FAR = GARBLE(BATT): the far end reads the switchboard "
                    "garble, provider the battery",
                    total, failed);
    morserelay_fact(w[7] == word_t::make_value_alias(1) &&
                        w[8] == word_t::make_value_alias(1),
                    "REP1 = REPEAT(KEY) and REP2 = REPEAT(KEY): the second "
                    "cord compresses to the first non-copy (the ruling)",
                    total, failed);
    morserelay_fact(w[9] == word_t::make_args_only_added(1),
                    "TAP = DOT(KEY): the tap's target re-points through the "
                    "repeat chain straight at the KEY",
                    total, failed);
    morserelay_fact(w[10] == word_t::make_const(7),
                    "LONE keeps CONST(7): a constant battery in a booth "
                    "with no impure path never changes (the const seat)",
                    total, failed);
    morserelay_fact(w[11] == word_t::make_dependent_const(),
                    "CAGE = DEP-CONST: the cage relaying the lone const "
                    "folds to the dependent hum (non-visited, not constlike)",
                    total, failed);
    uintlen_t nonconst = 0;
    for (const word_t &word : w)
      nonconst += uintlen_t(!word.is_constlike());
    morserelay_fact(board.total_nonconst_count == nonconst && nonconst == 10,
                    "total_nonconst_count = 10: the ten live words counted "
                    "(the battery counts, the const hums do not)",
                    total, failed);
    const std::vector<uintlen_t> idoms = morserelay_dom_oracle(args, seeds);
    const std::vector<uintlen_t> want_idoms = {
        0, 0, 0, 0, 0, 3, 0, 1, 7, 7, uintlen_t(-1), uintlen_t(-1)};
    morserelay_fact(idoms == want_idoms,
                    "my dom-set oracle: HARM hangs off MIX, REP2 off REP1, "
                    "TAP off REP1, the booth pair unvisited (-1)",
                    total, failed);
    const std::vector<uintlen_t> lib_idoms =
        calculate_dominators_from_entries<version_t{}>(
            board.imidiate_dependants_of_def.node_index_range() |
                std::views::filter([&board](uintlen_t def) noexcept {
                  return board.analysis_of_def[size_t(def)].is_impure();
                }),
            board.imidiate_dependants_of_def);
    morserelay_fact(lib_idoms == idoms,
                    "the PUBLIC kernel's dominators over the dependants CSR "
                    "with the impure-only entry set agree with my oracle",
                    total, failed);
    const std::vector<uintlen_t> depths = morserelay_depth_of(idoms);
    bool depth_ok = board.dominance_depth()[1] == depths[1] + 1 &&
                    board.dominance_depth()[7] == depths[7] + 1 &&
                    board.dominance_depth()[8] == depths[8] + 1 &&
                    board.dominance_depth()[9] == depths[9] + 1;
    morserelay_fact(depth_ok,
                    "the struct's dominance_depth = my chain+1: KEY 2, REP1 "
                    "3, REP2/TAP 4 (the virtual-root offset)",
                    total, failed);
    const morserelay_lattice_t oracle_board =
        morserelay_lattice_t::make_oracle(args, seeds);
    morserelay_fact(oracle_board.analysis_of_def == board.analysis_of_def,
                    "THE CRITERION: make_oracle() (the eager walk) lands the "
                    "identical words as make() (the sweep)",
                    total, failed);
    morserelay_lattice_t probe = board;
    morserelay_fact(probe.update_operation_oracle() == 0 &&
                        probe.update_operations() == 0,
                    "the eager re-sweep and the sweep re-run are both no-ops "
                    "at the fixpoint (0 changed words)",
                    total, failed);
    morserelay_lattice_t second = board;
    second.update_all_copy_targets();
    morserelay_fact(second.analysis_of_def == board.analysis_of_def,
                    "re-running the copy-targets pass alone changes nothing "
                    "(the fold is its own fixpoint)",
                    total, failed);
  }

  { // ( 3 ) the three-cycle board ( the criterion's own seat )
    const std::vector<std::vector<uintlen_t>> rows{{}, {0, 2}, {0, 3}, {0, 1}};
    const auto args = make_basic_forest<version_t{}>(rows);
    const std::vector<word_t> seeds{
        word_t::make_impure(), word_t::make_args_only_added(),
        word_t::make_args_only_added(), word_t::make_args_mult_by_consts()};
    const morserelay_lattice_t cycle = morserelay_lattice_t::make(args, seeds);
    bool ok = cycle.analysis_of_def[1] == word_t::make_linear_transformation(0);
    ok =
        ok && cycle.analysis_of_def[2] == word_t::make_linear_transformation(0);
    ok =
        ok && cycle.analysis_of_def[3] == word_t::make_linear_transformation(0);
    morserelay_fact(ok,
                    "the three-cycle round the battery closes MIXED(0) all "
                    "around -- one late DASH ride needs the full closure",
                    total, failed);
    morserelay_fact(
        morserelay_lattice_t::make_oracle(args, seeds).analysis_of_def ==
            cycle.analysis_of_def,
        "the criterion on the cycle: the eager walk and the "
        "sweep land the identical three words",
        total, failed);
  }

  { // ( 4 ) the echo loop + the split cord
    const std::vector<std::vector<uintlen_t>> rows{{1}, {0}};
    const auto args = make_basic_forest<version_t{}>(rows);
    const std::vector<word_t> seeds{word_t::make_value_alias(1),
                                    word_t::make_value_alias(0)};
    const morserelay_lattice_t echo = morserelay_lattice_t::make(args, seeds);
    morserelay_fact(echo.analysis_of_def[0] == word_t::make_dependent_const() &&
                        echo.analysis_of_def[1] ==
                            word_t::make_dependent_const(),
                    "the echo loop ( two cords into each other, no battery "
                    "anywhere ) folds to the dependent hum",
                    total, failed);
    const std::vector<std::vector<uintlen_t>> rows2{{}, {0, 1}};
    const auto args2 = make_basic_forest<version_t{}>(rows2);
    const std::vector<word_t> seeds2{word_t::make_impure(),
                                     word_t::make_value_alias(0)};
    const morserelay_lattice_t split =
        morserelay_lattice_t::make(args2, seeds2);
    morserelay_fact(split.analysis_of_def[1] == word_t::make_uninitialized(),
                    "the split cord ( a repeat wired to two args ) answers "
                    "the UNINIT word -- the 1-arg copy contract",
                    total, failed);
  }

  { // ( 5 ) the HUD seat
    auto hud = mjz::bstr_ns::format_ns::format(
        mjz::bstr_ns::format_ns::fmt_litteral_ns::operator_fmt<
            version_t{}, "relay {} stations {} cords {} live">(),
        12, 14, 10);
    const std::string flat(hud.data(), hud.data() + hud.length());
    morserelay_fact(flat == "relay 12 stations 14 cords 10 live",
                    "the byte_str HUD renders 'relay 12 stations 14 cords "
                    "10 live' on the operator's strip",
                    total, failed);
  }

  { // ( 6 ) the self-fuzz : the handbook sweep + the cascade differential
    uint64_t state = 0x9e3779b97f4a7c15ULL;
    uintlen_t checks = 0;
    uintlen_t fails = 0;
    for (int a = 0; a < 8; ++a)
      for (int b = 0; b < 8; ++b) {
        const op_t got = word_t::join_op(op_t(a), op_t(b));
        fails += uintlen_t(got != morserelay_join_expect(op_t(a), op_t(b)));
        fails += uintlen_t(word_t::join_op(op_t(b), op_t(a)) != got);
        ++checks;
        ++checks;
        for (int c = 0; c < 8; ++c)
          fails += uintlen_t(
              word_t::join_op(word_t::join_op(op_t(a), op_t(b)), op_t(c)) !=
              word_t::join_op(op_t(a), word_t::join_op(op_t(b), op_t(c))));
        ++checks;
      }
    for (uintlen_t draw = 0; draw < 150; ++draw) {
      const uintlen_t n = 2 + uintlen_t(morserelay_lcg(state) % 12);
      const bool acyclic = (morserelay_lcg(state) % 100) < 80;
      std::vector<std::vector<uintlen_t>> rows(n);
      for (uintlen_t d = 0; d < n; ++d) {
        const uintlen_t argc =
            acyclic && !d ? uintlen_t{} : uintlen_t(morserelay_lcg(state) % 5);
        for (uintlen_t a = 0; a < argc; ++a)
          rows[size_t(d)].push_back(acyclic
                                        ? uintlen_t(morserelay_lcg(state) % d)
                                        : uintlen_t(morserelay_lcg(state) % n));
      }
      const auto args = make_basic_forest<version_t{}>(rows);
      std::vector<word_t> seeds(n);
      for (uintlen_t d = 0; d < n; ++d) {
        if (rows[size_t(d)].empty()) {
          switch (morserelay_lcg(state) % 4) {
          case 0:
            seeds[size_t(d)] =
                word_t::make_const(1 + morserelay_lcg(state) % 8);
            break;
          case 1:
            seeds[size_t(d)] = word_t::make_impure();
            break;
          case 2:
            seeds[size_t(d)] = word_t::make_uninitialized();
            break;
          default:
            seeds[size_t(d)] = word_t::make_value_alias(d);
            break;
          }
          continue;
        }
        switch (morserelay_lcg(state) % 8) {
        case 0:
          seeds[size_t(d)] = rows[size_t(d)].size() == 1
                                 ? word_t::make_value_alias(rows[size_t(d)][0])
                                 : word_t::make_args_only_added();
          break;
        case 1:
          seeds[size_t(d)] = word_t::make_select_merge(
              acyclic ? uintlen_t(morserelay_lcg(state) % (d + 1))
                      : uintlen_t(morserelay_lcg(state) % n));
          break;
        case 2:
          seeds[size_t(d)] = word_t::make_args_only_added();
          break;
        case 3:
          seeds[size_t(d)] = word_t::make_args_mult_by_consts();
          break;
        case 4:
          seeds[size_t(d)] = word_t::make_linear_transformation();
          break;
        case 5:
          seeds[size_t(d)] = word_t::make_polynomial();
          break;
        case 6:
          seeds[size_t(d)] = word_t::make_general_pure_function();
          break;
        default:
          seeds[size_t(d)] = word_t::make_const(1 + morserelay_lcg(state) % 8);
          break;
        }
      }
      const morserelay_lattice_t board =
          morserelay_lattice_t::make(args, seeds);
      const std::vector<uintlen_t> idoms = morserelay_dom_oracle(args, seeds);
      const std::vector<word_t> want =
          morserelay_brute_words(args, seeds, idoms);
      for (uintlen_t d = 0; d < n; ++d) {
        fails += uintlen_t(board.analysis_of_def[size_t(d)] != want[size_t(d)]);
        ++checks;
      }
      fails += uintlen_t(
          morserelay_lattice_t::make_oracle(args, seeds).analysis_of_def !=
          board.analysis_of_def);
      ++checks;
      const std::vector<uintlen_t> lib_idoms =
          calculate_dominators_from_entries<version_t{}>(
              board.imidiate_dependants_of_def.node_index_range() |
                  std::views::filter([&board](uintlen_t def) noexcept {
                    return board.analysis_of_def[size_t(def)].is_impure();
                  }),
              board.imidiate_dependants_of_def);
      for (uintlen_t d = 0; d < n; ++d) {
        fails += uintlen_t(lib_idoms[size_t(d)] != idoms[size_t(d)]);
        ++checks;
      }
      const std::vector<uintlen_t> depths = morserelay_depth_of(idoms);
      for (uintlen_t d = 0; d < n; ++d) {
        if (idoms[size_t(d)] == uintlen_t(-1))
          continue;
        fails += uintlen_t(board.dominance_depth()[size_t(d)] !=
                           depths[size_t(d)] + 1);
        ++checks;
      }
      {
        morserelay_lattice_t probe = board;
        fails += uintlen_t(probe.update_operation_oracle() != 0);
        ++checks;
        morserelay_lattice_t second = board;
        second.update_all_copy_targets();
        fails += uintlen_t(second.analysis_of_def != board.analysis_of_def);
        ++checks;
      }
      {
        morserelay_lattice_t base =
            morserelay_lattice_t::make_copy_targets(args, seeds);
        const std::vector<word_t> staged = base.analysis_of_def;
        morserelay_lattice_t twin = base;
        const uintlen_t sweep_count = base.update_operations();
        const uintlen_t eager_count = twin.update_operation_oracle();
        uintlen_t staged_diff = 0;
        for (uintlen_t d = 0; d < n; ++d)
          staged_diff += uintlen_t(twin.analysis_of_def[size_t(d)].op() !=
                                   staged[size_t(d)].op());
        fails +=
            uintlen_t(sweep_count != eager_count || sweep_count != staged_diff);
        ++checks;
      }
    }
    std::printf("self-fuzz: %u checks, %u fails\n", unsigned(checks),
                unsigned(fails));
    failed += fails != 0;
  }

  std::printf("morserelay: %d facts, %d failed\n", total, failed);
  return failed == 0 ? 0 : 1;
}

inline void morserelay_pad(const std::string &line, std::string &out) {
  const uintlen_t len = uintlen_t(line.size());
  if (len > 80)
    out.append(line, 0, 80);
  else
    out += line;
  if (len < 80)
    out.append(80 - len, ' ');
  out += '\n';
}

inline void tui_morserelay_frame(uintlen_t frame, std::string &out) {
  out.clear();
  frame = frame % morserelay_frames;
  const std::string title =
      "THE MORSE RELAY  --  one message, twelve stations, one lattice";
  morserelay_pad(std::string(80, ' ').replace((80 - title.size()) / 2,
                                              title.size(), title),
                 out);
  morserelay_pad("", out);
  if (frame == 0) {
    morserelay_pad("  Night at the coast cascade. The office must get one",
                   out);
    morserelay_pad("  message down twelve relay stations before dawn. Every",
                   out);
    morserelay_pad("  relay stamps its line discipline on the signal, and",
                   out);
    morserelay_pad("  the arrival class is a lattice word of the repo's own",
                   out);
    morserelay_pad("  ssa_linear_analysis:  STATIC  DOT  DASH  MIXED  REPEAT",
                   out);
    morserelay_pad("  SWITCH  HARMONIC  GARBLE.  The relay handbook is the",
                   out);
    morserelay_pad("  join table: a repeat never changes the class it", out);
    morserelay_pad("  carries, dot+dash reads as one mixed line, and any", out);
    morserelay_pad("  switchboard past the trivial classes garbles. The", out);
    morserelay_pad("  operator keys the message, the board folds it --", out);
    morserelay_pad("  and the criterion asks that the eager oracle and the",
                   out);
    morserelay_pad("  sweep land the identical words.", out);
    morserelay_pad("", out);
  }
  if (frame == 1) {
    morserelay_pad("  the relay handbook ( def_t::join_op , the semilattice )",
                   out);
    morserelay_pad("", out);
    morserelay_pad(
        "     join( DOT , DASH )   = MIXED    the two disciplines mix", out);
    morserelay_pad("     join( MIXED, DOT )   = MIXED    the ladder max holds",
                   out);
    morserelay_pad(
        "     join( REPEAT, X )   = X        a repeat is transparent", out);
    morserelay_pad(
        "     join( STATIC, REPEAT)= STATIC   a copy of a const IS it", out);
    morserelay_pad("     join( SWITCH, DOT ) = GARBLE   a pick garbles past",
                   out);
    morserelay_pad("                                the trivial classes", out);
    morserelay_pad("     join( GARBLE, X )   = GARBLE   the top absorbs all",
                   out);
    morserelay_pad("", out);
    morserelay_pad("  the lattice: STATIC < DOT < DASH < MIXED < REPEAT <",
                   out);
    morserelay_pad("  SWITCH < HARMONIC < GARBLE  ( join_lattice folds the",
                   out);
    morserelay_pad("  8-bit mask through the 256-cell table -- same answers ).",
                   out);
    morserelay_pad("", out);
  }
  if (frame == 2) {
    morserelay_pad("  the cascade board ( every cord = one arg of one def ):",
                   out);
    morserelay_pad("     BATT  feeds KEY , DASH           MIX  feeds HARM",
                   out);
    morserelay_pad("     KEY  feeds MIX , SWBD , REP1     HARM feeds FAR", out);
    morserelay_pad("     DASH feeds MIX , SWBD            SWBD feeds FAR", out);
    morserelay_pad("     REP1 feeds REP2 , TAP            LONE feeds CAGE",
                   out);
    morserelay_pad("     REP2 feeds TAP", out);
    morserelay_pad("", out);
    morserelay_pad("  BATT is the impure noise floor. KEY keys dots, DASH",
                   out);
    morserelay_pad("  keys dashes. MIX carries both. SWBD picks between", out);
    morserelay_pad("  KEY and DASH. REP1 and REP2 are plain repeat cords,",
                   out);
    morserelay_pad("  TAP taps the repeat line, LONE is a const battery in",
                   out);
    morserelay_pad("  its booth, CAGE relays the lone const onward.", out);
    morserelay_pad("", out);
  }
  if (frame == 3) {
    morserelay_pad("  the battery's authority ( the dominators over the", out);
    morserelay_pad("  dependants CSR , the impure-only entry set ):", out);
    morserelay_pad("", out);
    morserelay_pad("     KEY  DASH  MIX  SWBD  FAR <- BATT   ( depth 2 )", out);
    morserelay_pad("     HARM <- MIX                      ( depth 3 )", out);
    morserelay_pad("     REP1 <- KEY                      ( depth 3 )", out);
    morserelay_pad("     REP2 TAP  <- REP1                ( depth 4 )", out);
    morserelay_pad("     LONE CAGE -- unvisited ( -1 ): no impure path", out);
    morserelay_pad("", out);
    morserelay_pad("  every word's target field IS its immediate dominator:",
                   out);
    morserelay_pad("  HARM's word rides MIX, REP2's rides REP1, and the", out);
    morserelay_pad("  booth pair never gets visited -- their words fold to",
                   out);
    morserelay_pad("  the const seats instead.", out);
    morserelay_pad("", out);
  }
  if (frame == 4) {
    morserelay_pad("  the words arrive ( make ( ) -- the sweep ):", out);
    morserelay_pad("", out);
    morserelay_pad("     BATT  STATIC                    ( the noise floor )",
                   out);
    morserelay_pad("     KEY   DOT(BATT)    DASH  DASH(BATT)", out);
    morserelay_pad("     MIX   MIXED(BATT)  SWBD  GARBLE(BATT)", out);
    morserelay_pad("     HARM  HARMONIC(MIX)  FAR  GARBLE(BATT)", out);
    morserelay_pad("     REP1  REPEAT(KEY)   REP2 REPEAT(KEY)", out);
    morserelay_pad("     TAP   DOT(KEY)  <- the target re-pointed through",
                   out);
    morserelay_pad("                         the repeat chain to the KEY", out);
    morserelay_pad("     LONE  CONST(7)      CAGE  DEP-CONST ( the hum )", out);
    morserelay_pad("", out);
    morserelay_pad("  ten live words: total_nonconst_count = 10.", out);
    morserelay_pad("", out);
  }
  if (frame == 5) {
    morserelay_pad("  the repeat relays and the compression ruling:", out);
    morserelay_pad("", out);
    morserelay_pad("     REP1 = copy( KEY )  -> REPEAT( KEY )   unchanged",
                   out);
    morserelay_pad("     REP2 = copy( REP1 ) -> REPEAT( KEY )   compressed:",
                   out);
    morserelay_pad("                            after the third pass no copy",
                   out);
    morserelay_pad("                            targets another copy", out);
    morserelay_pad("     TAP  rides REP1 as its idom , and the alias level",
                   out);
    morserelay_pad("           re-points TAP straight through the cord", out);
    morserelay_pad("           chain:  DOT( KEY )", out);
    morserelay_pad("", out);
    morserelay_pad("  a copy of an add keeps the copy op with the add as", out);
    morserelay_pad("  the target -- the op never adopts. And the split", out);
    morserelay_pad("  cord ( a repeat wired to two args ) answers the", out);
    morserelay_pad("  UNINIT word: the 1-arg copy contract.", out);
    morserelay_pad("", out);
  }
  if (frame == 6) {
    morserelay_pad("  the switchboard seat:", out);
    morserelay_pad("", out);
    morserelay_pad("     SWBD picks between the KEY ( dot ) and the DASH", out);
    morserelay_pad("     line. A pick past the trivial classes garbles:", out);
    morserelay_pad("         join( SWITCH , DOT ) = GARBLE", out);
    morserelay_pad("     and GARBLE rides the battery all the way to FAR --",
                   out);
    morserelay_pad("     the far end's word is GARBLE(BATT).", out);
    morserelay_pad("", out);
    morserelay_pad("     the switchboard feeding a repeat reads SWITCH: a",
                   out);
    morserelay_pad("     copy of a pick IS the pick. But the harmonic", out);
    morserelay_pad("     seat HARM rides MIX ( the mixed line ) and keeps",
                   out);
    morserelay_pad("     HARMONIC( MIX ): the distortion class survives one",
                   out);
    morserelay_pad("     provider hop.", out);
    morserelay_pad("", out);
  }
  if (frame == 7) {
    morserelay_pad("  the three-cycle seat ( the criterion's own board ):",
                   out);
    morserelay_pad("", out);
    morserelay_pad("     three stations round the battery , each reading the",
                   out);
    morserelay_pad("     battery and the next one around: DOT , DOT , DASH.",
                   out);
    morserelay_pad("", out);
    morserelay_pad("     the sweep closes MIXED(0) all around -- the late",
                   out);
    morserelay_pad("     DASH only arrives through the full closure , and a",
                   out);
    morserelay_pad("     one-sweep local join can NOT close it.", out);
    morserelay_pad("     THE CRITERION:  make_oracle ( ) == make ( ) --", out);
    morserelay_pad("     the eager walk and the sweep land the identical", out);
    morserelay_pad("     three words, cycles included.", out);
    morserelay_pad("", out);
  }
  if (frame == 8) {
    morserelay_pad("  the echo loop ( the degenerate cord pair ):", out);
    morserelay_pad("", out);
    morserelay_pad("     two cords wired into each other , no battery", out);
    morserelay_pad("     anywhere on the board:", out);
    morserelay_pad("", out);
    morserelay_pad("         E1 = copy( E2 )    E2 = copy( E1 )", out);
    morserelay_pad("", out);
    morserelay_pad("     the chain never leaves the copies -- a degenerate",
                   out);
    morserelay_pad("     impure-free loop -- and both words fold to the", out);
    morserelay_pad("     DEPENDENT-CONST hum: no noise , no source , just",
                   out);
    morserelay_pad("     the constant the line reads as.", out);
    morserelay_pad("     the operator hears it as a flat tone at midnight.",
                   out);
    morserelay_pad("", out);
  }
  if (frame == 9) {
    morserelay_pad("  the split cord:", out);
    morserelay_pad("", out);
    morserelay_pad("     a repeat relay wired to two args at once:", out);
    morserelay_pad("         S = copy( BATT , S )   -- the second arg is its",
                   out);
    morserelay_pad("                                own self-loop", out);
    morserelay_pad("     the word answers UNINIT -- the 1-arg copy", out);
    morserelay_pad("     contract: a copy with more than one arg is the", out);
    morserelay_pad("     uninitialized word , and the idom anchor alone", out);
    morserelay_pad("     can not save it.", out);
    morserelay_pad("", out);
    morserelay_pad("     the tape prints the verdict: UNINIT words carry no",
                   out);
    morserelay_pad("     class at all -- the line must be rewired by hand.",
                   out);
    morserelay_pad("", out);
  }
  if (frame == 10) {
    morserelay_pad(
        "  +------------------------------------------------------------+",
        out);
    morserelay_pad(
        "  |  THE MESSAGE ARRIVES :  GARBLE ( BATT )  AT THE FAR END   |", out);
    morserelay_pad(
        "  +------------------------------------------------------------+",
        out);
    morserelay_pad("", out);
    morserelay_pad("  the night's verdict, from the tape:", out);
    morserelay_pad("     dot + dash = MIXED            a clean mixed line",
                   out);
    morserelay_pad("     the pick at SWBD = GARBLE     the switchboard's toll",
                   out);
    morserelay_pad("     repeats never change a class   the cords held fast",
                   out);
    morserelay_pad("     the echo booth hums DEP-CONST the unvisited pair",
                   out);
    morserelay_pad("", out);
    morserelay_pad("  the operator re-keys the pick as a straight repeat and",
                   out);
    morserelay_pad("  the far end reads MIXED -- the message lands clean.",
                   out);
    morserelay_pad("  dawn shift takes over the board.", out);
  }
  if (frame == 11) {
    morserelay_pad(
        "  +------------------------------------------------------------+",
        out);
    morserelay_pad(
        "  |  THE MORSE RELAY  --  the night cascade , closed out      |", out);
    morserelay_pad(
        "  +------------------------------------------------------------+",
        out);
    morserelay_pad("", out);
    morserelay_pad("  driven faces : def_linear_analysis_result_t :: make /",
                   out);
    morserelay_pad("  make_oracle / make_copy_targets / update_operations /",
                   out);
    morserelay_pad("  update_operation_oracle / update_all_copy_targets /",
                   out);
    morserelay_pad("  dominance_depth / total_nonconst_count / join_op /", out);
    morserelay_pad("  join_lattice + calculate_dominators_from_entries ( the",
                   out);
    morserelay_pad("  impure-only entry set ) + the byte_str HUD.", out);
    morserelay_pad("", out);
    morserelay_pad("  31 pinned facts. self-fuzz : the 64-pair + 512-triple",
                   out);
    morserelay_pad("  handbook sweep , then 150 cascade draws x ( the brute",
                   out);
    morserelay_pad("  jacobi words + the criterion + the dom wiring + the",
                   out);
    morserelay_pad("  depths + the no-ops + the counts ) -- 0 fails.", out);
  }
  const char *phase[12] = {
      "the office wakes. one message, twelve stations, one lattice.",
      "the handbook: the join table every operator learns by lamp.",
      "the board: 12 stations, 14 cords -- the cascade is wired.",
      "the battery's authority: every word's target is its idom.",
      "the words arrive: DOT, DASH, MIXED, GARBLE down the line.",
      "the repeats: cords compress, every copy targets a non-copy.",
      "the switchboard picks -- and the pick garbles past trivial.",
      "the three-cycle closes MIXED all around: the criterion seat.",
      "the echo loop: no battery, no noise -- the dependent hum.",
      "the split cord: two args on a repeat answer UNINIT.",
      "the far end reads GARBLE; re-keyed, the message lands MIXED.",
      "dawn. the cascade closed: facts pinned, fuzz green."};
  morserelay_pad(std::string("  ") + phase[frame], out);
  morserelay_pad("", out);
  while (out.size() < 24 * 81)
    morserelay_pad("", out);
  out.resize(24 * 81);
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
run_test_graph_users_tui_wonder_comp_agent_c_usage_morserelay(int argc,
                                                              char **argv) {
  (void)argc;
  (void)argv;
  return run_morserelay();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_TUI_agent_c_morserelay_FILE_
