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
// usage_contourloom.hpp -- THE CONTOUR LOOM ( the cartographer 's garret ,
// project one ) : the weaver 's relief map of the def-use province . every
// def is a survey point ; its lattice word ( target << 3 | op ) is its
// contour -- the target the reading-chain dominator ( the contour the
// point hangs from ) , the op the elevation band ( the sea floor ~ up to
// the sage summit ) . the sweep ( make ) and the eager oracle
// ( make_oracle ) must weave ONE cloth -- the criterion -- and the
// independent brute ( the removal-dominance idoms + the definition sweep )
// re-draws the whole relief from scratch .
#ifndef MJZ_SRC_TUI_WONDER_AGENT_D_contourloom_FILE_
#define MJZ_SRC_TUI_WONDER_AGENT_D_contourloom_FILE_
#include "../../../../ssa_linear_analysis.hpp"
#include "agent_d_common.hpp"

//
namespace mjz::graph_ns::test_ns {

using cl_draft_t = def_linear_analysis_result_t<version_t{}>;
using cl_def_t = cl_draft_t::def_t;
using cl_op_t = cl_def_t::op_flag_e;

/* the province : 12 survey points , 15 arg threads . the sea d0 feeds the
   first terrace , the fen gate , the channel and the wellspring ; the
   observatory d5 reads the saddle and the gate ; the harbor master d7
   reads the channel ; the north massif d8 reads the observatory and the
   harbor master ( the massif 's own band LIFTS into the sage band -- the
   glow ) ; the glacier chain d9 <- d10 closes the north . */
inline constexpr uintlen_t cl_points_v = 12;
inline const char *const cl_names_v[cl_points_v] = {
    "the sea",      "first terrace", "orchard slope", "the saddle",
    "the fen gate", "observatory",   "the channel",   "harbor master",
    "north massif", "glacier step",  "firn shelf",    "the wellspring"};
inline constexpr uintlen_t cl_seed_ops_v[cl_points_v] = {0, 1, 2, 3, 5, 7,
                                                         4, 7, 6, 1, 2, 0};
inline constexpr uintlen_t cl_arg_count_v[cl_points_v] = {0, 1, 1, 2, 1, 2,
                                                          1, 1, 2, 1, 2, 1};
inline const uintlen_t cl_args_v[15] = {0, 1, 1, 2, 0, 3, 4, 0,
                                        6, 5, 7, 8, 9, 9, 0};

inline std::vector<std::vector<uintlen_t>> cl_rows() {
  std::vector<std::vector<uintlen_t>> rows(cl_points_v);
  uintlen_t at = 0;
  for (uintlen_t d = 0; d < cl_points_v; d++)
    for (uintlen_t a = 0; a < cl_arg_count_v[d]; a++)
      rows[size_t(d)].push_back(cl_args_v[at++]);
  return rows;
}

inline std::vector<cl_def_t> cl_seeds() {
  std::vector<cl_def_t> seeds(cl_points_v);
  seeds[0] = cl_def_t::make_impure();
  for (uintlen_t d = 1; d < cl_points_v; d++)
    seeds[size_t(d)] = d == 6 ? cl_def_t::make_value_alias(0)
                       : d == 11
                           ? cl_def_t::make_const(4)
                           : cl_def_t::make_def(cl_def_t::invalid_target,
                                                cl_op_t(cl_seed_ops_v[d]));
  return seeds;
}

inline traversal_result_t<> cl_args() {
  return make_basic_forest<version_t{}>(cl_rows());
}

inline const char *cl_band_name(cl_op_t op) noexcept {
  switch (op) {
  case cl_op_t::impure_or_constlike_op:
    return "CONLIKE";
  case cl_op_t::args_only_added_op:
    return "ADDED";
  case cl_op_t::args_mult_by_consts_op:
    return "MULCN";
  case cl_op_t::linear_transformation_op:
    return "LINEAR";
  case cl_op_t::value_alias_op:
    return "ALIAS"; // the uninit spelling rides the frame side
  case cl_op_t::select_merge_op:
    return "SELECT";
  case cl_op_t::mul_by_nonconst_op:
    return "POLY";
  case cl_op_t::general_pure_function_op:
    return "SAGE";
  }
  return "?";
}

inline char cl_band_glyph(cl_op_t op) noexcept {
  switch (op) {
  case cl_op_t::impure_or_constlike_op:
    return '~';
  case cl_op_t::args_only_added_op:
    return '+';
  case cl_op_t::args_mult_by_consts_op:
    return '*';
  case cl_op_t::linear_transformation_op:
    return '/';
  case cl_op_t::value_alias_op:
    return '=';
  case cl_op_t::select_merge_op:
    return '?';
  case cl_op_t::mul_by_nonconst_op:
    return 'A';
  case cl_op_t::general_pure_function_op:
    return 'M';
  }
  return '?';
}

/* ------------------------------------------------------------------ the
   independent brute : the removal-dominance idoms ( x dominates v iff
   deleting x strands v off the entry coast ) + the definition sweep ( the
   fold + the subgraph join ) , re-written plain . */
inline std::vector<std::vector<uintlen_t>>
cl_users_of(const traversal_result_t<> &args) noexcept {
  const uintlen_t n = args.node_count();
  std::vector<std::vector<uintlen_t>> users(n);
  for (uintlen_t d = 0; d < n; d++)
    for (uintlen_t arg : args.get_row_of(d))
      users[size_t(arg)].push_back(d);
  return users;
}

inline bool cl_reach(const std::vector<std::vector<uintlen_t>> &users,
                     const std::vector<uintlen_t> &entries, uintlen_t banned,
                     uintlen_t want) noexcept {
  if (banned == want)
    return false;
  const uintlen_t n = uintlen_t(users.size());
  std::vector<uint8_t> seen(n, 0);
  std::vector<uintlen_t> stack{};
  for (uintlen_t e : entries) {
    if (e == banned)
      continue;
    if (!seen[size_t(e)]) {
      seen[size_t(e)] = 1;
      stack.push_back(e);
    }
  }
  while (!stack.empty()) {
    const uintlen_t v = stack.back();
    stack.pop_back();
    if (v == want)
      return true;
    for (uintlen_t u : users[size_t(v)]) {
      if (u == banned || seen[size_t(u)])
        continue;
      seen[size_t(u)] = 1;
      stack.push_back(u);
    }
  }
  return false;
}

inline std::vector<uintlen_t>
cl_brute_idoms(const traversal_result_t<> &args,
               const std::vector<cl_def_t> &seeds) noexcept {
  const uintlen_t n = args.node_count();
  const std::vector<std::vector<uintlen_t>> users = cl_users_of(args);
  std::vector<uintlen_t> entries{};
  for (uintlen_t d = 0; d < n; d++)
    if (seeds[size_t(d)].is_impure())
      entries.push_back(d);
  std::vector<std::vector<uint8_t>> doms(n, std::vector<uint8_t>(n, 0));
  std::vector<uintlen_t> dom_cnt(n, 0);
  for (uintlen_t v = 0; v < n; v++) {
    doms[size_t(v)][size_t(v)] = 1;
    dom_cnt[size_t(v)] = 1;
    if (!cl_reach(users, entries, uintlen_t(-1), v))
      continue;
    for (uintlen_t x = 0; x < n; x++)
      if (x != v && !cl_reach(users, entries, x, v)) {
        doms[size_t(v)][size_t(x)] = 1;
        dom_cnt[size_t(v)]++;
      }
  }
  std::vector<uintlen_t> idoms(n, uintlen_t(-1));
  for (uintlen_t v = 0; v < n; v++) {
    if (!cl_reach(users, entries, uintlen_t(-1), v))
      continue;
    uintlen_t best = v, cnt = 0;
    for (uintlen_t x = 0; x < n; x++) {
      if (x == v || !doms[size_t(v)][size_t(x)])
        continue;
      if (dom_cnt[size_t(x)] >= cnt) {
        cnt = dom_cnt[size_t(x)];
        best = x;
      }
    }
    idoms[size_t(v)] = best;
  }
  return idoms;
}

inline std::vector<uintlen_t>
cl_depths_of(const std::vector<uintlen_t> &idoms) noexcept {
  const uintlen_t n = uintlen_t(idoms.size());
  std::vector<uintlen_t> depths(n, uintlen_t(-1));
  for (uintlen_t d = 0; d < n; d++) {
    if (idoms[size_t(d)] == uintlen_t(-1))
      continue;
    std::vector<uintlen_t> chain{};
    uintlen_t v = d;
    while (depths[size_t(v)] == uintlen_t(-1) &&
           idoms[size_t(v)] != uintlen_t(-1) && idoms[size_t(v)] != v) {
      chain.push_back(v);
      v = idoms[size_t(v)];
    }
    if (depths[size_t(v)] == uintlen_t(-1))
      depths[size_t(v)] = idoms[size_t(v)] == v ? 0u : uintlen_t(-1);
    const uintlen_t base = depths[size_t(v)];
    if (base != uintlen_t(-1))
      for (uintlen_t i = 0; i < chain.size(); i++)
        depths[size_t(chain[i])] = base + uintlen_t(chain.size() - i);
  }
  return depths;
}

inline cl_def_t cl_fold(const traversal_result_t<> &args,
                        const std::vector<cl_def_t> &cur,
                        const std::vector<uintlen_t> &idoms, uintlen_t d,
                        const cl_def_t old_def) noexcept {
  cl_def_t next = old_def;
  if (old_def.is_impure() || old_def.is_uninitialized())
    return next;
  const uintlen_t new_target = idoms[size_t(d)];
  if (new_target == d) {
    return cl_def_t::make_def(cl_def_t::invalid_target, old_def.op());
  }
  const bool non_visited = uintlen_t(-1) == new_target;
  const bool was_consteval = old_def.is_constlike();
  if (non_visited) {
    if (was_consteval)
      return next;
    return cl_def_t::make_dependent_const();
  }
  if (was_consteval)
    return cl_def_t::make_uninitialized();
  if (old_def.target() != new_target)
    next.set_target(new_target);
  if (next.is_alias() && args.get_row_of(d).size() != 1)
    return cl_def_t::make_uninitialized();
  if (!next.has_target() || next.target() == d)
    return next;
  uintlen_t t = next.target();
  const uintlen_t node_count = args.node_count();
  for (uintlen_t hop = 0; hop <= node_count; ++hop) {
    const cl_def_t word = cl_fold(args, cur, idoms, t, cur[size_t(t)]);
    if (!word.is_alias()) {
      if (next.target() != t)
        next.set_target(t);
      return next;
    }
    const auto row = args.get_row_of(t);
    if (row.size() != 1)
      return cl_def_t::make_uninitialized();
    t = row.front();
  }
  return cl_def_t::make_dependent_const();
}

inline cl_def_t cl_classify(const traversal_result_t<> &args,
                            const std::vector<cl_def_t> &cur,
                            const std::vector<uintlen_t> &idoms,
                            const std::vector<uintlen_t> &depths,
                            uintlen_t d) noexcept {
  const cl_def_t next = cl_fold(args, cur, idoms, d, cur[size_t(d)]);
  if (next.is_unreducible() || next.is_alias())
    return next;
  cl_op_t joined = next.op();
  std::vector<uint8_t> seen(args.node_count(), 0);
  std::vector<uintlen_t> wl{};
  const uintlen_t tgt = next.target();
  const uintlen_t diving_min =
      next.has_target() ? depths[size_t(tgt)] : uintlen_t(-1);
  auto folded = [&](uintlen_t x) noexcept {
    return cl_fold(args, cur, idoms, x, cur[size_t(x)]);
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
    const cl_def_t fv = folded(v);
    if (!fv.is_unreducible())
      joined = cl_def_t::join_op(joined, fv.op());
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
  return cl_def_t::make_def(next.target(), joined);
}

inline std::vector<cl_def_t>
cl_brute_words(const traversal_result_t<> &args,
               const std::vector<cl_def_t> &seeds,
               const std::vector<uintlen_t> &idoms) noexcept {
  const uintlen_t n = args.node_count();
  const std::vector<uintlen_t> depths = cl_depths_of(idoms);
  std::vector<cl_def_t> cur{seeds};
  for (uintlen_t pass = 0; pass <= 2 * n + 8; ++pass) {
    bool changed = false;
    for (uintlen_t d = 0; d < n; ++d) {
      const cl_def_t w = cl_classify(args, cur, idoms, depths, d);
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

/* ------------------------------------------------------------------ the suite
 */
inline int run_contourloom() {
  wd_facts_t facts{"contourloom"};
  const traversal_result_t<> args = cl_args();
  const std::vector<cl_def_t> seeds = cl_seeds();
  cl_draft_t woven = cl_draft_t::make(args, seeds);
  const cl_draft_t eager = cl_draft_t::make_oracle(args, seeds);

  facts.check_val("the province owns 12 survey points",
                  woven.imidiate_dependancies_of_def.node_count(), 12);
  facts.check_val("wired by 15 arg threads",
                  woven.imidiate_dependancies_of_def.edge_count(), 15);
  facts.check("the arg table is a clean graph (is_graph)",
              woven.imidiate_dependancies_of_def.is_graph());
  facts.check("THE CRITERION : the sweep and the eager oracle weave ONE cloth",
              woven.analysis_of_def == eager.analysis_of_def);
  facts.check_val("the cloth 's deepest contour chain is 4 ( the firn shelf )",
                  woven.dominance_max_depth, 4);

  const cl_def_t *w = woven.analysis_of_def.data();
  facts.check("the sea keeps its impure floor ( target 0 , the IMPURE band )",
              w[0].is_impure() && w[0].target() == 0);
  facts.check("the first terrace hangs from the sea ( ADD band )",
              w[1].target() == 0 && w[1].op() == cl_op_t::args_only_added_op);
  facts.check("the orchard slope hangs from the terrace ( MULCN band )",
              w[2].target() == 1 &&
                  w[2].op() == cl_op_t::args_mult_by_consts_op);
  facts.check("the saddle hangs from the terrace and keeps LINEAR",
              w[3].target() == 1 &&
                  w[3].op() == cl_op_t::linear_transformation_op);
  facts.check("the fen gate keeps its SELECT off the sea",
              w[4].target() == 0 && w[4].op() == cl_op_t::select_merge_op);
  facts.check("the observatory sits SAGE off the sea",
              w[5].target() == 0 &&
                  w[5].op() == cl_op_t::general_pure_function_op);
  facts.check("the channel aliases the sea ( one-arg copy contract )",
              w[6].is_alias() && w[6].target() == 0 &&
                  woven.get_def_alias(6) == 0);
  facts.check(
      "the harbor master rides the channel to the sea ( copy collapse )",
      w[7].target() == 0 && w[7].op() == cl_op_t::general_pure_function_op);
  facts.check("the north massif LIFTS into the SAGE band ( the glow )",
              w[8].target() == 0 &&
                  w[8].op() == cl_op_t::general_pure_function_op);
  facts.check("the glacier step hangs from the massif ( ADD )",
              w[9].target() == 8 && w[9].op() == cl_op_t::args_only_added_op);
  facts.check("the firn shelf hangs from the glacier ( MULCN , double read )",
              w[10].target() == 9 &&
                  w[10].op() == cl_op_t::args_mult_by_consts_op);
  facts.check(
      "the wellspring drowns ( a const reading the impure goes uninit )",
      w[11].is_uninitialized());

  {
    cl_draft_t staged = cl_draft_t::make_copy_targets(args, seeds);
    facts.check_val("the staged cloth counts 12 non-const words",
                    staged.total_nonconst_count, 12);
    facts.check("the staged massif still wears its POLY band",
                staged.analysis_of_def[8].op() == cl_op_t::mul_by_nonconst_op);
    const uintlen_t sweep_cnt = staged.update_operations();
    facts.check_val("the sweep re-bands exactly ONE point ( the massif )",
                    sweep_cnt, 1);
    cl_draft_t staged2 = cl_draft_t::make_copy_targets(args, seeds);
    const uintlen_t eager_cnt = staged2.update_operation_oracle();
    facts.check_val("the eager face re-bands the same ONE point", eager_cnt, 1);
    facts.check("both faces land the same cloth",
                staged.analysis_of_def == staged2.analysis_of_def);
  }
  {
    cl_draft_t settled = woven;
    facts.check("the settled cloth : both valves price zero",
                !settled.update_operations() &&
                    !settled.update_operation_oracle());
  }
  {
    uintlen_t sage_band = 0;
    for (uintlen_t d = 0; d < 12; d++)
      sage_band += uintlen_t(w[d].op() == cl_op_t::general_pure_function_op);
    facts.check_val("the SAGE band census : observatory , harbor , massif",
                    sage_band, 3);
    facts.check_val("the firn shelf 's depth is the cloth 's deepest",
                    woven.dominance_depth()[10], 4);
    facts.check_val("the sea 's own contour depth is 1",
                    woven.dominance_depth()[0], 1);
  }

  /* the lattice vocabulary : the join table + the packed-lattice face */
  {
    facts.check("the saddle rule : join ( ADDED , MULCN ) = LINEAR",
                cl_def_t::join_op(cl_op_t::args_only_added_op,
                                  cl_op_t::args_mult_by_consts_op) ==
                    cl_op_t::linear_transformation_op);
    facts.check("the phi lift : join ( SELECT , ADDED ) = SAGE",
                cl_def_t::join_op(cl_op_t::select_merge_op,
                                  cl_op_t::args_only_added_op) ==
                    cl_op_t::general_pure_function_op);
    facts.check("the constlike bottom : join ( IMPURE , SAGE ) = SAGE",
                cl_def_t::join_op(cl_op_t::impure_or_constlike_op,
                                  cl_op_t::general_pure_function_op) ==
                    cl_op_t::general_pure_function_op);
    facts.check(
        "the alias rule : join ( ALIAS , SELECT ) = SELECT",
        cl_def_t::join_op(cl_op_t::value_alias_op, cl_op_t::select_merge_op) ==
            cl_op_t::select_merge_op);
    facts.check("the ladder max : join ( LINEAR , POLY ) = POLY",
                cl_def_t::join_op(cl_op_t::linear_transformation_op,
                                  cl_op_t::mul_by_nonconst_op) ==
                    cl_op_t::mul_by_nonconst_op);
    facts.check("the packed-lattice face agrees with the join table",
                cl_def_t::join_lattice(uint8_t(
                    cl_def_t::make_lattice(cl_op_t::args_only_added_op) |
                    cl_def_t::make_lattice(cl_op_t::args_mult_by_consts_op))) ==
                    cl_op_t::linear_transformation_op);
    facts.check("the join is commutative on the pinned pair ( SEL , ADD )",
                cl_def_t::join_op(cl_op_t::select_merge_op,
                                  cl_op_t::args_only_added_op) ==
                    cl_def_t::join_op(cl_op_t::args_only_added_op,
                                      cl_op_t::select_merge_op));
    facts.check("the join is idempotent on the SAGE band",
                cl_def_t::join_op(cl_op_t::general_pure_function_op,
                                  cl_op_t::general_pure_function_op) ==
                    cl_op_t::general_pure_function_op);
    facts.check("the sea floor is not constlike ( the unpredictable floor )",
                !w[0].is_constlike() && w[0].is_unpredictable());
  }

  /* the self-fuzz : the removal-idom brute vs the sweep vs the eager , on
     LCG provinces ( cyclic + acyclic + tideless ) */
  {
    wd_fuzz_t fuzz;
    wd_rng_t rng;
    for (uintlen_t trial = 0; trial < 300; ++trial) {
      const uintlen_t n = 3 + rng.pick(9);
      const bool cyclic = (rng.pick(4) == 0);
      const bool tideless = (trial % 13 == 0);
      std::vector<std::vector<uintlen_t>> rows(n);
      std::vector<cl_def_t> draws(n);
      for (uintlen_t d = 0; d < n; ++d) {
        const uintlen_t argc = d ? rng.pick(4) : uintlen_t{};
        for (uintlen_t a = 0; a < argc; ++a)
          rows[size_t(d)].push_back(cyclic ? rng.pick(n) : rng.pick(d));
        if (d == 0 && !tideless) {
          draws[0] = cl_def_t::make_impure();
          continue;
        }
        const uintlen_t op = rng.pick(8);
        draws[size_t(d)] =
            op == 0 ? cl_def_t::make_const(1 + rng.pick(6))
                    : (op == 4 ? cl_def_t::make_value_alias(rng.pick(n))
                               : cl_def_t::make_def(cl_def_t::invalid_target,
                                                    cl_op_t(op)));
      }
      const traversal_result_t<> fargs = make_basic_forest<version_t{}>(rows);
      cl_draft_t sweep = cl_draft_t::make(fargs, draws);
      const cl_draft_t oracle = cl_draft_t::make_oracle(fargs, draws);
      const std::vector<uintlen_t> idoms = cl_brute_idoms(fargs, draws);
      const std::vector<cl_def_t> brute = cl_brute_words(fargs, draws, idoms);
      for (uintlen_t d = 0; d < n; ++d) {
        fuzz.note(sweep.analysis_of_def[size_t(d)] ==
                  oracle.analysis_of_def[size_t(d)]);
        fuzz.note(sweep.analysis_of_def[size_t(d)] == brute[size_t(d)]);
      }
      cl_draft_t sweep2 = sweep;
      fuzz.note(!sweep.update_operations() &&
                !sweep2.update_operation_oracle());
      cl_draft_t fstaged = cl_draft_t::make_copy_targets(fargs, draws);
      cl_draft_t fstaged2 = cl_draft_t::make_copy_targets(fargs, draws);
      {
        const std::vector<std::vector<uintlen_t>> fusers = cl_users_of(fargs);
        const traversal_result_t<> users_forest =
            make_basic_forest<version_t{}>(fusers);
        const std::vector<uintlen_t> lib_idoms =
            calculate_dominators_from_entries<version_t{}>(
                users_forest.node_index_range() |
                    std::views::filter([&draws](uintlen_t d) noexcept {
                      return draws[size_t(d)].is_impure();
                    }),
                users_forest);
        fuzz.note(lib_idoms == idoms);
      }
      fuzz.note(fstaged.update_operations() ==
                fstaged2.update_operation_oracle());
    }
    fuzz.finish("contourloom");
    facts.check("the self-fuzz closes with zero fails", !fuzz.fails);
  }

  return int(facts.finish());
}

/* ------------------------------------------------------------------ the frames
 */
inline void tui_contourloom_frame(uintlen_t idx, std::string &out) {
  out.clear();
  idx = idx % wd_frame_count_v;
  const traversal_result_t<> args = cl_args();
  const std::vector<cl_def_t> seeds = cl_seeds();
  const cl_draft_t woven = cl_draft_t::make(args, seeds);
  const cl_draft_t staged = cl_draft_t::make_copy_targets(args, seeds);
  const char *const story[wd_frame_count_v] = {
      "the blank cloth : 12 pins , 15 threads , the sea at the floor",
      "the fold walks the reading chains : every pin takes its contour",
      "the terrace and the slope hang from the sea ( bands 1 and 2 )",
      "the saddle joins its two feeders and keeps LINEAR",
      "the channel : one thread only , an alias of the sea itself",
      "the harbor master reads the channel and sits SAGE above it",
      "the observatory pours its glow down the whole north face",
      "THE GLOW : the massif lifts from POLY into the SAGE band",
      "the glacier and the firn shelf terrace the far north",
      "the wellspring drowns : a const reading the impure goes uninit",
      "THE CRITERION : sweep and eager weave one identical cloth",
      "the finished relief : eight bands , three sage summits , done"};
  const uintlen_t reveal = idx == 0 ? 0 : idx >= 10 ? 12 : idx * 12 / 9;
  char buf[96];
  std::snprintf(
      buf, sizeof buf,
      "THE CONTOUR LOOM -- frame %2llu/12 -- the cartographer 's garret",
      (unsigned long long)idx);
  wd_row(out, buf);
  wd_row(out, "the province : 12 points / 15 threads / sweep==eager ( PASS )");
  wd_row(out, "");
  for (uintlen_t d = 0; d < cl_points_v; ++d) {
    const cl_def_t seed_word = seeds[size_t(d)];
    const cl_def_t final_word = woven.analysis_of_def[size_t(d)];
    const cl_def_t word =
        d < reveal ? final_word
                   : (idx <= 1 ? seed_word : staged.analysis_of_def[size_t(d)]);
    const bool mark = (idx >= 2 && idx <= 9) ? (d == reveal || d == reveal - 1)
                                             : (d == 8 && idx >= 6);
    std::string line = mark ? ">>" : "  ";
    const bool drowned = word.is_uninitialized();
    std::string tstr =
        word.has_target() ? std::to_string(word.target()) : std::string("--");
    while (tstr.size() < 2)
      tstr = "0" + tstr;
    std::snprintf(buf, sizeof buf, " d%02llu %-14s t:%s %-6s ",
                  (unsigned long long)d, cl_names_v[d], tstr.c_str(),
                  drowned ? "UNINIT" : cl_band_name(word.op()));
    line += buf;
    const uintlen_t band = uintlen_t(word.op());
    const char bglyph = drowned ? 'x' : cl_band_glyph(word.op());
    for (uintlen_t i = 0; i < 8; i++)
      line += char(i <= band ? bglyph : '.');
    while (line.size() < 76)
      line += ' ';
    const uintlen_t depth = woven.dominance_depth()[d];
    line += "z";
    line += char('0' + int(depth));
    line += mark ? "<<" : "  ";
    wd_row(out, line);
  }
  wd_row(out, "");
  wd_row(out, story[idx]);
  wd_bar(out, "the warp ( woven points )", reveal, 12, '#');
  wd_bar(out, "the weft ( arg threads )", idx * 15 / 11, 15, '-');
  wd_row(out, "band chart : ~ impure | = alias | + added | * mul | / lin |");
  wd_row(out, "            ? select | A poly | M sage  ( the relief key )");
  std::snprintf(
      buf, sizeof buf,
      "criterion : make()==make_oracle() ... %s   [flip me : 12 frames]",
      idx == 10 ? "ONE CLOTH" : "PASS");
  wd_row(out, buf);
  while (std::ranges::count(out, '\n') < int(wd_frame_rows_v))
    wd_row(out, "");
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
run_test_graph_users_tui_wonder_comp_agent_d_usage_contourloom(int argc,
                                                               char **argv) {
  (void)argc;
  (void)argv;
  return run_contourloom();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_TUI_WONDER_AGENT_D_contourloom_FILE_
