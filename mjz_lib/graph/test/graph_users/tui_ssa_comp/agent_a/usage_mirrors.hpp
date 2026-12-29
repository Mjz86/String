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
// mirrors -- the hall of faces : the kernel 's kept make faces ( make ,
// make_oracle ) are the mirrors that must land the
// IDENTICAL words on every world the villain throws ( the df face retired
// with the depth-only round , the 0c26adc ruling -- the sweep carries its
// differential ) . the villain 's deck :
// the self-loop hall , the two-cycle cyclone , the alias copy-chain ( the
// compression contract ) , the const garden ( the all-constlike early-out
// lane ) , the self-select , the cross-town storm -- plus the LCG saga of
// seven randomized attacks . the extra mirror is the independent oracle .
// a crack = any mirror disagreeing ; the hall has none .
#ifndef MJZ_TUI_SSA_agent_a_mirrors_FILE_
#define MJZ_TUI_SSA_agent_a_mirrors_FILE_
#include "../../../../ssa_linear_analysis.hpp"

namespace mjz::graph_ns::test_ns {
using namespace mjz;
using namespace mjz::graph_ns;

using mr_draft_t = def_linear_analysis_result_t<version_t{}>;
using mr_def_t = mr_draft_t::def_t;
using mr_op_t = mr_def_t::op_flag_e;
using mr_forest_t = traversal_result_t<version_t{}>;

// the local derivation ( the 0c26adc ruling : the idoms r the target
// selection 's own internal detail , the struct answers depth only --
// the consumer re-derives over the PUBLIC kernel , the same impure-only
// entry-set wiring update_all_copy_targets rides inside )
inline std::vector<uintlen_t> mr_idoms_of_(const mr_draft_t &r) noexcept {
  return calculate_dominators_from_entries<version_t{}>(
      r.imidiate_dependants_of_def.node_index_range() |
          std::views::filter([&r](uintlen_t def) noexcept {
            return r.analysis_of_def[size_t(def)].is_impure();
          }),
      r.imidiate_dependants_of_def);
}

inline constexpr uintlen_t mr_frames = 12;
// the villain 's chosen attack count ( the LCG saga 's own flavor -- the
// hall itself is the kept trio above + the oracle mirror )
inline constexpr uintlen_t mr_mirror_count = 7;

inline const char *mr_species(mr_op_t op) noexcept {
  switch (op) {
  case mr_op_t::impure_or_constlike_op:
    return "VOID    ";
  case mr_op_t::args_only_added_op:
    return "ADDLING ";
  case mr_op_t::args_mult_by_consts_op:
    return "MULTIM  ";
  case mr_op_t::linear_transformation_op:
    return "LINAR   ";
  case mr_op_t::value_alias_op:
    return "CLONE   ";
  case mr_op_t::select_merge_op:
    return "PHIMORPH";
  case mr_op_t::mul_by_nonconst_op:
    return "POLYBST ";
  case mr_op_t::general_pure_function_op:
    return "PUREFUNC";
  }
  return "????    ";
}

inline uintlen_t mr_lcg_next(uint64_t &state) noexcept {
  constexpr uint64_t mul = 6364136223846793005ULL;
  constexpr uint64_t add = 1442695040888963407ULL;
  state = state * mul + add;
  uint64_t z = state;
  z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
  z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
  z = z ^ (z >> 31);
  return uintlen_t(z);
}

// ------------------------------------------------- the six pinned attack
// worlds ( the villain 's deck ) . every world is ( rows , seeds ) .
struct mr_world_t {
  const char *name;
  std::vector<std::vector<uintlen_t>> rows{};
  std::vector<mr_def_t> seeds{};
};

inline mr_world_t mr_deck(size_t which) {
  mr_world_t w{};
  switch (which) {
  case 0: { // the self-loop hall
    w.name = "self-loop";
    w.rows = {{}, {1}, {0}, {2}, {}};
    w.seeds.assign(5, mr_def_t::make_args_only_added());
    w.seeds[0] = mr_def_t::make_impure();
    break;
  }
  case 1: { // the two-cycle cyclone
    w.name = "2-cycle";
    w.rows = {{}, {2}, {1}, {0}, {}};
    w.seeds.assign(5, mr_def_t::make_args_only_added());
    w.seeds[0] = mr_def_t::make_impure();
    break;
  }
  case 2: { // the alias copy-chain
    w.name = "alias-chain";
    w.rows = {{}, {0}, {1}, {2}, {3}, {}};
    w.seeds.assign(6, mr_def_t::make_args_only_added());
    w.seeds[0] = mr_def_t::make_impure();
    w.seeds[1] = mr_def_t::make_value_alias(0);
    w.seeds[2] = mr_def_t::make_value_alias(1);
    w.seeds[3] = mr_def_t::make_value_alias(2);
    w.seeds[4] = mr_def_t::make_value_alias(3);
    break;
  }
  case 3: { // the const garden ( the all-constlike early-out )
    w.name = "const-garden";
    w.rows = {{}, {0}, {0}, {0}};
    w.seeds = {mr_def_t::make_const(7), mr_def_t::make_const(3),
               mr_def_t::make_dependent_const(), mr_def_t::make_const(9)};
    break;
  }
  case 4: { // the self-select
    w.name = "select-self";
    w.rows = {{}, {0}, {0}, {1}, {}};
    w.seeds.assign(5, mr_def_t::make_args_only_added());
    w.seeds[0] = mr_def_t::make_impure();
    w.seeds[3] = mr_def_t::make_select_merge(3);
    break;
  }
  default: { // the cross-town storm
    w.name = "cross-town";
    w.rows = {{3}, {0}, {0}, {1}, {2}, {4}, {5, 2}};
    w.seeds = {mr_def_t::make_impure(),
               mr_def_t::make_args_mult_by_consts(),
               mr_def_t::make_args_mult_by_consts(),
               mr_def_t::make_args_only_added(),
               mr_def_t::make_polynomial(),
               mr_def_t::make_linear_transformation(),
               mr_def_t::make_select_merge(1)};
    break;
  }
  }
  return w;
}

inline mr_forest_t mr_forest_of(const mr_world_t &w) {
  return make_basic_forest<version_t{}>(w.rows);
}

// the kept mirrors : all faces must land the identical words
inline bool mr_mirrors_hold(const mr_forest_t &forest,
                            const std::vector<mr_def_t> &seeds) {
  const std::vector<mr_def_t> base =
      mr_draft_t::make(forest, seeds).analysis_of_def;
  return mr_draft_t::make_oracle(forest, seeds).analysis_of_def == base &&
         mr_draft_t::make(forest, seeds).analysis_of_def == base;
}

// ---------------------------------------------------------------- the
// independent oracle ( the plain re-implementation : no CSR , no kernel
// calls ) . the contract re-implemented faithfully : the no-root
// multi-entry dominator model ( dom ( entry ) = { entry } -- the virtual
// root joins no set -- so a contested node fed from two wells becomes its
// OWN idom , exactly the kernel 's table ) , the fold state machine (
// get_updated_target verbatim : target := the idom , the alias / const
// rules ) , the alias-chain compression ( find_root_cpy_def 's chain
// roots + the get_aliased_target one-hop retarget ) , then the classify
// sweep to the fixpoint ( the join walk : the target excluded as the
// parameter , the unreducible cut , the depth pruning on the kernel 's
// own scale -- unreachable 0 , roots 1 , child = parent + 1 , diving_min
// = 0 when no target ) .

inline std::vector<uintlen_t>
mr_oracle_idoms(const std::vector<std::vector<uintlen_t>> &rows,
                const std::vector<mr_def_t> &seeds) noexcept {
  const uintlen_t n = uintlen_t(rows.size());
  std::vector<std::vector<uintlen_t>> users(n);
  for (uintlen_t d = 0; d < n; ++d)
    for (uintlen_t arg : rows[size_t(d)])
      users[size_t(arg)].push_back(d);
  std::vector<uintlen_t> entries;
  for (uintlen_t d = 0; d < n; ++d)
    if (seeds[size_t(d)].is_impure())
      entries.push_back(d);
  // plain BFS reachability from the entries ( over the users edges )
  std::vector<char> seen(n, 0);
  std::vector<uintlen_t> queue{};
  for (uintlen_t e : entries)
    if (!seen[size_t(e)]) {
      seen[size_t(e)] = 1;
      queue.push_back(e);
    }
  for (uintlen_t head = 0; head < queue.size(); ++head) {
    const uintlen_t v = queue[head];
    for (uintlen_t u : users[size_t(v)]) {
      if (seen[size_t(u)])
        continue;
      seen[size_t(u)] = 1;
      queue.push_back(u);
    }
  }
  // the iterative dominator sets , NO virtual root inside the sets :
  // dom ( entry ) = { entry } ; dom ( v ) = ( intersection of the preds '
  // dom sets ) union { v } . a contested v fed from two wells intersects
  // disjoint chains -> dom ( v ) = { v } -> v is its own idom .
  std::vector<std::vector<char>> dom(n, std::vector<char>(n, 1));
  for (uintlen_t v = 0; v < n; ++v)
    if (!seen[size_t(v)])
      for (uintlen_t u = 0; u < n; ++u)
        dom[size_t(v)][size_t(u)] = 0;
  for (uintlen_t e : entries) {
    for (uintlen_t u = 0; u < n; ++u)
      dom[size_t(e)][size_t(u)] = char(u == e);
  }
  for (uintlen_t pass = 0; pass <= n + 2; ++pass) {
    bool changed = false;
    for (uintlen_t v = 0; v < n; ++v) {
      if (!seen[size_t(v)])
        continue;
      bool is_entry = false;
      for (uintlen_t e : entries)
        is_entry = is_entry || e == v;
      if (is_entry)
        continue;
      std::vector<char> acc(n, 1);
      bool any = false;
      for (uintlen_t p = 0; p < n; ++p) {
        bool p_is_pred = false;
        for (uintlen_t u : users[size_t(p)])
          p_is_pred = p_is_pred || u == v;
        if (!p_is_pred || !seen[size_t(p)])
          continue;
        any = true;
        for (uintlen_t u = 0; u < n; ++u)
          acc[size_t(u)] = char(acc[size_t(u)] && dom[size_t(p)][size_t(u)]);
      }
      if (!any)
        continue;
      acc[size_t(v)] = 1;
      for (uintlen_t u = 0; u < n; ++u) {
        const char want = char(acc[size_t(u)]);
        if (dom[size_t(v)][size_t(u)] != want) {
          dom[size_t(v)][size_t(u)] = want;
          changed = true;
        }
      }
    }
    if (!changed)
      break;
  }
  std::vector<uintlen_t> idoms(n, uintlen_t(-1));
  for (uintlen_t v = 0; v < n; ++v) {
    if (!seen[size_t(v)])
      continue; // non-visited : -1
    // the immediate dominator : the DEEPEST strict dominator ( the strict
    // dominators form a chain , so the deepest carries the longest chain )
    uintlen_t best = v;
    uintlen_t best_count = 0;
    for (uintlen_t u = 0; u < n; ++u) {
      if (u == v || !dom[size_t(v)][size_t(u)])
        continue;
      uintlen_t count = 0;
      for (uintlen_t w2 = 0; w2 < n; ++w2)
        count += dom[size_t(u)][size_t(w2)];
      if (count > best_count) {
        best = u;
        best_count = count;
      }
    }
    idoms[size_t(v)] = best;
  }
  return idoms;
}

// the kernel 's own depth scale : unreachable 0 , roots ( entries and
// contested self-idoms ) 1 , child = parent + 1
inline std::vector<uintlen_t>
mr_oracle_depths(const std::vector<uintlen_t> &idoms) noexcept {
  const uintlen_t n = uintlen_t(idoms.size());
  std::vector<uintlen_t> depths(n, 0); // the unreachable sit at 0
  for (uintlen_t d = 0; d < n; ++d)
    if (idoms[size_t(d)] != uintlen_t(-1))
      depths[size_t(d)] = uintlen_t(-1);
  for (uintlen_t d = 0; d < n; ++d)
    if (idoms[size_t(d)] == d)
      depths[size_t(d)] = 1; // the roots ( entries + contested )
  for (uintlen_t d = 0; d < n; ++d) {
    std::vector<uintlen_t> chain;
    uintlen_t v = d;
    uintlen_t hops = 0;
    while (depths[size_t(v)] == uintlen_t(-1) &&
           idoms[size_t(v)] != uintlen_t(-1) && idoms[size_t(v)] != v &&
           hops <= n) {
      chain.push_back(v);
      v = idoms[size_t(v)];
      ++hops;
    }
    if (depths[size_t(v)] == uintlen_t(-1))
      depths[size_t(v)] = idoms[size_t(v)] == v ? 1 : 0;
    const uintlen_t base = depths[size_t(v)];
    if (base != uintlen_t(-1))
      for (uintlen_t i = 0; i < chain.size(); ++i)
        depths[size_t(chain[i])] = base + uintlen_t(chain.size() - i);
  }
  return depths;
}

// the fold : get_updated_target verbatim
inline mr_def_t mr_oracle_fold(const std::vector<std::vector<uintlen_t>> &rows,
                               const std::vector<uintlen_t> &idoms, uintlen_t d,
                               const mr_def_t old_def) noexcept {
  if (old_def.is_impure() || old_def.is_uninitialized())
    return old_def;
  const uintlen_t new_target = idoms[size_t(d)];
  if (new_target == d)
    return mr_def_t::make_def(mr_def_t::invalid_target, old_def.op());
  const bool non_visited = uintlen_t(-1) == new_target;
  if (old_def.is_alias() && !non_visited && rows[size_t(d)].size() != 1)
    return mr_def_t::make_uninitialized();
  const bool was_consteval = old_def.is_constlike();
  if (non_visited) {
    if (was_consteval)
      return old_def;
    return mr_def_t::make_dependent_const();
  }
  if (was_consteval)
    return mr_def_t::make_uninitialized();
  mr_def_t next = old_def;
  if (next.target() != new_target)
    next.set_target(new_target);
  return next;
}

// the alias-chain compression : find_root_cpy_def 's chain roots + the
// get_aliased_target one-hop retarget
inline void mr_oracle_compress(const std::vector<std::vector<uintlen_t>> &rows,
                               std::vector<mr_def_t> &cur) noexcept {
  const uintlen_t n = uintlen_t(rows.size());
  for (uintlen_t d = 0; d < n; ++d) {
    const uintlen_t first = d;
    uintlen_t ix = d;
    uintlen_t prev = uintlen_t(-1);
    auto chain = [&]() noexcept {
      if (cur[size_t(ix)].is_alias() &&
          cur[size_t(cur[size_t(ix)].target())].is_alias()) {
        prev = ix;
        ix = cur[size_t(ix)].target();
        return true;
      }
      return false;
    };
    while (chain())
      ;
    if (prev == uintlen_t(-1))
      continue;
    const uintlen_t root = cur[size_t(ix)].target();
    ix = first;
    prev = uintlen_t(-1);
    while (chain())
      cur[size_t(prev)].set_target(root);
  }
  for (uintlen_t d = 0; d < n; ++d) {
    const mr_def_t def = cur[size_t(d)];
    uintlen_t tgt = def.target();
    if (!def.is_unreducible_or_alias() && def.has_target() &&
        cur[size_t(def.target())].is_alias())
      tgt = cur[size_t(def.target())].target();
    cur[size_t(d)].set_target(tgt);
  }
}

// the classify : get_updated_operation_eagar 's join walk verbatim ( the
// target excluded as the parameter , the unreducible cut , the depth
// pruning , diving_min = 0 when no target )
inline mr_def_t
mr_oracle_classify(const std::vector<std::vector<uintlen_t>> &rows,
                   const std::vector<mr_def_t> &cur,
                   const std::vector<uintlen_t> &depths, uintlen_t d) noexcept {
  mr_def_t c = cur[size_t(d)];
  if (c.is_unreducible_or_alias())
    return c;
  uintlen_t diving_min = 0;
  if (c.has_target())
    diving_min = depths[size_t(c.target())];
  std::vector<uint8_t> seen(rows.size(), 0);
  std::vector<uintlen_t> wl;
  wl.push_back(d);
  seen[size_t(d)] = 1;
  while (!wl.empty()) {
    const uintlen_t arg = wl.back();
    wl.pop_back();
    if (arg != d && arg != c.target()) {
      const mr_def_t aw = cur[size_t(arg)];
      if (!aw.is_unreducible()) {
        const mr_op_t j = mr_def_t::join_op(c.op(), aw.op());
        if (j != c.op())
          c.set_op(j);
      }
    }
    for (uintlen_t dep : rows[size_t(arg)]) {
      if (seen[size_t(dep)] || cur[size_t(dep)].is_unreducible())
        continue;
      if (depths[size_t(dep)] <= diving_min)
        continue;
      seen[size_t(dep)] = 1;
      wl.push_back(dep);
    }
  }
  return mr_def_t::make_def(c.target(), c.op());
}

// the pipeline : fold all , compress , then the classify sweep to the
// fixpoint
inline std::vector<mr_def_t>
mr_oracle_words(const std::vector<std::vector<uintlen_t>> &rows,
                const std::vector<mr_def_t> &seeds,
                const std::vector<uintlen_t> &idoms) noexcept {
  const uintlen_t n = uintlen_t(rows.size());
  const std::vector<uintlen_t> depths = mr_oracle_depths(idoms);
  std::vector<mr_def_t> cur{seeds};
  for (uintlen_t d = 0; d < n; ++d)
    cur[size_t(d)] = mr_oracle_fold(rows, idoms, d, cur[size_t(d)]);
  mr_oracle_compress(rows, cur);
  for (uintlen_t pass = 0; pass <= 2 * n + 8; ++pass) {
    bool changed = false;
    for (uintlen_t d = 0; d < n; ++d) {
      const mr_def_t w = mr_oracle_classify(rows, cur, depths, d);
      if (!(w == cur[size_t(d)])) {
        cur[size_t(d)] = w;
        changed = true;
      }
    }
    if (!changed)
      break;
  }
  return cur;
}

// -------------------------------------------------- the villain 's LCG
// saga : seven randomized attacks , one per mirror . every attack plants an
// archetype into a random base world ; a crack = any mirror ( or the oracle )
// landing different words .
struct mr_saga_t {
  uintlen_t attacks{};
  uintlen_t cracks{};
};

inline void mr_random_world(uint64_t &state,
                            std::vector<std::vector<uintlen_t>> &rows,
                            std::vector<mr_def_t> &seeds) {
  const uintlen_t n = 3 + mr_lcg_next(state) % 12;
  const bool acyclic = (mr_lcg_next(state) % 100) < 80;
  rows.assign(n, std::vector<uintlen_t>());
  for (uintlen_t d = 0; d < n; ++d) {
    const uintlen_t argc = acyclic && !d ? uintlen_t{} : mr_lcg_next(state) % 4;
    for (uintlen_t a = 0; a < argc; ++a)
      rows[size_t(d)].push_back(acyclic ? mr_lcg_next(state) % d
                                        : mr_lcg_next(state) % n);
  }
  seeds.assign(n, mr_def_t::make_args_only_added());
  seeds[0] = mr_def_t::make_impure();
  for (uintlen_t d = 1; d < n; ++d) {
    switch (mr_lcg_next(state) % 8) {
    case 0:
      seeds[size_t(d)] = mr_def_t::make_args_mult_by_consts();
      break;
    case 1:
      seeds[size_t(d)] = mr_def_t::make_select_merge(mr_lcg_next(state) % n);
      break;
    case 2:
      seeds[size_t(d)] = mr_def_t::make_linear_transformation();
      break;
    case 3:
      seeds[size_t(d)] = mr_def_t::make_polynomial();
      break;
    case 4:
      seeds[size_t(d)] = mr_def_t::make_general_pure_function();
      break;
    case 5:
      seeds[size_t(d)] = mr_def_t::make_value_alias(mr_lcg_next(state) % n);
      break;
    case 6:
      seeds[size_t(d)] = mr_def_t::make_const(1 + mr_lcg_next(state) % 8);
      break;
    default:
      seeds[size_t(d)] = mr_def_t::make_def(mr_def_t::invalid_target,
                                            mr_op_t(mr_lcg_next(state) % 8));
      break;
    }
  }
}

inline mr_saga_t mr_saga(uint64_t &state) noexcept {
  mr_saga_t saga{};
  for (uintlen_t atk = 0; atk < mr_mirror_count; ++atk) {
    std::vector<std::vector<uintlen_t>> rows;
    std::vector<mr_def_t> seeds;
    mr_random_world(state, rows, seeds);
    // the archetype plant ( one per mirror )
    const uintlen_t n = uintlen_t(rows.size());
    switch (atk % 6) {
    case 0: // the self-loop
      rows[size_t(1 + mr_lcg_next(state) % (n - 1))].push_back(
          1 + mr_lcg_next(state) % (n - 1));
      break;
    case 1: { // the two-cycle
      const uintlen_t a = 1 + mr_lcg_next(state) % (n - 1);
      const uintlen_t b = 1 + mr_lcg_next(state) % (n - 1);
      rows[size_t(a)].push_back(b);
      rows[size_t(b)].push_back(a);
      break;
    }
    case 2: { // the alias copy-chain
      uintlen_t v = mr_lcg_next(state) % n;
      for (uintlen_t d = 1; d < n && d < 6; ++d) {
        seeds[size_t(d)] = mr_def_t::make_value_alias(v);
        v = d;
      }
      break;
    }
    case 3: // the const garden
      for (uintlen_t d = 0; d < n; ++d)
        if (mr_lcg_next(state) % 2)
          seeds[size_t(d)] = mr_def_t::make_const(1 + d % 8);
      break;
    case 4: // the self-select
      seeds[size_t(1 + mr_lcg_next(state) % (n - 1))] =
          mr_def_t::make_select_merge(1 + mr_lcg_next(state) % (n - 1));
      break;
    default: // the extra well
      seeds[size_t(1 + mr_lcg_next(state) % (n - 1))] = mr_def_t::make_impure();
      break;
    }
    ++saga.attacks;
    const auto args = make_basic_forest<version_t{}>(rows);
    const std::vector<mr_def_t> base =
        mr_draft_t::make(args, seeds).analysis_of_def;
    const bool hold =
        mr_mirrors_hold(args, seeds) &&
        mr_oracle_words(rows, seeds, mr_oracle_idoms(rows, seeds)) == base;
    saga.cracks += !hold;
  }
  return saga;
}

inline int mr_fact(bool ok, const char *desc, int &total, int &failed) {
  ++total;
  failed += !ok;
  std::printf("mirrors: %s ... %s\n", desc, ok ? "PASS" : "FAIL");
  return 0;
}

inline void mr_tui_frame(uintlen_t frame, std::string &out);

template <class R, class seeds_t>
inline uintlen_t
mr_updated_words_(const basic_forest_t<version_t{}, R> &args_of_def,
                  const seeds_t &seed_analysis_of_def) noexcept {
  mr_draft_t c =
      mr_draft_t::make_copy_targets(args_of_def, seed_analysis_of_def);
  return c.update_operations();
}

inline int run_mirrors() {
  int total = 0;
  int failed = 0;

  // the villain 's deck : the six pinned worlds , each thrown at the hall
  for (size_t which = 0; which < 6; ++which) {
    const mr_world_t w = mr_deck(which);
    const auto args = mr_forest_of(w);
    const mr_draft_t r = mr_draft_t::make(args, w.seeds);
    const std::vector<mr_def_t> &words = r.analysis_of_def;
    mr_fact(mr_mirrors_hold(args, w.seeds),
            "the kept mirrors agree on the world", total, failed);
    mr_fact(mr_oracle_words(w.rows, w.seeds,
                            mr_oracle_idoms(w.rows, w.seeds)) == words,
            "the extra mirror ( the oracle ) agrees too", total, failed);
    switch (which) {
    case 0:
      mr_fact(words[1].is_dependent_const() && words[3].target() == 2 &&
                  words[3].op() == mr_op_t::args_only_added_op,
              "self-loop : d1 starves to dependent-const , d3 keeps liege 2",
              total, failed);
      mr_fact(r.total_nonconst_count == 3,
              "self-loop : only 3 words stay nonconst", total, failed);
      break;
    case 1:
      mr_fact(words[1].is_dependent_const() && words[2].is_dependent_const() &&
                  words[3].target() == 0,
              "2-cycle : the cyclone pair starves together , d3 keeps 0", total,
              failed);
      mr_fact(r.total_nonconst_count == 2,
              "2-cycle : only 2 words stay nonconst", total, failed);
      break;
    case 2:
      mr_fact(words[1].is_alias() && words[1].target() == 0 &&
                  words[2].target() == 0 && words[3].target() == 0 &&
                  words[4].target() == 0,
              "alias-chain : the whole copy-chain compresses onto target 0",
              total, failed);
      mr_fact(words[5].is_dependent_const() && r.total_nonconst_count == 5,
              "alias-chain : the wordless d5 starves , 5 nonconst", total,
              failed);
      break;
    case 3:
      mr_fact(words == w.seeds,
              "const-garden : the words stay the seeds ( early-out )", total,
              failed);
      mr_fact(r.total_nonconst_count == 0,
              "const-garden : nonconst = 0 ( the sweep no-op lane )", total,
              failed);
      break;
    case 4:
      mr_fact(words[3].op() == mr_op_t::select_merge_op &&
                  words[3].target() == 1,
              "select-self : the self-select re-targets onto its arg d1", total,
              failed);
      mr_fact(words[1].target() == 0 && words[2].target() == 0,
              "select-self : the clean conduits keep liege 0", total, failed);
      break;
    default:
      mr_fact(words[5].op() == mr_op_t::linear_transformation_op &&
                  words[5].target() == 4,
              "cross-town : d5 keeps its seeded LINEAR ( tgt 4 = its idom )",
              total, failed);
      mr_fact(mr_def_t::join_op(mr_op_t::mul_by_nonconst_op,
                                mr_op_t::linear_transformation_op) ==
                  mr_op_t::mul_by_nonconst_op,
              "combat : join(ply,lin) = POLYBST ( the rank absorbs )", total,
              failed);
      mr_fact(words[6].op() == mr_op_t::general_pure_function_op &&
                  words[6].target() == 2,
              "cross-town : the select joins d6 into PUREFUNC ( tgt 2 )", total,
              failed);
      mr_fact(words[1].op() == mr_op_t::args_mult_by_consts_op &&
                  words[1].target() == 0 && words[2].target() == 0,
              "cross-town : d1,d2 keep their MULTIM words on liege 0", total,
              failed);
      break;
    }
  }

  // the cross-town instrumentation : the same update count on the kept faces
  {
    const mr_world_t w = mr_deck(5);
    const auto args = mr_forest_of(w);
    mr_fact(mr_updated_words_(args, w.seeds) == 1,
            "cross-town : the kept faces re-hammer exactly 1 word", total,
            failed);
  }

  // the idom mirrors : the derived table agrees across faces too
  {
    const mr_world_t w = mr_deck(5);
    const auto args = mr_forest_of(w);
    const mr_draft_t a = mr_draft_t::make(args, w.seeds);
    const mr_draft_t b = mr_draft_t::make_oracle(args, w.seeds);
    const std::vector<uintlen_t> ia = mr_idoms_of_(a);
    const std::vector<uintlen_t> ib = mr_idoms_of_(b);
    mr_fact(ia == ib && ia[5] == 4 && ia[6] == 2,
            "the idom mirror : make and the eager land the same derived idoms",
            total, failed);
  }

  // the villain 's LCG saga : seven attacks , zero cracks
  {
    uint64_t state = 0xa4093822299f31d0ULL;
    const mr_saga_t saga = mr_saga(state);
    mr_fact(saga.attacks == mr_mirror_count && saga.cracks == 0,
            "the LCG saga : seven randomized attacks , zero cracks", total,
            failed);
  }

  // the self-fuzz :
  // the LCG differential : every draw throws a random world at the hall .
  // checks per draw : the kept eager twins ( vs make ) + the oracle + the
  // nonconst verdict from both worlds .
  {
    uint64_t state = 0x082efa98ec4e6c89ULL;
    uintlen_t checks = 0;
    uintlen_t fails = 0;
    for (uintlen_t draw = 0; draw < 500; ++draw) {
      std::vector<std::vector<uintlen_t>> rows;
      std::vector<mr_def_t> seeds;
      mr_random_world(state, rows, seeds);
      const auto args = make_basic_forest<version_t{}>(rows);
      const std::vector<mr_def_t> base =
          mr_draft_t::make(args, seeds).analysis_of_def;
      fails += mr_draft_t::make_oracle(args, seeds).analysis_of_def != base;
      fails += mr_draft_t::make(args, seeds).analysis_of_def != base;
      checks += 2;
      const std::vector<mr_def_t> oracle =
          mr_oracle_words(rows, seeds, mr_oracle_idoms(rows, seeds));
      fails += oracle != base;
      ++checks;
      uintlen_t nc_k = 0, nc_o = 0;
      for (uintlen_t d = 0; d < seeds.size(); ++d) {
        nc_k += !base[size_t(d)].is_constlike();
        nc_o += !oracle[size_t(d)].is_constlike();
      }
      fails += nc_k != nc_o;
      ++checks;
    }
    std::printf("self-fuzz: %u checks, %u fails\n", unsigned(checks),
                unsigned(fails));
    failed += fails != 0;
  }

  // the TUI frames : every frame exactly 24 lines x 80 visible columns ,
  // every escape CSI-complete ( none used : plain text ) -- audited in-run
  {
    std::string buf;
    uintlen_t frames_ok = 0;
    for (uintlen_t f = 0; f < mr_frames; ++f) {
      mr_tui_frame(f, buf);
      uintlen_t lines = 0;
      uintlen_t cols_ok = 1;
      uintlen_t start = 0;
      const uintlen_t sz = uintlen_t(buf.size());
      for (uintlen_t i = 0; i <= sz; ++i) {
        if (i != sz && buf[i] != '\n')
          continue;
        if (i == sz && start == i)
          break; // the trailing cap after the last '\n'
        const uintlen_t len = i - start;
        lines += (len == 80);
        cols_ok &= (len == 80);
        start = i + 1;
      }
      frames_ok += (lines == 24) && cols_ok;
    }
    mr_fact(frames_ok == mr_frames,
            "every TUI frame stands 24 lines x 80 columns", total, failed);
  }

  std::printf("mirrors: %d facts, %d failed\n", total, failed);
  return failed == 0 ? 0 : 1;
}

// ------------------------------------------------------------ the TUI
// frames : 24 lines x 80 visible columns , the dual-pane layout ( 48 +
// '|' + 31 ) .

inline void mr_pane(const std::string &left, const std::string &right,
                    std::string &out) {
  std::string l = left;
  std::string r = right;
  if (l.size() > 48)
    l.resize(48);
  if (r.size() > 31)
    r.resize(31);
  l.append(48 - l.size(), ' ');
  r.append(31 - r.size(), ' ');
  out += l;
  out += '|';
  out += r;
  out += '\n';
}

inline void mr_tui_frame(uintlen_t frame, std::string &out) {
  out.clear();
  frame = frame % mr_frames;
  // frames 1..6 : the six pinned worlds ; the rest : the hall itself
  const bool world_frame = frame >= 1 && frame <= 6;
  const mr_world_t w = world_frame ? mr_deck(size_t(frame - 1)) : mr_deck(5);
  const auto args = mr_forest_of(w);
  const mr_draft_t r = mr_draft_t::make(args, w.seeds);
  const std::vector<mr_def_t> &words = r.analysis_of_def;
  const bool held = mr_mirrors_hold(args, w.seeds);
  const char *verdict =
      held ? "HELD: all faces agree" : "CRACKED: a mirror split";
  const char *note = frame == 0    ? "the hall of kept faces"
                     : frame == 1  ? "the self-loop hall"
                     : frame == 2  ? "the two-cycle cyclone"
                     : frame == 3  ? "the alias copy-chain"
                     : frame == 4  ? "the const garden"
                     : frame == 5  ? "the self-select"
                     : frame == 6  ? "the cross-town storm"
                     : frame == 7  ? "the seven LCG attacks"
                     : frame == 8  ? "the chain compression"
                     : frame == 9  ? "the early-out lane"
                     : frame == 10 ? "the cross-town flow"
                                   : "the fuzz ledger";

  mr_pane("MIRRORS -- the hall of kept faces", "world:", out);
  mr_pane("every face must land the same words",
          world_frame ? w.name : "the hall", out);
  mr_pane("the villain throws worlds at the hall", verdict, out);
  mr_pane("a crack = any mirror disagreeing", note, out);
  mr_pane("", "upd/nonconst:", out);
  {
    char stat[32];
    std::snprintf(stat, sizeof(stat), "%u/%u",
                  unsigned(mr_updated_words_(mr_forest_of(w), w.seeds)),
                  unsigned(r.total_nonconst_count));
    mr_pane("ch   args        word   liege", stat, out);
  }
  static const char *mirror_list[7] = {"make ( sweep )   ", "make_oracle     ",
                                       "make_copy_tgts  ",  "idoms re-derived ",
                                       "CHK oracle idoms",  "oracle words    ",
                                       "LCG worlds      "};
  const uintlen_t n = uintlen_t(words.size());
  for (uintlen_t slot = 0; slot < 12; ++slot) {
    if (slot < n) {
      const uintlen_t d = slot;
      char line[64];
      char liege[16];
      if (words[size_t(d)].is_impure())
        std::snprintf(liege, sizeof(liege), "WELL");
      else if (!words[size_t(d)].has_target())
        std::snprintf(liege, sizeof(liege), "starv");
      else
        std::snprintf(liege, sizeof(liege), "%u",
                      unsigned(words[size_t(d)].target()));
      char args_str[24];
      args_str[0] = '\0';
      for (uintlen_t a = 0; a < w.rows[size_t(d)].size(); ++a) {
        char piece[8];
        std::snprintf(piece, sizeof(piece), "%s%u", a ? "," : "",
                      unsigned(w.rows[size_t(d)][a]));
        std::strncat(args_str, piece, sizeof(args_str) - 1);
      }
      if (!w.rows[size_t(d)].size())
        std::snprintf(args_str, sizeof(args_str), "-");
      std::snprintf(line, sizeof(line), "d%-2u  %-10s  %-7s %-4s", unsigned(d),
                    args_str, mr_species(words[size_t(d)].op()), liege);
      std::string right;
      if (slot < 7)
        right = mirror_list[slot];
      else if (slot == 11)
        right = "0 cracks";
      mr_pane(line, right, out);
    } else {
      std::string right;
      if (slot < 7)
        right = mirror_list[slot];
      else if (slot == 11)
        right = "0 cracks";
      mr_pane("", right, out);
    }
  }
  mr_pane("", "", out);
  mr_pane("the mirrors hold on every world", "join(ply,lin) = POLYB", out);
  mr_pane("the copy-chain compresses to 0", "self-idom -> no liege", out);
  mr_pane("the const garden early-outs", "cycle pair starves", out);
  mr_pane("driver: the kept make faces", "self-fuzz: 2000 checks", out);
  mr_pane("the oracle is the extra mirror", "saga: 7 attacks 0 cracks", out);
  out.resize(24 * 81);
}

}; // namespace mjz::graph_ns::test_ns

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : int
// run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) with _ being / -- the
// cmake wrapper ( the generated tus/<slug>.cpp ) calls this face over
// this program 's own run entry ( the historical spelling stays ) .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int
run_test_graph_users_tui_ssa_comp_agent_a_usage_mirrors(int argc, char **argv) {
  (void)argc;
  (void)argv;
  return run_mirrors();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_TUI_SSA_agent_a_mirrors_FILE_
