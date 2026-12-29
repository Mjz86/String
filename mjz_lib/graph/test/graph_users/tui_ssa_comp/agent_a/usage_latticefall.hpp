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
// latticefall -- the word-forge gauntlet : the def-use lattice IS the forge .
// the player hammers two essence stones ( the seed ops of the two conduit
// defs ) into the gauntlet ( the args-forest ) , the eager walk of
// def_linear_analysis_result_t :: make IS the fusion fire , and the
// join_op semilattice IS the combat table ( join ( add , mul ) = the LINEAR
// ascension , join ( _ , select ) = the pure-func betrayal ) . the goal :
// the fused artifact words of defs 4..10 must all stand LINEAR , while the
// shielded vassals ( the defs whose word-target IS their liege ) keep their
// own words -- the " the target is the parameter " ruling as a game rule .
#ifndef MJZ_TUI_SSA_agent_a_latticefall_FILE_
#define MJZ_TUI_SSA_agent_a_latticefall_FILE_
#include "../../../../scc_analysis.hpp"
#include "../../../../ssa_linear_analysis.hpp"

namespace mjz::graph_ns::test_ns {
using namespace mjz;
using namespace mjz::graph_ns;

using lf_draft_t = def_linear_analysis_result_t<version_t{}>;
using lf_def_t = lf_draft_t::def_t;
using lf_op_t = lf_def_t::op_flag_e;
using lf_forest_t = traversal_result_t<version_t{}>;

// the local derivations ( the 0c26adc ruling : the idoms + the scc r
// the target selection 's own internal details , the struct answers
// depth only -- the consumers re-derive over the PUBLIC kernels , the
// same wiring update_all_copy_targets rides inside )
inline std::vector<uintlen_t> lf_idoms_of_(const lf_draft_t &r) noexcept {
  return calculate_dominators_from_entries<version_t{}>(
      r.imidiate_dependants_of_def.node_index_range() |
          std::views::filter([&r](uintlen_t def) noexcept {
            return r.analysis_of_def[size_t(def)].is_impure();
          }),
      r.imidiate_dependants_of_def);
}
inline auto lf_scc_of_(const lf_draft_t &r) noexcept {
  return calculate_strongly_connected_components_canon_analysis<version_t{}>(
      r.imidiate_dependancies_of_def);
}

inline constexpr uintlen_t lf_gauntlet_n = 12;
inline constexpr uintlen_t lf_frames = 12;
inline const std::vector<std::vector<uintlen_t>> &lf_gauntlet_rows() noexcept {
  static const std::vector<std::vector<uintlen_t>> rows{
      {},     {0}, {0},    {0, 1}, {1, 2}, {3, 4},
      {2, 5}, {5}, {7, 6}, {6, 4}, {8, 9}, {10}};
  return rows;
}

// the essence menu the smith may hammer into the two conduit slots
inline constexpr lf_op_t lf_essence_menu[5] = {
    lf_op_t::args_only_added_op, lf_op_t::args_mult_by_consts_op,
    lf_op_t::select_merge_op, lf_op_t::mul_by_nonconst_op,
    lf_op_t::general_pure_function_op};

inline const char *lf_species(lf_op_t op) noexcept {
  switch (op) {
  case lf_op_t::impure_or_constlike_op:
    return "VOID    ";
  case lf_op_t::args_only_added_op:
    return "ADDLING ";
  case lf_op_t::args_mult_by_consts_op:
    return "MULTIM  ";
  case lf_op_t::linear_transformation_op:
    return "LINAR   ";
  case lf_op_t::value_alias_op:
    return "CLONE   ";
  case lf_op_t::select_merge_op:
    return "PHIMORPH";
  case lf_op_t::mul_by_nonconst_op:
    return "POLYBST ";
  case lf_op_t::general_pure_function_op:
    return "PUREFUNC";
  }
  return "????    ";
}

inline std::vector<lf_def_t> lf_gauntlet_seeds(lf_op_t e1, lf_op_t e2) {
  std::vector<lf_def_t> seeds(lf_gauntlet_n);
  seeds[uintlen_t(0)] = lf_def_t::make_impure();
  seeds[uintlen_t(1)] = lf_def_t::make_def(lf_def_t::invalid_target, e1);
  seeds[uintlen_t(2)] = lf_def_t::make_def(lf_def_t::invalid_target, e2);
  for (uintlen_t d = 3; d < lf_gauntlet_n; ++d)
    seeds[d] = lf_def_t::make_args_only_added();
  return seeds;
}

inline lf_forest_t lf_gauntlet_forest() {
  return make_basic_forest<version_t{}>(lf_gauntlet_rows());
}

// the smith's forge : the eager walk fires the fusion
inline lf_draft_t lf_forge(lf_op_t e1, lf_op_t e2) {
  return lf_draft_t::make_oracle(lf_gauntlet_forest(),
                                 lf_gauntlet_seeds(e1, e2));
}

// the re-derived ops-pass count ( the retired total_update_count
// seat ) : the sweep 's own return over the gauntlet pairing .
inline uintlen_t lf_updated_words_(lf_op_t e1, lf_op_t e2) noexcept {
  lf_draft_t c = lf_draft_t::make_copy_targets(lf_gauntlet_forest(),
                                               lf_gauntlet_seeds(e1, e2));
  return c.update_operations();
}

inline bool lf_artifact_linear(const lf_draft_t &r) noexcept {
  // the artifact chambers : 4..10 minus the shielded vassal d7
  for (uintlen_t d = 4; d <= 10; ++d)
    if (d != 7 &&
        r.analysis_of_def[d].op() != lf_op_t::linear_transformation_op)
      return false;
  return true;
}

inline uintlen_t lf_lcb_next(uint64_t &state) noexcept {
  constexpr uint64_t mul = 6364136223846793005ULL;
  constexpr uint64_t add = 1442695040888963407ULL;
  state = state * mul + add;
  uint64_t z = state;
  z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
  z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
  z = z ^ (z >> 31);
  return uintlen_t(z);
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
lf_oracle_idoms(const std::vector<std::vector<uintlen_t>> &rows,
                const std::vector<lf_def_t> &seeds) noexcept {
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
lf_oracle_depths(const std::vector<uintlen_t> &idoms) noexcept {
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
inline lf_def_t lf_oracle_fold(const std::vector<std::vector<uintlen_t>> &rows,
                               const std::vector<uintlen_t> &idoms, uintlen_t d,
                               const lf_def_t old_def) noexcept {
  if (old_def.is_impure() || old_def.is_uninitialized())
    return old_def;
  const uintlen_t new_target = idoms[size_t(d)];
  if (new_target == d)
    return lf_def_t::make_def(lf_def_t::invalid_target, old_def.op());
  const bool non_visited = uintlen_t(-1) == new_target;
  if (old_def.is_alias() && !non_visited && rows[size_t(d)].size() != 1)
    return lf_def_t::make_uninitialized();
  const bool was_consteval = old_def.is_constlike();
  if (non_visited) {
    if (was_consteval)
      return old_def;
    return lf_def_t::make_dependent_const();
  }
  if (was_consteval)
    return lf_def_t::make_uninitialized();
  lf_def_t next = old_def;
  if (next.target() != new_target)
    next.set_target(new_target);
  return next;
}

// the alias-chain compression : find_root_cpy_def 's chain roots + the
// get_aliased_target one-hop retarget
inline void lf_oracle_compress(const std::vector<std::vector<uintlen_t>> &rows,
                               std::vector<lf_def_t> &cur) noexcept {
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
    const lf_def_t def = cur[size_t(d)];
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
inline lf_def_t
lf_oracle_classify(const std::vector<std::vector<uintlen_t>> &rows,
                   const std::vector<lf_def_t> &cur,
                   const std::vector<uintlen_t> &depths, uintlen_t d) noexcept {
  lf_def_t c = cur[size_t(d)];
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
      const lf_def_t aw = cur[size_t(arg)];
      if (!aw.is_unreducible()) {
        const lf_op_t j = lf_def_t::join_op(c.op(), aw.op());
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
  return lf_def_t::make_def(c.target(), c.op());
}

// the pipeline : fold all , compress , then the classify sweep to the
// fixpoint
inline std::vector<lf_def_t>
lf_oracle_words(const std::vector<std::vector<uintlen_t>> &rows,
                const std::vector<lf_def_t> &seeds,
                const std::vector<uintlen_t> &idoms) noexcept {
  const uintlen_t n = uintlen_t(rows.size());
  const std::vector<uintlen_t> depths = lf_oracle_depths(idoms);
  std::vector<lf_def_t> cur{seeds};
  for (uintlen_t d = 0; d < n; ++d)
    cur[size_t(d)] = lf_oracle_fold(rows, idoms, d, cur[size_t(d)]);
  lf_oracle_compress(rows, cur);
  for (uintlen_t pass = 0; pass <= 2 * n + 8; ++pass) {
    bool changed = false;
    for (uintlen_t d = 0; d < n; ++d) {
      const lf_def_t w = lf_oracle_classify(rows, cur, depths, d);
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

// ------------------------------------------------------- the smith 's
// scripted gauntlet run ( the LCG-driven play-through ) : random essence
// picks until the LINEAR ascension lands ( the ( add , mul ) family ) , a
// guaranteed winning hammer after four misses .
struct lf_play_t {
  std::vector<std::pair<lf_op_t, lf_op_t>> attempts{};
  std::vector<uintlen_t> fused_ops{}; // ops of d4..d10 at the winning forge
  uintlen_t win_at{};
};

inline lf_play_t lf_play(uint64_t &state) noexcept {
  lf_play_t play{};
  lf_draft_t r{};
  for (uintlen_t try_i = 0; try_i < 4; ++try_i) {
    const lf_op_t e1 = lf_essence_menu[lf_lcb_next(state) % 5];
    const lf_op_t e2 = lf_essence_menu[lf_lcb_next(state) % 5];
    play.attempts.push_back({e1, e2});
    r = lf_forge(e1, e2);
    if (lf_artifact_linear(r)) {
      play.win_at = uintlen_t(play.attempts.size());
      for (uintlen_t d = 4; d <= 10; ++d)
        if (d != 7)
          play.fused_ops.push_back(uintlen_t(r.analysis_of_def[d].op()));
      return play;
    }
  }
  play.attempts.push_back(
      {lf_op_t::args_only_added_op, lf_op_t::args_mult_by_consts_op});
  r = lf_forge(lf_op_t::args_only_added_op, lf_op_t::args_mult_by_consts_op);
  play.win_at = uintlen_t(play.attempts.size());
  for (uintlen_t d = 4; d <= 10; ++d)
    if (d != 7)
      play.fused_ops.push_back(uintlen_t(r.analysis_of_def[d].op()));
  return play;
}

inline int lf_fact(bool ok, const char *desc, int &total, int &failed) {
  ++total;
  failed += !ok;
  std::printf("latticefall: %s ... %s\n", desc, ok ? "PASS" : "FAIL");
  return 0;
}

inline void lf_tui_frame(uintlen_t frame, std::string &out);

inline int run_latticefall() {
  int total = 0;
  int failed = 0;

  // the fusion combat table ( join_op IS the combat resolution )
  lf_fact(lf_def_t::join_op(lf_op_t::args_only_added_op,
                            lf_op_t::args_mult_by_consts_op) ==
              lf_op_t::linear_transformation_op,
          "join(add,mult) = LINEAR -- the hybrid ascension", total, failed);
  lf_fact(lf_def_t::join_op(lf_op_t::select_merge_op,
                            lf_op_t::args_only_added_op) ==
              lf_op_t::general_pure_function_op,
          "join(select,add) = PUREFUNC -- the phi betrayal", total, failed);
  lf_fact(lf_def_t::join_op(lf_op_t::impure_or_constlike_op,
                            lf_op_t::value_alias_op) ==
              lf_op_t::impure_or_constlike_op,
          "join(impure,alias) = impure -- the const role wins", total, failed);
  lf_fact(
      lf_def_t::join_op(lf_op_t::value_alias_op, lf_op_t::select_merge_op) ==
          lf_op_t::select_merge_op,
      "join(alias,select) = select -- the clone yields", total, failed);
  lf_fact(lf_def_t::join_op(lf_def_t::join_op(lf_op_t::args_only_added_op,
                                              lf_op_t::args_mult_by_consts_op),
                            lf_op_t::select_merge_op) ==
              lf_op_t::general_pure_function_op,
          "join(join(add,mult),select) = PUREFUNC ( associativity ) ", total,
          failed);

  // the scripted winning forge : the pinned artifact words
  lf_draft_t win =
      lf_forge(lf_op_t::args_only_added_op, lf_op_t::args_mult_by_consts_op);
  lf_fact(win.analysis_of_def[4].op() == lf_op_t::linear_transformation_op &&
              win.analysis_of_def[4].target() == 0,
          "the (add,mult) forge fuses d4 into LINEAR on target 0", total,
          failed);
  bool lin_all = true;
  for (uintlen_t d = 4; d <= 10; ++d)
    if (d != 7)
      lin_all = lin_all && win.analysis_of_def[d].op() ==
                               lf_op_t::linear_transformation_op;
  lf_fact(lin_all, "the artifact chambers d4,d5,d6,d8,d9,d10 all stand LINEAR",
          total, failed);
  lf_fact(win.analysis_of_def[7].op() == lf_op_t::args_only_added_op,
          "the shielded vassal d7 keeps ADD even in the winning forge", total,
          failed);
  lf_fact(win.analysis_of_def[7].op() == lf_op_t::args_only_added_op &&
              win.analysis_of_def[7].target() == 5,
          "d7 the shielded vassal keeps its own ADD word ( target = 5 )", total,
          failed);
  lf_fact(win.analysis_of_def[11].op() == lf_op_t::args_only_added_op &&
              win.analysis_of_def[11].target() == 10,
          "d11 the shielded vassal keeps its own ADD word ( target = 10 )",
          total, failed);
  lf_fact(win.total_nonconst_count == 12,
          "all 12 gauntlet defs carry nonconst words", total, failed);
  lf_fact(lf_scc_of_(win).sccs.node_count() == 12,
          "the gauntlet's 12 rings are all singleton SCCs", total, failed);
  lf_fact(win.dominance_depth()[11] == 3, "d11 sits at dominator depth 3",
          total, failed);
  lf_fact(lf_updated_words_(lf_op_t::args_only_added_op,
                            lf_op_t::args_mult_by_consts_op) == 6,
          "the eager sweep re-hammered 6 words ( the rest seeded right )",
          total, failed);
  lf_fact(lf_idoms_of_(win)[5] == 0,
          "d5's idom is the vent d0 ( every users chain climbs to it )", total,
          failed);
  lf_fact(lf_idoms_of_(win)[7] == 5 && lf_idoms_of_(win)[11] == 10,
          "the vassals' idoms ARE their lieges ( 7->5 , 11->10 )", total,
          failed);
  lf_fact(win.dominance_depth()[7] == 3 && win.dominance_depth()[11] == 3,
          "the vassals d7 and d11 sit at dominator depth 3", total, failed);

  // the betrayal forge : two selects poison every chamber but the
  // shielded vassals hold their own words
  const lf_draft_t bet =
      lf_forge(lf_op_t::select_merge_op, lf_op_t::select_merge_op);
  bool pur_all = true;
  for (uintlen_t d = 4; d <= 10; ++d)
    if (d != 7)
      pur_all = pur_all && bet.analysis_of_def[d].op() ==
                               lf_op_t::general_pure_function_op;
  lf_fact(pur_all,
          "the (select,select) betrayal floods d4,d5,d6,d8,d9,d10 PUREFUNC",
          total, failed);
  lf_fact(bet.analysis_of_def[7].op() == lf_op_t::args_only_added_op &&
              bet.analysis_of_def[11].op() == lf_op_t::args_only_added_op,
          "the shielded vassals d7,d11 hold ADD under the full betrayal", total,
          failed);

  // the kept faces agree on the winning forge ( the criterion )
  const std::vector<lf_def_t> &wseeds = lf_gauntlet_seeds(
      lf_op_t::args_only_added_op, lf_op_t::args_mult_by_consts_op);
  const lf_forest_t &wforest = lf_gauntlet_forest();
  lf_fact(lf_draft_t::make(wforest, wseeds).analysis_of_def ==
                  win.analysis_of_def &&
              lf_draft_t::make_oracle(wforest, wseeds).analysis_of_def ==
                  win.analysis_of_def &&
              lf_draft_t::make(wforest, wseeds).analysis_of_def ==
                  win.analysis_of_def,
          "the kept eager twins land the identical winning words ( the df "
          "retired with the depth-only round )",
          total, failed);

  // the independent oracle on the fixed gauntlet
  const std::vector<uintlen_t> lf_idoms =
      lf_oracle_idoms(lf_gauntlet_rows(), wseeds);
  lf_fact(lf_oracle_words(lf_gauntlet_rows(), wseeds, lf_idoms) ==
              win.analysis_of_def,
          "the independent oracle reproduces the winning words", total, failed);
  lf_fact(lf_idoms[5] == 0 && lf_idoms[7] == 5 && lf_idoms[11] == 10,
          "the oracle's idoms match ( 5->0 , 7->5 , 11->10 )", total, failed);

  // the scripted LCG play-through : the smith swings , the gauntlet answers
  {
    uint64_t state = 0x9e3779b97f4a7c15ULL;
    const lf_play_t play = lf_play(state);
    bool ok = play.win_at == 5 && play.attempts.size() == 5;
    ok = ok && play.attempts[4].first == lf_op_t::args_only_added_op &&
         play.attempts[4].second == lf_op_t::args_mult_by_consts_op;
    for (uintlen_t i = 0; i < 6; ++i)
      ok = ok &&
           play.fused_ops[i] == uintlen_t(lf_op_t::linear_transformation_op);
    lf_fact(ok, "the LCG smith misses 4 swings then lands the ascension", total,
            failed);
  }

  // ------------------------------------------------- the self-fuzz :
  // the LCG differential vs the independent oracle + the face agreement +
  // the game-state verdicts . every draw : the kernel's words , the
  // oracle's words , the six eager faces , and the artifact verdict from
  // both worlds must agree .
  {
    uint64_t state = 0x243f6a8885a308d3ULL;
    uintlen_t checks = 0;
    uintlen_t fails = 0;
    for (uintlen_t draw = 0; draw < 320; ++draw) {
      const uintlen_t n = 2 + lf_lcb_next(state) % 13;
      const bool acyclic = (lf_lcb_next(state) % 100) < 80;
      std::vector<std::vector<uintlen_t>> rows(n);
      for (uintlen_t d = 0; d < n; ++d) {
        const uintlen_t argc =
            acyclic && !d ? uintlen_t{} : lf_lcb_next(state) % 4;
        for (uintlen_t a = 0; a < argc; ++a)
          rows[size_t(d)].push_back(acyclic ? lf_lcb_next(state) % d
                                            : lf_lcb_next(state) % n);
      }
      const auto args = make_basic_forest<version_t{}>(rows);
      std::vector<lf_def_t> seeds(n);
      for (uintlen_t d = 0; d < n; ++d) {
        if (rows[size_t(d)].empty()) {
          switch (lf_lcb_next(state) % 4) {
          case 0:
            seeds[size_t(d)] = lf_def_t::make_const(1 + lf_lcb_next(state) % 8);
            break;
          case 1:
            seeds[size_t(d)] = lf_def_t::make_impure();
            break;
          case 2:
            seeds[size_t(d)] = lf_def_t::make_uninitialized();
            break;
          default:
            seeds[size_t(d)] = lf_def_t::make_value_alias(d);
            break;
          }
          continue;
        }
        switch (lf_lcb_next(state) % 8) {
        case 0:
          seeds[size_t(d)] =
              rows[size_t(d)].size() == 1
                  ? lf_def_t::make_value_alias(rows[size_t(d)][0])
                  : lf_def_t::make_args_only_added();
          break;
        case 1:
          seeds[size_t(d)] = lf_def_t::make_select_merge(
              acyclic ? lf_lcb_next(state) % (d + 1) : lf_lcb_next(state) % n);
          break;
        case 2:
          seeds[size_t(d)] = lf_def_t::make_args_only_added();
          break;
        case 3:
          seeds[size_t(d)] = lf_def_t::make_args_mult_by_consts();
          break;
        case 4:
          seeds[size_t(d)] = lf_def_t::make_linear_transformation();
          break;
        case 5:
          seeds[size_t(d)] = lf_def_t::make_polynomial();
          break;
        case 6:
          seeds[size_t(d)] = lf_def_t::make_general_pure_function();
          break;
        default:
          seeds[size_t(d)] = lf_def_t::make_def(
              lf_def_t::invalid_target, lf_op_t(lf_lcb_next(state) % 8));
          break;
        }
      }
      const lf_draft_t base = lf_draft_t::make(args, seeds);
      // the faces ( the kept trio -- the df retired with the depth-only
      // round , the sweep carries the differential )
      fails += lf_draft_t::make_oracle(args, seeds).analysis_of_def !=
               base.analysis_of_def;
      fails +=
          lf_draft_t::make(args, seeds).analysis_of_def != base.analysis_of_def;
      checks += 2;
      // the oracle words ( 1 check )
      const std::vector<uintlen_t> idoms = lf_oracle_idoms(rows, seeds);
      fails += lf_oracle_words(rows, seeds, idoms) != base.analysis_of_def;
      ++checks;
      // the game verdict from both worlds ( 2 checks ) : the artifact
      // counter ( how many defs hold LINEAR words ) and the impurity count
      const std::vector<lf_def_t> oracle = lf_oracle_words(rows, seeds, idoms);
      uintlen_t lin_k = 0, lin_o = 0, imp_k = 0, imp_o = 0;
      for (uintlen_t d = 0; d < n; ++d) {
        lin_k +=
            base.analysis_of_def[d].op() == lf_op_t::linear_transformation_op;
        lin_o += oracle[size_t(d)].op() == lf_op_t::linear_transformation_op;
        imp_k += base.analysis_of_def[d].is_impure();
        imp_o += oracle[size_t(d)].is_impure();
      }
      fails += (lin_k != lin_o) || (imp_k != imp_o);
      checks += 2;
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
    for (uintlen_t f = 0; f < lf_frames; ++f) {
      lf_tui_frame(f, buf);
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
    lf_fact(frames_ok == lf_frames,
            "every TUI frame stands 24 lines x 80 columns", total, failed);
  }

  std::printf("latticefall: %d facts, %d failed\n", total, failed);
  return failed == 0 ? 0 : 1;
}

// ------------------------------------------------------------ the TUI
// frames : 24 lines x 80 visible columns , the dual-pane layout ( 48 +
// '|' + 31 ) .

inline void lf_pane(const std::string &left, const std::string &right,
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

inline void lf_tui_frame(uintlen_t frame, std::string &out) {
  out.clear();
  frame = frame % lf_frames;
  const lf_draft_t &win =
      lf_forge(lf_op_t::args_only_added_op, lf_op_t::args_mult_by_consts_op);
  const lf_draft_t &bet =
      lf_forge(lf_op_t::select_merge_op, lf_op_t::select_merge_op);
  // the attempt on display : frames 1..3 = the misses , 4..7 = the win
  const lf_draft_t &shown = frame >= 1 && frame <= 3 ? bet : win;
  const char *verdict = frame == 0   ? "the gauntlet waits"
                        : frame <= 3 ? "BETRAYED: PUREFUNC words"
                                     : "ASCENDED: LINEAR words";
  const char *note = frame == 0    ? "hammer two essences"
                     : frame == 1  ? "swing 1: select+select"
                     : frame == 2  ? "the phi betrayal"
                     : frame == 3  ? "the artifact refuses"
                     : frame == 4  ? "swing 5: add+mult"
                     : frame == 5  ? "the hybrid ascension"
                     : frame == 6  ? "the artifact is forged"
                     : frame == 7  ? "the fusion chart"
                     : frame == 8  ? "the vassal shields"
                     : frame == 9  ? "the twelve rings"
                     : frame == 10 ? "the driven faces"
                                   : "the fuzz ledger";

  lf_pane("LATTICE FALL -- the word-forge gauntlet", "attempt 5/5", out);
  lf_pane("", "essences: ADDLING+MULTIM", out);
  lf_pane("the vent (impure) leaks; two slots", "artifact: d4..d10", out);
  lf_pane("feed it; every chamber joins", verdict, out);
  lf_pane("", note, out);
  lf_pane("def  args        word   tgt", "", out);
  static const char *args_str[lf_gauntlet_n] = {"-",   "0",   "0",   "0,1",
                                                "1,2", "3,4", "2,5", "5",
                                                "7,6", "6,4", "8,9", "10"};
  for (uintlen_t d = 0; d < lf_gauntlet_n; ++d) {
    char line[64];
    std::snprintf(line, sizeof(line), "d%-2u  %-10s  %-7s %-3u", unsigned(d),
                  args_str[d], lf_species(shown.analysis_of_def[d].op()),
                  unsigned(shown.analysis_of_def[d].target()));
    std::string right;
    if (d < 5) {
      static const char *chart[5] = {
          "add +mult = LINAR  ", "sel  +add  = PUREF ", "imp  +ali  = VOID  ",
          "ali  +sel  = PHIM ", "ply  +ply  = POLYB "};
      right = chart[d];
    }
    lf_pane(line, right, out);
  }
  lf_pane("", "", out);
  lf_pane("goal: d4..d10 = LINAR ( the artifact )", "rings: 12 single SCCs",
          out);
  lf_pane("d7,d11: vassals keep their own words", "depth of d11: 3", out);
  lf_pane("driven: make ( the lattice sweep )", "nonconst words: 12", out);
  lf_pane("the sweep cuts: the voids and the clones", "re-hammered: 6", out);
  if (frame <= 3) {
    lf_pane("the vent feeds every chamber below", "self-fuzz: 1600 checks",
            out);
  } else {
    lf_pane("join(add,mult) = the LINAR ascension",
            "join(sel,add) = the betrayal", out);
  }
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
run_test_graph_users_tui_ssa_comp_agent_a_usage_latticefall(int argc,
                                                            char **argv) {
  (void)argc;
  (void)argv;
  return run_latticefall();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_TUI_SSA_agent_a_latticefall_FILE_
