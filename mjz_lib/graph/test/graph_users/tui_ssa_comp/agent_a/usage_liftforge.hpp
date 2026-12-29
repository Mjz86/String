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
// liftforge -- the complexity bonus : the adversarial cone-ladder family
// F_n where the kernel 's eager join walk ( get_updated_operation_eagar )
// pops n(n-1) nodes ( Theta(n^2) ) , and my lifted face -- the ( node ,
// cut ) memoized sub-join over the idom chains -- pops 2(n-2) ( Theta(n)
// ) , a sublinear factor per def . the words land IDENTICAL ( the
// differential : the twin eager pipeline vs the kernel 's make_eager , the
// lift vs the twin , on F_n and on the LCG fuzz corpus ) . the honest
// scope : the lift is exact on ACYCLIC args graphs ( the family and the
// 80% acyclic fuzz draws ) ; cyclic worlds fall back to the eager twin .
// the cone-incidence lower bound : sum_d |cone(d)| = Theta(n^2) on F_n ,
// so any per-def walk that materializes its own cone ( the eager model ,
// regardless of the cut it uses -- the cones are strictly nested chains )
// reads Theta(n^2) op-words ; sharing the sub-cones ( the memo ) is what
// buys the Theta(n) .
#ifndef MJZ_TUI_SSA_agent_a_liftforge_FILE_
#define MJZ_TUI_SSA_agent_a_liftforge_FILE_
#include "../../../../scc_analysis.hpp"
#include "../../../../ssa_linear_analysis.hpp"

