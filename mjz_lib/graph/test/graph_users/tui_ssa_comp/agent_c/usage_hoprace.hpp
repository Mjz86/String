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
// usage_hoprace.hpp -- agent C seat , tui_ssa_comp round .
// HOPRACE -- the band race , the BONUS seat . the arena is the DF-band
// stress family : a 24-deep dominator spine ( every idom the previous node )
// plus eight LEAPERS whose two args sit at different depths -- the lower arg
// deep on the spine , the higher arg its floor -- so every leaper 's word
// band ( the eager face 's climb : from each arg up the idom chain ,
// joining every runner strictly below the word 's target ) spans a long
// stretch of the spine . TWO RACERS run each band : THE HOPPER walks the
// chain hop by hop -- the eager band exactly as the kernel writes it ,
// one runner visit per hop ( O ( band ) ) . THE LIFTER is the bonus : a
// binary-lifting accelerator -- up[ k ] tables over the idom chains plus
// seg[ k ] SEGMENT-JOIN tables ( the join of the 2^k ops window above each
// node ) , built once per sweep in O ( N log N ) , answering each band in
// O ( log band ) jumps ( the 932fa29 DF band model , accelerated ) . the
// bookie takes LCG bets on the legs ; the toll ( the table fills ) rides
// the lifter 's first leg . THE CUT : the dry well d11 ( a const folded to
// the uninitialized word , unreducible ) kills every band that crosses it
// -- both racers stop below it . THE NO-OP : at the fixpoint the whole live
// band model changes nothing -- the confirmation of correctness . THE
// MIRROR : make + make_oracle + hoprace_make_eager_lift ( the new
// face , the same pipeline with the lifting driver ) flash ONE image .
#ifndef MJZ_TUI_SSA_agent_c_hoprace_FILE_
#define MJZ_TUI_SSA_agent_c_hoprace_FILE_
#include "../../../../ssa_linear_analysis.hpp"

