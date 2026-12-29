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
// wordforge -- the relay gauntlet : a single-elimination bracket of defs
// whose merges ARE join_op combats , a toposort round schedule ( my own
// plain Kahn peel ) , and a copy-relay of aliases that must ALL compress
// onto the champion ( update_all_copy_targets 's alias-chain
// compression ) . the dark horse is a POLYBST seed : its rank poisons
// the champion's cone-join into POLYBST ; purify the horse into MULTIM
// and the champion ascends LINEAR . the villain drops the baton ( an
// uninit mid-relay ) -- the chain stops at the drop , the relay leaks ;
// a const decoy breaks the same way ( the fold 's const rule ) .
#ifndef MJZ_TUI_SSA_agent_a_wordforge_FILE_
#define MJZ_TUI_SSA_agent_a_wordforge_FILE_
#include "../../../../scc_analysis.hpp"
#include "../../../../ssa_linear_analysis.hpp"

namespace mjz::graph_ns::test_ns {
using namespace mjz;
using namespace mjz::graph_ns;

using wf_draft_t = def_linear_analysis_result_t<version_t{}>;
using wf_def_t = wf_draft_t::def_t;
using wf_op_t = wf_def_t::op_flag_e;
using wf_forest_t = traversal_result_t<version_t{}>;

// the local derivations ( the 0c26adc ruling : the idoms + the scc r
// the target selection 's own internal details , the struct answers
// depth only -- the consumers re-derive over the PUBLIC kernels , the
// same impure-only entry-set wiring update_all_copy_targets rides
// inside )
inline std::vector<uintlen_t> wf_idoms_of_(const wf_draft_t &r) noexcept {
  return calculate_dominators_from_entries<version_t{}>(
      r.imidiate_dependants_of_def.node_index_range() |
          std::views::filter([&r](uintlen_t def) noexcept {
            return r.analysis_of_def[size_t(def)].is_impure();
          }),
      r.imidiate_dependants_of_def);
}
inline auto wf_scc_of_(const wf_draft_t &r) noexcept {
  return calculate_strongly_connected_components_canon_analysis<version_t{}>(
      r.imidiate_dependancies_of_def);
}

inline constexpr uintlen_t wf_n = 10;
inline constexpr uintlen_t wf_frames = 12;
inline constexpr uintlen_t wf_champion = 6;
inline constexpr uintlen_t wf_horse = 4;
inline constexpr uintlen_t wf_relay1 = 7;
inline constexpr uintlen_t wf_relay2 = 8;
inline constexpr uintlen_t wf_relay3 = 9;

inline const std::vector<std::vector<uintlen_t>> &wf_rows() noexcept {
  // the bracket : d0 the vent ; d1,d2 the openers ; d3 the QF merge ;
  // d4 the dark horse ; d5 the semifinal ; d6 the champion ( drinks the
  // vent directly : arg 0 ) ; d7..d9 the copy-relay
  static const std::vector<std::vector<uintlen_t>> rows{
      {}, {0}, {0}, {1, 2}, {0}, {3, 4}, {5, 0}, {6}, {7}, {8}};
  return rows;
}

inline wf_forest_t wf_forest() {
  return make_basic_forest<version_t{}>(wf_rows());
}

// the bracket seeds : horse = the dark horse 's op ( ply poisons ,
// mult purifies ) ; the relay slot 7/8/9 may carry a broken baton
// ( uninit or a const decoy ) , 0 = none
inline std::vector<wf_def_t> wf_seeds(wf_op_t horse, uintlen_t broken_slot = 0,
                                      bool const_decoy = false) {
  std::vector<wf_def_t> seeds(wf_n);
  seeds[0] = wf_def_t::make_impure();
  seeds[1] = wf_def_t::make_args_only_added();
  seeds[2] = wf_def_t::make_args_mult_by_consts();
  seeds[3] = wf_def_t::make_args_only_added();
  seeds[wf_horse] = wf_def_t::make_def(wf_def_t::invalid_target, horse);
  seeds[5] = wf_def_t::make_args_only_added();
  seeds[wf_champion] = wf_def_t::make_args_mult_by_consts();
  seeds[wf_relay1] = wf_def_t::make_value_alias(wf_champion);
  seeds[wf_relay2] = wf_def_t::make_value_alias(wf_relay1);
  seeds[wf_relay3] = wf_def_t::make_value_alias(wf_relay2);
  if (broken_slot == wf_relay1 || broken_slot == wf_relay2 ||
      broken_slot == wf_relay3) {
    seeds[broken_slot] =
        const_decoy ? wf_def_t::make_const(5) : wf_def_t::make_uninitialized();
  }
  return seeds;
}

inline wf_draft_t wf_run(wf_op_t horse, uintlen_t broken_slot = 0,
                         bool const_decoy = false) {
  return wf_draft_t::make(wf_forest(),
                          wf_seeds(horse, broken_slot, const_decoy));
}

inline const char *wf_species(wf_op_t op) noexcept {
  switch (op) {
  case wf_op_t::impure_or_constlike_op:
    return "VOID    ";
  case wf_op_t::args_only_added_op:
    return "ADDLING ";
  case wf_op_t::args_mult_by_consts_op:
    return "MULTIM  ";
  case wf_op_t::linear_transformation_op:
    return "LINAR   ";
  case wf_op_t::value_alias_op:
    return "CLONE   ";
  case wf_op_t::select_merge_op:
    return "PHIMORPH";
  case wf_op_t::mul_by_nonconst_op:
    return "POLYBST ";
  case wf_op_t::general_pure_function_op:
    return "PUREFUNC";
  }
  return "????    ";
}

// the relay verdicts , read off the words : how many relay defs carry
// the champion 's target ( the compression ) , and how many batons broke
inline uintlen_t wf_relay_count(const std::vector<wf_def_t> &words) noexcept {
  uintlen_t c = 0;
  for (uintlen_t d = wf_relay1; d <= wf_relay3; ++d)
    c +=
        words[size_t(d)].is_alias() && words[size_t(d)].target() == wf_champion;
  return c;
}
inline uintlen_t wf_uninit_count(const std::vector<wf_def_t> &words) noexcept {
  uintlen_t c = 0;
  for (const wf_def_t &w : words)
    c += w.is_uninitialized();
  return c;
}

// the round schedule : my own plain Kahn peel ( the longest-path layer
// table -- no lib call ) . the layer = the round a contender fights in .
inline std::vector<uintlen_t>
wf_kahn_layers(const std::vector<std::vector<uintlen_t>> &rows) noexcept {
  const uintlen_t n = uintlen_t(rows.size());
  std::vector<std::vector<uintlen_t>> users(n);
  for (uintlen_t d = 0; d < n; ++d)
    for (uintlen_t a : rows[size_t(d)])
      users[size_t(a)].push_back(d);
  std::vector<uintlen_t> layer(n, 0);
  std::vector<uintlen_t> indeg(n, 0);
  for (uintlen_t d = 0; d < n; ++d)
    indeg[size_t(d)] = uintlen_t(rows[size_t(d)].size());
  std::vector<uintlen_t> ready{};
  for (uintlen_t d = 0; d < n; ++d)
    if (!indeg[size_t(d)])
      ready.push_back(d);
  for (uintlen_t head = 0; head < ready.size(); ++head) {
    const uintlen_t v = ready[size_t(head)];
    for (uintlen_t u : users[size_t(v)]) {
      layer[size_t(u)] = layer[size_t(v)] + 1 > layer[size_t(u)]
                             ? layer[size_t(v)] + 1
                             : layer[size_t(u)];
      if (--indeg[size_t(u)] == 0)
        ready.push_back(u);
    }
  }
  return layer;
}

inline uintlen_t wf_lcg_next(uint64_t &state) noexcept {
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
wf_oracle_idoms(const std::vector<std::vector<uintlen_t>> &rows,
                const std::vector<wf_def_t> &seeds) noexcept {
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
    const uintlen_t v = queue[size_t(head)];
    for (uintlen_t u : users[size_t(v)]) {
      if (seen[size_t(u)])
        continue;
      seen[size_t(u)] = 1;
      queue.push_back(u);
    }
  }
  // the iterative dominator sets , NO virtual root inside the sets :
  // dom ( entry ) = { entry } ; dom ( v ) = ( intersection of the preds '
  // dom sets ) union { v }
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
wf_oracle_depths(const std::vector<uintlen_t> &idoms) noexcept {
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
inline wf_def_t wf_oracle_fold(const std::vector<std::vector<uintlen_t>> &rows,
                               const std::vector<uintlen_t> &idoms, uintlen_t d,
                               const wf_def_t old_def) noexcept {
  if (old_def.is_impure() || old_def.is_uninitialized())
    return old_def;
  const uintlen_t new_target = idoms[size_t(d)];
  if (new_target == d)
    return wf_def_t::make_def(wf_def_t::invalid_target, old_def.op());
  const bool non_visited = uintlen_t(-1) == new_target;
  if (old_def.is_alias() && !non_visited && rows[size_t(d)].size() != 1)
    return wf_def_t::make_uninitialized();
  const bool was_consteval = old_def.is_constlike();
  if (non_visited) {
    if (was_consteval)
      return old_def;
    return wf_def_t::make_dependent_const();
  }
  if (was_consteval)
    return wf_def_t::make_uninitialized();
  wf_def_t next = old_def;
  if (next.target() != new_target)
    next.set_target(new_target);
  return next;
}

// the alias-chain compression : find_root_cpy_def 's chain roots + the
// get_aliased_target one-hop retarget
inline void wf_oracle_compress(const std::vector<std::vector<uintlen_t>> &rows,
                               std::vector<wf_def_t> &cur) noexcept {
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
    const wf_def_t def = cur[size_t(d)];
    uintlen_t tgt = def.target();
    if (!def.is_unreducible_or_alias() && def.has_target() &&
        cur[size_t(def.target())].is_alias())
      tgt = cur[size_t(def.target())].target();
    cur[size_t(d)].set_target(tgt);
  }
}

// the classify : the join walk ( the target excluded as the parameter ,
// the unreducible cut , the depth pruning , diving_min = 0 when no
// target )
inline wf_def_t
wf_oracle_classify(const std::vector<std::vector<uintlen_t>> &rows,
                   const std::vector<wf_def_t> &cur,
                   const std::vector<uintlen_t> &depths, uintlen_t d) noexcept {
  wf_def_t c = cur[size_t(d)];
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
      const wf_def_t aw = cur[size_t(arg)];
      if (!aw.is_unreducible()) {
        const wf_op_t j = wf_def_t::join_op(c.op(), aw.op());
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
  return wf_def_t::make_def(c.target(), c.op());
}

// the pipeline : fold all , compress , then the classify sweep to the
// fixpoint
inline std::vector<wf_def_t>
wf_oracle_words(const std::vector<std::vector<uintlen_t>> &rows,
                const std::vector<wf_def_t> &seeds,
                const std::vector<uintlen_t> &idoms) noexcept {
  const uintlen_t n = uintlen_t(rows.size());
  const std::vector<uintlen_t> depths = wf_oracle_depths(idoms);
  std::vector<wf_def_t> cur{seeds};
  for (uintlen_t d = 0; d < n; ++d)
    cur[size_t(d)] = wf_oracle_fold(rows, idoms, d, cur[size_t(d)]);
  wf_oracle_compress(rows, cur);
  for (uintlen_t pass = 0; pass <= 2 * n + 8; ++pass) {
    bool changed = false;
    for (uintlen_t d = 0; d < n; ++d) {
      const wf_def_t w = wf_oracle_classify(rows, cur, depths, d);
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

// ---------------------------------------------------- the smith 's
// scripted gauntlet run ( the LCG-driven play-through ) : the tainted
// bracket ( the ply horse ) opens the show . the villain drops the baton
// at an LCG-chosen relay slot , the smith heals it , then the smith
// purifies the horse ( ply -> mult ) and the champion ascends LINEAR .
struct wf_play_t {
  uintlen_t beats{};
  uintlen_t villain_slot{};
  std::vector<uintlen_t> champ_op_per_beat{};
  std::vector<uintlen_t> relay_per_beat{};
  std::vector<uintlen_t> uninit_per_beat{};
};

inline wf_play_t wf_play(uint64_t &state) noexcept {
  wf_play_t play{};
  auto beat = [&](wf_op_t horse, uintlen_t broken_slot, bool decoy) {
    const wf_draft_t r = wf_run(horse, broken_slot, decoy);
    play.champ_op_per_beat.push_back(
        uintlen_t(r.analysis_of_def[wf_champion].op()));
    play.relay_per_beat.push_back(wf_relay_count(r.analysis_of_def));
    play.uninit_per_beat.push_back(wf_uninit_count(r.analysis_of_def));
    ++play.beats;
  };
  // beat 1 : the tainted bracket ( the ply horse , the champion POLYBST )
  beat(wf_op_t::mul_by_nonconst_op, 0, false);
  // beat 2 : the villain drops the baton at an LCG-chosen relay slot
  play.villain_slot = wf_relay1 + wf_lcg_next(state) % 3;
  beat(wf_op_t::mul_by_nonconst_op, play.villain_slot, false);
  // beat 3 : the smith heals the baton ( the relay restored )
  beat(wf_op_t::mul_by_nonconst_op, 0, false);
  // beat 4 : the smith purifies the horse -- the champion ascends LINEAR
  beat(wf_op_t::args_mult_by_consts_op, 0, false);
  return play;
}

inline int wf_fact(bool ok, const char *desc, int &total, int &failed) {
  ++total;
  failed += !ok;
  std::printf("wordforge: %s ... %s\n", desc, ok ? "PASS" : "FAIL");
  return 0;
}

inline void wf_tui_frame(uintlen_t frame, std::string &out);

template <class R, class seeds_t>
inline uintlen_t
wf_updated_words_(const basic_forest_t<version_t{}, R> &args_of_def,
                  const seeds_t &seed_analysis_of_def) noexcept {
  wf_draft_t c =
      wf_draft_t::make_copy_targets(args_of_def, seed_analysis_of_def);
  return c.update_operations();
}

inline int run_wordforge() {
  int total = 0;
  int failed = 0;

  // the tainted bracket : the ply horse poisons the champion
  wf_draft_t tainted = wf_run(wf_op_t::mul_by_nonconst_op);
  const std::vector<wf_def_t> &tw = tainted.analysis_of_def;
  wf_fact(tw[3].op() == wf_op_t::linear_transformation_op &&
              tw[3].target() == 0,
          "the QF merge d3 lands LINEAR on target 0 ( join(add,mult) )", total,
          failed);
  wf_fact(tw[5].op() == wf_op_t::mul_by_nonconst_op && tw[5].target() == 0,
          "the semifinal d5 falls to POLYBST ( join(LINAR,ply) )", total,
          failed);
  wf_fact(tw[wf_champion].op() == wf_op_t::mul_by_nonconst_op &&
              tw[wf_champion].target() == 0,
          "the tainted champion d6 is POLYBST on target 0", total, failed);
  wf_fact(tw[wf_champion].target() == wf_idoms_of_(tainted)[wf_champion],
          "the champion's word target IS its idom ( 0 == 0 )", total, failed);
  wf_fact(wf_relay_count(tw) == 3 && tw[wf_relay1].target() == wf_champion &&
              tw[wf_relay2].target() == wf_champion &&
              tw[wf_relay3].target() == wf_champion,
          "the whole copy-relay d7,d8,d9 compresses onto the champion", total,
          failed);
  wf_fact(tw[wf_relay2].op() == wf_op_t::value_alias_op &&
              tw[wf_relay3].op() == wf_op_t::value_alias_op,
          "the relay words stay CLONE ( the compression is the retarget )",
          total, failed);
  wf_fact(tainted.total_nonconst_count == 10,
          "all 10 bracket defs carry nonconst words", total, failed);
  wf_fact(wf_scc_of_(tainted).sccs.node_count() == 10,
          "the bracket's 10 rings are all singleton SCCs ( no re-matches )",
          total, failed);
  wf_fact(wf_updated_words_(wf_forest(),
                            wf_seeds(wf_op_t::mul_by_nonconst_op)) == 3,
          "the make sweep re-hammers exactly 3 words ( the ladder levels )",
          total, failed);
  wf_fact(tainted.dominance_depth()[wf_relay3] == 5,
          "the last relay d9 sits at dominator depth 5", total, failed);

  // the purified bracket : the champion ascends LINEAR
  wf_draft_t pure = wf_run(wf_op_t::args_mult_by_consts_op);
  const std::vector<wf_def_t> &pw = pure.analysis_of_def;
  wf_fact(pw[wf_horse].op() == wf_op_t::args_mult_by_consts_op &&
              pw[5].op() == wf_op_t::linear_transformation_op,
          "the purified horse : the semifinal d5 lands LINEAR", total, failed);
  wf_fact(pw[wf_champion].op() == wf_op_t::linear_transformation_op &&
              pw[wf_champion].target() == 0,
          "the purified champion d6 ascends LINEAR on target 0", total, failed);
  wf_fact(pw[wf_horse].op() != tw[wf_horse].op() &&
              pw[wf_champion].op() != tw[wf_champion].op(),
          "one seed change at d4 re-forges the whole bracket verdict", total,
          failed);

  // the villain 's baton drop and the const decoy
  wf_draft_t dropped =
      wf_run(wf_op_t::args_mult_by_consts_op, wf_relay2, false);
  const std::vector<wf_def_t> &dw = dropped.analysis_of_def;
  wf_fact(dw[wf_relay2].is_uninitialized() && wf_relay_count(dw) == 1,
          "the dropped baton : d8 breaks , only d7 still carries the "
          "champion",
          total, failed);
  wf_fact(dw[wf_relay3].target() == wf_relay2 &&
              dw[wf_relay3].op() == wf_op_t::value_alias_op,
          "the chain stops at the drop : d9 keeps a CLONE word on target 8",
          total, failed);
  wf_fact(dw[wf_champion].op() == wf_op_t::linear_transformation_op,
          "the champion holds LINEAR under the drop ( the cone is intact )",
          total, failed);
  wf_draft_t decoy = wf_run(wf_op_t::args_mult_by_consts_op, wf_relay2, true);
  wf_fact(decoy.analysis_of_def[wf_relay2].is_uninitialized() &&
              wf_relay_count(decoy.analysis_of_def) == 1,
          "the const decoy breaks the relay the same way ( the fold 's "
          "const rule )",
          total, failed);

  // the round schedule : my own plain Kahn peel
  {
    const std::vector<uintlen_t> layer = wf_kahn_layers(wf_rows());
    const uintlen_t r1 =
        uintlen_t((layer[1] == 1) + (layer[2] == 1) + (layer[wf_horse] == 1));
    const uintlen_t r2 = uintlen_t(layer[3] == 2);
    const uintlen_t r3 = uintlen_t(layer[5] == 3);
    const uintlen_t r4 = uintlen_t(layer[wf_champion] == 4);
    const uintlen_t r5 = uintlen_t(layer[wf_relay3] == 7);
    wf_fact(r1 == 3 && r2 == 1 && r3 == 1 && r4 == 1 && r5 == 1,
            "the Kahn schedule : R1={d1,d2,d4} R2={d3} R3={d5} R4={d6} "
            "R5..R7= the relay",
            total, failed);
  }

  // the kept faces agree on the tainted bracket ( the criterion -- the
  // df retired with the depth-only round , the sweep carries the
  // differential )
  {
    const wf_forest_t &forest = wf_forest();
    const std::vector<wf_def_t> &seeds = wf_seeds(wf_op_t::mul_by_nonconst_op);
    wf_fact(wf_draft_t::make_oracle(forest, seeds).analysis_of_def == tw &&
                wf_draft_t::make(forest, seeds).analysis_of_def == tw,
            "the kept eager twins land the identical tainted words", total,
            failed);
  }

  // the independent oracle : the tainted , the purified , the dropped
  {
    const std::vector<uintlen_t> idoms =
        wf_oracle_idoms(wf_rows(), wf_seeds(wf_op_t::mul_by_nonconst_op));
    wf_fact(wf_oracle_words(wf_rows(), wf_seeds(wf_op_t::mul_by_nonconst_op),
                            idoms) == tw,
            "the independent oracle reproduces the tainted words", total,
            failed);
  }
  {
    const std::vector<uintlen_t> idoms =
        wf_oracle_idoms(wf_rows(), wf_seeds(wf_op_t::args_mult_by_consts_op));
    wf_fact(
        wf_oracle_words(wf_rows(), wf_seeds(wf_op_t::args_mult_by_consts_op),
                        idoms) == pw,
        "the independent oracle reproduces the purified words", total, failed);
  }
  {
    const std::vector<uintlen_t> idoms = wf_oracle_idoms(
        wf_rows(), wf_seeds(wf_op_t::args_mult_by_consts_op, wf_relay2, false));
    wf_fact(wf_oracle_words(
                wf_rows(),
                wf_seeds(wf_op_t::args_mult_by_consts_op, wf_relay2, false),
                idoms) == dw,
            "the independent oracle reproduces the dropped-baton words", total,
            failed);
    wf_fact(idoms[wf_relay2] == wf_relay1 && idoms[wf_relay3] == wf_relay2,
            "the oracle's idoms match ( 8->7 , 9->8 )", total, failed);
  }

  // the scripted LCG gauntlet run
  {
    uint64_t state = 0xc2b2ae3d27d4eb4fULL;
    const wf_play_t play = wf_play(state);
    bool ok = play.beats == 4;
    // beat 1 : the tainted champion POLYBST , the relay whole
    ok = ok &&
         play.champ_op_per_beat[0] == uintlen_t(wf_op_t::mul_by_nonconst_op) &&
         play.relay_per_beat[0] == 3 && play.uninit_per_beat[0] == 0;
    // beat 2 : the villain 's drop at the LCG slot d7 ( the first relay )
    ok = ok && play.villain_slot == wf_relay1;
    ok = ok && play.relay_per_beat[1] == 0 && play.uninit_per_beat[1] == 1;
    // beat 3 : the healed relay ( still tainted )
    ok = ok && play.relay_per_beat[2] == 3 && play.uninit_per_beat[2] == 0 &&
         play.champ_op_per_beat[2] == uintlen_t(wf_op_t::mul_by_nonconst_op);
    // beat 4 : the purification -- the champion ascends LINEAR
    ok = ok &&
         play.champ_op_per_beat[3] ==
             uintlen_t(wf_op_t::linear_transformation_op) &&
         play.relay_per_beat[3] == 3;
    wf_fact(ok, "the LCG gauntlet : taint , drop@7 , heal , purify ( LINAR )",
            total, failed);
    wf_fact(play.villain_slot == wf_relay1,
            "the LCG villain drops the baton at relay slot d7 ( pinned )",
            total, failed);
    wf_fact(play.relay_per_beat[1] == 0,
            "the d7 drop empties the relay ( no alias reaches the champion )",
            total, failed);
  }

  // ------------------------------------------------- the self-fuzz :
  // the LCG differential vs the independent oracle + the face agreement +
  // the two relay verdicts ( the relay count and the uninit count ) from
  // both worlds .
  {
    uint64_t state = 0x45283e2d1f6a3b7cULL;
    uintlen_t checks = 0;
    uintlen_t fails = 0;
    for (uintlen_t draw = 0; draw < 400; ++draw) {
      const uintlen_t n = 2 + wf_lcg_next(state) % 13;
      const bool acyclic = (wf_lcg_next(state) % 100) < 80;
      std::vector<std::vector<uintlen_t>> rows(n);
      for (uintlen_t d = 0; d < n; ++d) {
        const uintlen_t argc =
            acyclic && !d ? uintlen_t{} : wf_lcg_next(state) % 4;
        for (uintlen_t a = 0; a < argc; ++a)
          rows[size_t(d)].push_back(acyclic ? wf_lcg_next(state) % d
                                            : wf_lcg_next(state) % n);
      }
      const auto args = make_basic_forest<version_t{}>(rows);
      std::vector<wf_def_t> seeds(n);
      for (uintlen_t d = 0; d < n; ++d) {
        if (rows[size_t(d)].empty()) {
          switch (wf_lcg_next(state) % 4) {
          case 0:
            seeds[size_t(d)] = wf_def_t::make_const(1 + wf_lcg_next(state) % 8);
            break;
          case 1:
            seeds[size_t(d)] = wf_def_t::make_impure();
            break;
          case 2:
            seeds[size_t(d)] = wf_def_t::make_uninitialized();
            break;
          default:
            seeds[size_t(d)] = wf_def_t::make_value_alias(d);
            break;
          }
          continue;
        }
        switch (wf_lcg_next(state) % 8) {
        case 0:
          seeds[size_t(d)] =
              rows[size_t(d)].size() == 1
                  ? wf_def_t::make_value_alias(rows[size_t(d)][0])
                  : wf_def_t::make_args_only_added();
          break;
        case 1:
          seeds[size_t(d)] = wf_def_t::make_select_merge(
              acyclic ? wf_lcg_next(state) % (d + 1) : wf_lcg_next(state) % n);
          break;
        case 2:
          seeds[size_t(d)] = wf_def_t::make_args_only_added();
          break;
        case 3:
          seeds[size_t(d)] = wf_def_t::make_args_mult_by_consts();
          break;
        case 4:
          seeds[size_t(d)] = wf_def_t::make_linear_transformation();
          break;
        case 5:
          seeds[size_t(d)] = wf_def_t::make_polynomial();
          break;
        case 6:
          seeds[size_t(d)] = wf_def_t::make_general_pure_function();
          break;
        default:
          seeds[size_t(d)] = wf_def_t::make_def(
              wf_def_t::invalid_target, wf_op_t(wf_lcg_next(state) % 8));
          break;
        }
      }
      const wf_draft_t base = wf_draft_t::make(args, seeds);
      // the faces ( the kept twins -- the df retired with the depth-only
      // round , the sweep carries the differential )
      fails += wf_draft_t::make_oracle(args, seeds).analysis_of_def !=
               base.analysis_of_def;
      fails +=
          wf_draft_t::make(args, seeds).analysis_of_def != base.analysis_of_def;
      checks += 2;
      // the oracle words ( 1 check )
      const std::vector<uintlen_t> idoms = wf_oracle_idoms(rows, seeds);
      const std::vector<wf_def_t> oracle = wf_oracle_words(rows, seeds, idoms);
      fails += oracle != base.analysis_of_def;
      ++checks;
      // the relay verdicts from both worlds ( 2 checks ) : the alias
      // count and the uninit count
      uintlen_t ali_k = 0, ali_o = 0, uni_k = 0, uni_o = 0;
      for (uintlen_t d = 0; d < n; ++d) {
        ali_k += base.analysis_of_def[size_t(d)].is_alias();
        ali_o += oracle[size_t(d)].is_alias();
        uni_k += base.analysis_of_def[size_t(d)].is_uninitialized();
        uni_o += oracle[size_t(d)].is_uninitialized();
      }
      fails += (ali_k != ali_o) || (uni_k != uni_o);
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
    for (uintlen_t f = 0; f < wf_frames; ++f) {
      wf_tui_frame(f, buf);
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
    wf_fact(frames_ok == wf_frames,
            "every TUI frame stands 24 lines x 80 columns", total, failed);
  }

  std::printf("wordforge: %d facts, %d failed\n", total, failed);
  return failed == 0 ? 0 : 1;
}

// ------------------------------------------------------------ the TUI
// frames : 24 lines x 80 visible columns , the dual-pane layout ( 48 +
// '|' + 31 ) .

inline void wf_pane(const std::string &left, const std::string &right,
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

inline void wf_tui_frame(uintlen_t frame, std::string &out) {
  out.clear();
  frame = frame % wf_frames;
  // the state on display : frames 1..2 = the taint , 3..4 = the drop ,
  // 5 = the heal , 6+ = the purified ascension
  const wf_op_t horse = (frame >= 1 && frame <= 5)
                            ? wf_op_t::mul_by_nonconst_op
                            : wf_op_t::args_mult_by_consts_op;
  const uintlen_t broken = (frame == 3 || frame == 4) ? wf_relay2 : 0;
  const wf_draft_t shown = wf_run(horse, broken, false);
  const std::vector<wf_def_t> &w = shown.analysis_of_def;
  const uintlen_t relay = wf_relay_count(w);
  const char *verdict = w[wf_champion].op() == wf_op_t::linear_transformation_op
                            ? "ASCENDED: LINEAR champion"
                            : "TAINTED: POLYBST champion";
  const char *note = frame == 0    ? "the forge waits ( purified )"
                     : frame == 1  ? "the ply dark horse enters"
                     : frame == 2  ? "join(LINAR,ply) = POLYBST"
                     : frame == 3  ? "the villain drops the baton at d8"
                     : frame == 4  ? "the chain stops at the drop"
                     : frame == 5  ? "the smith heals the relay"
                     : frame == 6  ? "the horse purified : mult"
                     : frame == 7  ? "the Kahn round schedule"
                     : frame == 8  ? "the relay compression chart"
                     : frame == 9  ? "the kept faces agree"
                     : frame == 10 ? "the depths of the relay"
                                   : "the fuzz ledger";

  wf_pane("WORDFORGE -- the relay gauntlet", "relay:", out);
  {
    char rstat[32];
    std::snprintf(rstat, sizeof(rstat), "%u of 3 carry", unsigned(relay));
    wf_pane("the merges ARE join_op combats", rstat, out);
  }
  wf_pane("the copy-relay compresses on the champ", verdict, out);
  wf_pane("the dark horse decides the final", note, out);
  wf_pane("", "upd/nonconst:", out);
  {
    char stat[32];
    std::snprintf(stat, sizeof(stat), "%u/%u",
                  unsigned(wf_updated_words_(wf_forest(),
                                             wf_seeds(horse, broken, false))),
                  unsigned(shown.total_nonconst_count));
    wf_pane("ch   args        word   liege", stat, out);
  }
  static const char *args_str[wf_n] = {"-",   "0",   "0", "0,1", "0",
                                       "3,4", "5,0", "6", "7",   "8"};
  for (uintlen_t d = 0; d < wf_n; ++d) {
    char line[64];
    char liege[16];
    if (w[size_t(d)].is_impure())
      std::snprintf(liege, sizeof(liege), "VENT");
    else if (!w[size_t(d)].has_target())
      std::snprintf(liege, sizeof(liege), "brokn");
    else
      std::snprintf(liege, sizeof(liege), "%u",
                    unsigned(w[size_t(d)].target()));
    std::snprintf(line, sizeof(line), "d%-2u  %-10s  %-7s %-4s", unsigned(d),
                  args_str[d], wf_species(w[size_t(d)].op()), liege);
    std::string right;
    if (d == 1 || d == 2)
      right = "R1 openers";
    else if (d == 3)
      right = "R2 QF: LINAR";
    else if (d == wf_horse)
      right = frame <= 5 ? "R1 dark horse" : "R1 purified";
    else if (d == 5)
      right = "R3 semifinal";
    else if (d == wf_champion)
      right = "R4 champion";
    else if (d >= wf_relay1)
      right =
          w[size_t(d)].target() == wf_champion ? "relay->champ" : "relay->drop";
    wf_pane(line, right, out);
  }
  wf_pane("", "", out);
  wf_pane("goal: champion d6 = LINAR ( tgt 0 )", "R1: d1 d2 d4", out);
  wf_pane("the relay d7,d8,d9 -> all on d6", "R2: d3  R3: d5", out);
  wf_pane("the drop at d8 breaks the chain", "R4: d6 ( drinks the vent )", out);
  wf_pane("driver: make ( the watershed face )", "self-fuzz: 2000 checks", out);
  wf_pane("the const decoy breaks it the same", "sccs: 10 single rings", out);
  wf_pane("join(add,mult) = LINAR ( the QF verdict )", "upd: 3 ladder levels",
          out);
  wf_pane("join(LINAR,ply) = POLYBST ( rank absorbs )",
          "depth of the last relay: 5", out);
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
run_test_graph_users_tui_ssa_comp_agent_a_usage_wordforge(int argc,
                                                          char **argv) {
  (void)argc;
  (void)argv;
  return run_wordforge();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_TUI_SSA_agent_a_wordforge_FILE_