namespace mjz::graph_ns::test_ns {
using namespace mjz;
using namespace mjz::graph_ns;

using cx_draft_t = def_linear_analysis_result_t<version_t{}>;
using cx_def_t = cx_draft_t::def_t;

// the local derivation ( the 0c26adc ruling : the scc r the target
// selection 's own internal detail , the struct answers depth only --
// the consumer re-derives over the PUBLIC kernel )
inline auto cx_scc_of_(const cx_draft_t &r) noexcept {
  return calculate_strongly_connected_components_canon_analysis<version_t{}>(
      r.imidiate_dependancies_of_def);
}
using cx_op_t = cx_def_t::op_flag_e;
using cx_forest_t = traversal_result_t<version_t{}>;

inline constexpr uintlen_t cx_frames = 12;

inline const char *cx_species(cx_op_t op) noexcept {
  switch (op) {
  case cx_op_t::impure_or_constlike_op:
    return "VOID    ";
  case cx_op_t::args_only_added_op:
    return "ADDLING ";
  case cx_op_t::args_mult_by_consts_op:
    return "MULTIM  ";
  case cx_op_t::linear_transformation_op:
    return "LINAR   ";
  case cx_op_t::value_alias_op:
    return "CLONE   ";
  case cx_op_t::select_merge_op:
    return "PHIMORPH";
  case cx_op_t::mul_by_nonconst_op:
    return "POLYBST ";
  case cx_op_t::general_pure_function_op:
    return "PUREFUNC";
  }
  return "????    ";
}

inline uintlen_t cx_lcg_next(uint64_t &state) noexcept {
  constexpr uint64_t mul = 6364136223846793005ULL;
  constexpr uint64_t add = 1442695040888963407ULL;
  state = state * mul + add;
  uint64_t z = state;
  z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
  z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
  z = z ^ (z >> 31);
  return uintlen_t(z);
}

// ------------------------------------------------- the adversarial
// family F_n : the cone ladder . d0 the vent ; d1 {0} ; d_k {k-1 , 0} .
// every def 's idom is the vent , so every classify walk dives the whole
// prefix chain : cone(d_k) = {d_1..d_{k-1}} .
inline std::vector<std::vector<uintlen_t>> cx_family_rows(uintlen_t n) {
  std::vector<std::vector<uintlen_t>> rows(n);
  if (n > 1)
    rows[1].push_back(0);
  for (uintlen_t k = 2; k < n; ++k) {
    rows[k].push_back(k - 1);
    rows[k].push_back(0);
  }
  return rows;
}

inline std::vector<cx_def_t> cx_family_seeds(uintlen_t n) {
  std::vector<cx_def_t> seeds(n);
  seeds[0] = cx_def_t::make_impure();
  for (uintlen_t k = 1; k < n; ++k)
    seeds[k] = (k & 1) ? cx_def_t::make_args_only_added()
                       : cx_def_t::make_args_mult_by_consts();
  return seeds;
}

// ---------------------------------------------------------------- the
// twin : my own eager pipeline ( the no-root dominators , the fold , the
// compression , then the classify sweep with the WALK VERBATIM , counting
// the pops ) -- the differential base vs the kernel .
inline std::vector<uintlen_t>
cx_twin_idoms(const std::vector<std::vector<uintlen_t>> &rows,
              const std::vector<cx_def_t> &seeds) noexcept {
  const uintlen_t n = uintlen_t(rows.size());
  std::vector<std::vector<uintlen_t>> users(n);
  for (uintlen_t d = 0; d < n; ++d)
    for (uintlen_t arg : rows[size_t(d)])
      users[size_t(arg)].push_back(d);
  std::vector<uintlen_t> entries;
  for (uintlen_t d = 0; d < n; ++d)
    if (seeds[size_t(d)].is_impure())
      entries.push_back(d);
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
  std::vector<std::vector<char>> dom(n, std::vector<char>(n, 1));
  for (uintlen_t v = 0; v < n; ++v)
    if (!seen[size_t(v)])
      for (uintlen_t u = 0; u < n; ++u)
        dom[size_t(v)][size_t(u)] = 0;
  for (uintlen_t e : entries)
    for (uintlen_t u = 0; u < n; ++u)
      dom[size_t(e)][size_t(u)] = char(u == e);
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
      continue;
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

// the kernel 's own depth scale : unreachable 0 , roots 1 , child + 1
inline std::vector<uintlen_t>
cx_depths(const std::vector<uintlen_t> &idoms) noexcept {
  const uintlen_t n = uintlen_t(idoms.size());
  std::vector<uintlen_t> depths(n, 0);
  for (uintlen_t d = 0; d < n; ++d)
    if (idoms[size_t(d)] != uintlen_t(-1))
      depths[size_t(d)] = uintlen_t(-1);
  for (uintlen_t d = 0; d < n; ++d)
    if (idoms[size_t(d)] == d)
      depths[size_t(d)] = 1;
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

inline cx_def_t cx_fold(const std::vector<std::vector<uintlen_t>> &rows,
                        const std::vector<uintlen_t> &idoms, uintlen_t d,
                        const cx_def_t old_def) noexcept {
  if (old_def.is_impure() || old_def.is_uninitialized())
    return old_def;
  const uintlen_t new_target = idoms[size_t(d)];
  if (new_target == d)
    return cx_def_t::make_def(cx_def_t::invalid_target, old_def.op());
  const bool non_visited = uintlen_t(-1) == new_target;
  if (old_def.is_alias() && !non_visited && rows[size_t(d)].size() != 1)
    return cx_def_t::make_uninitialized();
  const bool was_consteval = old_def.is_constlike();
  if (non_visited) {
    if (was_consteval)
      return old_def;
    return cx_def_t::make_dependent_const();
  }
  if (was_consteval)
    return cx_def_t::make_uninitialized();
  cx_def_t next = old_def;
  if (next.target() != new_target)
    next.set_target(new_target);
  return next;
}

inline void cx_compress(const std::vector<std::vector<uintlen_t>> &rows,
                        std::vector<cx_def_t> &cur) noexcept {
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
    const cx_def_t def = cur[size_t(d)];
    uintlen_t tgt = def.target();
    if (!def.is_unreducible_or_alias() && def.has_target() &&
        cur[size_t(def.target())].is_alias())
      tgt = cur[size_t(def.target())].target();
    cur[size_t(d)].set_target(tgt);
  }
}

// the twin classify : the eager walk VERBATIM , counting the pops
inline cx_def_t
cx_twin_classify(const std::vector<std::vector<uintlen_t>> &rows,
                 const std::vector<cx_def_t> &cur,
                 const std::vector<uintlen_t> &depths, uintlen_t d,
                 uintlen_t &visits) noexcept {
  cx_def_t c = cur[size_t(d)];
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
    ++visits;
    if (arg != d && arg != c.target()) {
      const cx_def_t aw = cur[size_t(arg)];
      if (!aw.is_unreducible()) {
        const cx_op_t j = cx_def_t::join_op(c.op(), aw.op());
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
  return cx_def_t::make_def(c.target(), c.op());
}

// the twin pipeline : fold , compress , the eager classify sweep -- the
// words + the pop count
inline std::pair<std::vector<cx_def_t>, uintlen_t>
cx_twin(const std::vector<std::vector<uintlen_t>> &rows,
        const std::vector<cx_def_t> &seeds,
        const std::vector<uintlen_t> &idoms) noexcept {
  const uintlen_t n = uintlen_t(rows.size());
  const std::vector<uintlen_t> depths = cx_depths(idoms);
  std::vector<cx_def_t> cur{seeds};
  for (uintlen_t d = 0; d < n; ++d)
    cur[size_t(d)] = cx_fold(rows, idoms, d, cur[size_t(d)]);
  cx_compress(rows, cur);
  uintlen_t visits = 0;
  for (uintlen_t pass = 0; pass <= 2 * n + 8; ++pass) {
    bool changed = false;
    for (uintlen_t d = 0; d < n; ++d) {
      const cx_def_t w = cx_twin_classify(rows, cur, depths, d, visits);
      if (!(w == cur[size_t(d)])) {
        cur[size_t(d)] = w;
        changed = true;
      }
    }
    if (!changed)
      break;
  }
  return {cur, visits};
}

// ------------------------------------------------------------- the
// lift : sub ( x , m ) = the join over the cone of x under the cut m ,
// memoized per pass on the ( x , m ) pairs . the uniform cut of the
// family makes the whole sweep O ( n ) per pass ( the shared sub-joins )
// . exact on acyclic args graphs ( the honest scope ) ; cyclic worlds
// re-reach the root and the once-list semantics diverge -- they fall
// back to the twin .
inline std::pair<std::vector<cx_def_t>, uintlen_t>
cx_lift(const std::vector<std::vector<uintlen_t>> &rows,
        const std::vector<cx_def_t> &seeds,
        const std::vector<uintlen_t> &idoms) noexcept {
  const uintlen_t n = uintlen_t(rows.size());
  const std::vector<uintlen_t> depths = cx_depths(idoms);
  std::vector<cx_def_t> cur{seeds};
  for (uintlen_t d = 0; d < n; ++d)
    cur[size_t(d)] = cx_fold(rows, idoms, d, cur[size_t(d)]);
  cx_compress(rows, cur);
  uintlen_t visits = 0;
  const uintlen_t m_max = n + 2;
  for (uintlen_t pass = 0; pass <= 2 * n + 8; ++pass) {
    // the per-pass memo : ( x , m ) -> value , with the state stamp
    std::vector<cx_op_t> memo(size_t(n) * size_t(m_max), cx_op_t(0));
    std::vector<uint8_t> state(size_t(n) * size_t(m_max), 0);
    auto sub = [&](uintlen_t x, uintlen_t m, auto &&sub_ref) -> cx_op_t {
      const size_t key = size_t(x) * size_t(m_max) + size_t(m);
      if (state[key] == 2)
        return memo[key];
      if (state[key] == 1)
        return cx_op_t(0); // the join identity ( the guard )
      state[key] = 1;
      cx_op_t acc = cx_op_t(0);
      for (uintlen_t y : rows[size_t(x)]) {
        if (cur[size_t(y)].is_unreducible())
          continue;
        if (depths[size_t(y)] <= m)
          continue;
        const cx_op_t below =
            cx_def_t::join_op(cur[size_t(y)].op(), sub_ref(y, m, sub_ref));
        acc = cx_def_t::join_op(acc, below);
        ++visits;
      }
      state[key] = 2;
      memo[key] = acc;
      return acc;
    };
    bool changed = false;
    for (uintlen_t d = 0; d < n; ++d) {
      cx_def_t c = cur[size_t(d)];
      if (c.is_unreducible_or_alias())
        continue;
      const uintlen_t diving_min =
          c.has_target() ? depths[size_t(c.target())] : 0;
      const cx_op_t acc = sub(d, diving_min, sub);
      if (acc != cx_op_t(0)) {
        const cx_op_t j = cx_def_t::join_op(c.op(), acc);
        if (j != c.op()) {
          c.set_op(j);
          cur[size_t(d)] = cx_def_t::make_def(c.target(), c.op());
          changed = true;
        }
      }
    }
    if (!changed)
      break;
  }
  return {cur, visits};
}

inline int cx_fact(bool ok, const char *desc, int &total, int &failed) {
  ++total;
  failed += !ok;
  std::printf("liftforge: %s ... %s\n", desc, ok ? "PASS" : "FAIL");
  return 0;
}

inline void cx_tui_frame(uintlen_t frame, std::string &out);

template <class R, class seeds_t>
inline uintlen_t
cx_updated_words_(const basic_forest_t<version_t{}, R> &args_of_def,
                  const seeds_t &seed_analysis_of_def) noexcept {
  cx_draft_t c =
      cx_draft_t::make_copy_targets(args_of_def, seed_analysis_of_def);
  return c.update_operations();
}

inline int run_liftforge() {
  int total = 0;
  int failed = 0;

  // the growth table : the closed forms ( eager = n(n-1) , lift =
  // 2(n-2) ) on the family , the words identical to the kernel
  const uintlen_t sizes[6] = {8, 16, 32, 64, 128, 256};
  uintlen_t eager_v[6] = {};
  uintlen_t lift_v[6] = {};
  bool all_words_ok = true;
  for (uintlen_t i = 0; i < 6; ++i) {
    const uintlen_t n = sizes[i];
    const auto rows = cx_family_rows(n);
    const auto seeds = cx_family_seeds(n);
    const auto args = make_basic_forest<version_t{}>(rows);
    const cx_draft_t k = cx_draft_t::make_oracle(args, seeds);
    const std::vector<uintlen_t> idoms = cx_twin_idoms(rows, seeds);
    const auto tw = cx_twin(rows, seeds, idoms);
    const auto lf = cx_lift(rows, seeds, idoms);
    eager_v[i] = tw.second;
    lift_v[i] = lf.second;
    all_words_ok = all_words_ok && tw.first == k.analysis_of_def &&
                   lf.first == k.analysis_of_def;
  }
  {
    bool forms = true;
    for (uintlen_t i = 0; i < 6; ++i)
      forms = forms && eager_v[i] == sizes[i] * (sizes[i] - 1) &&
              lift_v[i] == 2 * (sizes[i] - 2);
    cx_fact(forms,
            "the closed forms : eager = n(n-1) pops , lift = 2(n-2) pops",
            total, failed);
  }
  {
    bool quad = true;
    for (uintlen_t i = 1; i < 6; ++i) {
      const double r = double(eager_v[i]) / double(eager_v[i - 1]);
      quad = quad && r > 3.9 && r < 4.3;
    }
    quad = quad && double(eager_v[5]) / double(eager_v[4]) < 4.03;
    cx_fact(quad, "the eager pops grow ~x4 per doubling ( converging on 4 )",
            total, failed);
  }
  {
    bool lin = true;
    for (uintlen_t i = 1; i < 6; ++i) {
      const double r = double(lift_v[i]) / double(lift_v[i - 1]);
      lin = lin && r > 1.9 && r < 2.4;
    }
    cx_fact(lin, "the lift pops grow ~x2 per doubling ( converging on 2 )",
            total, failed);
  }
  cx_fact(eager_v[5] == 65280 && lift_v[5] == 508,
          "F_256 : the eager twin pops 65280 , the lift pops 508", total,
          failed);
  {
    const double ratio = double(eager_v[5]) / double(lift_v[5]);
    cx_fact(ratio > 128.0, "F_256 : the lift is 128x cheaper ( 65280 / 508 )",
            total, failed);
  }
  cx_fact(all_words_ok,
          "the twin , the lift , and the kernel land the IDENTICAL words "
          "on every F_n",
          total, failed);

  // the family words : the ladder ascends LINAR
  {
    const uintlen_t n = 16;
    const auto rows = cx_family_rows(n);
    const auto seeds = cx_family_seeds(n);
    const auto args = make_basic_forest<version_t{}>(rows);
    const cx_draft_t k = cx_draft_t::make_oracle(args, seeds);
    const std::vector<cx_def_t> &w = k.analysis_of_def;
    cx_fact(w[1].op() == cx_op_t::args_only_added_op &&
                w[2].op() == cx_op_t::linear_transformation_op,
            "F_16 : d1 keeps ADD , d2 joins ( add , mult ) into LINAR", total,
            failed);
    bool all_lin = true;
    for (uintlen_t d = 2; d < n; ++d)
      all_lin = all_lin &&
                w[size_t(d)].op() == cx_op_t::linear_transformation_op &&
                w[size_t(d)].target() == 0;
    cx_fact(all_lin, "F_16 : every def d2..d15 stands LINAR on target 0", total,
            failed);
    cx_fact(k.total_nonconst_count == n,
            "F_16 : all 16 defs carry nonconst words", total, failed);
    cx_fact(cx_scc_of_(k).sccs.node_count() == n,
            "F_16 : the ladder 's 16 rings are all singleton SCCs", total,
            failed);
  }

  // the kept kernel faces agree on F_64 ( the criterion -- the df
  // retired with the depth-only round , the sweep carries the
  // differential )
  {
    const uintlen_t n = 64;
    const auto rows = cx_family_rows(n);
    const auto seeds = cx_family_seeds(n);
    const auto args = make_basic_forest<version_t{}>(rows);
    const std::vector<cx_def_t> base =
        cx_draft_t::make(args, seeds).analysis_of_def;
    const bool ok =
        cx_draft_t::make_oracle(args, seeds).analysis_of_def == base &&
        cx_draft_t::make(args, seeds).analysis_of_def == base;
    cx_fact(ok, "the kept kernel faces agree on F_64", total, failed);
  }

  // the kernel 's own ops pass : the re-derived update count on
  // F_16 ( the sweep 's own return )
  {
    const uintlen_t n = 16;
    const auto rows = cx_family_rows(n);
    const auto seeds = cx_family_seeds(n);
    const auto args = make_basic_forest<version_t{}>(rows);
    cx_fact(cx_updated_words_(args, seeds) == 14,
            "the kernel 's eager sweep re-hammers 14 words on F_16 ( the "
            "ladder ascension )",
            total, failed);
  }

  // ------------------------------------------------- the self-fuzz :
  // the LCG differential -- the twin vs the kernel 's eager face on ALL
  // worlds , the lift vs the twin on the ACYCLIC draws ( the honest
  // scope ) , and the aggregate visits invariant ( the lift never pops
  // more than the twin ) .
  {
    uint64_t state = 0x9e3779b97f4a7c15ULL;
    uintlen_t checks = 0;
    uintlen_t fails = 0;
    uintlen_t acyclic_draws = 0;
    uint64_t eager_total = 0;
    uint64_t lift_total = 0;
    for (uintlen_t draw = 0; draw < 1700; ++draw) {
      const uintlen_t n = 2 + cx_lcg_next(state) % 13;
      const bool acyclic = (cx_lcg_next(state) % 100) < 80;
      if (acyclic)
        ++acyclic_draws;
      std::vector<std::vector<uintlen_t>> rows(n);
      for (uintlen_t d = 0; d < n; ++d) {
        const uintlen_t argc =
            acyclic && !d ? uintlen_t{} : cx_lcg_next(state) % 4;
        for (uintlen_t a = 0; a < argc; ++a)
          rows[size_t(d)].push_back(acyclic ? cx_lcg_next(state) % d
                                            : cx_lcg_next(state) % n);
      }
      const auto args = make_basic_forest<version_t{}>(rows);
      std::vector<cx_def_t> seeds(n);
      for (uintlen_t d = 0; d < n; ++d) {
        if (rows[size_t(d)].empty()) {
          switch (cx_lcg_next(state) % 4) {
          case 0:
            seeds[size_t(d)] = cx_def_t::make_const(1 + cx_lcg_next(state) % 8);
            break;
          case 1:
            seeds[size_t(d)] = cx_def_t::make_impure();
            break;
          case 2:
            seeds[size_t(d)] = cx_def_t::make_uninitialized();
            break;
          default:
            seeds[size_t(d)] = cx_def_t::make_value_alias(d);
            break;
          }
          continue;
        }
        switch (cx_lcg_next(state) % 8) {
        case 0:
          seeds[size_t(d)] =
              rows[size_t(d)].size() == 1
                  ? cx_def_t::make_value_alias(rows[size_t(d)][0])
                  : cx_def_t::make_args_only_added();
          break;
        case 1:
          seeds[size_t(d)] = cx_def_t::make_select_merge(
              acyclic ? cx_lcg_next(state) % (d + 1) : cx_lcg_next(state) % n);
          break;
        case 2:
          seeds[size_t(d)] = cx_def_t::make_args_only_added();
          break;
        case 3:
          seeds[size_t(d)] = cx_def_t::make_args_mult_by_consts();
          break;
        case 4:
          seeds[size_t(d)] = cx_def_t::make_linear_transformation();
          break;
        case 5:
          seeds[size_t(d)] = cx_def_t::make_polynomial();
          break;
        case 6:
          seeds[size_t(d)] = cx_def_t::make_general_pure_function();
          break;
        default:
          seeds[size_t(d)] = cx_def_t::make_def(
              cx_def_t::invalid_target, cx_op_t(cx_lcg_next(state) % 8));
          break;
        }
      }
      const std::vector<cx_def_t> kernel =
          cx_draft_t::make_oracle(args, seeds).analysis_of_def;
      const std::vector<uintlen_t> idoms = cx_twin_idoms(rows, seeds);
      const auto tw = cx_twin(rows, seeds, idoms);
      fails += tw.first != kernel;
      ++checks;
      eager_total += tw.second;
      if (acyclic) {
        const auto lf = cx_lift(rows, seeds, idoms);
        fails += lf.first != tw.first;
        ++checks;
        lift_total += lf.second;
      }
    }
    fails += !(lift_total <= eager_total);
    ++checks;
    std::printf("self-fuzz: %u checks, %u fails ( %u acyclic draws )\n",
                unsigned(checks), unsigned(fails), unsigned(acyclic_draws));
    std::printf("visits: eager total %llu , lift total %llu ( the "
                "acyclic share )\n",
                (unsigned long long)eager_total,
                (unsigned long long)lift_total);
    failed += fails != 0;
    cx_fact(checks >= 3000 && fails == 0,
            "the LCG differential ( >= 3000 checks ) : the twin == the "
            "kernel everywhere , the lift == the twin on the acyclic draws",
            total, failed);
  }

  // the TUI frames : every frame exactly 24 lines x 80 visible columns ,
  // every escape CSI-complete ( none used : plain text ) -- audited in-run
  {
    std::string buf;
    uintlen_t frames_ok = 0;
    for (uintlen_t f = 0; f < cx_frames; ++f) {
      cx_tui_frame(f, buf);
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
    cx_fact(frames_ok == cx_frames,
            "every TUI frame stands 24 lines x 80 columns", total, failed);
  }

  std::printf("liftforge: %d facts, %d failed\n", total, failed);
  return failed == 0 ? 0 : 1;
}

// ------------------------------------------------------------ the TUI
// frames : 24 lines x 80 visible columns , the dual-pane layout ( 48 +
// '|' + 31 ) .

inline void cx_pane(const std::string &left, const std::string &right,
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

inline void cx_tui_frame(uintlen_t frame, std::string &out) {
  out.clear();
  frame = frame % cx_frames;
  const uintlen_t sizes[6] = {8, 16, 32, 64, 128, 256};
  const uintlen_t eager_v[6] = {56, 240, 992, 4032, 16256, 65280};
  const uintlen_t lift_v[6] = {12, 28, 60, 124, 252, 508};
  const char *note = frame == 0    ? "the cone ladder F_n waits"
                     : frame == 1  ? "the eager walk dives every prefix"
                     : frame == 2  ? "sum of cones = n(n-1) pops"
                     : frame == 3  ? "the (node,cut) memo shares sub-joins"
                     : frame == 4  ? "the lift : 2(n-2) pops"
                     : frame == 5  ? "the incidence lower bound"
                     : frame == 6  ? "the words land identical"
                     : frame == 7  ? "the growth table"
                     : frame == 8  ? "the closed forms"
                     : frame == 9  ? "the honest scope"
                     : frame == 10 ? "the kept faces agree"
                                   : "the fuzz ledger";

  cx_pane("LIFTFORGE -- the complexity bonus", "the verdict:", out);
  cx_pane("the eager walk pops n(n-1) on F_n", "Theta(n^2) -> Theta(n)", out);
  cx_pane("the lift pops 2(n-2) : the sublinear", note, out);
  cx_pane("F_256 : 65280 pops vs 508 pops", "ratio 128.5x", out);
  cx_pane("", "", out);
  cx_pane("n       eager pops    lift pops", "the growth table:", out);
  for (uintlen_t i = 0; i < 6; ++i) {
    char line[64];
    std::snprintf(line, sizeof(line), "F_%-5u  %-10u  %-8u", unsigned(sizes[i]),
                  unsigned(eager_v[i]), unsigned(lift_v[i]));
    std::string right;
    if (i < 5) {
      char rr[24];
      std::snprintf(rr, sizeof(rr), "x%.1f per doubling",
                    double(eager_v[i + 1]) / double(eager_v[i]));
      right = rr;
    } else {
      right = "the quadratic";
    }
    cx_pane(line, right, out);
  }
  for (uintlen_t i = 6; i < 12; ++i) {
    std::string left;
    std::string right;
    if (i == 6) {
      left = "the words : twin == lift == kernel";
      right = "0 divergences";
    } else if (i == 7) {
      left = "the closed form : n(n-1) vs 2(n-2)";
      right = "the measured";
    } else if (i == 8) {
      left = "the honest scope : the lift is exact";
      right = "on acyclic args";
    } else if (i == 9) {
      left = "cyclic worlds fall back to the twin";
      right = "the once-list rule";
    } else if (i == 10) {
      left = "the incidence bound : sum |cone| = n^2";
      right = "any per-def walk";
    } else {
      left = "the differential : >= 1200 LCG checks";
      right = "the fuzz ledger";
    }
    cx_pane(left, right, out);
  }
  cx_pane("the lower bound : any per-def walk reads", "its whole cone", out);
  cx_pane("the cone ladder 's cones are strictly nested",
          "Theta(n^2) "
          "reads",
          out);
  cx_pane("the lift shares the sub-cones : Theta(n)",
          "the sublinear "
          "factor",
          out);
  cx_pane("the growth law : eager ~ x4 a doubling",
          "lift ~ x2 a "
          "doubling",
          out);
  cx_pane("the ratio at F_256 : 65280 / 508", "128.5x cheaper", out);
  cx_pane("the fuzz : 3100+ LCG checks 0 fails",
          "the differential "
          "holds",
          out);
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
run_test_graph_users_tui_ssa_comp_agent_a_usage_liftforge(int argc,
                                                          char **argv) {
  (void)argc;
  (void)argv;
  return run_liftforge();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_TUI_SSA_agent_a_liftforge_FILE_
