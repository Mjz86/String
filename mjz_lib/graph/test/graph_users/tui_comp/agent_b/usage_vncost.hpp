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
#ifndef MJZ_SRC_TUI_COMP_agent_b_vncost_FILE_
#define MJZ_SRC_TUI_COMP_agent_b_vncost_FILE_
#include "../../../../../byte_str/formatting/format.hpp"
#include "../../../../../byte_str/formatting/range_formatters.hpp"
#include "../../../../csr.hpp"
#include "../../../../dom_dominators.hpp"
#include "../../../../dom_forest.hpp"
#include "../../../../opt/cse.hpp"
#include "../../../../opt/vn.hpp"
#include "agent_b_common.hpp"

namespace mjz::graph_ns::test_ns {
namespace vncost_ns {
using namespace mjz::bstr_ns::format_ns;
using namespace mjz::bstr_ns::format_ns::fmt_litteral_ns;
using namespace mjz::graph_ns::opt_ns;

inline constexpr uintlen_t vc_frames_v = 10;
inline constexpr uintlen_t vc_nb_v = 7;
inline constexpr uintlen_t vc_nv_v = 20;
inline constexpr uintlen_t vc_ns_v = 20;
inline constexpr uintlen_t vc_cost_const_v = 1;
inline constexpr uintlen_t vc_cost_phi_v = 2;
inline constexpr uintlen_t vc_cost_bin_v = 3;

inline void tui_vncost_frame(uintlen_t frame, std::string &out);

inline mjz::bstr_ns::dynamic_string_view_t<mjz::version_t{}>
    vc_dview(const std::string &s) noexcept {
  return {s.data(), s.length()};
}
template <class S> inline std::string vc_to_std(const S &s) {
  return std::string(s.data(), s.length());
}
inline std::vector<uintlen_t> vc_row(const traversal_result_t<> &f,
                                     uintlen_t i) {
  std::vector<uintlen_t> r{};
  for (uintlen_t v : f.range()[i])
    r.push_back(v);
  return r;
}

struct vc_prog_t {
  std::vector<std::vector<uintlen_t>> succs{}, sites{}, args{}, preds{};
  std::vector<vn_site_t<>> info{};
  std::vector<uintlen_t> cmask{}, cval{}, cost{};
  std::vector<uintlen_t> block_of{};
  uintlen_t nv{}, ns{}, nb{};
};

inline vc_prog_t vc_prog() {
  vc_prog_t p{};
  p.nb = vc_nb_v;
  p.nv = vc_nv_v;
  p.ns = vc_ns_v;
  p.succs.assign(vc_nb_v, {});
  p.sites.assign(vc_nb_v, {});
  p.info.assign(vc_ns_v, vn_site_t<>{});
  p.args.assign(vc_ns_v, {});
  p.preds.assign(vc_ns_v, {});
  p.cmask.assign(vc_nv_v, 0);
  p.cval.assign(vc_nv_v, 0);
  p.cost.assign(vc_ns_v, 0);
  p.block_of.assign(vc_ns_v, 0);
  p.succs[0] = {1};
  p.succs[1] = {2, 5};
  p.succs[2] = {3};
  p.succs[3] = {4};
  p.succs[4] = {1};
  p.succs[5] = {6};
  p.succs[6] = {};
  auto put = [&](uintlen_t s, uintlen_t blk, uintlen_t tag, uintlen_t dst,
                 uintlen_t op, int64_t c, uintlen_t flags,
                 std::vector<uintlen_t> a, std::vector<uintlen_t> pr) {
    p.info[s] = vn_site_t<>{tag, dst, op, c, uint8_t(flags)};
    p.args[s] = std::move(a);
    p.preds[s] = std::move(pr);
    p.cost[s] = (tag == vn_const_v)
                    ? vc_cost_const_v
                    : ((tag == vn_phi_v) ? vc_cost_phi_v : vc_cost_bin_v);
    p.block_of[s] = blk;
    p.sites[blk].push_back(s);
  };
  put(0, 0, vn_const_v, 0, 0, 10, 0, {}, {});
  put(1, 0, vn_const_v, 1, 0, 3, 0, {}, {});
  put(2, 0, vn_const_v, 2, 0, 10, 0, {}, {});
  put(3, 0, vn_bin_v, 3, 1, 0, vn_comm_v, {0, 1}, {});
  put(4, 0, vn_bin_v, 4, 1, 0, vn_comm_v, {2, 1}, {});
  put(5, 0, vn_bin_v, 5, 2, 0, vn_comm_v, {0, 0}, {});
  put(6, 0, vn_bin_v, 6, 1, 0, vn_comm_v, {1, 0}, {});
  put(7, 1, vn_phi_v, 7, 0, 0, 0, {5, 14}, {0, 4});
  put(8, 1, vn_phi_v, 8, 0, 0, 0, {5, 14}, {0, 4});
  put(9, 1, vn_bin_v, 9, 1, 0, vn_comm_v, {7, 1}, {});
  put(10, 2, vn_bin_v, 10, 1, 0, vn_comm_v, {3, 1}, {});
  put(11, 2, vn_bin_v, 11, 1, 0, vn_comm_v, {1, 3}, {});
  put(12, 3, vn_bin_v, 12, 2, 0, vn_comm_v, {5, 5}, {});
  put(13, 3, vn_bin_v, 13, 1, 0, vn_comm_v, {7, 1}, {});
  put(14, 4, vn_bin_v, 14, 1, 0, vn_comm_v, {10, 1}, {});
  put(15, 5, vn_bin_v, 15, 1, 0, vn_comm_v, {3, 1}, {});
  put(16, 5, vn_bin_v, 16, 2, 0, vn_comm_v, {0, 0}, {});
  put(17, 5, vn_const_v, 17, 0, 3, 0, {}, {});
  put(18, 6, vn_bin_v, 18, 1, 0, vn_comm_v, {7, 16}, {});
  put(19, 6, vn_bin_v, 19, 1, 0, vn_comm_v, {16, 7}, {});
  p.cmask[0] = 1;
  p.cval[0] = 10;
  p.cmask[1] = 1;
  p.cval[1] = 3;
  p.cmask[2] = 1;
  p.cval[2] = 10;
  p.cmask[17] = 1;
  p.cval[17] = 3;
  return p;
}

struct vc_fold_t {
  std::vector<uintlen_t> mask{}, val{};
  std::vector<uintlen_t> round_of{}, value_of{};
  uintlen_t rounds{}, folds{};
};

inline vc_fold_t vc_do_fold(const vc_prog_t &p,
                            const std::vector<std::vector<uintlen_t>> &args,
                            const std::vector<uintlen_t> &ops,
                            uintlen_t max_rounds,
                            const std::vector<char> *keep) {
  vc_fold_t f{};
  f.mask = p.cmask;
  f.val = p.cval;
  f.round_of.assign(p.ns, 0);
  f.value_of.assign(p.ns, 0);
  std::vector<uintlen_t> snap_mask{}, snap_val{};
  f.rounds = calculate_fixpoint_rounds(
      [&](uintlen_t r) noexcept {
        snap_mask = f.mask;
        snap_val = f.val;
        bool changed = false;
        for (uintlen_t s = 0; s < p.ns; ++s) {
          if (f.round_of[s] || p.info[s].tag != vn_bin_v)
            continue;
          if (keep && s < keep->size() && !(*keep)[s])
            continue;
          bool foldable = false;
          for (uintlen_t op : ops)
            foldable = foldable || (p.info[s].op == op);
          if (!foldable || args[s].size() != 2)
            continue;
          const uintlen_t a0 = args[s][0], a1 = args[s][1];
          if (a0 >= p.nv || a1 >= p.nv)
            continue;
          if (!snap_mask[a0] || !snap_mask[a1])
            continue;
          const uintlen_t dst = p.info[s].dst;
          if (dst == uintlen_t(-1) || dst >= p.nv)
            continue;
          uint64_t z = uint64_t(snap_val[a0]) + uint64_t(snap_val[a1]);
          if (p.info[s].op == 2)
            z = uint64_t(snap_val[a0]) * uint64_t(snap_val[a1]);
          f.round_of[s] = r + 1;
          f.value_of[s] = uintlen_t(z);
          f.mask[dst] = 1;
          f.val[dst] = uintlen_t(z);
          ++f.folds;
          changed = true;
        }
        return changed;
      },
      max_rounds);
  return f;
}

struct vc_analysis_t {
  vc_prog_t p{};
  traversal_result_t<> g{}, preds{}, domf{};
  std::vector<uintlen_t> idoms{};
  vn_result_t<> vn{};
  std::vector<cse_hit_t> cse1{}, cse2{};
  std::vector<std::vector<uintlen_t>> rargs{};
  std::vector<cse_query_t> q1{}, q2{};
  vc_fold_t fold{};
  uintlen_t before{}, after{}, loop_before{}, loop_after{}, final_cost{};
};

inline std::vector<cse_query_t> vc_queries(const vc_prog_t &p) {
  std::vector<cse_query_t> q(p.ns);
  for (uintlen_t s = 0; s < p.ns; ++s) {
    if (p.info[s].tag == vn_const_v) {
      q[s] = cse_query_t{0, uintlen_t(p.info[s].c), p.info[s].dst, true};
    } else if (p.info[s].tag == vn_bin_v) {
      q[s] = cse_query_t{p.info[s].op, 0, p.info[s].dst, true};
    } else {
      q[s] = cse_query_t{0, 0, p.info[s].dst, false};
    }
  }
  return q;
}

inline uintlen_t vc_resolve(const std::vector<uintlen_t> &ren, uintlen_t v) {
  uintlen_t hops = 0;
  while (v != uintlen_t(-1) && v < ren.size() && ren[v] != uintlen_t(-1) &&
         hops++ < 64)
    v = ren[v];
  return v;
}

inline vc_analysis_t vc_analyze() {
  vc_analysis_t a{};
  a.p = vc_prog();
  a.g = make_basic_forest(a.p.succs);
  a.preds = a.g.make_inv();
  a.idoms = calculate_dominators_from_entry(uintlen_t(0), a.g, a.preds);
  a.domf = make_dominator_forest_given_dominators(a.idoms);
  a.vn = value_number(a.p.nv, a.domf, a.p.sites, a.p.info, a.p.args, a.p.preds,
                      a.p.cmask, a.p.cval);
  a.q1 = vc_queries(a.p);
  a.cse1 =
      calculate_dominator_scoped_memo_hits(a.domf, a.p.sites, a.p.args, a.q1);
  a.q2.assign(a.p.ns, cse_query_t{});
  a.rargs.assign(a.p.ns, {});
  for (uintlen_t s = 0; s < a.p.ns; ++s) {
    a.rargs[s] = a.p.args[s];
    if (!a.vn.keep[s]) {
      a.q2[s] = cse_query_t{0, 0, a.p.info[s].dst, false};
      continue;
    }
    for (uintlen_t k = 0; k < a.rargs[s].size(); ++k)
      a.rargs[s][k] = vc_resolve(a.vn.ren, a.rargs[s][k]);
    a.q2[s] = a.q1[s];
  }
  a.cse2 =
      calculate_dominator_scoped_memo_hits(a.domf, a.p.sites, a.rargs, a.q2);
  a.fold =
      vc_do_fold(a.p, a.rargs, std::vector<uintlen_t>{1, 2}, 16, &a.vn.keep);
  for (uintlen_t s = 0; s < a.p.ns; ++s) {
    a.before += a.p.cost[s];
    const uintlen_t blk = a.p.block_of[s];
    if (blk >= 1 && blk <= 4)
      a.loop_before += a.p.cost[s];
    if (!a.vn.keep[s])
      continue;
    a.after += a.p.cost[s];
    a.final_cost += (a.fold.round_of[s] && a.p.info[s].tag == vn_bin_v)
                        ? vc_cost_const_v
                        : a.p.cost[s];
    if (blk >= 1 && blk <= 4)
      a.loop_after += a.p.cost[s];
  }
  return a;
}

struct vc_counts_t {
  uintlen_t checks{}, fails{};
  void add(bool ok) {
    ++checks;
    if (!ok)
      ++fails;
  }
};

inline bool vc_dominates(const std::vector<uintlen_t> &idom, uintlen_t x,
                         uintlen_t b) {
  uintlen_t c = b;
  while (true) {
    if (c == x)
      return true;
    const uintlen_t up = idom[c];
    if (up == c || up == uintlen_t(-1))
      return false;
    c = up;
  }
}

inline std::vector<uintlen_t> vc_brute_idoms(const traversal_result_t<> &g) {
  const uintlen_t n = g.node_count();
  std::vector<uintlen_t> idom(n, uintlen_t(-1));
  std::vector<char> reach(n, 0);
  std::vector<uintlen_t> q{0};
  reach[0] = 1;
  for (uintlen_t qi = 0; qi < q.size(); ++qi)
    for (uintlen_t v : g.get_row_of(q[qi]))
      if (!reach[v]) {
        reach[v] = 1;
        q.push_back(v);
      }
  if (n == 0)
    return idom;
  std::vector<std::vector<char>> dom(n, std::vector<char>(n, 0));
  for (uintlen_t v = 0; v < n; ++v)
    if (reach[v])
      for (uintlen_t u = 0; u < n; ++u)
        dom[v][u] = reach[u];
  dom[0].assign(n, 0);
  dom[0][0] = 1;
  const traversal_result_t<> preds = g.make_inv();
  bool changed = true;
  while (changed) {
    changed = false;
    for (uintlen_t v = 1; v < n; ++v) {
      if (!reach[v])
        continue;
      std::vector<char> next(dom[v]);
      bool first = true;
      for (uintlen_t pr : preds.get_row_of(v)) {
        if (!reach[pr])
          continue;
        if (first) {
          next = dom[pr];
          first = false;
        } else
          for (uintlen_t u = 0; u < n; ++u)
            next[u] = char(next[u] && dom[pr][u]);
      }
      next[v] = 1;
      if (next != dom[v]) {
        dom[v] = next;
        changed = true;
      }
    }
  }
  idom[0] = 0;
  for (uintlen_t v = 1; v < n; ++v) {
    if (!reach[v])
      continue;
    uintlen_t best = uintlen_t(-1), best_size = 0;
    for (uintlen_t d = 0; d < n; ++d) {
      if (d == v || !dom[v][d])
        continue;
      uintlen_t size = 0;
      for (uintlen_t u = 0; u < n; ++u)
        size += uintlen_t(dom[d][u]);
      if (size >= best_size) {
        best_size = size;
        best = d;
      }
    }
    idom[v] = best;
  }
  return idom;
}

inline void vc_brute_cse_rec(uintlen_t b, const traversal_result_t<> &domf,
                             const std::vector<std::vector<uintlen_t>> &sites,
                             const std::vector<cse_query_t> &q,
                             const std::vector<std::vector<uintlen_t>> &kargs,
                             std::vector<std::vector<uintlen_t>> &table,
                             std::vector<cse_hit_t> &out) {
  uintlen_t pushed = 0;
  if (b < sites.size()) {
    for (uintlen_t s : sites[b]) {
      if (s >= q.size() || !q[s].eligible)
        continue;
      uintlen_t found = uintlen_t(-1);
      for (uintlen_t t = 0; t < table.size(); ++t) {
        const std::vector<uintlen_t> &te = table[t];
        if (te[0] != q[s].key_a || te[1] != q[s].key_b)
          continue;
        if (te.size() - 4 != kargs[s].size())
          continue;
        bool eq = true;
        for (uintlen_t k = 0; k < kargs[s].size() && eq; ++k)
          eq = eq && (te[4 + k] == kargs[s][k]);
        if (eq) {
          found = t;
          break;
        }
      }
      if (found != uintlen_t(-1)) {
        out[s] = cse_hit_t{true, table[found][2], table[found][3]};
      } else {
        std::vector<uintlen_t> ent{q[s].key_a, q[s].key_b, q[s].val, s};
        for (uintlen_t k : kargs[s])
          ent.push_back(k);
        table.push_back(ent);
        ++pushed;
      }
    }
  }
  for (uintlen_t c : domf.range()[b])
    if (c < domf.node_count())
      vc_brute_cse_rec(c, domf, sites, q, kargs, table, out);
  for (uintlen_t i = 0; i < pushed; ++i)
    table.pop_back();
}

inline std::vector<cse_hit_t>
vc_brute_cse(const traversal_result_t<> &domf,
             const std::vector<std::vector<uintlen_t>> &sites,
             const std::vector<cse_query_t> &q,
             const std::vector<std::vector<uintlen_t>> &kargs) {
  std::vector<cse_hit_t> out(q.size(), cse_hit_t{});
  std::vector<std::vector<uintlen_t>> table{};
  if (domf.node_count())
    vc_brute_cse_rec(0, domf, sites, q, kargs, table, out);
  return out;
}

inline void vc_fuzz(vc_counts_t &c) {
  uint64_t lcg = agent_b_seed_v;
  for (uintlen_t round = 0; round < 150; ++round) {
    const uintlen_t nb = 3 + uintlen_t(agent_b_lcg(lcg) % 6);
    const uintlen_t nv = 4 + uintlen_t(agent_b_lcg(lcg) % 12);
    std::vector<std::vector<uintlen_t>> rows(nb);
    for (uintlen_t b = 1; b < nb; ++b) {
      const uintlen_t spine = uintlen_t(agent_b_lcg(lcg) % b);
      if (std::find(rows[spine].begin(), rows[spine].end(), b) ==
          rows[spine].end())
        rows[spine].push_back(b);
    }
    const uintlen_t extra = uintlen_t(agent_b_lcg(lcg) % 4);
    for (uintlen_t e = 0; e < extra; ++e) {
      const uintlen_t from = uintlen_t(agent_b_lcg(lcg) % nb);
      const uintlen_t to = uintlen_t(agent_b_lcg(lcg) % nb);
      if (std::find(rows[from].begin(), rows[from].end(), to) ==
          rows[from].end())
        rows[from].push_back(to);
    }
    vc_prog_t p{};
    p.nb = nb;
    p.nv = nv;
    p.succs = rows;
    p.sites.assign(nb, {});
    p.cmask.assign(nv, 0);
    p.cval.assign(nv, 0);
    uintlen_t used = 0;
    auto take_dst = [&]() -> uintlen_t {
      if (used >= nv)
        return uintlen_t(-1);
      ++used;
      return used - 1;
    };
    for (uintlen_t b = 0; b < nb; ++b) {
      const uintlen_t m = uintlen_t(agent_b_lcg(lcg) % 4);
      for (uintlen_t i = 0; i < m; ++i) {
        const uintlen_t kind = uintlen_t(agent_b_lcg(lcg) % 6);
        const uintlen_t dst = take_dst();
        const uintlen_t s = uintlen_t(p.info.size());
        p.block_of.push_back(b);
        p.sites[b].push_back(s);
        if (dst == uintlen_t(-1)) {
          p.info.push_back(vn_site_t<>{});
          p.args.push_back({});
          p.preds.push_back({});
          p.cost.push_back(0);
          continue;
        }
        if (kind < 2) {
          const int64_t cv = int64_t(agent_b_lcg(lcg) % 9);
          p.info.push_back(vn_site_t<>{vn_const_v, dst, 0, cv, 0});
          p.args.push_back({});
          p.preds.push_back({});
          p.cmask[dst] = 1;
          p.cval[dst] = uintlen_t(cv);
          p.cost.push_back(vc_cost_const_v);
        } else if (kind == 2) {
          std::vector<uintlen_t> pa{};
          for (uintlen_t k = 0; k < 2; ++k)
            pa.push_back(uintlen_t(agent_b_lcg(lcg) % nv));
          const uintlen_t p0 = uintlen_t(agent_b_lcg(lcg) % nb);
          const uintlen_t p1 = uintlen_t(agent_b_lcg(lcg) % nb);
          p.info.push_back(vn_site_t<>{vn_phi_v, dst, 0, 0, 0});
          p.args.push_back(pa);
          p.preds.push_back({p0, p1});
          p.cost.push_back(vc_cost_phi_v);
        } else {
          const uintlen_t op = 1 + uintlen_t(agent_b_lcg(lcg) % 2);
          const uintlen_t flags =
              uintlen_t(agent_b_lcg(lcg) % 2) ? vn_comm_v : uintlen_t(0);
          std::vector<uintlen_t> pa{};
          for (uintlen_t k = 0; k < 2; ++k) {
            const uintlen_t r = uintlen_t(agent_b_lcg(lcg) % 10);
            pa.push_back(r == 0 ? uintlen_t(-1)
                                : uintlen_t(agent_b_lcg(lcg) % nv));
          }
          p.info.push_back(vn_site_t<>{vn_bin_v, dst, op, 0, uint8_t(flags)});
          p.args.push_back(pa);
          p.preds.push_back({});
          p.cost.push_back(vc_cost_bin_v);
        }
      }
    }
    p.ns = uintlen_t(p.info.size());
    traversal_result_t<> g = make_basic_forest(p.succs);
    c.add(g.is_graph());
    traversal_result_t<> pr = g.make_inv();
    const std::vector<uintlen_t> idoms =
        calculate_dominators_from_entry(uintlen_t(0), g, pr);
    const std::vector<uintlen_t> bidoms = vc_brute_idoms(g);
    for (uintlen_t b = 0; b < nb; ++b)
      c.add(idoms[b] == bidoms[b]);
    traversal_result_t<> domf = make_dominator_forest_given_dominators(idoms);
    const vn_result_t<> r1 = value_number(p.nv, domf, p.sites, p.info, p.args,
                                          p.preds, p.cmask, p.cval);
    const vn_result_t<> r2 = value_number(p.nv, domf, p.sites, p.info, p.args,
                                          p.preds, p.cmask, p.cval);
    c.add(r1.hits == r2.hits && r1.ren == r2.ren && r1.keep == r2.keep);
    uintlen_t dropped = 0;
    for (uintlen_t s = 0; s < p.ns; ++s)
      dropped += uintlen_t(r1.keep[s] == 0);
    c.add(r1.hits == dropped);
    for (uintlen_t v = 0; v < p.nv; ++v)
      c.add(r1.ren[v] == uintlen_t(-1) || (r1.ren[v] != v && r1.ren[v] < p.nv));
    std::vector<uintlen_t> definer(p.nv, uintlen_t(-1));
    for (uintlen_t s = 0; s < p.ns; ++s)
      if (p.info[s].dst != uintlen_t(-1) && p.info[s].dst < p.nv)
        definer[p.info[s].dst] = s;
    for (uintlen_t s = 0; s < p.ns; ++s) {
      if (r1.keep[s])
        continue;
      const uintlen_t dst = p.info[s].dst;
      const uintlen_t w = r1.ren[dst];
      c.add(w != uintlen_t(-1) && w != dst && w < p.nv);
      const uintlen_t ds = definer[w];
      c.add(ds != uintlen_t(-1) && r1.keep[ds] == 1);
      if (ds == uintlen_t(-1))
        continue;
      c.add(p.info[ds].tag == p.info[s].tag);
      c.add(vc_dominates(bidoms, p.block_of[ds], p.block_of[s]));
      if (p.info[s].tag == vn_const_v)
        c.add(p.info[ds].c == p.info[s].c);
      if (p.info[s].tag == vn_bin_v) {
        c.add(p.info[ds].op == p.info[s].op);
        c.add(p.args[ds].size() == p.args[s].size());
      }
      if (p.info[s].tag == vn_phi_v) {
        c.add(p.block_of[ds] == p.block_of[s]);
        c.add(p.preds[ds] == p.preds[s]);
        c.add(p.args[ds].size() == p.args[s].size());
      }
    }
    const std::vector<cse_query_t> q = vc_queries(p);
    const std::vector<cse_hit_t> lib_hits =
        calculate_dominator_scoped_memo_hits(domf, p.sites, p.args, q);
    const std::vector<cse_hit_t> brute_hits =
        vc_brute_cse(domf, p.sites, q, p.args);
    c.add(lib_hits == brute_hits);
    for (uintlen_t s = 0; s < p.ns; ++s) {
      if (!lib_hits[s].found)
        continue;
      c.add(q[lib_hits[s].site].eligible);
      c.add(lib_hits[s].val == q[lib_hits[s].site].val);
      c.add(vc_dominates(bidoms, p.block_of[lib_hits[s].site], p.block_of[s]));
    }
    const vc_fold_t f =
        vc_do_fold(p, p.args, std::vector<uintlen_t>{1}, 64, nullptr);
    for (uintlen_t s = 0; s < p.ns; ++s) {
      if (!f.round_of[s])
        continue;
      c.add(f.round_of[s] <= f.rounds);
      c.add(p.info[s].tag == vn_bin_v && p.info[s].op == 1);
      c.add(f.mask[p.info[s].dst] == 1 &&
            f.val[p.info[s].dst] == f.value_of[s]);
    }
    for (uintlen_t s = 0; s < p.ns; ++s) {
      if (p.info[s].tag != vn_bin_v || p.info[s].dst == uintlen_t(-1) ||
          p.info[s].dst >= p.nv || p.args[s].size() != 2 || p.info[s].op != 1)
        continue;
      const uintlen_t a0 = p.args[s][0], a1 = p.args[s][1];
      if (a0 >= p.nv || a1 >= p.nv)
        continue;
      if (f.mask[a0] && f.mask[a1])
        c.add(f.rounds == 64 || f.round_of[s] != 0);
    }
  }
}

inline int run_vncost() {
  agent_b_factlog_t log{"vncost"};
  const vc_analysis_t a = vc_analyze();
  log.fact("the program: 7 blocks, 7 CFG edges, 20 sites, 20 vars",
           a.p.ns == vc_ns_v && a.p.nv == vc_nv_v &&
               a.g.node_count() == vc_nb_v && a.g.edge_count() == 7 &&
               a.g.is_graph());
  {
    uintlen_t consts = 0, phis = 0, bins = 0;
    for (uintlen_t s = 0; s < a.p.ns; ++s) {
      consts += uintlen_t(a.p.info[s].tag == vn_const_v);
      phis += uintlen_t(a.p.info[s].tag == vn_phi_v);
      bins += uintlen_t(a.p.info[s].tag == vn_bin_v);
    }
    log.fact("site census: 4 consts (s0,s1,s2,s17), 2 phis (s7,s8), 14 bins",
             consts == 4 && phis == 2 && bins == 14);
  }
  log.fact("idoms are [0,0,1,2,3,1,5] (hand derived)",
           a.idoms == std::vector<uintlen_t>{0, 0, 1, 2, 3, 1, 5});
  log.fact(
      "dom rows: kids[0]={1} kids[1]={2,5} kids[2]={3} kids[3]={4} kids[5]={6}",
      vc_row(a.domf, 0) == std::vector<uintlen_t>{1} &&
          vc_row(a.domf, 1) == std::vector<uintlen_t>{2, 5} &&
          vc_row(a.domf, 2) == std::vector<uintlen_t>{3} &&
          vc_row(a.domf, 3) == std::vector<uintlen_t>{4} &&
          vc_row(a.domf, 4).empty() &&
          vc_row(a.domf, 5) == std::vector<uintlen_t>{6} &&
          vc_row(a.domf, 6).empty());
  log.fact("value_number reports 9 hits over 20 sites",
           a.vn.hits == 9 && a.vn.keep.size() == 20);
  {
    std::vector<uintlen_t> hit_sites{}, keep_sites{};
    for (uintlen_t s = 0; s < a.p.ns; ++s)
      (a.vn.keep[s] ? keep_sites : hit_sites).push_back(s);
    log.fact("the dropped sites are exactly s2 s4 s6 s8 s11 s13 s16 s17 s19",
             hit_sites ==
                 std::vector<uintlen_t>{2, 4, 6, 8, 11, 13, 16, 17, 19});
    log.fact("the kept sites are s0 s1 s3 s5 s7 s9 s10 s12 s14 s15 s18",
             keep_sites ==
                 std::vector<uintlen_t>{0, 1, 3, 5, 7, 9, 10, 12, 14, 15, 18});
  }
  {
    std::vector<uintlen_t> ren(a.p.nv, uintlen_t(-1));
    ren[2] = 0;
    ren[4] = 3;
    ren[6] = 3;
    ren[8] = 7;
    ren[11] = 10;
    ren[13] = 9;
    ren[16] = 5;
    ren[17] = 1;
    ren[19] = 18;
    log.fact("ren: v2->v0 v4->v3 v6->v3 v8->v7 v11->v10 v13->v9 v16->v5 "
             "v17->v1 v19->v18",
             a.vn.ren == ren);
  }
  log.fact("const hits preserve payloads: K10->K10 (s2 onto s0), K3->K3 (s17 "
           "onto s1)",
           a.vn.ren[2] == 0 && a.p.cval[0] == 10 && a.vn.ren[17] == 1 &&
               a.p.cval[1] == 3);
  log.fact(
      "s4 (v2+v1) hits s3 through the ren resolve: raw v2 was renamed to v0",
      a.vn.ren[4] == 3 && !a.vn.keep[4] &&
          a.p.args[4] == std::vector<uintlen_t>{2, 1});
  log.fact(
      "commuted twins hit: s6 (v1+v0), s11 (v1+v3), s19 (v16+v7) all rename",
      a.vn.ren[6] == 3 && a.vn.ren[11] == 10 && a.vn.ren[19] == 18);
  log.fact("s13 (v7+v1 in the body) reuses the header's s9: the loop-invariant "
           "story",
           a.vn.ren[13] == 9 && a.p.block_of[13] == 3 && a.p.block_of[9] == 1);
  log.fact(
      "the phi twin s8 renames onto s7 (same block b1, same pred row (0,4))",
      a.vn.ren[8] == 7 && a.p.preds[7] == std::vector<uintlen_t>{0, 4} &&
          a.p.preds[8] == std::vector<uintlen_t>{0, 4} &&
          a.p.block_of[7] == 1 && a.p.block_of[8] == 1);
  log.fact(
      "s15 (v3+v1 in sibling branch b5) is a MISS: b2 does not dominate b5",
      a.vn.keep[15] == 1 && a.vn.ren[15] == uintlen_t(-1) &&
          a.p.args[15] == a.p.args[10]);
  log.fact("before-cost is 50 units (const=1, phi=2, bin=3)", a.before == 50);
  log.fact("vn drops 22 units: after-cost 28 (44% of the program)",
           a.after == 28 && a.before - a.after == 22);
  log.fact("the loop blocks b1..b4 fall from 22 units to 14 per iteration",
           a.loop_before == 22 && a.loop_after == 14);
  {
    uintlen_t cse_hits = 0;
    std::vector<uintlen_t> hit_list{};
    for (uintlen_t s = 0; s < a.p.ns; ++s)
      if (a.cse1[s].found) {
        ++cse_hits;
        hit_list.push_back(s);
      }
    log.fact("the raw cse memo pass finds only 4 hits: s2 s13 s16 s17",
             cse_hits == 4 &&
                 hit_list == std::vector<uintlen_t>{2, 13, 16, 17});
  }
  log.fact("cse hit rows: s2->(v0,s0) s13->(v9,s9) s16->(v5,s5) s17->(v1,s1)",
           a.cse1[2] == cse_hit_t{true, 0, 0} &&
               a.cse1[13] == cse_hit_t{true, 9, 9} &&
               a.cse1[16] == cse_hit_t{true, 5, 5} &&
               a.cse1[17] == cse_hit_t{true, 1, 1});
  {
    const bool near_miss = !a.cse1[4].found && !a.cse1[6].found &&
                           !a.cse1[11].found && !a.cse1[19].found;
    log.fact("4 vn-hits are memo misses: s4 (renamed operand), s6/s11/s19 "
             "(commuted)",
             near_miss);
  }
  log.fact("the memo is phi-blind by policy: s7 and s8 read as quiet misses",
           !a.cse1[7].found && !a.cse1[8].found);
  log.fact("the rewrite folds s18's operands (v7,v16) into (v7,v5) through ren",
           a.rargs[18] == std::vector<uintlen_t>{7, 5} &&
               a.p.args[18] == std::vector<uintlen_t>{7, 16});
  {
    uintlen_t second = 0;
    for (uintlen_t s = 0; s < a.p.ns; ++s)
      second += uintlen_t(a.cse2[s].found);
    log.fact("the rewritten program is a cse fixpoint: pass 2 finds 0 hits",
             second == 0);
  }
  log.fact(
      "the fold driver answers 3 changed rounds, 6 folds (quiet 4th excluded)",
      a.fold.rounds == 3 && a.fold.folds == 6);
  {
    std::vector<uintlen_t> r1{}, r2{}, r3{};
    for (uintlen_t s = 0; s < a.p.ns; ++s) {
      if (a.fold.round_of[s] == 1)
        r1.push_back(s);
      else if (a.fold.round_of[s] == 2)
        r2.push_back(s);
      else if (a.fold.round_of[s] == 3)
        r3.push_back(s);
    }
    log.fact("fold round 1: s3 (=13) and s5 (=100)",
             r1 == std::vector<uintlen_t>{3, 5} && a.fold.value_of[3] == 13 &&
                 a.fold.value_of[5] == 100);
    log.fact("fold round 2: s10 (=16), s12 (=10000), s15 (=16)",
             r2 == std::vector<uintlen_t>{10, 12, 15} &&
                 a.fold.value_of[10] == 16 && a.fold.value_of[12] == 10000 &&
                 a.fold.value_of[15] == 16);
    log.fact("fold round 3: s14 (=19) -- the v10 born in round 2 feeds it",
             r3 == std::vector<uintlen_t>{14} && a.fold.value_of[14] == 19);
  }
  log.fact(
      "never const: v7 (the phi), v9 (v7+v1), v18 (v7+v5) -- v7 gates the tail",
      a.fold.mask[7] == 0 && a.fold.mask[9] == 0 && a.fold.mask[18] == 0 &&
          a.fold.mask[3] == 1 && a.fold.mask[5] == 1 && a.fold.mask[10] == 1 &&
          a.fold.mask[12] == 1 && a.fold.mask[14] == 1 && a.fold.mask[15] == 1);
  log.fact("the cost arc: 50 before, 28 after vn, 16 after the fold (68% gone)",
           a.final_cost == 16 && a.before == 50 && a.after == 28 &&
               a.before - a.final_cost == 34);
  {
    const vn_result_t<> again =
        value_number(a.p.nv, a.domf, a.p.sites, a.p.info, a.p.args, a.p.preds,
                     a.p.cmask, a.p.cval);
    log.fact("value_number is deterministic: a second run is byte-identical",
             again.hits == a.vn.hits && again.ren == a.vn.ren &&
                 again.keep == a.vn.keep);
  }
  std::string frame{};
  bool frames_ok = true;
  for (uintlen_t f = 0; f <= vc_frames_v; ++f) {
    tui_vncost_frame(f, frame);
    frames_ok = frames_ok && agent_b_csi_clean(frame);
  }
  log.fact("all TUI frames render CSI-clean at 24 lines x 80 columns",
           frames_ok);
  vc_counts_t fuzz{};
  vc_fuzz(fuzz);
  agent_b_fuzz_report("vncost", fuzz.checks, fuzz.fails);
  const bool ok = log.finish() && fuzz.fails == 0;
  return ok ? 0 : 1;
}

inline std::string vc_site_str(const vc_prog_t &p, uintlen_t s) {
  const uintlen_t dst = p.info[s].dst;
  if (p.info[s].tag == vn_const_v)
    return vc_to_std(format("s{:<2} v{}=K{}"_fmt, s, dst, p.info[s].c));
  if (p.info[s].tag == vn_phi_v)
    return vc_to_std(format("s{:<2} v{}=phi({},{})<-({},{})"_fmt, s, dst,
                            p.args[s][0], p.args[s][1], p.preds[s][0],
                            p.preds[s][1]));
  const std::string op =
      p.info[s].op == 1 ? std::string{"+"} : std::string{"*"};
  const std::string comm =
      (p.info[s].flags & vn_comm_v) ? std::string{" comm"} : std::string{};
  return vc_to_std(format("s{:<2} v{}=(v{}{}v{}){}"_fmt, s, dst, p.args[s][0],
                          vc_dview(op), p.args[s][1], vc_dview(comm)));
}

inline std::string vc_keep_bits(const vn_result_t<> &vn) {
  std::string bits{};
  for (char c : vn.keep)
    bits.push_back(c ? '1' : '0');
  return bits;
}

inline std::vector<std::string> vc_block_lines(const vc_prog_t &p,
                                               uintlen_t b) {
  std::vector<std::string> out{};
  std::string cur = vc_to_std(format("  b{} |"_fmt, b));
  for (uintlen_t s : p.sites[b]) {
    const std::string t = vc_site_str(p, s) + ";";
    if (cur.size() + t.size() + 1 > 78 && cur.size() > 7) {
      out.push_back(cur);
      cur.assign(7, ' ');
    }
    cur.push_back(' ');
    cur += t;
  }
  if (p.sites[b].empty())
    cur += " (empty)";
  out.push_back(cur);
  return out;
}

inline void tui_vncost_frame(uintlen_t frame, std::string &out) {
  if (frame >= vc_frames_v)
    frame = vc_frames_v - 1;
  const vc_analysis_t a = vc_analyze();
  std::vector<std::string> lines{};
  lines.push_back("+-----------------------------------------------------------"
                  "-------------------+");
  lines.push_back(vc_to_std(format(
      " vncost [ frame {:>2} / {:>2} ]  value numbering -> cse memo -> fold -> cost"_fmt,
      frame + 1, vc_frames_v)));
  lines.push_back("+-----------------------------------------------------------"
                  "-------------------+");
  if (frame == 0) {
    lines.push_back(" the program (20 sites; costs: const=1, phi=2, bin=3):");
    for (uintlen_t b = 0; b < vc_nb_v; ++b) {
      const std::vector<std::string> bl = vc_block_lines(a.p, b);
      for (const std::string &r : bl)
        lines.push_back(r);
    }
    lines.push_back("");
    lines.push_back(" a 2-loop CFG: b1 heads the loop (b4 jumps back), b5");
    lines.push_back(
        " is the early-exit sibling of the b2/b3/b4 chain, b6 halts.");
    lines.push_back(" next: the dominator tree the scoped table rides");
  } else if (frame == 1) {
    lines.push_back(" the scoping contract: a table entry is visible exactly");
    lines.push_back(" at the blocks its defining site dominates.");
    lines.push_back(vc_to_std(
        format("  idom row: {}"_fmt, std::span<const uintlen_t>(a.idoms))));
    for (uintlen_t b = 0; b < vc_nb_v; ++b) {
      const std::vector<uintlen_t> kids = vc_row(a.domf, b);
      lines.push_back(vc_to_std(format("  dom_kids[b{}] = {}"_fmt, b,
                                       std::span<const uintlen_t>(kids))));
    }
    lines.push_back("");
    lines.push_back(" the walk is the dom preorder b0 b1 b2 b3 b4 b5 b6 with");
    lines.push_back(" a watermark per frame: leaving a block truncates the");
    lines.push_back(" table back to its entry mark (vn.hpp rides the shared");
    lines.push_back(" for_each_dom_scoped_block spine from opt/base.hpp).");
    lines.push_back(" next: the value-numbering walk itself");
  } else if (frame == 2) {
    lines.push_back(" the vn walk (preorder, scoped table, first-match):");
    lines.push_back("  s2  K10      -> hits s0's K10 entry      (const hit)");
    lines.push_back("  s4  v2+v1   -> resolve(v2)=v0 -> v0+v1  (ren hit)");
    lines.push_back("  s6  v1+v0   -> comm sort -> v0+v1       (comm hit)");
    lines.push_back("  s8  phi     -> twin of s7, no taint     (phi hit)");
    lines.push_back("  s11 v1+v3   -> comm sort -> v3+v1      (comm hit)");
    lines.push_back("  s13 v7+v1   -> the header's s9 in scope (dom hit)");
    lines.push_back("  s16 v0*v0   -> b0's s5 still in scope  (dom hit)");
    lines.push_back("  s17 K3      -> hits s1's K3 entry      (const hit)");
    lines.push_back("  s19 v16+v7  -> resolve(v16)=v5, sorted (comm hit)");
    lines.push_back("  s15 v3+v1   -> MISS: same key as s10 but b2 is a");
    lines.push_back("                  sibling of b5 -- no dominance, no hit.");
    lines.push_back("");
    lines.push_back(
        vc_to_std(format(" 9 hits of 20 sites; keep bits: {} (1 = kept)"_fmt,
                         vc_dview(vc_keep_bits(a.vn)))));
  } else if (frame == 3) {
    lines.push_back(" the rename map (the client's second pass rides this):");
    {
      std::string row1 = " ";
      std::string row2 = " ";
      uintlen_t col = 0;
      for (uintlen_t v = 0; v < a.p.nv; ++v) {
        if (a.vn.ren[v] == uintlen_t(-1))
          continue;
        const std::string pair =
            vc_to_std(format("v{}->v{}  "_fmt, v, a.vn.ren[v]));
        if (col >= 7) {
          row2 += pair;
        } else {
          row1 += pair;
          ++col;
        }
      }
      lines.push_back(row1);
      lines.push_back(row2);
    }
    lines.push_back("");
    lines.push_back(" every renamed var points at a KEPT definer whose block");
    lines.push_back(" dominates the renamed site's block -- the scoped");
    lines.push_back(" table's own invariant, fuzz-checked per hit below.");
    lines.push_back("");
    lines.push_back(" the phi seat: s7 v7=phi(v5,v14)<-(0,4) and its twin s8");
    lines.push_back(" share the resolved incoming map (v5,v14) and the pred");
    lines.push_back(" row (0,4); the taint rule (neither phi's raw args may");
    lines.push_back(" contain the other's dst) lets the twin rename.");
    lines.push_back("");
    lines.push_back(" next: what the drops are worth");
  } else if (frame == 4) {
    lines.push_back(" the cost ledger (const=1, phi=2, bin=3):");
    for (uintlen_t b = 0; b < vc_nb_v; ++b) {
      uintlen_t before = 0, after = 0;
      for (uintlen_t s : a.p.sites[b]) {
        before += a.p.cost[s];
        after += a.vn.keep[s] ? a.p.cost[s] : 0;
      }
      const uintlen_t kept = uintlen_t(
          std::count_if(a.p.sites[b].begin(), a.p.sites[b].end(),
                        [&](uintlen_t s) { return a.vn.keep[s] != 0; }));
      lines.push_back(vc_to_std(format(
          "  b{} : {:>2} units -> {:>2} units   ({} of {} sites kept)"_fmt, b,
          before, after, kept, a.p.sites[b].size())));
    }
    lines.push_back("");
    lines.push_back(vc_to_std(format(
        "  total: {} units before, {} after vn ({} units, 44% saved)"_fmt,
        a.before, a.after, a.before - a.after)));
    lines.push_back(vc_to_std(
        format("  loop blocks b1..b4: {} -> {} units per iteration"_fmt,
               a.loop_before, a.loop_after)));
    lines.push_back(" the biggest single drop is s13: the loop body's v7+v1");
    lines.push_back(" was the header's s9 all along.");
    lines.push_back(" next: the cse memo on the same program");
  } else if (frame == 5) {
    lines.push_back(" the cse memo (raw keys, same dom-scoped walk):");
    lines.push_back("  hit s2  K10        -> entry s0 (val v0)");
    lines.push_back("  hit s13 (v7+v1)    -> entry s9 (val v9)");
    lines.push_back("  hit s16 (v0*v0)    -> entry s5 (val v5)");
    lines.push_back("  hit s17 K3         -> entry s1 (val v1)");
    lines.push_back("");
    lines.push_back(" where the memo is blind and vn is not:");
    lines.push_back("  s4  raw (v2,v1)    renamed operand: v2 IS v0 after ren");
    lines.push_back("  s6  raw (v1,v0)    commuted row order");
    lines.push_back("  s11 raw (v1,v3)    commuted row order");
    lines.push_back("  s19 raw (v16,v7)   commuted row + renamed operand");
    lines.push_back("");
    lines.push_back(" 4 memo hits vs 9 vn hits: the resolve-through-ren and");
    lines.push_back(" the commutative sort ARE the extra value.");
  } else if (frame == 6) {
    lines.push_back(" the client half: rewrite operands through ren, drop");
    lines.push_back(" the renamed sites, re-run the memo.");
    lines.push_back("  s18 add (v7,v16) rewrites to (v7,v5)  (ren[v16]=v5)");
    lines.push_back("");
    lines.push_back(" pass 2 hit count: 0 -- the rewritten program is a cse");
    lines.push_back(" fixpoint. s15 still stands next to its b2 twin s10:");
    lines.push_back(" neither dominates the other, so no memo (and no vn)");
    lines.push_back(" may merge them -- scoping is the soundness story.");
    lines.push_back("");
    lines.push_back(" calculate_fixpoint_rounds drives the local fold next;");
    lines.push_back(" the driver owns ONLY the loop: rebuild/scan/cap are");
    lines.push_back(" the client's (the banner's own split).");
  } else if (frame == 7) {
    lines.push_back(" the fold cascade (snapshot per round: a const made in");
    lines.push_back(" round k is visible to round k+1):");
    lines.push_back("  round 1: s3 v3=(v0+v1)=13     s5 v5=(v0*v0)=100");
    lines.push_back("  round 2: s10 v10=(v3+v1)=16  s12 v12=(v5*v5)=10000");
    lines.push_back("          s15 v15=(v3+v1)=16");
    lines.push_back("  round 3: s14 v14=(v10+v1)=19  (v10 was born round 2)");
    lines.push_back("  round 4: quiet -- the driver stops, rounds = 3.");
    lines.push_back("");
    lines.push_back(vc_to_std(
        format("  calculate_fixpoint_rounds -> {} changed rounds, {} folds"_fmt,
               a.fold.rounds, a.fold.folds)));
    lines.push_back("");
    lines.push_back(" the phi policy never folds: s7's phi stays opaque even");
    lines.push_back(" once both its arguments are constants -- the fold");
    lines.push_back(" lattice is the client's, not the driver's.");
  } else if (frame == 8) {
    lines.push_back(" the final const table, by the round that minted it:");
    for (uintlen_t r = 0; r <= a.fold.rounds; ++r) {
      std::string row = vc_to_std(format("  round {} :"_fmt, r));
      for (uintlen_t v = 0; v < a.p.nv; ++v) {
        if (!a.fold.mask[v])
          continue;
        uintlen_t mint_round = 0;
        for (uintlen_t s = 0; s < a.p.ns; ++s)
          if (a.p.info[s].dst == v && a.fold.round_of[s])
            mint_round = a.fold.round_of[s];
        if (mint_round != r)
          continue;
        row += vc_to_std(format(" v{}={}"_fmt, v, a.fold.val[v]));
      }
      lines.push_back(row);
    }
    lines.push_back("");
    lines.push_back(" never-const row: v7 (phi), v9 (v7+v1), v18 (v7+v5)");
    lines.push_back(" -- every one of them drinks from the phi v7.");
    lines.push_back("");
    lines.push_back(" the cost arc:");
    lines.push_back(vc_to_std(format("  before    {} units"_fmt, a.before)));
    lines.push_back(vc_to_std(
        format("  after vn  {} units   (9 sites dropped)"_fmt, a.after)));
    lines.push_back(vc_to_std(
        format("  after fold {} units   (6 sites now cost const=1)"_fmt,
               a.final_cost)));
    lines.push_back(vc_to_std(format("  saved     {} of {} units = 68%"_fmt,
                                     a.before - a.final_cost, a.before)));
  } else {
    lines.push_back(" pipeline recap:");
    lines.push_back("  [1] program    7 blocks, 20 sites, 50 cost units");
    lines.push_back(
        "  [2] vn         9 hits (const/ren/comm/phi/dom), 28 units");
    lines.push_back(
        "  [3] cse memo   4 hits, the 4 vn-only near-misses pinned");
    lines.push_back("  [4] rewrite    ren closes the gap; cse pass 2 = 0 hits");
    lines.push_back("  [5] fold       3 rounds, 6 folds, 16 units (68% gone)");
    lines.push_back("");
    lines.push_back(" graph families driven:");
    lines.push_back("  csr / dom_dominators / dom_forest");
    lines.push_back(" opt families driven:");
    lines.push_back(
        "  vn (value_number) / cse (scoped memo + fixpoint_rounds)");
    lines.push_back(" byte_str formatting built every table row you read.");
    lines.push_back("");
    lines.push_back(
        " self-fuzz: 150 random programs; vn structural invariants");
    lines.push_back(" vs brute dominators, a recursive memo oracle, and the");
    lines.push_back(" fold's snapshot discipline.");
  }
  lines.push_back("+-----------------------------------------------------------"
                  "-------------------+");
  agent_b_render(out, lines);
}
} // namespace vncost_ns
using vncost_ns::run_vncost;
using vncost_ns::tui_vncost_frame;
} // namespace mjz::graph_ns::test_ns

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : int
// run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) with _ being / -- the
// cmake wrapper ( the generated tus/<slug>.cpp ) calls this face over
// this program 's own run entry ( the historical spelling stays ) .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int run_test_graph_users_tui_comp_agent_b_usage_vncost(int argc,
                                                              char **argv) {
  (void)argc;
  (void)argv;
  return run_vncost();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_TUI_COMP_agent_b_vncost_FILE_
