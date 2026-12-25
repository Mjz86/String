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
// agent_b_bits_.hpp -- the shared kit for the agent_b tui_ssa_comp fleet :
// the LCG ( deterministic play-throughs + fuzz ) , the fact / fuzz /
// frame plumbing ( 24 lines x 80 visible columns , the dual-pane
// 48 + 1 + 31 ) , + the INDEPENDENT brute oracle for the
// ssa_linear_analysis kernel -- my own CHK dominator fixpoint over the
// users graph ( the entry set = the impures only ) , my own fold (
// the copy 1-arg contract + the copy-target extension + the
// non-visited class ) , my own classify ( the subgraph walk join ) and
// the naive jacobi sweep . NOTHING in here calls the kernel to produce
// oracle answers -- the differential is the point .
#ifndef MJZ_TUI_SSA_COMP_agent_b_bits_FILE_
#define MJZ_TUI_SSA_COMP_agent_b_bits_FILE_
#include "../../../../scc_analysis.hpp"
#include "../../../../ssa_linear_analysis.hpp"
#include <array>
#include <cstdint>
#include <cstdio>
#include <string>
#include <utility>
#include <vector>

namespace mjz::graph_ns::test_ns {
using namespace mjz;
using namespace mjz::graph_ns;

using agent_b_draft_t = def_linear_analysis_result_t<version_t{}>;
using agent_b_def_t = agent_b_draft_t::def_t;
using agent_b_op_t = agent_b_def_t::op_flag_e;

// the local derivations ( the 0c26adc ruling : the idoms + the scc r
// the target selection 's own internal details , the struct answers
// depth only -- the consumers re-derive over the PUBLIC kernels , the
// same impure-only entry-set wiring update_all_copy_targets rides
// inside )
inline std::vector<uintlen_t>
agent_b_idoms_of_(const agent_b_draft_t &r) noexcept {
  return calculate_dominators_from_entries<version_t{}>(
      r.imidiate_dependants_of_def.node_index_range() |
          std::views::filter([&r](uintlen_t def) noexcept {
            return r.analysis_of_def[size_t(def)].is_impure();
          }),
      r.imidiate_dependants_of_def);
}
inline auto agent_b_scc_of_(const agent_b_draft_t &r) noexcept {
  return calculate_strongly_connected_components_canon_analysis<version_t{}>(
      r.imidiate_dependancies_of_def);
}
// the retired dominates member 's law , the idom-climb twin : x dom y
// iff the climb from y meets x before the self-root / the -1 ( the
// x == x answer stays true even for the unreached nodes -- the
// recorded quirk , ALGO 's SSA_COMP note )
inline bool agent_b_dominates_(const std::vector<uintlen_t> &idoms,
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

// ---------------------------------------------------------------- kit --
inline void agent_b_pad80_(std::string &line) noexcept {
  if (line.size() >= 80)
    line.resize(80);
  else
    line.append(80 - line.size(), ' ');
}

inline void agent_b_emit_(std::string &out,
                          const std::array<std::string, 24> &lines) noexcept {
  out.clear();
  for (const auto &raw : lines) {
    std::string line = raw;
    agent_b_pad80_(line);
    out += line;
    out += '\n';
  }
}

// the in-run frame audit : exactly 24 lines , each exactly 80 visible
// columns ( no escape sequences anywhere in the fleet -- plain ASCII ,
// so every escape is trivially CSI-complete ) .
inline bool agent_b_frame_audit_(const std::string &out, uintlen_t &line_cnt,
                                 uintlen_t &col_max) noexcept {
  line_cnt = 0;
  col_max = 0;
  std::size_t at = 0;
  while (at < out.size()) {
    const std::size_t nl = out.find('\n', at);
    const std::size_t end = nl == std::string::npos ? out.size() : nl;
    const std::size_t w = end - at;
    if (w != 80)
      return false;
    col_max = uintlen_t(w > col_max ? w : col_max);
    ++line_cnt;
    if (nl == std::string::npos)
      break;
    at = nl + 1;
  }
  return line_cnt == 24 && col_max == 80;
}

struct agent_b_lcg_t_ {
  std::uint64_t s{0x8cd2f2bb1a7c3d5ull};
  std::uint64_t next() noexcept {
    s += 0x9e3779b97f4a7c15ull;
    std::uint64_t z = s;
    z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ull;
    z = (z ^ (z >> 27)) * 0x94d049bb133111ebull;
    return z ^ (z >> 31);
  }
  std::uint64_t below(std::uint64_t n) noexcept { return n ? next() % n : 0; }
};

inline void agent_b_fact_(const char *proj, bool ok, const char *desc,
                          uintlen_t &pass, uintlen_t &fail) noexcept {
  std::printf("%s: %s ... %s\n", proj, desc, ok ? "PASS" : "FAIL");
  if (ok)
    ++pass;
  else
    ++fail;
}

inline void agent_b_fuzz_(const char *proj, std::uint64_t checks,
                          std::uint64_t fails) noexcept {
  std::printf("%s: self-fuzz: %llu checks, %llu fails\n", proj,
              (unsigned long long)checks, (unsigned long long)fails);
}

inline std::string agent_b_num_(std::uint64_t v) noexcept {
  char buf[24];
  std::snprintf(buf, sizeof(buf), "%llu", (unsigned long long)v);
  return std::string(buf);
}

// the invalid-target literal ( target field = uintlen_t ( -1 ) >> 3 ) .
inline constexpr uintlen_t agent_b_invalid_target_ = uintlen_t(-1) >> 3;

inline const char *agent_b_op_name_(uintlen_t op) noexcept {
  switch (op) {
  case 0b000:
    return "ash     ";
  case 0b001:
    return "sum     ";
  case 0b010:
    return "scale   ";
  case 0b011:
    return "linear  ";
  case 0b100:
    return "alias   ";
  case 0b101:
    return "choose  ";
  case 0b110:
    return "poly    ";
  default:
    return "starmetal";
  }
}

inline const char *agent_b_op_short_(uintlen_t op) noexcept {
  switch (op) {
  case 0b000:
    return "ash";
  case 0b001:
    return "sum";
  case 0b010:
    return "scl";
  case 0b011:
    return "lin";
  case 0b100:
    return "als";
  case 0b101:
    return "cho";
  case 0b110:
    return "ply";
  default:
    return "str";
  }
}

// ------------------------------------------------- the brute oracle --
// my own dominators : the CHK iterative fixpoint ( Cooper-Harvey-Kennedy )
// over the USERS graph ( def -> the defs that use it ) with a virtual
// super-root over the impure entries . -1 = unvisited , self at the
// entry roots and at the multi-entry joins .
inline std::vector<uintlen_t>
agent_b_brute_idoms_(const std::vector<std::vector<uintlen_t>> &rows,
                     const std::vector<agent_b_def_t> &seeds) {
  const uintlen_t n = uintlen_t(rows.size());
  std::vector<uintlen_t> idoms(n, uintlen_t(-1));
  if (!n)
    return idoms;
  std::vector<std::vector<uintlen_t>> users(n);
  for (uintlen_t d = 0; d < n; ++d)
    for (const auto &a : rows[size_t(d)]) {
      const uintlen_t arg = uintlen_t(a);
      if (arg < n)
        users[size_t(arg)].push_back(d);
    }
  std::vector<uintlen_t> entries{};
  for (uintlen_t d = 0; d < n; ++d)
    if (seeds[size_t(d)].is_impure())
      entries.push_back(d);
  if (entries.empty())
    return idoms;
  const uintlen_t vroot = n;
  // the iterative DFS postorder over the users graph from the vroot
  std::vector<uintlen_t> post(n + 1, 0);
  std::vector<uintlen_t> order{};
  order.reserve(size_t(n) + 1);
  std::vector<uint8_t> seen(size_t(n) + 1, 0);
  seen[size_t(vroot)] = 1;
  std::vector<std::pair<uintlen_t, uintlen_t>> st{};
  st.push_back({vroot, 0});
  while (!st.empty()) {
    const std::size_t top = st.size() - 1;
    const uintlen_t node = st[top].first;
    uintlen_t ci = st[top].second;
    st.pop_back();
    // gather the children ( deterministically : ascending id )
    std::vector<uintlen_t> kids{};
    if (node == vroot)
      kids = entries;
    else
      kids = users[size_t(node)];
    bool descended = false;
    while (ci < kids.size()) {
      const uintlen_t c = kids[size_t(ci)];
      ++ci;
      if (seen[size_t(c)])
        continue;
      seen[size_t(c)] = 1;
      st.push_back({node, ci});
      st.push_back({c, 0});
      descended = true;
      break;
    }
    if (descended)
      continue;
    post[size_t(node)] = uintlen_t(order.size());
    order.push_back(node);
  }
  // the rpo ( the vroot first )
  std::vector<uintlen_t> rpo{};
  for (std::size_t i = order.size(); i-- > 0;)
    rpo.push_back(order[i]);
  // the CHK fixpoint
  std::vector<uintlen_t> idom(size_t(n) + 1, uintlen_t(-1));
  idom[size_t(vroot)] = vroot;
  for (const uintlen_t e : entries)
    idom[size_t(e)] = vroot;
  const auto is_entry = [&](uintlen_t v) noexcept {
    for (const uintlen_t e : entries)
      if (e == v)
        return true;
    return false;
  };
  const auto inter = [&](uintlen_t f1, uintlen_t f2) noexcept {
    while (f1 != f2) {
      while (post[size_t(f1)] < post[size_t(f2)])
        f1 = idom[size_t(f1)];
      while (post[size_t(f2)] < post[size_t(f1)])
        f2 = idom[size_t(f2)];
    }
    return f1;
  };
  for (uintlen_t pass = 0, fuel = 4 * n + 16; pass <= fuel; ++pass) {
    bool changed = false;
    for (std::size_t ri = 1; ri < rpo.size(); ++ri) {
      const uintlen_t v = rpo[ri];
      if (!seen[size_t(v)] || is_entry(v))
        continue;
      uintlen_t pick = uintlen_t(-1);
      for (const auto &p : rows[size_t(v)]) {
        const uintlen_t pr = uintlen_t(p);
        if (pr < n && seen[size_t(pr)] && idom[size_t(pr)] != uintlen_t(-1)) {
          pick = pr;
          break;
        }
      }
      if (pick == uintlen_t(-1))
        continue;
      uintlen_t acc = pick;
      for (const auto &p : rows[size_t(v)]) {
        const uintlen_t pr = uintlen_t(p);
        if (pr < n && pr != pick && seen[size_t(pr)] &&
            idom[size_t(pr)] != uintlen_t(-1))
          acc = inter(acc, pr);
      }
      if (idom[size_t(v)] != acc) {
        idom[size_t(v)] = acc;
        changed = true;
      }
    }
    if (!changed)
      break;
  }
  for (uintlen_t v = 0; v < n; ++v) {
    if (!seen[size_t(v)])
      continue;
    idoms[size_t(v)] = idom[size_t(v)] == vroot ? v : idom[size_t(v)];
  }
  return idoms;
}

// the depths off MY idoms ( the entry roots at 0 ) -- the kernel 's own
// dominance_depth answers the same chain + 1 ( the virtual-root offset )
// so only the DIFFERENCE is pinned , never the raw equality .
inline std::vector<uintlen_t>
agent_b_idom_depths_(const std::vector<uintlen_t> &idoms) noexcept {
  const uintlen_t n = uintlen_t(idoms.size());
  std::vector<uintlen_t> depths(n, uintlen_t(-1));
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
      for (std::size_t i = 0; i < chain.size(); ++i)
        depths[size_t(chain[i])] = base + uintlen_t(chain.size() - i);
  }
  return depths;
}

// my own fold : the anchor re-assignment ( the idom target , the
// self-idom -> invalid , the non-visited class , the const->uninit
// rule ) , the copy 1-arg contract , + the copy-target extension (
// the single-arg chains walked to the first non-copy def , the op
// never adopted , the degenerate copy loop -> the dependent const ) .
inline agent_b_def_t
agent_b_fold_(const std::vector<std::vector<uintlen_t>> &rows,
              const std::vector<agent_b_def_t> &cur,
              const std::vector<uintlen_t> &idoms, uintlen_t d,
              const agent_b_def_t old_def) noexcept {
  agent_b_def_t next = old_def;
  if (old_def.is_impure())
    return next;
  if (old_def.is_uninitialized())
    return next;
  const uintlen_t new_target = idoms[size_t(d)];
  if (new_target == d) {
    next = agent_b_def_t::make_def(agent_b_def_t::invalid_target, old_def.op());
  } else {
    const bool non_visited = uintlen_t(-1) == new_target;
    const bool was_consteval = old_def.is_constlike();
    if (non_visited) {
      if (was_consteval)
        return next;
      return agent_b_def_t::make_dependent_const();
    }
    if (was_consteval)
      return agent_b_def_t::make_uninitialized();
    if (old_def.target() != new_target)
      next.set_target(new_target);
  }
  if (next.is_alias() && rows[size_t(d)].size() != 1)
    return agent_b_def_t::make_uninitialized();
  if (!next.has_target() || next.target() == d)
    return next;
  uintlen_t t = next.target();
  const uintlen_t node_count = uintlen_t(rows.size());
  for (uintlen_t hop = 0; hop <= node_count; ++hop) {
    if (t >= node_count)
      return agent_b_def_t::make_uninitialized();
    const agent_b_def_t w = cur[size_t(t)];
    if (!w.is_alias()) {
      if (next.target() != t)
        next.set_target(t);
      return next;
    }
    const auto &row = rows[size_t(t)];
    if (row.size() != 1)
      return agent_b_def_t::make_uninitialized();
    t = uintlen_t(row.front());
  }
  return agent_b_def_t::make_dependent_const();
}

// my own classify : the fold , then the subgraph walk join ( the join
// over the whole subgraph strictly dominated by the target +
// transitively reachable , the target itself EXCLUDED , the folded
// unreducible barriers + the depth floor cut , the self + target args
// skipped ) .
inline agent_b_def_t
agent_b_classify_(const std::vector<std::vector<uintlen_t>> &rows,
                  const std::vector<agent_b_def_t> &cur,
                  const std::vector<uintlen_t> &idoms,
                  const std::vector<uintlen_t> &depths, uintlen_t d) noexcept {
  const agent_b_def_t next = agent_b_fold_(rows, cur, idoms, d, cur[size_t(d)]);
  if (next.is_unreducible() || next.is_alias())
    return next;
  agent_b_op_t joined = next.op();
  const uintlen_t n = uintlen_t(rows.size());
  std::vector<uint8_t> seen(size_t(n), 0);
  std::vector<uintlen_t> wl{};
  const uintlen_t tgt = next.target();
  const uintlen_t diving_min =
      next.has_target() ? depths[size_t(tgt)] : uintlen_t(-1);
  const auto folded = [&](uintlen_t x) noexcept {
    return agent_b_fold_(rows, cur, idoms, x, cur[size_t(x)]);
  };
  for (const auto &a : rows[size_t(d)]) {
    const uintlen_t arg = uintlen_t(a);
    if (arg >= n || arg == d || arg == tgt)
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
    const agent_b_def_t fv = folded(v);
    if (!fv.is_unreducible())
      joined = agent_b_def_t::join_op(joined, fv.op());
    for (const auto &u : rows[size_t(v)]) {
      const uintlen_t uu = uintlen_t(u);
      if (uu >= n || seen[size_t(uu)] || uu == d)
        continue;
      if (folded(uu).is_unreducible())
        continue;
      if (diving_min != uintlen_t(-1) && depths[size_t(uu)] <= diving_min)
        continue;
      wl.push_back(uu);
    }
  }
  return agent_b_def_t::make_def(next.target(), joined);
}

// the naive jacobi sweep to the fixpoint ( the gauss-seidel seat , the
// bounded pass valve ) -- THE oracle entry point for the words .
inline std::vector<agent_b_def_t>
agent_b_brute_words_(const std::vector<std::vector<uintlen_t>> &rows,
                     const std::vector<agent_b_def_t> &seeds,
                     const std::vector<uintlen_t> &idoms) noexcept {
  const uintlen_t n = uintlen_t(rows.size());
  const std::vector<uintlen_t> depths = agent_b_idom_depths_(idoms);
  std::vector<agent_b_def_t> cur{seeds};
  for (uintlen_t pass = 0, fuel = 2 * n + 8; pass <= fuel; ++pass) {
    bool changed = false;
    for (uintlen_t d = 0; d < n; ++d) {
      const agent_b_def_t w = agent_b_classify_(rows, cur, idoms, depths, d);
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

// ---------------------------------------------------- the draw maker --
struct agent_b_draw_t_ {
  std::vector<std::vector<uintlen_t>> rows{};
  std::vector<agent_b_def_t> seeds{};
  bool acyclic{};
};

// the deterministic LCG draw ( the fuzz feed ) : sizes 2..max_nodes ,
// the acyclic / cyclic mix , 0..4 args per row , the seed vocabulary
// spread over the whole ladder .
inline agent_b_draw_t_ agent_b_draw_(agent_b_lcg_t_ &lcg,
                                     uintlen_t max_nodes) noexcept {
  agent_b_draw_t_ out{};
  const uintlen_t n = 2 + uintlen_t(lcg.below(max_nodes - 1));
  out.acyclic = lcg.below(5) < 3;
  out.rows.assign(size_t(n), {});
  for (uintlen_t d = 0; d < n; ++d) {
    const uintlen_t argc =
        (out.acyclic && !d) ? uintlen_t{} : uintlen_t(lcg.below(5));
    for (uintlen_t a = 0; a < argc; ++a)
      out.rows[size_t(d)].push_back(out.acyclic ? uintlen_t(lcg.below(d))
                                                : uintlen_t(lcg.below(n)));
  }
  out.seeds.assign(size_t(n), agent_b_def_t{});
  for (uintlen_t d = 0; d < n; ++d) {
    if (out.rows[size_t(d)].empty()) {
      switch (lcg.below(4)) {
      case 0:
        out.seeds[size_t(d)] = agent_b_def_t::make_const(1 + lcg.below(8));
        break;
      case 1:
        out.seeds[size_t(d)] = agent_b_def_t::make_impure();
        break;
      case 2:
        out.seeds[size_t(d)] = agent_b_def_t::make_uninitialized();
        break;
      default:
        out.seeds[size_t(d)] = agent_b_def_t::make_value_alias(d);
        break;
      }
      continue;
    }
    switch (lcg.below(8)) {
    case 0:
      out.seeds[size_t(d)] =
          out.rows[size_t(d)].size() == 1
              ? agent_b_def_t::make_value_alias(out.rows[size_t(d)][0])
              : agent_b_def_t::make_args_only_added();
      break;
    case 1:
      out.seeds[size_t(d)] = agent_b_def_t::make_select_merge(
          out.acyclic ? uintlen_t(lcg.below(d + 1)) : uintlen_t(lcg.below(n)));
      break;
    case 2:
      out.seeds[size_t(d)] = agent_b_def_t::make_args_only_added();
      break;
    case 3:
      out.seeds[size_t(d)] = agent_b_def_t::make_args_mult_by_consts();
      break;
    case 4:
      out.seeds[size_t(d)] = agent_b_def_t::make_linear_transformation();
      break;
    case 5:
      out.seeds[size_t(d)] = agent_b_def_t::make_polynomial();
      break;
    case 6:
      out.seeds[size_t(d)] = agent_b_def_t::make_general_pure_function();
      break;
    default:
      out.seeds[size_t(d)] =
          out.rows[size_t(d)].size() == 1
              ? agent_b_def_t::make_value_alias(out.rows[size_t(d)][0])
              : agent_b_def_t::make_select_merge();
      break;
    }
  }
  return out;
}

} // namespace mjz::graph_ns::test_ns
#endif // MJZ_TUI_SSA_COMP_agent_b_bits_FILE_