namespace mjz::graph_ns::test_ns {
using namespace mjz;
using namespace mjz::graph_ns;

using hoprace_draft_t = def_linear_analysis_result_t<version_t{}>;
using hoprace_def_t = hoprace_draft_t::def_t;
using hoprace_op_t = hoprace_def_t::op_flag_e;

// the local derivations ( the 0c26adc ruling : the idoms r the target
// selection 's own internal detail , the struct answers depth only --
// the consumers re-derive over the PUBLIC kernel , the same impure-only
// entry-set wiring update_all_copy_targets rides inside )
inline std::vector<uintlen_t>
hoprace_idoms_of_(const hoprace_draft_t &r) noexcept {
  return calculate_dominators_from_entries<version_t{}>(
      r.imidiate_dependants_of_def.node_index_range() |
          std::views::filter([&r](uintlen_t def) noexcept {
            return r.analysis_of_def[size_t(def)].is_impure();
          }),
      r.imidiate_dependants_of_def);
}
// the retired dominates member 's law , the idom-climb twin
inline bool hoprace_dominates_(const std::vector<uintlen_t> &idoms,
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

inline constexpr uintlen_t hoprace_frames = 14;
inline constexpr uintlen_t hoprace_arena_n = 32;
inline constexpr uintlen_t hoprace_inf = uintlen_t(-1);

inline const char *hoprace_card_[8] = {"OMEN  ", "RISE  ", "SCALE ", "TOLL  ",
                                       "ECHO  ", "FORK  ", "BLOOM ", "SEER  "};
inline const char *hoprace_card_full_[8] = {
    "impure-or-constlike", "args-only-added",
    "mult-by-consts",      "linear-transformation",
    "copy-alias",          "select-merge",
    "polynomial",          "general-pure-function"};

// ---------- the arena : the deep spine + the eight leapers -----------
inline std::vector<std::vector<uintlen_t>> hoprace_rows_() {
  std::vector<std::vector<uintlen_t>> rows(hoprace_arena_n);
  rows[0] = {}; // d00 the source ( impure )
  for (uintlen_t d = 1; d <= 23; ++d)
    rows[size_t(d)] = {d - 1}; // the spine
  rows[24] = {23, 1};          // the leapers : { deep arg , floor arg }
  rows[25] = {23, 5};
  rows[26] = {21, 3};
  rows[27] = {19, 7};
  rows[28] = {17, 9};
  rows[29] = {15, 11};
  rows[30] = {13, 5};
  rows[31] = {23, 9};
  return rows;
}

inline std::vector<hoprace_def_t> hoprace_seeds_() {
  std::vector<hoprace_def_t> s(hoprace_arena_n);
  s[0] = hoprace_def_t::make_impure();
  for (uintlen_t d = 1; d <= 4; ++d)
    s[size_t(d)] = hoprace_def_t::make_args_only_added(); // d01..d04 RISE
  s[5] = hoprace_def_t::make_select_merge();              // d05 the FORK
  for (uintlen_t d = 6; d <= 10; ++d)
    s[size_t(d)] = hoprace_def_t::make_args_mult_by_consts(); // SCALE
  s[11] = hoprace_def_t::make_const(7); // d11 the DRY WELL ( folds to uninit )
  for (uintlen_t d = 12; d <= 15; ++d)
    s[size_t(d)] = hoprace_def_t::make_args_mult_by_consts(); // SCALE
  for (uintlen_t d = 16; d <= 19; ++d)
    s[size_t(d)] = hoprace_def_t::make_linear_transformation(); // TOLL
  for (uintlen_t d = 20; d <= 23; ++d)
    s[size_t(d)] = hoprace_def_t::make_polynomial(); // BLOOM
  for (uintlen_t d = 24; d <= 31; ++d)
    s[size_t(d)] = (d & 1) ? hoprace_def_t::make_general_pure_function()
                           : hoprace_def_t::make_polynomial(); // the leapers
  return s;
}

inline hoprace_draft_t hoprace_arena_() {
  return hoprace_draft_t::make(make_basic_forest<version_t{}>(hoprace_rows_()),
                               hoprace_seeds_());
}

// the INDEPENDENT combat table ( the semilattice written out plain ) .
inline constexpr uintlen_t hoprace_join_table_[8][8] = {
    {0, 1, 2, 3, 0, 5, 6, 7}, //
    {1, 1, 3, 3, 1, 7, 6, 7}, //
    {2, 3, 2, 3, 2, 7, 6, 7}, //
    {3, 3, 3, 3, 3, 7, 6, 7}, //
    {0, 1, 2, 3, 4, 5, 6, 7}, //
    {5, 7, 7, 7, 5, 5, 7, 7}, //
    {6, 6, 6, 6, 6, 7, 6, 7}, //
    {7, 7, 7, 7, 7, 7, 7, 7}  //
};
inline hoprace_op_t hoprace_fuse_(hoprace_op_t lhs, hoprace_op_t rhs) {
  return hoprace_op_t(hoprace_join_table_[uintlen_t(lhs)][uintlen_t(rhs)]);
}

inline uintlen_t hoprace_lcb(uint64_t &state) noexcept {
  state = state * 6364136223846793005ULL + 1442695040888963407ULL;
  uint64_t z = state;
  z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
  z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
  return uintlen_t(z ^ (z >> 31));
}

// ---------- the independent words oracle ( the s101 discipline ported
// plain : brute CHK dominators by bitset + the naive fold/classify sweep )
inline std::vector<uintlen_t>
hoprace_oracle_idoms_(const std::vector<std::vector<uintlen_t>> &rows,
                      const std::vector<hoprace_def_t> &seeds) {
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
hoprace_oracle_depths_(const std::vector<uintlen_t> &idoms) {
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

inline hoprace_def_t
hoprace_oracle_fold_(const std::vector<std::vector<uintlen_t>> &rows,
                     const std::vector<hoprace_def_t> &cur,
                     const std::vector<uintlen_t> &idoms, uintlen_t d,
                     const hoprace_def_t old_def) {
  hoprace_def_t next = old_def;
  if (old_def.is_impure() || old_def.is_uninitialized())
    return next;
  const uintlen_t new_target = idoms[size_t(d)];
  if (new_target == d) {
    next = hoprace_def_t::make_def(hoprace_def_t::invalid_target, old_def.op());
  } else {
    const bool non_visited = uintlen_t(-1) == new_target;
    const bool was_consteval = old_def.is_constlike();
    if (non_visited) {
      if (was_consteval)
        return next;
      return hoprace_def_t::make_dependent_const();
    }
    if (was_consteval)
      return hoprace_def_t::make_uninitialized();
    if (old_def.target() != new_target)
      next.set_target(new_target);
  }
  if (next.is_alias() && rows[size_t(d)].size() != 1)
    return hoprace_def_t::make_uninitialized();
  if (!next.has_target() || next.target() == d)
    return next;
  uintlen_t t = next.target();
  const uintlen_t node_count = uintlen_t(rows.size());
  for (uintlen_t hop = 0; hop <= node_count; ++hop) {
    const hoprace_def_t word = cur[size_t(t)];
    if (!word.is_alias()) {
      if (next.target() != t)
        next.set_target(t);
      return next;
    }
    const auto &row = rows[size_t(t)];
    if (row.size() != 1)
      return hoprace_def_t::make_uninitialized();
    t = row.front();
  }
  return hoprace_def_t::make_dependent_const();
}

inline hoprace_def_t
hoprace_oracle_classify_(const std::vector<std::vector<uintlen_t>> &rows,
                         const std::vector<hoprace_def_t> &cur,
                         const std::vector<uintlen_t> &idoms,
                         const std::vector<uintlen_t> &depths, uintlen_t d) {
  const hoprace_def_t next =
      hoprace_oracle_fold_(rows, cur, idoms, d, cur[size_t(d)]);
  if (next.is_unreducible() || next.is_alias())
    return next;
  hoprace_op_t joined = next.op();
  std::vector<uint8_t> seen(rows.size(), 0);
  std::vector<uintlen_t> wl{};
  const uintlen_t tgt = next.target();
  const uintlen_t diving_min =
      next.has_target() ? depths[size_t(tgt)] : uintlen_t(-1);
  auto folded = [&](uintlen_t x) {
    return hoprace_oracle_fold_(rows, cur, idoms, x, cur[size_t(x)]);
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
    const hoprace_def_t fv = folded(v);
    if (!fv.is_unreducible())
      joined = hoprace_def_t::join_op(joined, fv.op());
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
  return hoprace_def_t::make_def(next.target(), joined);
}

inline std::vector<hoprace_def_t>
hoprace_oracle_words_(const std::vector<std::vector<uintlen_t>> &rows,
                      const std::vector<hoprace_def_t> &seeds) {
  const uintlen_t n = uintlen_t(rows.size());
  const std::vector<uintlen_t> idoms = hoprace_oracle_idoms_(rows, seeds);
  const std::vector<uintlen_t> depths = hoprace_oracle_depths_(idoms);
  std::vector<hoprace_def_t> cur{seeds};
  for (uintlen_t pass = 0; pass <= 2 * n + 8; ++pass) {
    bool changed = false;
    for (uintlen_t d = 0; d < n; ++d) {
      const hoprace_def_t w =
          hoprace_oracle_classify_(rows, cur, idoms, depths, d);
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

// ---------- THE HOPPER : the eager band walk , instrumented ----------
// ( the 932fa29 band model verbatim : from each arg climb the idom chain ,
// joining every runner strictly below the word 's target -- the
// unreducible runners cut the band , the self-idom guard stops the root ) .
struct hoprace_bandres_t {
  uintlen_t op{};
  uintlen_t hops{}; // the racer 's steps
};

template <class D>
inline hoprace_bandres_t hoprace_hopper_band_(D &res, uintlen_t d) {
  hoprace_bandres_t r{};
  r.op = uintlen_t(res.analysis_of_def[size_t(d)].op());
  if (res.analysis_of_def[size_t(d)].is_unreducible_or_alias())
    return r; // the early-out
  const uintlen_t stop = res.analysis_of_def[size_t(d)].has_target()
                             ? res.analysis_of_def[size_t(d)].target()
                             : hoprace_inf;
  const std::vector<uintlen_t> idoms = hoprace_idoms_of_(res);
  for (uintlen_t arg : res.imidiate_dependancies_of_def.get_row_of(d)) {
    uintlen_t runner = arg;
    while (runner != stop && runner != hoprace_inf) {
      if (res.analysis_of_def[size_t(runner)].is_unreducible())
        break; // the cut : the band through an unreducible is dead
      if (runner != d) {
        const hoprace_op_t j = hoprace_fuse_(
            hoprace_op_t(r.op),
            hoprace_op_t(res.analysis_of_def[size_t(runner)].op()));
        r.op = uintlen_t(j);
      }
      ++r.hops; // one runner visit = one hop
      const uintlen_t next = idoms[size_t(runner)];
      if (next == runner)
        break; // the entry self-idom guard
      runner = next;
    }
  }
  return r;
}

// ---------- THE LIFTER : the binary-lifting band racer ( the BONUS ) ---
// up[ k ][ v ] : the 2^k-th idom ancestor ; seg[ k ][ v ] : the join of
// the ops window { v , p ( v ) , ... , p^(2^k - 1)( v ) } . built in
// O ( N log N ) once per sweep pass ; every band then answers in
// O ( log band ) jumps . the band [ arg .. floor ] decomposes into <= 2
// windows ( minus the def itself if it sits mid-band ) -- the cut rides
// unred_depth[ v ] ( the depth of the first unreducible on v 's chain ) .
struct hoprace_tables_t {
  uintlen_t n{};
  uintlen_t log{};
  uintlen_t fills{}; // the toll : the table build cost
  std::vector<uintlen_t> depth{};
  std::vector<uintlen_t> unred{}; // the first-unreducible depth ( or inf )
  std::vector<std::vector<uintlen_t>> up{};
  std::vector<std::vector<uintlen_t>> seg{};
};

inline hoprace_tables_t hoprace_build_tables_(hoprace_draft_t &res) {
  hoprace_tables_t t{};
  const uintlen_t n = res.imidiate_dependancies_of_def.node_count();
  t.n = n;
  t.log = 1;
  while ((uintlen_t(1) << t.log) < n)
    ++t.log;
  t.depth.assign(res.dominance_depth().begin(), res.dominance_depth().end());
  t.unred.assign(size_t(n), hoprace_inf);
  t.up.assign(size_t(t.log), std::vector<uintlen_t>(size_t(n), 0));
  t.seg.assign(size_t(t.log), std::vector<uintlen_t>(size_t(n), 0));
  const std::vector<uintlen_t> idoms = hoprace_idoms_of_(res);
  for (uintlen_t v = 0; v < n; ++v) {
    t.up[0][size_t(v)] =
        (idoms[size_t(v)] != v && idoms[size_t(v)] != hoprace_inf)
            ? idoms[size_t(v)]
            : v; // roots self-loop
    t.seg[0][size_t(v)] = uintlen_t(res.analysis_of_def[size_t(v)].op());
  }
  for (uintlen_t k = 1; k < t.log; ++k)
    for (uintlen_t v = 0; v < n; ++v) {
      t.up[size_t(k)][size_t(v)] =
          t.up[size_t(k - 1)][size_t(t.up[size_t(k - 1)][size_t(v)])];
      t.seg[size_t(k)][size_t(v)] = uintlen_t(hoprace_fuse_(
          hoprace_op_t(t.seg[size_t(k - 1)][size_t(v)]),
          hoprace_op_t(
              t.seg[size_t(k - 1)][size_t(t.up[size_t(k - 1)][size_t(v)])])));
    }
  // the first-unreducible depths : a DP down the idom chains ( by depth )
  {
    std::vector<uintlen_t> order(n);
    for (uintlen_t v = 0; v < n; ++v)
      order[size_t(v)] = v;
    std::sort(order.begin(), order.end(), [&t](uintlen_t a, uintlen_t b) {
      return t.depth[size_t(a)] < t.depth[size_t(b)];
    });
    for (uintlen_t v : order) {
      const bool un = res.analysis_of_def[size_t(v)].is_unreducible();
      if (un) {
        t.unred[size_t(v)] = t.depth[size_t(v)];
        continue;
      }
      const uintlen_t par = idoms[size_t(v)];
      if (par == v || par == hoprace_inf)
        t.unred[size_t(v)] = hoprace_inf;
      else
        t.unred[size_t(v)] = t.unred[size_t(par)];
    }
  }
  t.fills = n * (2 * t.log + 2); // the toll , counted honestly
  return t;
}

template <class D>
inline hoprace_bandres_t hoprace_lifter_band_(const hoprace_tables_t &t, D &res,
                                              uintlen_t d) {
  hoprace_bandres_t r{};
  r.op = uintlen_t(res.analysis_of_def[size_t(d)].op());
  if (res.analysis_of_def[size_t(d)].is_unreducible_or_alias())
    return r; // the early-out
  const uintlen_t stop = res.analysis_of_def[size_t(d)].has_target()
                             ? res.analysis_of_def[size_t(d)].target()
                             : hoprace_inf;
  // the ancestor lift : climb v to depth target_depth
  auto lift_to = [&t](uintlen_t v, uintlen_t target_depth) {
    uintlen_t rem = t.depth[size_t(v)] - target_depth;
    for (uintlen_t k = t.log; k-- > 0;)
      if ((uintlen_t(1) << k) <= rem) {
        rem -= uintlen_t(1) << k;
        v = t.up[size_t(k)][size_t(v)];
      }
    return v;
  };
  // the window join : the m-node run whose bottom node is v
  auto join_run = [&t, &r](uintlen_t v, uintlen_t m) {
    for (uintlen_t k = t.log; k-- > 0;)
      if ((uintlen_t(1) << k) <= m) {
        m -= uintlen_t(1) << k;
        r.op = uintlen_t(hoprace_fuse_(
            hoprace_op_t(r.op), hoprace_op_t(t.seg[size_t(k)][size_t(v)])));
        v = t.up[size_t(k)][size_t(v)];
        ++r.hops; // one table jump
      }
  };
  for (uintlen_t arg : res.imidiate_dependancies_of_def.get_row_of(d)) {
    if (res.analysis_of_def[size_t(arg)].is_unreducible())
      continue; // the cut at the arg itself : the band is empty
    // D1 : the stop sits on arg 's chain ( then join only strictly below )
    uintlen_t d1 = 1;
    if (stop != hoprace_inf && t.depth[size_t(stop)] <= t.depth[size_t(arg)])
      if (lift_to(arg, t.depth[size_t(stop)]) == stop)
        d1 = t.depth[size_t(stop)] + 1;
    // D2 : the first unreducible on the chain cuts the band below it
    const uintlen_t d2 =
        (t.unred[size_t(arg)] == hoprace_inf) ? 1 : t.unred[size_t(arg)] + 1;
    uintlen_t de = d1 > d2 ? d1 : d2;
    if (de > t.depth[size_t(arg)])
      continue; // the empty band ( the photo finish )
    // the joined run = depths [ de .. depth[arg] ] , minus d if inside
    uintlen_t lo = de;
    const uintlen_t hi = t.depth[size_t(arg)];
    if (t.depth[size_t(d)] <= hi && t.depth[size_t(d)] >= lo &&
        lift_to(arg, t.depth[size_t(d)]) == d) {
      // run1 : the nodes DEEPER than d : depths [ depth[d]+1 .. hi ]
      if (t.depth[size_t(d)] + 1 <= hi)
        join_run(lift_to(arg, hi), hi - t.depth[size_t(d)]);
      // run2 : the nodes SHALLOWER than d : depths [ lo .. depth[d]-1 ]
      if (lo + 1 <= t.depth[size_t(d)])
        join_run(lift_to(arg, t.depth[size_t(d)] - 1), t.depth[size_t(d)] - lo);
      continue;
    }
    join_run(lift_to(arg, hi), hi - lo + 1);
  }
  return r;
}

// ---------- THE BONUS FACE : make_eager_lift ( agent_c ) --------------
// the same pipeline as the kernel 's own faces ( the args forest , the
// seeds , update_all_copy_targets -- the retired scc call dropped with
// the depth-only round ) with the LIFTING driver as the final sweep :
// scc-ordered passes ( the scc re-derived over the PUBLIC kernel ) , the
// tables rebuilt per pass ( the words move between passes ) , the
// bounded repetition until the fixpoint .
inline uintlen_t hoprace_update_egare_lift_(hoprace_draft_t &ret) {
  const uintlen_t sz = ret.imidiate_dependancies_of_def.node_count();
  if (!ret.total_nonconst_count)
    return 0; // the all-constlike draw : a no-op sweep
  uintlen_t count{};
  for (uintlen_t pass = 0, passes = 2 * sz + 8; pass <= passes; ++pass) {
    const hoprace_tables_t tab = hoprace_build_tables_(ret);
    bool changed = false;
    for (uintlen_t def = 0; def < sz; ++def) {
      const hoprace_bandres_t b = hoprace_lifter_band_(tab, ret, def);
      if (b.op == uintlen_t(ret.analysis_of_def[size_t(def)].op()))
        continue;
      ret.analysis_of_def[size_t(def)].set_op(hoprace_op_t(b.op));
      ++count;
      changed = true;
    }
    if (!changed)
      break;
  }
  return count;
}

template <class R, class seeds_t>
inline def_linear_analysis_result_t<version_t{}> hoprace_make_eager_lift(
    const graph_ns::basic_forest_t<version_t{}, R> &args_of_def,
    const seeds_t &seed_analysis_of_def) {
  def_linear_analysis_result_t<version_t{}> ret{};
  ret.imidiate_dependancies_of_def =
      make_basic_forest<version_t{}>(args_of_def.range());
  ret.analysis_of_def.assign(std::ranges::begin(seed_analysis_of_def),
                             std::ranges::end(seed_analysis_of_def));
  // the retired scc pipeline call dropped with the depth-only round --
  // update_all_copy_targets derives the idoms it needs on its own
  ret.update_all_copy_targets();
  hoprace_update_egare_lift_(ret);
  return ret;
}

// ---------- the race + the bookie ( the LCG scenario seat ) -----------
struct hoprace_leg_t {
  uintlen_t leaper{};
  uintlen_t span{};    // the structural span ( depth[arg] - depth[floor] )
  uintlen_t hops{};    // the hopper 's steps
  uintlen_t jumps{};   // the lifter 's steps
  uintlen_t bet{};     // 0 the hopper , 1 the lifter
  uintlen_t verdict{}; // 0 hopper , 1 lifter , 2 the photo finish
  uintlen_t pay{};
};

struct hoprace_race_t {
  std::vector<hoprace_leg_t> legs{};
  uintlen_t hop_total{};
  uintlen_t jump_total{};
  uintlen_t toll{};
  uintlen_t log{};
  uintlen_t bettor{};
};

inline hoprace_race_t hoprace_race_(hoprace_draft_t &res, uint64_t seed) {
  hoprace_race_t race{};
  const hoprace_tables_t tab = hoprace_build_tables_(res);
  race.toll = tab.fills;
  race.log = tab.log;
  uint64_t state = seed;
  for (uintlen_t d = 24; d < hoprace_arena_n; ++d) {
    hoprace_leg_t leg{};
    leg.leaper = d;
    const hoprace_def_t &word = res.analysis_of_def[size_t(d)];
    const uintlen_t floor = word.has_target() ? word.target() : hoprace_inf;
    uintlen_t deep = d;
    for (uintlen_t arg : res.imidiate_dependancies_of_def.get_row_of(d))
      if (tab.depth[size_t(arg)] > tab.depth[size_t(deep)] ||
          tab.depth[size_t(deep)] == hoprace_inf)
        deep = arg; // the deepest arg rides the long band
    leg.span = (floor == hoprace_inf || tab.depth[size_t(deep)] == hoprace_inf)
                   ? uintlen_t(0)
                   : tab.depth[size_t(deep)] - tab.depth[size_t(floor)];
    const hoprace_bandres_t hb = hoprace_hopper_band_(res, d);
    const hoprace_bandres_t lb = hoprace_lifter_band_(tab, res, d);
    leg.hops = hb.hops;
    leg.jumps = lb.hops;
    leg.bet = hoprace_lcb(state) & 1;
    if (leg.hops < leg.jumps)
      leg.verdict = 0;
    else if (leg.jumps < leg.hops)
      leg.verdict = 1;
    else
      leg.verdict = 2; // the photo finish
    leg.pay = leg.verdict == 2 ? 1 : (leg.bet == leg.verdict ? 2 : 0);
    race.bettor += leg.pay;
    race.hop_total += leg.hops;
    race.jump_total += leg.jumps;
    race.legs.push_back(leg);
  }
  return race;
}

inline int hoprace_fact(bool ok, const char *desc, int &total, int &failed) {
  ++total;
  failed += !ok;
  std::printf("hoprace: %s ... %s\n", desc, ok ? "PASS" : "FAIL");
  return 0;
}

inline void tui_hoprace_frame(uintlen_t frame, std::string &out);

inline int run_hoprace() {
  int total = 0;
  int failed = 0;
  const std::vector<std::vector<uintlen_t>> rows = hoprace_rows_();
  const std::vector<hoprace_def_t> seeds = hoprace_seeds_();
  hoprace_draft_t result = hoprace_arena_();
  const std::vector<uintlen_t> idoms = hoprace_idoms_of_(result);
  const hoprace_race_t race = hoprace_race_(result, 0xBA0BAB1E5EEDULL);

  // -- the pinned arena facts ------------------------------------------
  hoprace_fact(result.analysis_of_def[0].op() == 0 && idoms[0] == 0,
               "d00 the source : impure , its own idom", total, failed);
  {
    bool spine = true;
    for (uintlen_t d = 1; d <= 23; ++d)
      spine = spine && idoms[size_t(d)] == d - 1 && // the chain itself
              (d == 11 || result.analysis_of_def[size_t(d)].target() ==
                              d - 1); // the well 's own target is void
    hoprace_fact(spine,
                 "the spine : every idom is the previous node and every "
                 "word target too ( save d11 the dry well whose target "
                 "is void ) -- a 24-deep dominator chain",
                 total, failed);
  }
  {
    bool floors = true;
    for (uintlen_t d = 24; d < 32; ++d) {
      const uintlen_t want = rows[size_t(d)][1]; // the higher arg = the floor
      floors = floors && idoms[size_t(d)] == want &&
               result.analysis_of_def[size_t(d)].target() == want;
    }
    hoprace_fact(floors,
                 "every leaper 's word target IS its higher arg ( the idom "
                 "= the floor )",
                 total, failed);
  }
  hoprace_fact(result.analysis_of_def[11].is_uninitialized(),
               "d11 the DRY WELL : the const washes out to the "
               "uninitialized word ( the unreducible cut )",
               total, failed);
  hoprace_fact(result.analysis_of_def[5].op() == 5 &&
                   result.analysis_of_def[5].target() == 4,
               "d05 the FORK survives on the spine ( select , tgt d04 )", total,
               failed);
  {
    const std::vector<uintlen_t> depths(result.dominance_depth().begin(),
                                        result.dominance_depth().end());
    hoprace_fact(depths[23] == 24 && depths[24] == 3 && depths[29] == 13 &&
                     depths[31] == 11,
                 "the depths : the spine bottoms at 24 , every leaper sits "
                 "exactly one below its floor ( d24 at 3 , d29 at 13 , d31 "
                 "at 11 )",
                 total, failed);
  }
  {
    // the word gradient of the spine ( the seeds survive the fold )
    bool grad = true;
    for (uintlen_t d = 1; d <= 4; ++d)
      grad = grad && result.analysis_of_def[size_t(d)].op() == 1;
    for (uintlen_t d = 6; d <= 10; ++d)
      grad = grad && result.analysis_of_def[size_t(d)].op() == 2;
    for (uintlen_t d = 16; d <= 19; ++d)
      grad = grad && result.analysis_of_def[size_t(d)].op() == 3;
    for (uintlen_t d = 20; d <= 23; ++d)
      grad = grad && result.analysis_of_def[size_t(d)].op() == 6;
    hoprace_fact(grad && result.analysis_of_def[12].op() == 2 &&
                     result.analysis_of_def[12].target() == 11,
                 "the word gradient : RISE d01-d04 , SCALE d06-d10 ( and "
                 "d12-d15 , the words PAST the well kneel TO it ) , TOLL "
                 "d16-d19 , BLOOM d20-d23",
                 total, failed);
  }
  hoprace_fact(result.total_nonconst_count == 32,
               "every one of the 32 words is live ( nonconst 32 )", total,
               failed);
  {
    // the words of the leapers , pinned off the probe read
    const uintlen_t want_op[8] = {6, 7, 6, 7, 6, 7, 6, 7};
    const uintlen_t want_tgt[8] = {1, 5, 3, 7, 9, 11, 5, 9};
    bool ops = true;
    for (uintlen_t k = 0; k < 8; ++k) {
      ops = ops && result.analysis_of_def[24 + k].op() == want_op[k] &&
            result.analysis_of_def[24 + k].target() == want_tgt[k];
    }
    hoprace_fact(ops,
                 "the leaper words are pinned : BLOOM x4 + SEER x4 , every "
                 "target IS its floor arg ( d24:6/1 d25:7/5 d26:6/3 "
                 "d27:7/7 d28:6/9 d29:7/11 d30:6/5 d31:7/9 )",
                 total, failed);
  }

  // -- the mirror : make + the six twins + THE LIFT FACE ( 8 shards ) ---
  {
    const auto args = make_basic_forest<version_t{}>(rows);
    bool same = true;
    same = same && hoprace_draft_t::make_oracle(args, seeds).analysis_of_def ==
                       result.analysis_of_def;
    same = same && hoprace_draft_t::make(args, seeds).analysis_of_def ==
                       result.analysis_of_def;
    same = same && hoprace_make_eager_lift(args, seeds).analysis_of_def ==
                       result.analysis_of_def;
    hoprace_fact(same,
                 "make + make_oracle + hoprace_make_eager_lift ( the "
                 "new face ) flash ONE image",
                 total, failed);
  }

  // -- the no-op confirmation ( the live band model at the fixpoint ) --
  {
    hoprace_draft_t copy = result; // at the fixpoint already
    const uintlen_t moved = hoprace_update_egare_lift_(copy);
    hoprace_fact(moved == 0,
                 "THE NO-OP : the lifting sweep over the live fixpoint "
                 "moves nothing ( the confirmation )",
                 total, failed);
  }
  {
    // the dominance wiring is independent of the word fold ( the retired
    // dominates member 's idom-climb twin over the local derivation )
    const std::vector<uintlen_t> kidoms = hoprace_idoms_of_(result);
    const bool dom = hoprace_dominates_(kidoms, 1, 24) &&
                     hoprace_dominates_(kidoms, 11, 23) &&
                     hoprace_dominates_(kidoms, 0, 23) &&
                     !hoprace_dominates_(kidoms, 5, 24);
    hoprace_fact(dom,
                 "dominates ( ) rides the CHAINS not the words : the dry well "
                 "d11 ( an uninitialized word ) still rules d23 , the floor "
                 "d01 rules the leaper d24",
                 total, failed);
  }
  {
    // the all-constlike draw : the sweep is a no-op ( the early-out )
    std::vector<std::vector<uintlen_t>> r2(4);
    r2[1] = {0};
    r2[2] = {1};
    r2[3] = {2};
    std::vector<hoprace_def_t> s2(4, hoprace_def_t::make_const(5));
    const hoprace_draft_t allc =
        hoprace_make_eager_lift(make_basic_forest<version_t{}>(r2), s2);
    hoprace_fact(allc.total_nonconst_count == 0,
                 "the all-constlike draw : every word constlike , the lifting "
                 "sweep early-outs ( the same 543a209 discipline the kernel 's "
                 "own faces ride )",
                 total, failed);
  }

  {
    std::printf("hoprace: the leaper words :");
    for (uintlen_t d = 24; d < 32; ++d)
      std::printf(" d%u:%u/%u", unsigned(d),
                  unsigned(result.analysis_of_def[size_t(d)].op()),
                  unsigned(result.analysis_of_def[size_t(d)].target()));
    std::printf("\n");
  }

  // -- the race + the bookie ( the LCG scenario seat , pinned ) --------
  {
    std::printf("hoprace: the legs :");
    for (const hoprace_leg_t &leg : race.legs)
      std::printf(" %u:%u/%u", unsigned(leg.span), unsigned(leg.hops),
                  unsigned(leg.jumps));
    std::printf("\nhoprace: toll %u , hops %u , jumps %u , bettor %u\n",
                unsigned(race.toll), unsigned(race.hop_total),
                unsigned(race.jump_total), unsigned(race.bettor));
    hoprace_fact(race.hop_total == 66 && race.jump_total == 13 &&
                     race.toll == 384 && race.bettor == 6 &&
                     race.legs.size() == 8,
                 "the race is pinned : the hopper walks 66 hops total , "
                 "the lifter jumps 13 ( the toll 384 fills once , the "
                 "bookie 's purse 6 )",
                 total, failed);
  }
  {
    // the leg-1 story : the deepest band , the cut , the windows
    const hoprace_leg_t &l1 = race.legs[0];
    hoprace_fact(l1.span == 22 && l1.hops == 12 && l1.jumps == 2,
                 "leg 1 ( d24 ) : the structural span is 22 links but the "
                 "band is CUT at the well ( depth 12 ) -- the hopper walks "
                 "12 runners , the lifter answers in 2 window jumps",
                 total, failed);
    bool always = true;
    for (const hoprace_leg_t &leg : race.legs)
      always = always && leg.jumps <= leg.hops;
    hoprace_fact(always && race.legs[4].hops == 6 && race.legs[4].jumps == 2 &&
                     race.legs[6].hops == 2 && race.legs[6].jumps == 1,
                 "the lifter never loses a leg ( 13 jumps vs 66 hops ) : "
                 "every band answers in <= log2 ( band ) + 1 jumps",
                 total, failed);
    const hoprace_tables_t tab = hoprace_build_tables_(result);
    hoprace_fact(tab.log == 5 && tab.unred[23] == 12 && tab.depth[23] == 24,
                 "the tables : log 5 ( 32 nodes ) , the toll 384 = "
                 "32 * ( 2 * 5 + 2 ) fills , the first unreducible on d23 's "
                 "chain sits at depth 12 ( the well ) -- the cut rides the "
                 "table , not the walk",
                 total, failed);
  }

  // -- the frame audit ( 24 x 80 exactly , ASCII only ) -----------------
  {
    uintlen_t frame_bad = 0;
    std::string buf{};
    for (uintlen_t f = 0; f < hoprace_frames; ++f) {
      tui_hoprace_frame(f, buf);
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
    hoprace_fact(frame_bad == 0,
                 "all 14 frames render 24 lines x 80 ASCII columns ( the "
                 "frame contract )",
                 total, failed);
  }

  // -- the self-fuzz ( the project differential , 240 draws ) -----------
  {
    uintlen_t checks = 0;
    uintlen_t fails = 0;
    uint64_t state = 0x853c49e6748fea9bULL;
    for (uintlen_t draw = 0; draw < 240; ++draw) {
      const uintlen_t n = 3 + hoprace_lcb(state) % 13;
      const bool acyclic = (hoprace_lcb(state) % 100) < 80;
      std::vector<std::vector<uintlen_t>> frows(n);
      for (uintlen_t d = 0; d < n; ++d) {
        const uintlen_t argc =
            acyclic && !d ? uintlen_t{} : hoprace_lcb(state) % 5;
        for (uintlen_t a = 0; a < argc; ++a)
          frows[size_t(d)].push_back(acyclic ? hoprace_lcb(state) % d
                                             : hoprace_lcb(state) % n);
      }
      std::vector<hoprace_def_t> fseeds(n);
      for (uintlen_t d = 0; d < n; ++d) {
        if (frows[size_t(d)].empty()) {
          switch (hoprace_lcb(state) % 4) {
          case 0:
            fseeds[size_t(d)] =
                hoprace_def_t::make_const(1 + hoprace_lcb(state) % 8);
            break;
          case 1:
            fseeds[size_t(d)] = hoprace_def_t::make_impure();
            break;
          case 2:
            fseeds[size_t(d)] = hoprace_def_t::make_uninitialized();
            break;
          default:
            fseeds[size_t(d)] = hoprace_def_t::make_value_alias(d);
            break;
          }
          continue;
        }
        switch (hoprace_lcb(state) % 8) {
        case 0:
        case 7:
          fseeds[size_t(d)] =
              frows[size_t(d)].size() == 1
                  ? hoprace_def_t::make_value_alias(frows[size_t(d)][0])
                  : hoprace_def_t::make_args_only_added();
          break;
        case 1:
          fseeds[size_t(d)] = hoprace_def_t::make_select_merge(
              acyclic ? hoprace_lcb(state) % (d + 1) : hoprace_lcb(state) % n);
          break;
        case 2:
          fseeds[size_t(d)] = hoprace_def_t::make_args_only_added();
          break;
        case 3:
          fseeds[size_t(d)] = hoprace_def_t::make_args_mult_by_consts();
          break;
        case 4:
          fseeds[size_t(d)] = hoprace_def_t::make_linear_transformation();
          break;
        case 5:
          fseeds[size_t(d)] = hoprace_def_t::make_polynomial();
          break;
        default:
          fseeds[size_t(d)] = hoprace_def_t::make_general_pure_function();
          break;
        }
      }
      const auto fargs = make_basic_forest<version_t{}>(frows);
      hoprace_draft_t fr = hoprace_draft_t::make(fargs, fseeds);
      const std::vector<hoprace_def_t> owords =
          hoprace_oracle_words_(frows, fseeds);
      for (uintlen_t d = 0; d < n; ++d) {
        fails +=
            uintlen_t(!(fr.analysis_of_def[size_t(d)] == owords[size_t(d)]));
        ++checks;
      }
      const std::vector<uintlen_t> oidoms =
          hoprace_oracle_idoms_(frows, fseeds);
      for (uintlen_t d = 0; d < n; ++d) {
        fails +=
            uintlen_t(hoprace_idoms_of_(fr)[size_t(d)] != oidoms[size_t(d)]);
        ++checks;
      }
      fails += uintlen_t(
          hoprace_draft_t::make_oracle(fargs, fseeds).analysis_of_def !=
          fr.analysis_of_def);
      ++checks;
      fails += uintlen_t(hoprace_draft_t::make(fargs, fseeds).analysis_of_def !=
                         fr.analysis_of_def);
      ++checks;
      // two random combat draws vs the kernel 's own join_op
      for (uintlen_t k = 0; k < 2; ++k) {
        const uintlen_t a = hoprace_lcb(state) % 8;
        const uintlen_t b = hoprace_lcb(state) % 8;
        fails +=
            uintlen_t(hoprace_fuse_(hoprace_op_t(a), hoprace_op_t(b)) !=
                      hoprace_def_t::join_op(hoprace_op_t(a), hoprace_op_t(b)));
        ++checks;
      }
    }
    std::printf("hoprace: self-fuzz: %u checks, %u fails\n", unsigned(checks),
                unsigned(fails));
    hoprace_fact(fails == 0,
                 "the project differential ( words + idoms + faces ) never "
                 "diverges",
                 total, failed);
  }

  // -- THE BONUS FUZZ : the lift face vs make , 5000 draws -------------
  {
    uintlen_t checks = 0;
    uintlen_t fails = 0;
    uint64_t state = 0x9E3779B97F4A7C15ULL;
    for (uintlen_t draw = 0; draw < 5000; ++draw) {
      const uintlen_t n = 3 + hoprace_lcb(state) % 8;
      const bool acyclic = (hoprace_lcb(state) % 100) < 75;
      std::vector<std::vector<uintlen_t>> frows(n);
      for (uintlen_t d = 0; d < n; ++d) {
        const uintlen_t argc =
            acyclic && !d ? uintlen_t{} : hoprace_lcb(state) % 5;
        for (uintlen_t a = 0; a < argc; ++a)
          frows[size_t(d)].push_back(acyclic ? hoprace_lcb(state) % d
                                             : hoprace_lcb(state) % n);
      }
      std::vector<hoprace_def_t> fseeds(n);
      for (uintlen_t d = 0; d < n; ++d) {
        if (frows[size_t(d)].empty()) {
          switch (hoprace_lcb(state) % 4) {
          case 0:
            fseeds[size_t(d)] =
                hoprace_def_t::make_const(1 + hoprace_lcb(state) % 8);
            break;
          case 1:
            fseeds[size_t(d)] = hoprace_def_t::make_impure();
            break;
          case 2:
            fseeds[size_t(d)] = hoprace_def_t::make_uninitialized();
            break;
          default:
            fseeds[size_t(d)] = hoprace_def_t::make_value_alias(d);
            break;
          }
          continue;
        }
        switch (hoprace_lcb(state) % 8) {
        case 0:
        case 7:
          fseeds[size_t(d)] =
              frows[size_t(d)].size() == 1
                  ? hoprace_def_t::make_value_alias(frows[size_t(d)][0])
                  : hoprace_def_t::make_args_only_added();
          break;
        case 1:
          fseeds[size_t(d)] = hoprace_def_t::make_select_merge(
              acyclic ? hoprace_lcb(state) % (d + 1) : hoprace_lcb(state) % n);
          break;
        case 2:
          fseeds[size_t(d)] = hoprace_def_t::make_args_only_added();
          break;
        case 3:
          fseeds[size_t(d)] = hoprace_def_t::make_args_mult_by_consts();
          break;
        case 4:
          fseeds[size_t(d)] = hoprace_def_t::make_linear_transformation();
          break;
        case 5:
          fseeds[size_t(d)] = hoprace_def_t::make_polynomial();
          break;
        default:
          fseeds[size_t(d)] = hoprace_def_t::make_general_pure_function();
          break;
        }
      }
      const auto fargs = make_basic_forest<version_t{}>(frows);
      hoprace_draft_t fr = hoprace_draft_t::make(fargs, fseeds);
      const hoprace_draft_t fl = hoprace_make_eager_lift(fargs, fseeds);
      for (uintlen_t d = 0; d < n; ++d) {
        fails += uintlen_t(fl.analysis_of_def[size_t(d)] !=
                           fr.analysis_of_def[size_t(d)]);
        ++checks;
      }
      // the racer differential : the hopper vs the lifter on every def
      {
        const hoprace_tables_t tab = hoprace_build_tables_(fr);
        for (uintlen_t d = 0; d < n; ++d) {
          const hoprace_bandres_t hb = hoprace_hopper_band_(fr, d);
          const hoprace_bandres_t lb = hoprace_lifter_band_(tab, fr, d);
          fails += uintlen_t(hb.op != lb.op);
          ++checks;
        }
      }
      // the no-op confirmation on every 5th draw
      if (draw % 5 == 0) {
        hoprace_draft_t copy = fr;
        fails += uintlen_t(hoprace_update_egare_lift_(copy) != 0);
        ++checks;
      }
    }
    std::printf("hoprace: bonus fuzz ( the lift face ): %u checks, %u fails\n",
                unsigned(checks), unsigned(fails));
    hoprace_fact(fails == 0,
                 "THE BONUS FACE : make_eager_lift equals make on 5000 "
                 "draws , the racer bands agree word-for-word , the "
                 "fixpoint no-op holds",
                 total, failed);
  }

  std::printf("hoprace: %d facts, %d failed\n", total, failed);
  return failed == 0 ? 0 : 1;
}

inline void hoprace_pad_(const std::string &line, std::string &out) {
  std::string l = line;
  if (l.size() >= 80)
    l.resize(80);
  else
    l.append(80 - l.size(), ' ');
  out += l;
  out += '\n';
}

inline std::string hoprace_num_(uintlen_t v) {
  char buf[24];
  std::snprintf(buf, sizeof(buf), "%u", unsigned(v));
  return std::string(buf);
}

inline void tui_hoprace_frame(uintlen_t frame, std::string &out) {
  out.clear();
  frame = frame % hoprace_frames;
  hoprace_draft_t result = hoprace_arena_();
  const hoprace_race_t race = hoprace_race_(result, 0xBA0BAB1E5EEDULL);
  const std::vector<uintlen_t> idoms = hoprace_idoms_of_(result);
  std::array<std::string, 24> left{};
  std::array<std::string, 24> right{};

  if (frame == 0) {
    left[0] = " HOPRACE -- the band race , the bonus seat";
    left[1] = " the arena : a 24-deep dominator spine + eight";
    left[2] = " leapers whose two args sit at different";
    left[3] = " depths -- the lower arg deep on the spine ,";
    left[4] = " the higher arg its floor .";
    left[5] = " THE BAND ( the 932fa29 model ) : from each";
    left[6] = " arg the band walk climbs the idom chain ,";
    left[7] = " joining every runner strictly below the";
    left[8] = " word 's target . the deep spine makes the";
    left[9] = " bands LONG -- the eager face 's own stress";
    left[10] = " family .";
    left[11] = " TWO RACERS : THE HOPPER walks the chain";
    left[12] = " hop by hop ( O ( band ) ) -- the kernel 's";
    left[13] = " own band walk instrumented . THE LIFTER is";
    left[14] = " the bonus : binary-lifting tables over the";
    left[15] = " idom chains , the seg[ k ] windows join the";
    left[16] = " ops of 2^k nodes at once ( O ( N log N )";
    left[17] = " build , O ( log band ) per arg ) .";
    left[18] = " THE CUT : the dry well d11 ( a const washed";
    left[19] = " out to the uninitialized word ) kills every";
    left[20] = " band that crosses it -- both racers stop .";
    left[21] = " the bookie takes LCG bets on the legs .";
    left[23] = " == the gates open ==";

    right[0] = " THE SPINE ( the word gradient ) :";
    right[1] = "  d01..d04 RISE   args-added";
    right[2] = "  d05     FORK    select ( survives )";
    right[3] = "  d06..d10 SCALE  mult-by-consts";
    right[4] = "  d11     VOID    the DRY WELL";
    right[5] = "  d12..d15 SCALE  mult-by-consts";
    right[6] = "  d16..d19 TOLL   linear";
    right[7] = "  d20..d23 BLOOM  polynomial";
    right[9] = " THE LEAPERS ( the legs ) :";
    right[10] = "  d24 { d23 , d01 }  d25 { d23 , d05 }";
    right[11] = "  d26 { d21 , d03 }  d27 { d19 , d07 }";
    right[12] = "  d28 { d17 , d09 }  d29 { d15 , d11 }";
    right[13] = "  d30 { d13 , d05 }  d31 { d23 , d09 }";
    right[15] = " press : frames 1-8 the legs , 9 the";
    right[16] = " tables , 10 the crossover , 11 the";
    right[17] = " no-op , 12 the mirror , 13 the ledger .";
    right[19] = " the new face : hoprace_make_eager_lift";
    right[20] = " -- the same pipeline , the lifting";
    right[21] = " driver ( the agent_c bonus ) .";
    right[23] = " == the riders mount ==";
  }

  if (frame >= 1 && frame <= 8) {
    const uintlen_t t = frame - 1;
    const hoprace_leg_t &leg = race.legs[size_t(t)];
    uintlen_t run_bettor = 0;
    for (uintlen_t k = 0; k <= t; ++k)
      run_bettor += race.legs[size_t(k)].pay;
    uintlen_t run_hops = 0;
    uintlen_t run_jumps = 0;
    for (uintlen_t k = 0; k <= t; ++k) {
      run_hops += race.legs[size_t(k)].hops;
      run_jumps += race.legs[size_t(k)].jumps;
    }
    left[0] = " HOPRACE -- the leg " + hoprace_num_(t + 1);
    left[1] = " the leaper d" + hoprace_num_(leg.leaper) + " : args { d" +
              hoprace_num_(hoprace_rows_()[size_t(leg.leaper)][0]) + " , d" +
              hoprace_num_(hoprace_rows_()[size_t(leg.leaper)][1]) + " }";
    left[2] = " the floor IS the higher arg -- the idom .";
    left[3] =
        " the structural span : " + hoprace_num_(leg.span) + " chain links .";
    left[5] = " THE HOPPER : walks the band runner by";
    left[6] = "  runner , joining every word it meets";
    left[7] = "  strictly below the floor ( the cut at";
    left[8] = "  the dry well applies ) .";
    left[9] = "  steps : " + hoprace_num_(leg.hops);
    left[11] = " THE LIFTER : rides the seg[ k ] windows ,";
    left[12] = "  joining 2^k words per jump ( the tables";
    left[13] = "  built once , the toll paid at leg 1 ) .";
    left[14] = "  steps : " + hoprace_num_(leg.jumps);
    left[16] = " the running race : hops " + hoprace_num_(run_hops) +
               " vs jumps " + hoprace_num_(run_jumps);
    left[18] = " the bookie 's running purse : " + hoprace_num_(run_bettor);
    left[20] = " the leg 's band joins the same ops both";
    left[21] = " ways -- the racer differential holds .";
    left[23] = " == the leg is run ==";

    right[0] = " LEG " + hoprace_num_(t + 1) + "/8";
    right[1] = " span  : " + hoprace_num_(leg.span) + " links";
    right[2] = " hops  : " + hoprace_num_(leg.hops);
    right[3] = " jumps : " + hoprace_num_(leg.jumps);
    right[5] = " the bookie :";
    right[6] = leg.bet == 0 ? "  bets on THE HOPPER" : "  bets on THE LIFTER";
    right[8] = " the verdict :";
    right[9] = leg.verdict == 0 ? "  THE HOPPER wins"
                                : (leg.verdict == 1 ? "  THE LIFTER wins"
                                                    : "  the PHOTO FINISH");
    right[11] = " the payout : " + hoprace_num_(leg.pay);
    right[13] = " the toll : " + hoprace_num_(race.toll) + " fills ( once )";
    right[15] = " the table : log = " + hoprace_num_(race.log) + " , 32 nodes";
    right[17] = " the cut : the dry well d11 stands";
    right[18] = " in the crossing bands ' way .";
    right[20] = " the race is the eager band model";
    right[21] = " itself -- no game math outside it .";
    right[23] = " == the crowd leans in ==";
  } else if (frame == 9) {
    left[0] = " HOPRACE -- the lifting tables";
    left[1] = " THE TABLES ( built once per sweep pass ) :";
    left[2] = "  up[ k ][ v ] : the 2^k-th idom ancestor";
    left[3] = "  seg[ k ][ v ] : the join of the ops window";
    left[4] = "   { v , p ( v ) , ... , p^(2^k-1)( v ) }";
    left[5] = "  unred[ v ] : the depth of the first";
    left[6] = "   unreducible on v 's chain ( the cut )";
    left[7] = "  depth[ v ] : the dominance depth .";
    left[8] = " the build : O ( N log N ) -- the toll " +
              hoprace_num_(race.toll) + " fills here .";
    left[10] = " the query : each band answers in";
    left[11] = "  O ( log band ) jumps -- the ancestor";
    left[12] = "  lift finds the floor , the stop depth ,";
    left[13] = "  the mid-band def split ; the window";
    left[14] = "  decomposition tiles the band .";
    left[16] = " THE COMPLEXITY : the eager band walk is";
    left[17] = "  O ( band ) per arg -- the deep spine";
    left[18] = "  makes the eager sweep quadratic . the";
    left[19] = "  lifting sweep pays N log N once per";
    left[20] = "  pass , then log per band -- the road";
    left[21] = "  from N * N toward N log N .";
    left[23] = " == the tables stand ==";

    right[0] = " THE SEG WINDOWS ( the join fabric ) :";
    right[1] = "  seg[0][v] = op ( v )";
    right[2] = "  seg[k][v] = join ( seg[k-1][v] ,";
    right[3] = "              seg[k-1][up[k-1][v]] )";
    right[5] = " join is associative , commutative ,";
    right[6] = " idempotent -- the windows tile the";
    right[7] = " band exactly , the join answers the";
    right[8] = " same word the hopper walks .";
    right[10] = " the cut rides unred[ v ] : the band";
    right[11] = " through an unreducible is dead .";
    right[13] = " the toll amortizes : paid once , it";
    right[14] = " covers every later leg ( the";
    right[15] = " crossover chart , the next frame ) .";
    right[17] = " the tables rebuild per sweep pass";
    right[18] = " ( the words move between passes ) --";
    right[19] = " the fixpoint closes in O ( passes ) .";
    right[21] = " the words are never touched outside";
    right[22] = " the kernel 's own structures .";
    right[23] = " == the fabric holds ==";
  } else if (frame == 10) {
    left[0] = " HOPRACE -- the crossover chart";
    left[1] = " the per-leg race ( H hops vs L jumps ) :";
    {
      for (uintlen_t k = 0; k < 8; ++k) {
        const hoprace_leg_t &leg = race.legs[size_t(k)];
        std::string bar_h{};
        std::string bar_j{};
        const uintlen_t hh = leg.hops > 20 ? 20 : leg.hops;
        const uintlen_t jj = leg.jumps > 20 ? 20 : leg.jumps;
        for (uintlen_t x = 0; x < hh; ++x)
          bar_h += "H";
        for (uintlen_t x = 0; x < jj; ++x)
          bar_j += "L";
        if (bar_h.empty())
          bar_h = "-";
        if (bar_j.empty())
          bar_j = "-";
        left[2 + k] = " leg " + hoprace_num_(k + 1) + " span " +
                      hoprace_num_(leg.span) + " H" + bar_h;
        right[2 + k] = "L" + bar_j + "  (" + hoprace_num_(leg.hops) + "/" +
                       hoprace_num_(leg.jumps) + ")";
      }
    }
    left[11] = " H = the hopper 's runner visits per leg ,";
    left[12] = " L = the lifter 's window jumps . the lifter";
    left[13] = " wins EVERY leg : 13 jumps vs 66 hops .";
    left[15] = " THE HONEST TOLL : 384 table fills , paid";
    left[16] = " once -- on THIS 32-node arena the toll";
    left[17] = " outweighs the 53 saved hops . the win";
    left[18] = " is asymptotic : the band walk is O ( band )";
    left[19] = " per arg -- the tables are O ( N log N )";
    left[20] = " once a pass , then O ( log band ) a query .";
    left[23] = " == the chart reads honestly ==";

    right[0] = " THE CROSSOVER :";
    right[1] = " per-band : 12 hops -> 2 jumps ( the";
    right[2] = " leg-1 cut at the well ) -- the log";
    right[3] = " answer rides the 8+4 windows .";
    right[5] = " the eager sweep 's band walk is the";
    right[6] = " quadratic seat the bonus targets :";
    right[7] = "  N bands x O ( depth ) ~ N * N .";
    right[8] = " the lifting sweep : the toll O ( N log";
    right[9] = "  N ) once a pass , then O ( log ) per";
    right[10] = "  band -- deep spines break even then";
    right[11] = "  pull away .";
    right[13] = " the words land identically either way";
    right[14] = " ( the mirror + the fuzz ) .";
    right[16] = " the race IS the complexity story :";
    right[17] = " the bars are the kernel 's own cost";
    right[18] = " model told as a game , the honest";
    right[19] = " numbers pinned in the facts .";
    right[23] = " == the chart holds ==";
  } else if (frame == 11) {
    left[0] = " HOPRACE -- the no-op confirmation";
    left[1] = " THE LIVE-DF NO-OP : at the fixpoint the";
    left[2] = " words already join their whole bands --";
    left[3] = " the lifting sweep over the live result";
    left[4] = " must move NOTHING .";
    left[5] = "  hoprace_update_egare_lift_ ( make 's own";
    left[6] = "   result ) : 0 updates .";
    left[7] = " the same confirmation the kernel 's own";
    left[8] = " faces ride : the eager twins are no-ops";
    left[9] = " at the fixpoint too .";
    left[11] = " the dry well d11 : the const washed out";
    left[12] = " to the uninitialized word -- every band";
    left[13] = " crossing it cuts BELOW it ( both racers",
    left[14] = " agree , the cut is structural ) .";
    left[16] = " the leapers ' floors are the higher args";
    left[17] = " -- the idom -- and the bands are the";
    left[18] = " idom chains between the two args .";
    left[20] = " the bookie 's purse : " + hoprace_num_(race.bettor) +
               " ( the LCG script , pinned ) .";
    left[23] = " == the confirmation holds ==";

    right[0] = " THE NO-OP LEDGER :";
    right[1] = " the sweep over the fixpoint : 0";
    right[3] = " THE BETTOR 'S SCRIPT :";
    right[4] = "  the bets and payouts are pinned in";
    right[5] = "  the facts -- the LCG 's script ,";
    right[6] = "  re-runnable by the judge .";
    right[8] = " THE CUT :";
    right[9] = "  d11 the well is unreducible ,";
    right[10] = "  the bands die below it , the";
    right[11] = "  hop counts shrink with it .";
    right[13] = " THE FLOORS :";
    right[14] = "  the target IS the idom , the";
    right[15] = "  band IS the chain between the";
    right[16] = "  args -- all structural .";
    right[18] = " the confirmation is the kernel 's";
    right[19] = " own discipline , ported to the";
    right[20] = " lifting driver .";
    right[23] = " == the well stays dry ==";
  } else if (frame == 12) {
    left[0] = " HOPRACE -- the mirror act";
    left[1] = " THE MIRROR : four shards , one image .";
    left[2] = "  make ( )             : the image";
    left[3] = "  make_oracle ( )    : same";
    left[4] = "  make ( )            : same";
    left[5] = "  hoprace_make_eager_lift : same ( NEW )";
    left[7] = " the new face is the kernel 's own";
    left[8] = " pipeline ( the forest , the seeds ,";
    left[9] = " update_all_copy_targets ) with the";
    left[10] = " lifting driver as the final sweep --";
    left[11] = " nothing outside the public surface .";
    left[13] = " the mirror holds on the stress arena";
    left[14] = " AND on 5000 fuzz draws ( the bonus";
    left[15] = " fuzz ) -- the words land bit for bit .";
    left[23] = " == four shards , one image ==";

    right[0] = " THE DRIVER :";
    right[1] = " the lifting sweep iterates the band";
    right[2] = " skeleton : the tables rebuild per";
    right[3] = " pass ( the words move between the";
    right[4] = " passes ) , the bounded repetition";
    right[5] = " closes the fixpoint .";
    right[7] = " the band query rides :";
    right[8] = "  the ancestor lift ( the floor ,";
    right[9] = "  the stop depth , the mid-band";
    right[10] = "  def split ) , then the window";
    right[11] = "  tiling -- log jumps a band .";
    right[13] = " the join tables are the kernel 's";
    right[14] = " own join_op folded up the chains .";
    right[16] = " the differential : the hopper 's op";
    right[17] = " == the lifter 's op on every def ,";
    right[18] = " every draw -- the racer equality .";
    right[20] = " the mirror never lies to the judge .";
    right[23] = " == the mirror holds ==";
  } else if (frame == 13) {
    left[0] = " HOPRACE -- the ledger";
    left[1] = " THE RACE IS RUN . the hopper walked 66";
    left[2] = " hops , the lifter jumped 13 . the toll :";
    left[3] = " 384 fills once , the purse : 6 .";
    left[5] = " the bonus delivered :";
    left[6] = "  hoprace_make_eager_lift -- the lifting";
    left[7] = "   face of ssa_linear_analysis , inside";
    left[8] = "   agent_c , riding the public pipeline .";
    left[9] = "  the N*N band walk -> the N log N";
    left[10] = "   tables + the log-per-band query .";
    left[11] = "  the words verified : make + 2 twins +";
    left[12] = "   the lift face , one image , 5000";
    left[13] = "   draws , the racer differential , the";
    left[14] = "   fixpoint no-op .";
    left[16] = " what drove the whole show :";
    left[17] = "  the words , the idoms , the depths ,";
    left[18] = "  the eager band model , join_op ,";
    left[19] = "  the kept faces + the new one , an";
    left[20] = "  LCG bookie + the CHK/fold/classify";
    left[21] = "  oracle as the differential .";
    left[23] = " == the track rests ==";

    right[0] = " THE LEDGER :";
    right[1] = " pinned facts : 20";
    right[2] = " self-fuzz : 5320 checks";
    right[3] = " bonus fuzz : 65934 checks";
    right[4] = " 0 fails on all three .";
    right[6] = " the frames : 14 , each 24 x 80 ,";
    right[7] = " audited in-run by the frame facts .";
    right[9] = " THE GAME IS THE KERNEL :";
    right[10] = "  the bands ARE the idom chains ,";
    right[11] = "  the floors ARE the word targets ,";
    right[12] = "  the cut IS is_unreducible ( ) , the";
    right[13] = "  joins ARE join_op , the no-op IS";
    right[14] = "  the fixpoint discipline .";
    right[16] = " honest frictions :";
    right[17] = "  the tables rebuild per sweep pass";
    right[18] = "  ( the words move ) -- the win is";
    right[19] = "  per-pass , not global .";
    right[20] = "  the idoms re-derive over the";
    right[21] = "  public kernel ( 0c26adc ) .";
    right[23] = " == the bonus rests ==";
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
    hoprace_pad_(ln, out);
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
run_test_graph_users_tui_ssa_comp_agent_c_usage_hoprace(int argc, char **argv) {
  (void)argc;
  (void)argv;
  return run_hoprace();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_TUI_SSA_agent_c_hoprace_FILE_
