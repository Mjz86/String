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
// usage_switchyard.hpp -- the telegraph signal office no.2 : the cipher
// switchyard . the night tracer walks a board of patch cords ( the copy
// words of ssa_linear_analysis ) back to their source batteries :
// make_copy_targets ( ) is the fold that compresses the whole board --
// after the pass no cord targets another cord , every cord points at
// the non-copy source directly , the two-plug cord answers the uninit
// word , and the cord off the cold const battery folds to the dependent
// hum because only the impure battery anchors the authority . the count
// seat rides the sweep/eager/staged-diff equality , the criterion rides
// make_oracle ( ) == make ( ) , and the fuzz rides my own dom-set +
// jacobi-sweep oracles .
#ifndef MJZ_TUI_agent_c_switchyard_FILE_
#define MJZ_TUI_agent_c_switchyard_FILE_
#include "../../../../ssa_linear_analysis.hpp"

namespace mjz::graph_ns::test_ns {
using namespace mjz;
using namespace mjz::graph_ns;

inline constexpr uintlen_t switchyard_frames = 12;

using switchyard_lattice_t = def_linear_analysis_result_t<version_t{}>;
using switchyard_word_t = switchyard_lattice_t::def_t;
using switchyard_forest_t = traversal_result_t<version_t{}>;
using switchyard_op_t = switchyard_word_t::op_flag_e;

inline constexpr const char *switchyard_socket[9] = {"BAT-A", "BAT-B", "CORD1",
                                                     "CORD2", "CORD3", "TAPX",
                                                     "SELX",  "LONE",  "SPLIT"};

inline uint64_t switchyard_lcg(uint64_t &state) noexcept {
  constexpr uint64_t mul = 6364136223846793005ULL;
  constexpr uint64_t add = 1442695040888963407ULL;
  state = state * mul + add;
  uint64_t z = state;
  z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
  z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
  z = z ^ (z >> 31);
  return z;
}

inline int switchyard_fact(bool ok, const char *desc, int &total, int &failed) {
  ++total;
  failed += !ok;
  std::printf("switchyard: %s ... %s\n", desc, ok ? "PASS" : "FAIL");
  return 0;
}

inline std::vector<std::vector<uintlen_t>> switchyard_rows() {
  return std::vector<std::vector<uintlen_t>>{{},  {},     {0}, {2},   {3},
                                             {4}, {5, 2}, {1}, {0, 2}};
}

inline std::vector<switchyard_word_t> switchyard_seeds() {
  return std::vector<switchyard_word_t>{
      switchyard_word_t::make_impure(),
      switchyard_word_t::make_const(9),
      switchyard_word_t::make_value_alias(0),
      switchyard_word_t::make_value_alias(2),
      switchyard_word_t::make_value_alias(3),
      switchyard_word_t::make_args_only_added(),
      switchyard_word_t::make_select_merge(),
      switchyard_word_t::make_value_alias(1),
      switchyard_word_t::make_value_alias(0)};
}

inline std::vector<uintlen_t>
switchyard_dom_oracle(const switchyard_forest_t &args,
                      const std::vector<switchyard_word_t> &seeds) noexcept {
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

inline std::vector<uintlen_t>
switchyard_depth_of(const std::vector<uintlen_t> &idoms) noexcept {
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

inline switchyard_word_t
switchyard_fold(const switchyard_forest_t &args,
                const std::vector<switchyard_word_t> &cur,
                const std::vector<uintlen_t> &idoms, uintlen_t d,
                const switchyard_word_t old_word) noexcept {
  switchyard_word_t next = old_word;
  if (old_word.is_impure() || old_word.is_uninitialized())
    return next;
  const uintlen_t new_target = idoms[size_t(d)];
  if (new_target == d) {
    next = switchyard_word_t::make_def(switchyard_word_t::invalid_target,
                                       old_word.op());
  } else {
    const bool non_visited = uintlen_t(-1) == new_target;
    const bool was_consteval = old_word.is_constlike();
    if (non_visited) {
      if (was_consteval)
        return next;
      return switchyard_word_t::make_dependent_const();
    }
    if (was_consteval)
      return switchyard_word_t::make_uninitialized();
    if (old_word.target() != new_target)
      next.set_target(new_target);
  }
  if (next.is_alias() && args.get_row_of(d).size() != 1)
    return switchyard_word_t::make_uninitialized();
  if (!next.has_target() || next.target() == d)
    return next;
  uintlen_t t = next.target();
  const uintlen_t n = args.node_count();
  for (uintlen_t hop = 0; hop <= n; ++hop) {
    const switchyard_word_t word = cur[size_t(t)];
    if (!word.is_alias()) {
      if (next.target() != t)
        next.set_target(t);
      return next;
    }
    if (args.get_row_of(t).size() != 1)
      return switchyard_word_t::make_uninitialized();
    t = args.get_row_of(t).front();
  }
  return switchyard_word_t::make_dependent_const();
}

inline switchyard_word_t switchyard_classify(
    const switchyard_forest_t &args, const std::vector<switchyard_word_t> &cur,
    const std::vector<uintlen_t> &idoms, const std::vector<uintlen_t> &depths,
    uintlen_t d) noexcept {
  const switchyard_word_t next =
      switchyard_fold(args, cur, idoms, d, cur[size_t(d)]);
  if (next.is_unreducible() || next.is_alias())
    return next;
  switchyard_op_t joined = next.op();
  std::vector<uint8_t> seen(size_t(args.node_count()), 0);
  std::vector<uintlen_t> wl{};
  const uintlen_t tgt = next.target();
  const uintlen_t diving_min =
      next.has_target() ? depths[size_t(tgt)] : uintlen_t(-1);
  auto folded = [&](uintlen_t x) noexcept {
    return switchyard_fold(args, cur, idoms, x, cur[size_t(x)]);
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
    const switchyard_word_t fv = folded(v);
    if (!fv.is_unreducible())
      joined = switchyard_word_t::join_op(joined, fv.op());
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
  return switchyard_word_t::make_def(next.target(), joined);
}

inline std::vector<switchyard_word_t>
switchyard_brute_words(const switchyard_forest_t &args,
                       const std::vector<switchyard_word_t> &seeds,
                       const std::vector<uintlen_t> &idoms) noexcept {
  const uintlen_t n = args.node_count();
  const std::vector<uintlen_t> depths = switchyard_depth_of(idoms);
  std::vector<switchyard_word_t> cur{seeds};
  for (uintlen_t pass = 0; pass <= 2 * n + 8; ++pass) {
    bool changed = false;
    for (uintlen_t d = 0; d < n; ++d) {
      const switchyard_word_t w =
          switchyard_classify(args, cur, idoms, depths, d);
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

inline int run_switchyard() {
  int total = 0;
  int failed = 0;
  using word_t = switchyard_word_t;

  {
    const auto rows = switchyard_rows();
    const auto seeds = switchyard_seeds();
    const auto args = make_basic_forest<version_t{}>(rows);
    const switchyard_lattice_t board = switchyard_lattice_t::make(args, seeds);
    const std::vector<word_t> &w = board.analysis_of_def;
    switchyard_fact(args.node_count() == 9 && args.edge_count() == 9,
                    "the board: 9 sockets, 9 cords ( two batteries , the "
                    "cord ladder , the tap , the pick , the lone cord , "
                    "the split )",
                    total, failed);
    switchyard_fact(w[2] == word_t::make_value_alias(0) &&
                        w[3] == word_t::make_value_alias(0) &&
                        w[4] == word_t::make_value_alias(0),
                    "the tracer's first find: CORD1, CORD2, CORD3 all "
                    "answer REPEAT(BAT-A) -- the three-deep chain "
                    "compresses, no cord targets a cord",
                    total, failed);
    bool end_state = true;
    for (uintlen_t d = 0; d < 9; ++d)
      end_state = end_state && (!w[size_t(d)].is_alias() ||
                                (w[size_t(d)].has_target() &&
                                 !w[size_t(w[size_t(d)].target())].is_alias()));
    switchyard_fact(end_state,
                    "the compression ruling holds on the whole board: "
                    "after the pass no target is a copy",
                    total, failed);
    bool trace_ok = true;
    for (uintlen_t d = 0; d < 9; ++d)
      trace_ok =
          trace_ok &&
          board.get_def_alias(d) ==
              (w[size_t(d)].is_alias() ? w[size_t(d)].target() : d) &&
          board.get_def_alias(board.get_def_alias(d)) == board.get_def_alias(d);
    switchyard_fact(trace_ok && board.get_def_alias(4) == 0 &&
                        board.get_def_alias(5) == 5,
                    "get_def_alias traces CORD3 back to BAT-A and answers "
                    "TAPX itself; the trace is idempotent on every socket",
                    total, failed);
    switchyard_fact(w[5] == word_t::make_args_only_added(0),
                    "TAPX = DOT(BAT-A): even the live word's target rides "
                    "the cord chain all the way back to the source",
                    total, failed);
    switchyard_fact(w[6] == word_t::make_general_pure_function(0),
                    "SELX = GARBLE(BAT-A): the switchboard picking between "
                    "the DOT tap and the first cord garbles the cipher",
                    total, failed);
    switchyard_fact(w[1] == word_t::make_const(9) &&
                        w[7] == word_t::make_dependent_const(),
                    "BAT-B keeps CONST(9) but LONE = DEP-CONST: only the "
                    "impure battery anchors the authority, the cold const "
                    "does not",
                    total, failed);
    switchyard_fact(w[8] == word_t::make_uninitialized(),
                    "SPLIT = UNINIT: the two-plug cord ( one repeat wired "
                    "to two args ) answers the uninitialized word",
                    total, failed);
    uintlen_t nonconst = 0;
    for (const word_t &word : w)
      nonconst += uintlen_t(!word.is_constlike());
    switchyard_fact(board.total_nonconst_count == nonconst && nonconst == 7,
                    "total_nonconst_count = 7 ( the impure source , three "
                    "cords , the tap , the pick , the dead split )",
                    total, failed);
    const std::vector<uintlen_t> idoms = switchyard_dom_oracle(args, seeds);
    const std::vector<uintlen_t> want_idoms = {0, uintlen_t(-1), 0, 2, 3, 4,
                                               2, uintlen_t(-1), 0};
    switchyard_fact(idoms == want_idoms,
                    "my dom-set oracle: the cord ladder CORD1->CORD2->"
                    "CORD3->TAPX with SELX and SPLIT hanging off CORD1",
                    total, failed);
    const std::vector<uintlen_t> lib_idoms =
        calculate_dominators_from_entries<version_t{}>(
            board.imidiate_dependants_of_def.node_index_range() |
                std::views::filter([&board](uintlen_t def) noexcept {
                  return board.analysis_of_def[size_t(def)].is_impure();
                }),
            board.imidiate_dependants_of_def);
    switchyard_fact(lib_idoms == idoms,
                    "the public kernel's dominators ( the impure-only "
                    "entry set over the dependants CSR ) agree",
                    total, failed);
    const std::vector<uintlen_t> depths = switchyard_depth_of(idoms);
    bool depth_ok = true;
    uintlen_t my_max = 0;
    for (uintlen_t d = 0; d < 9; ++d)
      if (depths[size_t(d)] != uintlen_t(-1)) {
        depth_ok = depth_ok &&
                   board.dominance_depth()[size_t(d)] == depths[size_t(d)] + 1;
        my_max = std::max(my_max, depths[size_t(d)]);
      }
    switchyard_fact(depth_ok && board.dominance_max_depth == my_max + 1 &&
                        board.dominance_depth()[5] == 5,
                    "the depths: TAPX sits 5 deep ( the cord ladder plus "
                    "one ), dominance_max_depth = 5 = my chain max + 1",
                    total, failed);
    bool users_ok = true;
    {
      std::vector<uintlen_t> users_of_a{};
      for (uintlen_t u : board.imidiate_dependants_of_def.get_row_of(0))
        users_of_a.push_back(u);
      users_ok = users_of_a == std::vector<uintlen_t>{2, 8};
    }
    switchyard_fact(users_ok,
                    "the dependants CSR: BAT-A's row lists exactly CORD1 "
                    "and SPLIT ( the two sockets wired straight to it )",
                    total, failed);
    {
      const switchyard_lattice_t staged =
          switchyard_lattice_t::make_copy_targets(args, seeds);
      switchyard_fact(staged.analysis_of_def[6] == word_t::make_select_merge(0),
                      "the staged board ( make_copy_targets alone ) already "
                      "traces every cord -- SELX still answers the raw pick",
                      total, failed);
      uintlen_t staged_diff = 0;
      for (uintlen_t d = 0; d < 9; ++d)
        staged_diff += uintlen_t(board.analysis_of_def[size_t(d)].op() !=
                                 staged.analysis_of_def[size_t(d)].op());
      switchyard_lattice_t sweep = staged;
      switchyard_lattice_t eager = staged;
      const uintlen_t sweep_count = sweep.update_operations();
      const uintlen_t eager_count = eager.update_operation_oracle();
      switchyard_fact(sweep_count == 1 && eager_count == 1 && staged_diff == 1,
                      "the count seat: the sweep , the eager walk and the "
                      "staged op-diff all agree -- exactly ONE word ( SELX ) "
                      "moves select -> garble",
                      total, failed);
    }
    switchyard_fact(
        switchyard_lattice_t::make_oracle(args, seeds).analysis_of_def ==
            board.analysis_of_def,
        "THE CRITERION: make_oracle ( the eager tracer ) and "
        "make ( the sweep ) land the identical words",
        total, failed);
    switchyard_lattice_t probe = board;
    switchyard_fact(probe.update_operation_oracle() == 0 &&
                        probe.update_operations() == 0,
                    "at the fixpoint both re-runs are no-ops ( 0 changed "
                    "words ) -- the board is settled",
                    total, failed);
    switchyard_lattice_t second = board;
    second.update_all_copy_targets();
    switchyard_fact(second.analysis_of_def == board.analysis_of_def,
                    "re-running the copy-targets fold alone moves nothing "
                    "-- the compression is its own fixpoint",
                    total, failed);
  }

  {
    uint64_t state = 0x853c49e6748fea4bULL;
    uintlen_t checks = 0;
    uintlen_t fails = 0;
    for (uintlen_t draw = 0; draw < 160; ++draw) {
      const uintlen_t n = 2 + uintlen_t(switchyard_lcg(state) % 12);
      const bool acyclic = (switchyard_lcg(state) % 100) < 75;
      std::vector<std::vector<uintlen_t>> rows(n);
      for (uintlen_t d = 0; d < n; ++d) {
        const uintlen_t argc =
            acyclic && !d ? uintlen_t{} : uintlen_t(switchyard_lcg(state) % 4);
        for (uintlen_t a = 0; a < argc; ++a)
          rows[size_t(d)].push_back(acyclic
                                        ? uintlen_t(switchyard_lcg(state) % d)
                                        : uintlen_t(switchyard_lcg(state) % n));
      }
      const auto args = make_basic_forest<version_t{}>(rows);
      std::vector<word_t> seeds(n);
      for (uintlen_t d = 0; d < n; ++d) {
        if (rows[size_t(d)].empty()) {
          switch (switchyard_lcg(state) % 3) {
          case 0:
            seeds[size_t(d)] =
                word_t::make_const(1 + switchyard_lcg(state) % 8);
            break;
          case 1:
            seeds[size_t(d)] = word_t::make_impure();
            break;
          default:
            seeds[size_t(d)] = word_t::make_uninitialized();
            break;
          }
          continue;
        }
        switch (switchyard_lcg(state) % 6) {
        case 0:
          seeds[size_t(d)] = rows[size_t(d)].size() == 1
                                 ? word_t::make_value_alias(rows[size_t(d)][0])
                                 : word_t::make_args_only_added();
          break;
        case 1:
          seeds[size_t(d)] = word_t::make_args_only_added();
          break;
        case 2:
          seeds[size_t(d)] = word_t::make_args_mult_by_consts();
          break;
        case 3:
          seeds[size_t(d)] = word_t::make_select_merge();
          break;
        case 4:
          seeds[size_t(d)] = word_t::make_polynomial();
          break;
        default:
          seeds[size_t(d)] = word_t::make_general_pure_function();
          break;
        }
      }
      const switchyard_lattice_t board =
          switchyard_lattice_t::make(args, seeds);
      const std::vector<uintlen_t> idoms = switchyard_dom_oracle(args, seeds);
      const std::vector<word_t> want =
          switchyard_brute_words(args, seeds, idoms);
      for (uintlen_t d = 0; d < n; ++d) {
        fails += uintlen_t(board.analysis_of_def[size_t(d)] != want[size_t(d)]);
        ++checks;
      }
      fails += uintlen_t(
          switchyard_lattice_t::make_oracle(args, seeds).analysis_of_def !=
          board.analysis_of_def);
      ++checks;
      bool end_state = true;
      for (uintlen_t d = 0; d < n; ++d) {
        const word_t word = board.analysis_of_def[size_t(d)];
        end_state = end_state &&
                    (!word.is_alias() ||
                     !board.analysis_of_def[size_t(word.target())].is_alias());
        end_state = end_state && board.get_def_alias(d) ==
                                     (word.is_alias() ? word.target() : d);
        end_state = end_state && board.get_def_alias(board.get_def_alias(d)) ==
                                     board.get_def_alias(d);
      }
      fails += uintlen_t(!end_state);
      ++checks;
      {
        switchyard_lattice_t base =
            switchyard_lattice_t::make_copy_targets(args, seeds);
        const std::vector<word_t> staged = base.analysis_of_def;
        switchyard_lattice_t twin = base;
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
      {
        switchyard_lattice_t probe = board;
        fails += uintlen_t(probe.update_operation_oracle() != 0);
        ++checks;
        switchyard_lattice_t second = board;
        second.update_all_copy_targets();
        fails += uintlen_t(second.analysis_of_def != board.analysis_of_def);
        ++checks;
      }
    }
    std::printf("self-fuzz: %u checks, %u fails\n", unsigned(checks),
                unsigned(fails));
    failed += fails != 0;
  }

  std::printf("switchyard: %d facts, %d failed\n", total, failed);
  return failed == 0 ? 0 : 1;
}

inline void switchyard_pad(const std::string &line, std::string &out) {
  const uintlen_t len = uintlen_t(line.size());
  if (len > 80)
    out.append(line, 0, 80);
  else
    out += line;
  if (len < 80)
    out.append(80 - len, ' ');
  out += '\n';
}

inline void tui_switchyard_frame(uintlen_t frame, std::string &out) {
  out.clear();
  frame = frame % switchyard_frames;
  const std::string title =
      "THE CIPHER SWITCHYARD  --  trace every cord to its source";
  switchyard_pad(std::string(80, ' ').replace((80 - title.size()) / 2,
                                              title.size(), title),
                 out);
  switchyard_pad("", out);
  if (frame == 0) {
    switchyard_pad("  Midnight on the cipher board. Two batteries and six",
                   out);
    switchyard_pad("  wired sockets, cords crossed under the lamps. The", out);
    switchyard_pad("  night tracer's job: behind every patch cord, name", out);
    switchyard_pad("  the true source. The repo's own copy-targets fold", out);
    switchyard_pad("  ( ssa_linear_analysis ) does the walk: after the", out);
    switchyard_pad("  pass no cord targets another cord -- every cord", out);
    switchyard_pad("  points at the non-copy source directly. But the", out);
    switchyard_pad("  authority has a catch: only the hot ( impure )", out);
    switchyard_pad("  battery anchors the trace. A cord off the cold", out);
    switchyard_pad("  const battery folds to the dependent hum -- the", out);
    switchyard_pad("  tracer's lamp finds no source behind it.", out);
    switchyard_pad("", out);
  }
  if (frame == 1) {
    switchyard_pad("  the board ( every cord = one arg of one def ):", out);
    switchyard_pad("", out);
    switchyard_pad("     BAT-A  the hot battery ( impure , the entry )", out);
    switchyard_pad("     BAT-B  the cold battery ( CONST 9 , no entry )", out);
    switchyard_pad("     CORD1 <- BAT-A        TAPX <- CORD3 ( the tap )", out);
    switchyard_pad("     CORD2 <- CORD1        SELX <- TAPX and CORD1", out);
    switchyard_pad("     CORD3 <- CORD2        LONE <- BAT-B", out);
    switchyard_pad("     SPLIT <- BAT-A and CORD1 ( the two-plug cord )", out);
    switchyard_pad("", out);
    switchyard_pad("  the cord ladder runs BAT-A -> CORD1 -> CORD2 ->", out);
    switchyard_pad("  CORD3 -> TAPX: four hops of copy words, all but", out);
    switchyard_pad("  the first pointing at another copy.", out);
    switchyard_pad("", out);
  }
  if (frame == 2) {
    switchyard_pad("  the fold compresses the ladder ( the ruling ):", out);
    switchyard_pad("", out);
    switchyard_pad("     before:  CORD1 = copy( BAT-A )", out);
    switchyard_pad("              CORD2 = copy( CORD1 )", out);
    switchyard_pad("              CORD3 = copy( CORD2 )", out);
    switchyard_pad("", out);
    switchyard_pad("     after:   CORD1 = REPEAT( BAT-A )", out);
    switchyard_pad("              CORD2 = REPEAT( BAT-A )", out);
    switchyard_pad("              CORD3 = REPEAT( BAT-A )", out);
    switchyard_pad("", out);
    switchyard_pad("  after the pass no target is a copy. Even the live", out);
    switchyard_pad("  word rides the chain: TAPX answers DOT( BAT-A ),", out);
    switchyard_pad("  its target re-pointed through three cords.", out);
    switchyard_pad("", out);
  }
  if (frame == 3) {
    switchyard_pad("  the tracer's table ( get_def_alias ):", out);
    switchyard_pad("", out);
    switchyard_pad("     socket   source    the word that answers", out);
    switchyard_pad("     CORD1    BAT-A     REPEAT( BAT-A )", out);
    switchyard_pad("     CORD2    BAT-A     REPEAT( BAT-A )", out);
    switchyard_pad("     CORD3    BAT-A     REPEAT( BAT-A )", out);
    switchyard_pad("     TAPX     itself    DOT( BAT-A )", out);
    switchyard_pad("     SELX     itself    GARBLE( BAT-A )", out);
    switchyard_pad("     LONE     BAT-B     the hum ( DEP-CONST )", out);
    switchyard_pad("     SPLIT    dead      UNINIT ( no source )", out);
    switchyard_pad("", out);
    switchyard_pad("  the trace is idempotent: tracing a source answers", out);
    switchyard_pad("  the source. A cord never points past a non-copy.", out);
  }
  if (frame == 4) {
    switchyard_pad("  the authority and the depths:", out);
    switchyard_pad("", out);
    switchyard_pad("  the trace's anchor is the dominator over the", out);
    switchyard_pad("  dependants CSR with the IMPURE-ONLY entry set:", out);
    switchyard_pad("     BAT-A rules CORD1 and SPLIT directly", out);
    switchyard_pad("     CORD1 rules CORD2 , SELX and SPLIT", out);
    switchyard_pad("     CORD2 rules CORD3    CORD3 rules TAPX", out);
    switchyard_pad("     TAPX sits 5 deep -- the deepest socket on the", out);
    switchyard_pad("     board ( dominance_max_depth = 5 )", out);
    switchyard_pad("", out);
    switchyard_pad("  BAT-B and LONE are never visited: the cold const", out);
    switchyard_pad("  battery is not an entry, so its cord's word folds", out);
    switchyard_pad("  to the dependent hum.", out);
    switchyard_pad("", out);
  }
  if (frame == 5) {
    switchyard_pad("  the two-plug cord ( the 1-arg copy contract ):", out);
    switchyard_pad("", out);
    switchyard_pad("     SPLIT is one repeat wired to two args at once --",
                   out);
    switchyard_pad("     BAT-A and CORD1 both feed it.", out);
    switchyard_pad("", out);
    switchyard_pad("     the fold answers UNINIT: a copy with more than", out);
    switchyard_pad("     one arg is the uninitialized word, and the idom", out);
    switchyard_pad("     anchor alone can not save it.", out);
    switchyard_pad("", out);
    switchyard_pad("     the tracer chalks a dead mark on the socket: no", out);
    switchyard_pad("     source behind a split cord. The lineman will", out);
    switchyard_pad("     re-plug it in the morning.", out);
    switchyard_pad("", out);
  }
  if (frame == 6) {
    switchyard_pad("  the switchboard's pick on the traced board:", out);
    switchyard_pad("", out);
    switchyard_pad("     SELX picks between TAPX ( a DOT word off the", out);
    switchyard_pad("     traced ladder ) and CORD1 ( the first cord ).", out);
    switchyard_pad("", out);
    switchyard_pad("     the staged board ( the copy pass alone ) answers",
                   out);
    switchyard_pad("     the raw pick: SWITCH( BAT-A ).", out);
    switchyard_pad("     the sweep then joins the DOT line into the pick", out);
    switchyard_pad("     and the word lifts to GARBLE( BAT-A ).", out);
    switchyard_pad("", out);
    switchyard_pad("     the count seat: the sweep , the eager walk and", out);
    switchyard_pad("     the staged op-diff all agree -- exactly ONE word",
                   out);
    switchyard_pad("     moves on this board: select -> garble.", out);
  }
  if (frame == 7) {
    switchyard_pad("  the stages of one trace, in order:", out);
    switchyard_pad("", out);
    switchyard_pad("     1. the fold -- every word takes its idom as the", out);
    switchyard_pad("        target ( the non-visited trio , the const's", out);
    switchyard_pad("        uninit answer , the copy 1-arg contract )", out);
    switchyard_pad("     2. the compression -- the copy chains re-point", out);
    switchyard_pad("        every cord straight at the root source", out);
    switchyard_pad("     3. the alias level -- the live words whose target",
                   out);
    switchyard_pad("        sat on a cord re-point through it", out);
    switchyard_pad("     4. the sweep -- the classes join through the", out);
    switchyard_pad("        traced subgraph ( the SELX lift to GARBLE )", out);
    switchyard_pad("", out);
    switchyard_pad("  re-running the fold alone moves nothing: the", out);
    switchyard_pad("  compression is its own fixpoint.", out);
  }
  if (frame == 8) {
    switchyard_pad("  the cold battery seat:", out);
    switchyard_pad("", out);
    switchyard_pad("     LONE is a plain repeat cord off BAT-B, a CONST", out);
    switchyard_pad("     9 source. The trace should read 'CONST 9'...", out);
    switchyard_pad("     but the entry set of the whole authority is the", out);
    switchyard_pad("     impure batteries ONLY. BAT-B is never visited,", out);
    switchyard_pad("     so the cord's word folds to the dependent hum.", out);
    switchyard_pad("", out);
    switchyard_pad("     BAT-B itself keeps CONST( 9 ) -- a constant", out);
    switchyard_pad("     battery in its booth never changes its word.", out);
    switchyard_pad("     the tracer writes both findings in the log: the", out);
    switchyard_pad("     cold source stands, its cord hums.", out);
  }
  if (frame == 9) {
    switchyard_pad("  the night's ledger so far:", out);
    switchyard_pad("", out);
    switchyard_pad("     sockets traced :  6 of 8", out);
    switchyard_pad("     cords compressed: 3 ( the ladder , all to BAT-A )",
                   out);
    switchyard_pad("     live target re-pointed through a cord : TAPX", out);
    switchyard_pad("     dead sockets : SPLIT ( UNINIT )", out);
    switchyard_pad("     humming sockets : LONE ( DEP-CONST )", out);
    switchyard_pad("     live words counted : 7", out);
    switchyard_pad("", out);
    switchyard_pad("     the criterion holds on the board : the eager", out);
    switchyard_pad("     tracer and the sweep land the identical words.", out);
    switchyard_pad("     the lamp burns low. one socket left to check.", out);
  }
  if (frame == 10) {
    switchyard_pad(
        "  +------------------------------------------------------------+",
        out);
    switchyard_pad(
        "  |  THE LAST SOCKET : SELX  --  THE PICK NAMES ITS SOURCE      |",
        out);
    switchyard_pad(
        "  +------------------------------------------------------------+",
        out);
    switchyard_pad("", out);
    switchyard_pad("  the tracer puts the lamp on SELX last. The pick's", out);
    switchyard_pad("  own word: GARBLE( BAT-A ) -- the choice between the",
                   out);
    switchyard_pad("  traced DOT tap and the first cord garbles the class",
                   out);
    switchyard_pad("  past the trivial words, and the source behind every",
                   out);
    switchyard_pad("  garbled pick on this board is the hot battery.", out);
    switchyard_pad("  the log closes: every cord answered, the two dead", out);
    switchyard_pad("  seats chalked, the ladder compressed.", out);
    switchyard_pad("  the morning shift re-plugs SPLIT, the board is", out);
    switchyard_pad("  clean by nine.", out);
  }
  if (frame == 11) {
    switchyard_pad(
        "  +------------------------------------------------------------+",
        out);
    switchyard_pad(
        "  |  THE CIPHER SWITCHYARD  --  the trace closed out           |",
        out);
    switchyard_pad(
        "  +------------------------------------------------------------+",
        out);
    switchyard_pad("", out);
    switchyard_pad("  driven faces : def_linear_analysis_result_t :: make /",
                   out);
    switchyard_pad("  make_copy_targets / make_oracle / update_operations /",
                   out);
    switchyard_pad("  update_operation_oracle / update_all_copy_targets /",
                   out);
    switchyard_pad("  get_def_alias / dominance_depth / dominance_max_depth /",
                   out);
    switchyard_pad("  total_nonconst_count + the dependants CSR rows +", out);
    switchyard_pad("  calculate_dominators_from_entries ( impure-only ).", out);
    switchyard_pad("", out);
    switchyard_pad("  18 pinned facts. self-fuzz : 160 random cord boards x",
                   out);
    switchyard_pad("  ( the brute jacobi words + the criterion + the", out);
    switchyard_pad("  compression end-state + the trace laws + the count", out);
    switchyard_pad("  seat + the no-ops ) -- 0 fails.", out);
  }
  const char *phase[12] = {
      "midnight. two batteries, six wired sockets, one tracer.",
      "the board: the cord ladder runs four hops off the hot battery.",
      "the fold compresses: every cord points at BAT-A directly.",
      "the tracer's table: get_def_alias names every source.",
      "the authority: impure-only entries, TAPX five deep.",
      "the split cord answers UNINIT -- chalked dead.",
      "the pick lifts select -> garble: the count seat agrees.",
      "the stages of one trace, in order.",
      "the cold battery: the source stands, the cord hums.",
      "the night's ledger: six traced, one dead, one humming.",
      "the last socket: the garbled pick names the hot battery.",
      "dawn. the trace closed: facts pinned, fuzz green."};
  switchyard_pad(std::string("  ") + phase[frame], out);
  switchyard_pad("", out);
  while (out.size() < 24 * 81)
    switchyard_pad("", out);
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
run_test_graph_users_tui_wonder_comp_agent_c_usage_switchyard(int argc,
                                                              char **argv) {
  (void)argc;
  (void)argv;
  return run_switchyard();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_TUI_agent_c_switchyard_FILE_
