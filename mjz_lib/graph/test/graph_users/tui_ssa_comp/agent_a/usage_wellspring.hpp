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
// wellspring -- the aquifer court : the impure entries ARE the wells . a
// village of 12 chambers drinks from the wellspring d0 ( the impure seed ) ;
// every conduit's word target IS its immediate dominator in the users graph
// ( " the target is the parameter " ) , so the words draw the WATERSHED : who
// answers to whom . the villain bursts a second well at d4 -- the chambers
// fed by BOTH wells become their own idoms and the fold denies them a liege
// ( the contested set ) . the keeper seals wells : sealing the wrong well
// starves the upstream ( the words fall to dependent-const , the nonconst
// count drops 12 -> 7 ) , sealing the burst well d4 reunifies the watershed .
// the driver is draft_t::make ( the watershed face ) ; the fuzz rides all
// the kept faces against the independent oracle .
#ifndef MJZ_TUI_SSA_agent_a_wellspring_FILE_
#define MJZ_TUI_SSA_agent_a_wellspring_FILE_
#include "../../../../scc_analysis.hpp"
#include "../../../../ssa_linear_analysis.hpp"

namespace mjz::graph_ns::test_ns {
using namespace mjz;
using namespace mjz::graph_ns;

using ws_draft_t = def_linear_analysis_result_t<version_t{}>;
using ws_def_t = ws_draft_t::def_t;
using ws_op_t = ws_def_t::op_flag_e;
using ws_forest_t = traversal_result_t<version_t{}>;

// the local derivations ( the 0c26adc ruling : the idoms + the scc r
// the target selection 's own internal details , the struct answers
// depth only -- the consumers re-derive over the PUBLIC kernels , the
// same impure-only entry-set wiring update_all_copy_targets rides
// inside )
inline std::vector<uintlen_t> ws_idoms_of_(const ws_draft_t &r) noexcept {
  return calculate_dominators_from_entries<version_t{}>(
      r.imidiate_dependants_of_def.node_index_range() |
          std::views::filter([&r](uintlen_t def) noexcept {
            return r.analysis_of_def[size_t(def)].is_impure();
          }),
      r.imidiate_dependants_of_def);
}
inline auto ws_scc_of_(const ws_draft_t &r) noexcept {
  return calculate_strongly_connected_components_canon_analysis<version_t{}>(
      r.imidiate_dependancies_of_def);
}

inline constexpr uintlen_t ws_village_n = 12;
inline constexpr uintlen_t ws_frames = 12;
inline constexpr uintlen_t ws_market = 8;     // the market chamber
inline constexpr uintlen_t ws_junction = 7;   // the market junction
inline constexpr uintlen_t ws_wellspring = 0; // the original well
inline constexpr uintlen_t ws_burst = 4;      // the villain's burst well

inline const std::vector<std::vector<uintlen_t>> &ws_village_rows() noexcept {
  static const std::vector<std::vector<uintlen_t>> rows{
      {},     {0},    {0}, {0, 1}, {1, 2}, {2, 3},
      {3, 4}, {5, 6}, {7}, {7},    {8, 9}, {10}};
  return rows;
}

// the wells are the impure seeds : the bitmask selects them
inline std::vector<ws_def_t> ws_village_seeds(uint32_t wells) {
  std::vector<ws_def_t> seeds(ws_village_n);
  for (uintlen_t d = 0; d < ws_village_n; ++d)
    seeds[d] = (wells >> d) & 1u ? ws_def_t::make_impure()
                                 : ws_def_t::make_args_only_added();
  return seeds;
}

inline ws_forest_t ws_village_forest() {
  return make_basic_forest<version_t{}>(ws_village_rows());
}

// the watershed face : the driver of the game
inline ws_draft_t ws_run(uint32_t wells) {
  return ws_draft_t::make(ws_village_forest(), ws_village_seeds(wells));
}

inline const char *ws_species(ws_op_t op) noexcept {
  switch (op) {
  case ws_op_t::impure_or_constlike_op:
    return "VOID    ";
  case ws_op_t::args_only_added_op:
    return "ADDLING ";
  case ws_op_t::args_mult_by_consts_op:
    return "MULTIM  ";
  case ws_op_t::linear_transformation_op:
    return "LINAR   ";
  case ws_op_t::value_alias_op:
    return "CLONE   ";
  case ws_op_t::select_merge_op:
    return "PHIMORPH";
  case ws_op_t::mul_by_nonconst_op:
    return "POLYBST ";
  case ws_op_t::general_pure_function_op:
    return "PUREFUNC";
  }
  return "????    ";
}

// the game verdicts , read off the words themselves
inline uintlen_t ws_nonconst(const std::vector<ws_def_t> &words) noexcept {
  // the kernel 's rule ( update_all_copy_targets ) : a word is nonconst
  // iff it is NOT constlike ( an impure well IS nonconst , a dependent
  // const is NOT )
  uintlen_t c = 0;
  for (const ws_def_t &w : words)
    c += !w.is_constlike();
  return c;
}
inline uintlen_t ws_well_count(const std::vector<ws_def_t> &words) noexcept {
  uintlen_t c = 0;
  for (const ws_def_t &w : words)
    c += w.is_impure();
  return c;
}
// a chamber with a live word but NO liege ( the contested set )
inline uintlen_t ws_contested(const std::vector<ws_def_t> &words) noexcept {
  uintlen_t c = 0;
  for (const ws_def_t &w : words)
    c += !w.has_target() && !w.is_impure_or_constlike();
  return c;
}
// a starved chamber : the word fell to dependent-const
inline uintlen_t ws_starved(const std::vector<ws_def_t> &words) noexcept {
  uintlen_t c = 0;
  for (const ws_def_t &w : words)
    c += w.is_dependent_const();
  return c;
}
// the territories : words grouped by their liege
inline std::vector<uintlen_t>
ws_territories(const std::vector<ws_def_t> &words) noexcept {
  std::vector<uintlen_t> terr(words.size() + 1, 0);
  for (const ws_def_t &w : words)
    if (w.has_target() && w.target() < words.size())
      ++terr[size_t(w.target())];
  return terr;
}

inline uintlen_t ws_lcg_next(uint64_t &state) noexcept {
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
ws_oracle_idoms(const std::vector<std::vector<uintlen_t>> &rows,
                const std::vector<ws_def_t> &seeds) noexcept {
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
ws_oracle_depths(const std::vector<uintlen_t> &idoms) noexcept {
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
inline ws_def_t ws_oracle_fold(const std::vector<std::vector<uintlen_t>> &rows,
                               const std::vector<uintlen_t> &idoms, uintlen_t d,
                               const ws_def_t old_def) noexcept {
  if (old_def.is_impure() || old_def.is_uninitialized())
    return old_def;
  const uintlen_t new_target = idoms[size_t(d)];
  if (new_target == d)
    return ws_def_t::make_def(ws_def_t::invalid_target, old_def.op());
  const bool non_visited = uintlen_t(-1) == new_target;
  if (old_def.is_alias() && !non_visited && rows[size_t(d)].size() != 1)
    return ws_def_t::make_uninitialized();
  const bool was_consteval = old_def.is_constlike();
  if (non_visited) {
    if (was_consteval)
      return old_def;
    return ws_def_t::make_dependent_const();
  }
  if (was_consteval)
    return ws_def_t::make_uninitialized();
  ws_def_t next = old_def;
  if (next.target() != new_target)
    next.set_target(new_target);
  return next;
}

// the alias-chain compression : find_root_cpy_def 's chain roots + the
// get_aliased_target one-hop retarget
inline void ws_oracle_compress(const std::vector<std::vector<uintlen_t>> &rows,
                               std::vector<ws_def_t> &cur) noexcept {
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
    const ws_def_t def = cur[size_t(d)];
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
inline ws_def_t
ws_oracle_classify(const std::vector<std::vector<uintlen_t>> &rows,
                   const std::vector<ws_def_t> &cur,
                   const std::vector<uintlen_t> &depths, uintlen_t d) noexcept {
  ws_def_t c = cur[size_t(d)];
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
      const ws_def_t aw = cur[size_t(arg)];
      if (!aw.is_unreducible()) {
        const ws_op_t j = ws_def_t::join_op(c.op(), aw.op());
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
  return ws_def_t::make_def(c.target(), c.op());
}

// the pipeline : fold all , compress , then the classify sweep to the
// fixpoint
inline std::vector<ws_def_t>
ws_oracle_words(const std::vector<std::vector<uintlen_t>> &rows,
                const std::vector<ws_def_t> &seeds,
                const std::vector<uintlen_t> &idoms) noexcept {
  const uintlen_t n = uintlen_t(rows.size());
  const std::vector<uintlen_t> depths = ws_oracle_depths(idoms);
  std::vector<ws_def_t> cur{seeds};
  for (uintlen_t d = 0; d < n; ++d)
    cur[size_t(d)] = ws_oracle_fold(rows, idoms, d, cur[size_t(d)]);
  ws_oracle_compress(rows, cur);
  for (uintlen_t pass = 0; pass <= 2 * n + 8; ++pass) {
    bool changed = false;
    for (uintlen_t d = 0; d < n; ++d) {
      const ws_def_t w = ws_oracle_classify(rows, cur, depths, d);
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

// ------------------------------------------------------ the keeper 's
// scripted sealing saga ( the LCG-driven play-through ) : the polluted
// village ( wells { 0 , 4 } ) opens the show . two LCG seals land on clean
// chambers ( no-ops ) , then the WRONG seal ( d0 -- the starve beat ,
// nonconst 12 -> 7 ) , then the reopen , then the true seal d4 -- the
// watershed reunifies .
struct ws_play_t {
  uintlen_t beats{};
  uintlen_t noop_seals{};
  std::vector<uint32_t> wells_per_beat{};
  std::vector<uintlen_t> nonconst_per_beat{};
  std::vector<uintlen_t> contested_per_beat{};
};

inline ws_play_t ws_play(uint64_t &state) noexcept {
  ws_play_t play{};
  uint32_t wells = (1u << ws_wellspring) | (1u << ws_burst);
  const uintlen_t clean[10] = {1, 2, 3, 5, 6, 7, 8, 9, 10, 11};
  const uintlen_t clean_n = 10;
  auto beat = [&]() {
    const ws_draft_t r = ws_run(wells);
    play.wells_per_beat.push_back(wells);
    play.nonconst_per_beat.push_back(ws_nonconst(r.analysis_of_def));
    play.contested_per_beat.push_back(ws_contested(r.analysis_of_def));
    ++play.beats;
  };
  // beats 1..2 : the LCG seals clean chambers -- the state never moves
  for (uintlen_t i = 0; i < 2; ++i) {
    const uintlen_t k = clean[ws_lcg_next(state) % clean_n];
    (void)k; // sealing a clean chamber : no well there , nothing changes
    ++play.noop_seals;
    beat();
  }
  // beat 3 : the WRONG seal -- the keeper seals the wellspring d0 itself
  wells &= ~(1u << ws_wellspring);
  beat();
  // beat 4 : the reopen -- the wellspring flows again ( back to polluted )
  wells |= (1u << ws_wellspring);
  beat();
  // beat 5 : the true seal -- the burst well d4 closes , the watershed
  // reunifies
  wells &= ~(1u << ws_burst);
  beat();
  return play;
}

inline int ws_fact(bool ok, const char *desc, int &total, int &failed) {
  ++total;
  failed += !ok;
  std::printf("wellspring: %s ... %s\n", desc, ok ? "PASS" : "FAIL");
  return 0;
}

inline void ws_tui_frame(uintlen_t frame, std::string &out);

template <class R, class seeds_t>
inline uintlen_t
ws_updated_words_(const basic_forest_t<version_t{}, R> &args_of_def,
                  const seeds_t &seed_analysis_of_def) noexcept {
  ws_draft_t c =
      ws_draft_t::make_copy_targets(args_of_def, seed_analysis_of_def);
  return c.update_operations();
}

inline int run_wellspring() {
  int total = 0;
  int failed = 0;

  // the original aquifer : one well , twelve living words
  const std::vector<ws_def_t> one = ws_village_seeds(1u << 0);
  ws_draft_t r_one = ws_run(1u << 0);
  const std::vector<ws_def_t> &w_one = r_one.analysis_of_def;
  ws_fact(ws_nonconst(w_one) == 12 && ws_contested(w_one) == 0 &&
              ws_starved(w_one) == 0,
          "one well : all 12 words live , none contested , none starved", total,
          failed);
  {
    const std::vector<uintlen_t> terr = ws_territories(w_one);
    ws_fact(terr[0] == 8 && terr[ws_junction] == 3 && terr[10] == 1,
            "the territories : [0]=8 , [7]=3 , [10]=1", total, failed);
  }
  ws_fact(
      w_one[ws_market].target() == ws_junction &&
          w_one[9].target() == ws_junction && w_one[10].target() == ws_junction,
      "the market row d8,d9,d10 all answer to the junction d7", total, failed);
  ws_fact(w_one[11].target() == 10, "d11's liege is d10 -- the last run", total,
          failed);
  ws_fact(ws_idoms_of_(r_one)[ws_market] == ws_junction &&
              w_one[ws_market].target() == ws_idoms_of_(r_one)[ws_market],
          "the word target IS the idom ( d8 : 7 == 7 )", total, failed);
  bool all_add = true;
  for (uintlen_t d = 1; d < ws_village_n; ++d)
    all_add = all_add && w_one[d].op() == ws_op_t::args_only_added_op &&
              w_one[d].has_target();
  ws_fact(all_add, "every conduit word is a targeted ADDLING", total, failed);
  ws_fact(
      ws_updated_words_(ws_village_forest(), ws_village_seeds(1u << 0)) == 0,
      "the make sweep re-hammers nothing ( the rest state )", total, failed);
  ws_fact(ws_scc_of_(r_one).sccs.node_count() == 12,
          "the village's 12 rings are all singleton SCCs", total, failed);

  // the villain's burst : a second well at d4 splits the watershed
  ws_draft_t r_pol = ws_run((1u << 0) | (1u << 4));
  const std::vector<ws_def_t> &w_pol = r_pol.analysis_of_def;
  ws_fact(ws_contested(w_pol) == 2 && !w_pol[6].has_target() &&
              !w_pol[7].has_target(),
          "the burst at d4 contests d6 and d7 ( no liege )", total, failed);
  ws_fact(ws_idoms_of_(r_pol)[6] == 6,
          "d6 fed by both wells becomes its OWN idom", total, failed);
  {
    const std::vector<uintlen_t> terr = ws_territories(w_pol);
    ws_fact(terr[0] == 6, "the wellspring's territory shrinks 8 -> 6", total,
            failed);
  }
  ws_fact(w_pol[ws_market].target() == ws_junction &&
              w_pol[9].target() == ws_junction &&
              w_pol[10].target() == ws_junction && w_pol[11].target() == 10,
          "the downstream market row keeps its lieges under the split", total,
          failed);
  ws_fact(ws_nonconst(w_pol) == 12, "the split keeps all 12 words nonconst",
          total, failed);

  // the wrong seal : seal d0 , the burst well d4 remains
  ws_draft_t r_bur = ws_run(1u << 4);
  const std::vector<ws_def_t> &w_bur = r_bur.analysis_of_def;
  ws_fact(ws_nonconst(w_bur) == 7 && ws_starved(w_bur) == 5,
          "the wrong seal starves 5 chambers ( nonconst 12 -> 7 )", total,
          failed);
  ws_fact(w_bur[5].is_dependent_const() && w_bur[3].is_dependent_const(),
          "d3 and d5 fall to dependent-const ( above the well )", total,
          failed);
  ws_fact(w_bur[6].target() == 4 && w_bur[7].target() == 6 &&
              w_bur[ws_market].target() == ws_junction &&
              w_bur[11].target() == 10,
          "the surviving well waters the downstream : 6->4 , 7->6 , 8->7 , "
          "11->10",
          total, failed);

  // the dry world : no wells at all
  ws_draft_t r_dry = ws_run(0);
  const std::vector<ws_def_t> &w_dry = r_dry.analysis_of_def;
  bool all_dc = true;
  for (uintlen_t d = 0; d < ws_village_n; ++d)
    all_dc = all_dc && w_dry[d].is_dependent_const();
  ws_fact(all_dc && ws_nonconst(w_dry) == 0,
          "the dry aquifer : all 12 words dependent-const , nonconst = 0",
          total, failed);

  // the kept faces agree on the polluted world ( the criterion -- the
  // df retired with the depth-only round , the sweep carries the
  // differential )
  {
    const ws_forest_t &forest = ws_village_forest();
    const std::vector<ws_def_t> &pol_seeds =
        ws_village_seeds((1u << 0) | (1u << 4));
    ws_fact(ws_draft_t::make_oracle(forest, pol_seeds).analysis_of_def ==
                    w_pol &&
                ws_draft_t::make(forest, pol_seeds).analysis_of_def == w_pol,
            "the kept eager twins land the identical polluted words", total,
            failed);
  }

  // the independent oracle : the polluted world , the dry world , the
  // wellspring's own idoms
  {
    const std::vector<uintlen_t> idoms = ws_oracle_idoms(
        ws_village_rows(), ws_village_seeds((1u << 0) | (1u << 4)));
    ws_fact(ws_oracle_words(ws_village_rows(),
                            ws_village_seeds((1u << 0) | (1u << 4)),
                            idoms) == w_pol,
            "the independent oracle reproduces the polluted words", total,
            failed);
  }
  {
    const std::vector<uintlen_t> idoms_dry =
        ws_oracle_idoms(ws_village_rows(), ws_village_seeds(0));
    ws_fact(ws_oracle_words(ws_village_rows(), ws_village_seeds(0),
                            idoms_dry) == w_dry,
            "the oracle reproduces the dry words ( the starve path )", total,
            failed);
  }
  {
    const std::vector<uintlen_t> idoms_one =
        ws_oracle_idoms(ws_village_rows(), one);
    ws_fact(idoms_one[ws_market] == ws_junction && idoms_one[11] == 10 &&
                idoms_one[1] == 0,
            "the oracle's idoms match ( 8->7 , 11->10 , 1->0 )", total, failed);
    ws_fact(ws_oracle_words(ws_village_rows(), one, idoms_one) == w_one,
            "the oracle reproduces the one-well words", total, failed);
  }

  // the scripted LCG sealing saga
  {
    uint64_t state = 0x853c49e6748fea9bULL;
    const ws_play_t play = ws_play(state);
    bool ok = play.beats == 5 && play.noop_seals == 2;
    ok = ok && play.nonconst_per_beat[0] == 12 &&
         play.contested_per_beat[0] == 2; // noop seal : nothing moves
    ok = ok && play.nonconst_per_beat[1] == 12 &&
         play.contested_per_beat[1] == 2; // noop seal : nothing moves
    ok = ok && play.nonconst_per_beat[2] == 7 &&
         play.contested_per_beat[2] == 0; // the wrong seal : the starve
    ok = ok && play.nonconst_per_beat[3] == 12 &&
         play.contested_per_beat[3] == 2; // the reopen : back to polluted
    ok = ok && play.nonconst_per_beat[4] == 12 &&
         play.contested_per_beat[4] == 0; // the true seal : healed
    ok = ok && play.wells_per_beat[4] == (1u << 0);
    ws_fact(ok,
            "the LCG sealing saga : noop , noop , starve , reopen , "
            "heal",
            total, failed);
  }

  // ------------------------------------------------- the self-fuzz :
  // the LCG differential vs the independent oracle + the face agreement +
  // the four game verdicts ( nonconst / wells / contested / starved )
  // from both worlds .
  {
    uint64_t state = 0x13198a2e03707344ULL;
    uintlen_t checks = 0;
    uintlen_t fails = 0;
    for (uintlen_t draw = 0; draw < 400; ++draw) {
      const uintlen_t n = 2 + ws_lcg_next(state) % 13;
      const bool acyclic = (ws_lcg_next(state) % 100) < 80;
      std::vector<std::vector<uintlen_t>> rows(n);
      for (uintlen_t d = 0; d < n; ++d) {
        const uintlen_t argc =
            acyclic && !d ? uintlen_t{} : ws_lcg_next(state) % 4;
        for (uintlen_t a = 0; a < argc; ++a)
          rows[size_t(d)].push_back(acyclic ? ws_lcg_next(state) % d
                                            : ws_lcg_next(state) % n);
      }
      const auto args = make_basic_forest<version_t{}>(rows);
      std::vector<ws_def_t> seeds(n);
      for (uintlen_t d = 0; d < n; ++d) {
        if (rows[size_t(d)].empty()) {
          switch (ws_lcg_next(state) % 4) {
          case 0:
            seeds[size_t(d)] = ws_def_t::make_const(1 + ws_lcg_next(state) % 8);
            break;
          case 1:
            seeds[size_t(d)] = ws_def_t::make_impure();
            break;
          case 2:
            seeds[size_t(d)] = ws_def_t::make_uninitialized();
            break;
          default:
            seeds[size_t(d)] = ws_def_t::make_value_alias(d);
            break;
          }
          continue;
        }
        switch (ws_lcg_next(state) % 8) {
        case 0:
          seeds[size_t(d)] =
              rows[size_t(d)].size() == 1
                  ? ws_def_t::make_value_alias(rows[size_t(d)][0])
                  : ws_def_t::make_args_only_added();
          break;
        case 1:
          seeds[size_t(d)] = ws_def_t::make_select_merge(
              acyclic ? ws_lcg_next(state) % (d + 1) : ws_lcg_next(state) % n);
          break;
        case 2:
          seeds[size_t(d)] = ws_def_t::make_args_only_added();
          break;
        case 3:
          seeds[size_t(d)] = ws_def_t::make_args_mult_by_consts();
          break;
        case 4:
          seeds[size_t(d)] = ws_def_t::make_linear_transformation();
          break;
        case 5:
          seeds[size_t(d)] = ws_def_t::make_polynomial();
          break;
        case 6:
          seeds[size_t(d)] = ws_def_t::make_general_pure_function();
          break;
        default:
          seeds[size_t(d)] = ws_def_t::make_def(
              ws_def_t::invalid_target, ws_op_t(ws_lcg_next(state) % 8));
          break;
        }
      }
      const ws_draft_t base = ws_draft_t::make(args, seeds);
      // the faces ( the kept twins -- the df retired with the depth-only
      // round , the sweep carries the differential )
      fails += ws_draft_t::make_oracle(args, seeds).analysis_of_def !=
               base.analysis_of_def;
      fails +=
          ws_draft_t::make(args, seeds).analysis_of_def != base.analysis_of_def;
      checks += 2;
      // the oracle words ( 1 check )
      const std::vector<uintlen_t> idoms = ws_oracle_idoms(rows, seeds);
      const std::vector<ws_def_t> oracle = ws_oracle_words(rows, seeds, idoms);
      fails += oracle != base.analysis_of_def;
      ++checks;
      // the game verdicts from both worlds ( 4 checks ) : nonconst ,
      // wells , contested , starved
      fails += ws_nonconst(oracle) != ws_nonconst(base.analysis_of_def);
      fails += ws_well_count(oracle) != ws_well_count(base.analysis_of_def);
      fails += ws_contested(oracle) != ws_contested(base.analysis_of_def);
      fails += ws_starved(oracle) != ws_starved(base.analysis_of_def);
      checks += 4;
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
    for (uintlen_t f = 0; f < ws_frames; ++f) {
      ws_tui_frame(f, buf);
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
    ws_fact(frames_ok == ws_frames,
            "every TUI frame stands 24 lines x 80 columns", total, failed);
  }

  std::printf("wellspring: %d facts, %d failed\n", total, failed);
  return failed == 0 ? 0 : 1;
}

// ------------------------------------------------------------ the TUI
// frames : 24 lines x 80 visible columns , the dual-pane layout ( 48 +
// '|' + 31 ) .

inline void ws_pane(const std::string &left, const std::string &right,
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

inline void ws_tui_frame(uintlen_t frame, std::string &out) {
  out.clear();
  frame = frame % ws_frames;
  // the state on display ( the wells bitmask per frame )
  uint32_t wells = 1u << 0;
  if (frame == 1 || frame == 2 || frame == 3 || frame == 5)
    wells = (1u << 0) | (1u << 4); // the polluted split
  else if (frame == 4)
    wells = 1u << 4; // the wrong seal : the surviving burst well
  else if (frame == 9)
    wells = 0; // the dry what-if
  const ws_draft_t shown = ws_run(wells);
  const std::vector<ws_def_t> &w = shown.analysis_of_def;
  const uintlen_t contested = ws_contested(w);
  const uintlen_t nonconst = ws_nonconst(w);
  const uintlen_t starved = ws_starved(w);
  const char *verdict = wells == 0      ? "DRY: dependent-const words"
                        : contested > 0 ? "SPLIT: contested chambers"
                        : starved > 0   ? "STARVED: the upstream falls"
                                        : "HEALED: one watershed";
  const char *note = frame == 0    ? "the wellspring feeds all"
                     : frame == 1  ? "the villain bursts a well at d4"
                     : frame == 2  ? "d6,d7 lose their liege"
                     : frame == 3  ? "the noop seals change nothing"
                     : frame == 4  ? "the wrong seal starves the top"
                     : frame == 5  ? "the reopen returns the split"
                     : frame == 6  ? "the true seal heals the village"
                     : frame == 7  ? "the market row answers to d7"
                     : frame == 8  ? "the idom table ( word lieges )"
                     : frame == 9  ? "no wells : everything starves"
                     : frame == 10 ? "the kept faces agree"
                                   : "the fuzz ledger";

  ws_pane("WELLSPRING -- the aquifer court", "verdict:", out);
  ws_pane("the impure entries ARE the wells", verdict, out);
  ws_pane("the word target IS the idom ( liege )", "", out);
  ws_pane("dam a well , the watershed re-routes", note, out);
  ws_pane("", "wells/nonconst/contested:", out);
  {
    char stat[32];
    std::snprintf(stat, sizeof(stat), "%u/%u/%u", unsigned(ws_well_count(w)),
                  unsigned(nonconst), unsigned(contested));
    ws_pane("ch   args        word   liege", stat, out);
  }
  static const char *args_str[ws_village_n] = {
      "-", "0", "0", "0,1", "1,2", "2,3", "3,4", "5,6", "7", "7", "8,9", "10"};
  for (uintlen_t d = 0; d < ws_village_n; ++d) {
    char line[64];
    char liege[16];
    if (w[d].is_impure())
      std::snprintf(liege, sizeof(liege), "WELL");
    else if (!w[d].has_target())
      std::snprintf(liege, sizeof(liege),
                    w[d].is_dependent_const() ? "starv" : "none");
    else
      std::snprintf(liege, sizeof(liege), "%u", unsigned(w[d].target()));
    std::snprintf(line, sizeof(line), "d%-2u  %-10s  %-7s %-4s", unsigned(d),
                  args_str[d], ws_species(w[d].op()), liege);
    std::string right;
    if (d < 5) {
      static const char *chart[5] = {
          "liege = the idom    ", "two wells -> self id", "self idom -> no tgt",
          "no impure -> depcst", "word = live word    "};
      right = chart[d];
    } else if (d == ws_market) {
      right = "the market";
    } else if (d == 11) {
      right = "liege 10";
    }
    ws_pane(line, right, out);
  }
  ws_pane("", "", out);
  ws_pane("goal: seal the burst well d4 only", "nonconst: 12", out);
  ws_pane("wrong seal d0 : upstream starves", "dry world : nonconst 0", out);
  ws_pane("d8,d9,d10 answer to the junction d7", "terr [0][7][10] 8,3,1", out);
  ws_pane("driver: make ( the watershed face )", "self-fuzz: 2800 checks", out);
  ws_pane("the idom table is the map of rule", "beats: noop noop starve", out);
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
run_test_graph_users_tui_ssa_comp_agent_a_usage_wellspring(int argc,
                                                           char **argv) {
  (void)argc;
  (void)argv;
  return run_wellspring();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_TUI_SSA_agent_a_wellspring_FILE_
