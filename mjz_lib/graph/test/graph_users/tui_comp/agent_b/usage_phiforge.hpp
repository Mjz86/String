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
#ifndef MJZ_SRC_TUI_COMP_agent_b_phiforge_FILE_
#define MJZ_SRC_TUI_COMP_agent_b_phiforge_FILE_
#include "../../../../../byte_str/formatting/format.hpp"
#include "../../../../../byte_str/formatting/range_formatters.hpp"
#include "../../../../csr.hpp"
#include "../../../../dom_dominators.hpp"
#include "../../../../dom_forest.hpp"
#include "../../../../idf_frontiers.hpp"
#include "../../../../idf_iterated.hpp"
#include "../../../../ssa_events.hpp"
#include "../../../../ssa_live.hpp"
#include "../../../../ssa_phi_placement.hpp"
#include "../../../../ssa_rename.hpp"
#include "agent_b_common.hpp"

namespace mjz::graph_ns::test_ns {
namespace phiforge_ns {
using namespace mjz::bstr_ns::format_ns;
using namespace mjz::bstr_ns::format_ns::fmt_litteral_ns;

inline constexpr uintlen_t pf_frames_v = 10;
inline constexpr const char *pf_src_v = "L0: a=1\n"
                                        "b=2\n"
                                        "if a -> L1 else L2\n"
                                        "L1: a=3\n"
                                        "goto L3\n"
                                        "L2: b=5\n"
                                        "d=7\n"
                                        "goto L3\n"
                                        "L3: c=a+b\n"
                                        "if c -> L4 else L5\n"
                                        "L4: c=c-1\n"
                                        "goto L3\n"
                                        "L5: print c\n"
                                        "print b\n"
                                        "print e\n"
                                        "halt";

inline void tui_phiforge_frame(uintlen_t frame, std::string &out);

inline mjz::bstr_ns::dynamic_string_view_t<mjz::version_t{}>
    pf_dview(const std::string &s) noexcept {
  return {s.data(), s.length()};
}
template <class S> inline std::string pf_to_std(const S &s) {
  return std::string(s.data(), s.length());
}
inline std::string pf_num(uintlen_t x) {
  return pf_to_std(format("{}"_fmt, x));
}
inline std::string pf_vname(uintlen_t v) {
  return std::string(1, char('a' + int(v)));
}
inline std::vector<uintlen_t> pf_row(const traversal_result_t<> &f,
                                     uintlen_t i) {
  std::vector<uintlen_t> r{};
  for (uintlen_t v : f.range()[i])
    r.push_back(v);
  return r;
}

struct pf_event_t {
  uintlen_t source{};
  uintlen_t var{};
  bool reads{};
  bool writes{};
};
struct pf_program_t {
  std::vector<std::vector<pf_event_t>> events{};
  std::vector<std::vector<uintlen_t>> succs{};
  std::vector<std::vector<uintlen_t>> ops_of_write{};
  uintlen_t var_count{}, source_count{}, write_count{}, read_count{},
      const_count{}, stmt_count{}, line_count{}, block_count{};
};

inline pf_program_t pf_parse(const char *src) {
  struct raw_t {
    uintlen_t block{}, var{};
    bool reads{}, writes{};
  };
  std::vector<raw_t> raw{};
  std::vector<std::vector<uintlen_t>> succs{};
  std::vector<std::pair<uintlen_t, std::vector<uintlen_t>>> write_ops{};
  std::vector<char> names{};
  uintlen_t stmts{}, consts{}, lines{}, block = 0;
  const char *p = src;
  while (*p) {
    const char *eol = p;
    while (*eol && *eol != '\n')
      ++eol;
    ++lines;
    std::vector<std::string> toks{};
    std::string cur{};
    for (const char *q = p; q != eol; ++q) {
      if (*q == ' ') {
        if (!cur.empty())
          toks.push_back(cur);
        cur.clear();
      } else
        cur.push_back(*q);
    }
    if (!cur.empty())
      toks.push_back(cur);
    p = (*eol) ? eol + 1 : eol;
    if (toks.empty())
      continue;
    ++stmts;
    if (toks[0].size() == 3 && toks[0][0] == 'L' && toks[0][2] == ':') {
      block = uintlen_t(toks[0][1] - '0');
      if (succs.size() <= block)
        succs.resize(block + 1);
      toks.erase(toks.begin());
      if (toks.empty())
        continue;
    }
    if (succs.size() <= block)
      succs.resize(block + 1);
    if (toks[0] == "halt")
      continue;
    if (toks[0] == "goto") {
      succs[block].push_back(uintlen_t(toks[1][1] - '0'));
      continue;
    }
    if (toks[0] == "if") {
      raw.push_back({block, uintlen_t(toks[1][0]), true, false});
      succs[block].push_back(uintlen_t(toks[3][1] - '0'));
      succs[block].push_back(uintlen_t(toks[5][1] - '0'));
      continue;
    }
    if (toks[0] == "print") {
      raw.push_back({block, uintlen_t(toks[1][0]), true, false});
      continue;
    }
    const std::string &s = toks[0];
    const uintlen_t dst = uintlen_t(s[0]);
    std::vector<uintlen_t> op_reads{};
    if (s.size() == 5 && (s[3] == '+' || s[3] == '-')) {
      for (const uintlen_t vc : {uintlen_t(s[2]), uintlen_t(s[4])}) {
        if (char(vc) >= '0' && char(vc) <= '9')
          continue;
        raw.push_back({block, vc, true, false});
        op_reads.push_back(uintlen_t(raw.size() - 1));
      }
    } else if (s.size() >= 3 && s[2] != '=' && !(s[2] >= '0' && s[2] <= '9')) {
      raw.push_back({block, uintlen_t(s[2]), true, false});
      op_reads.push_back(uintlen_t(raw.size() - 1));
    } else
      ++consts;
    raw.push_back({block, dst, false, true});
    write_ops.push_back({uintlen_t(raw.size() - 1), op_reads});
  }
  for (const raw_t &r : raw)
    if (std::find(names.begin(), names.end(), char(r.var)) == names.end())
      names.push_back(char(r.var));
  std::sort(names.begin(), names.end());
  pf_program_t prog{};
  prog.line_count = lines;
  prog.stmt_count = stmts;
  prog.const_count = consts;
  prog.var_count = uintlen_t(names.size());
  prog.source_count = uintlen_t(raw.size());
  prog.succs = succs;
  prog.block_count = uintlen_t(succs.size());
  prog.events.assign(prog.block_count, {});
  prog.ops_of_write.assign(prog.source_count, {});
  for (const auto &wo : write_ops)
    if (wo.first < prog.source_count)
      prog.ops_of_write[wo.first] = wo.second;
  std::vector<uintlen_t> name_id(128, uintlen_t(-1));
  for (uintlen_t i = 0; i < names.size(); ++i)
    name_id[uintlen_t(names[i])] = i;
  for (const raw_t &r : raw) {
    pf_event_t e{};
    e.source = uintlen_t(&r - raw.data());
    e.var = name_id[r.var];
    e.reads = r.reads;
    e.writes = r.writes;
    prog.read_count += e.reads ? 1 : 0;
    prog.write_count += e.writes ? 1 : 0;
    prog.events[r.block].push_back(e);
  }
  return prog;
}

struct pf_analysis_t {
  pf_program_t prog{};
  traversal_result_t<> succs{}, preds{}, dom_forest{}, df{};
  traversal_result_t<> write_blocks{}, read_blocks{}, rw_blocks{}, rxw_blocks{};
  traversal_result_t<> blocks_of_phis{}, phis_of_block{}, args_of_def{};
  std::vector<uintlen_t> succ_to_pred{}, idoms{}, roots{}, live{};
  std::vector<uintlen_t> reach_by_source{};
  std::vector<uintlen_t> starts{}, ends{}, scratch{};
  bool scratch_ok{};
  std::vector<std::vector<std::pair<uintlen_t, uintlen_t>>> phi_args_of{};
  std::vector<uintlen_t> rd_src{}, rd_ev{}, rd_blk{}, rd_reach{}, rd_var{};
  std::vector<uintlen_t> wr_src{}, wr_ev{}, wr_blk{}, wr_var{};
  std::vector<uintlen_t> pe_src{}, pe_phi{}, pe_blk{}, pe_reach{}, pe_var{};
  std::vector<uintlen_t> sl_phi{}, sl_slot{}, sl_from{}, sl_to{}, sl_reach{},
      sl_var{}, sl_succ{}, sl_pred{};
  uintlen_t uninit_count{}, phi_count{}, def_count{}, live_count{},
      dead_count{}, unpack_count{};
};

inline pf_analysis_t pf_analyze(const char *src) {
  pf_analysis_t a{};
  a.prog = pf_parse(src);
  const uintlen_t nb = a.prog.block_count;
  const uintlen_t vc = a.prog.var_count;
  a.succs = make_basic_forest(a.prog.succs);
  auto inv = a.succs.make_inv_bij(nb, false);
  a.preds = std::move(inv.first);
  a.succ_to_pred = std::move(inv.second);
  a.idoms = calculate_dominators_from_entry(uintlen_t(0), a.succs, a.preds);
  a.dom_forest = make_dominator_forest_given_dominators(a.idoms);
  a.df = calculate_dominance_frontiers_given_dominators(a.idoms, a.preds);
  a.write_blocks = calculate_write_blocks_of_var(vc, a.prog.events);
  a.read_blocks = calculate_read_blocks_of_var(vc, a.prog.events);
  a.rw_blocks = calculate_read_and_write_blocks_of_var(vc, a.prog.events);
  a.rxw_blocks = calculate_read_xor_write_blocks_of_var(vc, a.prog.events);
  a.blocks_of_phis = calculate_blocks_of_phis(
      a.df, a.write_blocks, make_edgeless_view_of(a.write_blocks));
  a.phis_of_block = calculate_phis_of_block(
      a.df, a.write_blocks, make_edgeless_view_of(a.write_blocks));
  a.phi_count = a.phis_of_block.edge_count();
  const uintlen_t src_n = a.prog.source_count;
  a.reach_by_source.assign(src_n, uintlen_t(-1));
  a.scratch.assign(7, 777u);
  rename_ssa(
      a.scratch, vc, src_n, a.prog.write_count, a.idoms, a.dom_forest, a.succs,
      a.preds, a.succ_to_pred, a.phis_of_block, a.prog.events,
      [&](auto &&, uintlen_t, uintlen_t phi, uintlen_t blk, uintlen_t reach,
          uintlen_t var) noexcept {
        a.pe_src.push_back(src_n + phi);
        a.pe_phi.push_back(phi);
        a.pe_blk.push_back(blk);
        a.pe_reach.push_back(reach);
        a.pe_var.push_back(var);
      },
      [&](auto &&, uintlen_t phi, bi_edge_id_t<> edge, uintlen_t slot,
          uintlen_t reach, uintlen_t var) noexcept {
        a.sl_phi.push_back(phi);
        a.sl_slot.push_back(slot);
        a.sl_succ.push_back(edge.succ_index);
        a.sl_pred.push_back(edge.pred_index);
        a.sl_from.push_back(edge.from);
        a.sl_to.push_back(edge.to);
        a.sl_reach.push_back(reach);
        a.sl_var.push_back(var);
      },
      [&](auto &&, uintlen_t s, uintlen_t ev, uintlen_t blk, uintlen_t reach,
          uintlen_t var) noexcept {
        a.rd_src.push_back(s);
        a.rd_ev.push_back(ev);
        a.rd_blk.push_back(blk);
        a.rd_reach.push_back(reach);
        a.rd_var.push_back(var);
        if (s < a.reach_by_source.size())
          a.reach_by_source[s] = reach;
      },
      [&](auto &&, uintlen_t s, uintlen_t ev, uintlen_t blk,
          uintlen_t var) noexcept {
        a.wr_src.push_back(s);
        a.wr_ev.push_back(ev);
        a.wr_blk.push_back(blk);
        a.wr_var.push_back(var);
      },
      [](auto &&, uintlen_t) noexcept {}, [](auto &&, uintlen_t) noexcept {},
      [](auto &&, bi_edge_id_t<>, uintlen_t) noexcept {},
      [&](auto &&, uintlen_t blk) noexcept { a.starts.push_back(blk); },
      [](auto &&, uintlen_t) noexcept {},
      [&](auto &&, uintlen_t blk) noexcept { a.ends.push_back(blk); },
      [](auto &&, uintlen_t, uintlen_t, uintlen_t) noexcept {},
      [](auto &&, uintlen_t, uintlen_t, uintlen_t) noexcept {});
  a.scratch_ok = (a.scratch == std::vector<uintlen_t>(7, 777u));
  a.uninit_count = for_each_maybe_uninitialized_read(
      a.scratch, vc, src_n, a.prog.write_count, a.idoms, a.dom_forest, a.succs,
      a.preds, a.succ_to_pred, a.phis_of_block, a.prog.events,
      [&](uintlen_t, uintlen_t, uintlen_t, uintlen_t) noexcept {},
      [&](uintlen_t, bi_edge_id_t<>, uintlen_t, uintlen_t) noexcept {},
      [&](uintlen_t, uintlen_t, uintlen_t) noexcept {});
  a.def_count = a.prog.write_count + a.phi_count;
  std::vector<std::vector<uintlen_t>> def_rows(src_n + a.phi_count);
  for (uintlen_t wi = 0; wi < a.wr_src.size(); ++wi) {
    const uintlen_t s = a.wr_src[wi];
    if (s >= a.prog.ops_of_write.size())
      continue;
    for (const uintlen_t op : a.prog.ops_of_write[s]) {
      const uintlen_t r = (op < a.reach_by_source.size())
                              ? a.reach_by_source[op]
                              : uintlen_t(-1);
      if (r != uintlen_t(-1) && r < def_rows.size() && s < def_rows.size())
        def_rows[s].push_back(r);
    }
  }
  for (uintlen_t ph = 0; ph < a.phi_count; ++ph) {
    std::vector<std::pair<uintlen_t, uintlen_t>> args{};
    for (uintlen_t i = 0; i < a.sl_phi.size(); ++i)
      if (a.sl_phi[i] == ph)
        args.push_back({a.sl_slot[i], a.sl_reach[i]});
    std::sort(args.begin(), args.end());
    for (const auto &pr : args)
      if (pr.second != uintlen_t(-1) && src_n + ph < def_rows.size())
        def_rows[src_n + ph].push_back(pr.second);
    a.phi_args_of.push_back(args);
  }
  a.args_of_def = make_basic_forest(def_rows);
  for (uintlen_t i = 0; i < a.rd_reach.size(); ++i)
    if (a.rd_reach[i] != uintlen_t(-1))
      a.roots.push_back(a.rd_reach[i]);
  std::sort(a.roots.begin(), a.roots.end());
  a.roots.erase(std::unique(a.roots.begin(), a.roots.end()), a.roots.end());
  a.live = calculate_live_defs(a.args_of_def, a.roots);
  a.live_count = uintlen_t(a.live.size());
  a.dead_count = a.def_count - a.live_count;
  {
    std::vector<uintlen_t> unpack{5};
    const std::vector<uintlen_t> wa = pf_row(a.write_blocks, 0);
    a.unpack_count = uintlen_t(
        calculate_iterated_dominance_frontiers_given_dominance_frontiers(
            a.df, std::span<const uintlen_t>(wa),
            std::span<const uintlen_t>(unpack))
            .size());
  }
  return a;
}

struct pf_counts_t {
  uintlen_t checks{}, fails{};
  void add(bool ok) {
    ++checks;
    if (!ok)
      ++fails;
  }
};

inline std::vector<uintlen_t> pf_brute_idoms(const traversal_result_t<> &g) {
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
      for (uintlen_t p : preds.get_row_of(v)) {
        if (!reach[p])
          continue;
        if (first) {
          next = dom[p];
          first = false;
        } else
          for (uintlen_t u = 0; u < n; ++u)
            next[u] = char(next[u] && dom[p][u]);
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
inline bool pf_dominates(const std::vector<uintlen_t> &idom, uintlen_t x,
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
inline std::vector<std::vector<uintlen_t>>
pf_brute_df(const traversal_result_t<> &g, const std::vector<uintlen_t> &idom) {
  const uintlen_t n = g.node_count();
  const traversal_result_t<> preds = g.make_inv();
  std::vector<std::vector<uintlen_t>> df(n);
  for (uintlen_t x = 0; x < n; ++x)
    for (uintlen_t y = 0; y < n; ++y) {
      bool hit = false;
      for (uintlen_t p : preds.get_row_of(y))
        if (pf_dominates(idom, x, p)) {
          hit = true;
          break;
        }
      if (hit && !(x != y && pf_dominates(idom, x, y)))
        df[x].push_back(y);
    }
  return df;
}
inline std::vector<uintlen_t>
pf_brute_idf(const std::vector<std::vector<uintlen_t>> &df,
             const std::vector<uintlen_t> &defs) {
  const uintlen_t nn = uintlen_t(df.size());
  std::vector<char> walked(nn, 0), hit(nn, 0);
  std::vector<uintlen_t> work{};
  for (uintlen_t d : defs)
    if (d < nn && !walked[d]) {
      walked[d] = 1;
      work.push_back(d);
    }
  for (uintlen_t qi = 0; qi < work.size(); ++qi)
    for (uintlen_t y : df[work[qi]])
      if (y < nn) {
        hit[y] = 1;
        if (!walked[y]) {
          walked[y] = 1;
          work.push_back(y);
        }
      }
  std::vector<uintlen_t> out{};
  for (uintlen_t i = 0; i < nn; ++i)
    if (hit[i])
      out.push_back(i);
  return out;
}
inline std::vector<uintlen_t> pf_sorted(const std::vector<uintlen_t> &v) {
  std::vector<uintlen_t> r = v;
  std::sort(r.begin(), r.end());
  return r;
}
inline uintlen_t pf_phi_of_var(const traversal_result_t<> &phis_of_block,
                               uintlen_t blk, uintlen_t var) {
  for (uintlen_t e : phis_of_block.index_range()[blk])
    if (phis_of_block.get_edge_to(e) == var)
      return e;
  return uintlen_t(-1);
}
inline uintlen_t
pf_oracle_reach(const std::vector<std::vector<pf_event_t>> &events,
                const traversal_result_t<> &phis_of_block,
                uintlen_t source_count, const std::vector<uintlen_t> &idom,
                uintlen_t b, uintlen_t upto_ev, uintlen_t v,
                bool own_phi_fired = true) {
  const auto &ev = events[b];
  for (uintlen_t i = upto_ev; i-- > 0;)
    if (ev[i].writes && ev[i].var == v)
      return ev[i].source;
  if (own_phi_fired) {
    const uintlen_t ph = pf_phi_of_var(phis_of_block, b, v);
    if (ph != uintlen_t(-1))
      return source_count + ph;
  }
  uintlen_t x = idom[b];
  if (x == b || x == uintlen_t(-1))
    return uintlen_t(-1);
  while (true) {
    const auto &evx = events[x];
    for (uintlen_t i = evx.size(); i-- > 0;)
      if (evx[i].writes && evx[i].var == v)
        return evx[i].source;
    const uintlen_t phx = pf_phi_of_var(phis_of_block, x, v);
    if (phx != uintlen_t(-1))
      return source_count + phx;
    const uintlen_t up = idom[x];
    if (up == x || up == uintlen_t(-1))
      return uintlen_t(-1);
    x = up;
  }
}
inline void pf_fuzz(pf_counts_t &c) {
  uint64_t lcg = agent_b_seed_v;
  for (uintlen_t round = 0; round < 150; ++round) {
    const uintlen_t n = 4 + uintlen_t(agent_b_lcg(lcg) % 6);
    const uintlen_t vars = 2 + uintlen_t(agent_b_lcg(lcg) % 4);
    std::vector<std::vector<uintlen_t>> rows(n);
    for (uintlen_t b = 0; b < n; ++b) {
      const uint64_t k_roll = agent_b_lcg(lcg);
      const uintlen_t k = (k_roll % 8 == 0) ? 0 : ((k_roll % 8 < 5) ? 1 : 2);
      for (uintlen_t i = 0; i < k; ++i) {
        const uint64_t r = agent_b_lcg(lcg);
        uintlen_t t;
        if (b + 1 < n && (r % 4) != 0)
          t = b + 1 + uintlen_t((r / 4) % (n - b - 1));
        else
          t = uintlen_t(agent_b_lcg(lcg) % n);
        if (std::find(rows[b].begin(), rows[b].end(), t) == rows[b].end())
          rows[b].push_back(t);
      }
    }
    std::vector<std::vector<pf_event_t>> events(n);
    uintlen_t source_count{}, write_count{};
    for (uintlen_t b = 0; b < n; ++b) {
      const uintlen_t m = uintlen_t(agent_b_lcg(lcg) % 5);
      for (uintlen_t i = 0; i < m; ++i) {
        const uint64_t r = agent_b_lcg(lcg);
        const uintlen_t kind = uintlen_t(r % 3);
        pf_event_t e{};
        e.source = source_count++;
        e.var = uintlen_t(agent_b_lcg(lcg) % vars);
        e.reads = kind != 1;
        e.writes = kind != 0;
        write_count += e.writes ? 1 : 0;
        events[b].push_back(e);
      }
    }
    traversal_result_t<> succs = make_basic_forest(rows);
    c.add(succs.is_graph());
    auto invb = succs.make_inv_bij(n, false);
    traversal_result_t<> preds = std::move(invb.first);
    std::vector<uintlen_t> succ_to_pred = std::move(invb.second);
    const std::vector<uintlen_t> idoms =
        calculate_dominators_from_entry(uintlen_t(0), succs, preds);
    const std::vector<uintlen_t> bidoms = pf_brute_idoms(succs);
    c.add(idoms == bidoms);
    const traversal_result_t<> df =
        calculate_dominance_frontiers_given_dominators(idoms, preds);
    const std::vector<std::vector<uintlen_t>> bdf = pf_brute_df(succs, bidoms);
    for (uintlen_t x = 0; x < n; ++x)
      c.add(pf_row(df, x) == bdf[x]);
    traversal_result_t<> write_blocks =
        calculate_write_blocks_of_var(vars, events);
    for (uintlen_t v = 0; v < vars; ++v) {
      std::vector<uintlen_t> expect{};
      for (uintlen_t b = 0; b < n; ++b)
        for (const pf_event_t &e : events[b])
          if (e.writes && e.var == v)
            expect.push_back(b);
      c.add(pf_row(write_blocks, v) == expect);
    }
    const traversal_result_t<> blocks_of_phis = calculate_blocks_of_phis(
        df, write_blocks, make_edgeless_view_of(write_blocks));
    for (uintlen_t v = 0; v < vars; ++v)
      c.add(pf_sorted(pf_row(blocks_of_phis, v)) ==
            pf_brute_idf(bdf, pf_row(write_blocks, v)));
    const traversal_result_t<> phis_of_block = calculate_phis_of_block(
        df, write_blocks, make_edgeless_view_of(write_blocks));
    uintlen_t pair_count{};
    std::vector<std::pair<uintlen_t, uintlen_t>> pairs{};
    pair_count = for_each_phi_block_of_var(
        df, write_blocks, make_edgeless_view_of(write_blocks),
        [&](uintlen_t v, uintlen_t b) noexcept { pairs.push_back({v, b}); });
    uintlen_t row_sum{};
    for (uintlen_t v = 0; v < vars; ++v)
      row_sum += uintlen_t(pf_row(blocks_of_phis, v).size());
    c.add(pair_count == row_sum && pairs.size() == row_sum);
    for (uintlen_t b = 0; b < n; ++b)
      for (uintlen_t v = 0; v < vars; ++v) {
        const std::vector<uintlen_t> row_b = pf_row(phis_of_block, b);
        const std::vector<uintlen_t> row_v = pf_row(blocks_of_phis, v);
        const bool in_row =
            std::find(row_b.begin(), row_b.end(), v) != row_b.end();
        const bool in_var =
            std::find(row_v.begin(), row_v.end(), b) != row_v.end();
        c.add(in_row == in_var);
      }
    const traversal_result_t<> phis_of_block_c =
        calculate_phis_of_block_scc_condensed(
            df, write_blocks, make_edgeless_view_of(write_blocks));
    for (uintlen_t b = 0; b < n; ++b)
      c.add(pf_sorted(pf_row(phis_of_block, b)) ==
            pf_sorted(pf_row(phis_of_block_c, b)));
    const traversal_result_t<> dom_forest =
        make_dominator_forest_given_dominators(idoms);
    std::vector<uintlen_t> starts{}, ends{}, wr_src{}, wr_ev{}, wr_blk{},
        wr_var{}, rd_src{}, rd_ev{}, rd_blk{}, rd_reach{}, rd_var{}, pe_phi{},
        pe_blk{}, pe_reach{}, pe_var{}, sl_phi{}, sl_slot{}, sl_from{},
        sl_reach{}, sl_var{};
    std::vector<uintlen_t> scratch{31, 7};
    rename_ssa(
        scratch, vars, source_count, write_count, idoms, dom_forest, succs,
        preds, succ_to_pred, phis_of_block, events,
        [&](auto &&, uintlen_t, uintlen_t phi, uintlen_t blk, uintlen_t reach,
            uintlen_t var) noexcept {
          pe_phi.push_back(phi);
          pe_blk.push_back(blk);
          pe_reach.push_back(reach);
          pe_var.push_back(var);
        },
        [&](auto &&, uintlen_t phi, bi_edge_id_t<> edge, uintlen_t slot,
            uintlen_t reach, uintlen_t var) noexcept {
          sl_phi.push_back(phi);
          sl_slot.push_back(slot);
          sl_from.push_back(edge.from);
          sl_reach.push_back(reach);
          sl_var.push_back(var);
        },
        [&](auto &&, uintlen_t s, uintlen_t ev, uintlen_t blk, uintlen_t reach,
            uintlen_t var) noexcept {
          rd_src.push_back(s);
          rd_ev.push_back(ev);
          rd_blk.push_back(blk);
          rd_reach.push_back(reach);
          rd_var.push_back(var);
        },
        [&](auto &&, uintlen_t s, uintlen_t ev, uintlen_t blk,
            uintlen_t var) noexcept {
          wr_src.push_back(s);
          wr_ev.push_back(ev);
          wr_blk.push_back(blk);
          wr_var.push_back(var);
        },
        [](auto &&, uintlen_t) noexcept {}, [](auto &&, uintlen_t) noexcept {},
        [](auto &&, bi_edge_id_t<>, uintlen_t) noexcept {},
        [&](auto &&, uintlen_t blk) noexcept { starts.push_back(blk); },
        [](auto &&, uintlen_t) noexcept {},
        [&](auto &&, uintlen_t blk) noexcept { ends.push_back(blk); },
        [](auto &&, uintlen_t, uintlen_t, uintlen_t) noexcept {},
        [](auto &&, uintlen_t, uintlen_t, uintlen_t) noexcept {});
    c.add(scratch == std::vector<uintlen_t>{31, 7});
    {
      std::vector<std::vector<uintlen_t>> kids(n);
      for (uintlen_t x = 0; x < n; ++x)
        if (bidoms[x] != uintlen_t(-1) && bidoms[x] != x)
          kids[bidoms[x]].push_back(x);
      std::vector<uintlen_t> bstarts{}, bends{};
      for (uintlen_t r = 0; r < n; ++r) {
        if (bidoms[r] != r)
          continue;
        std::vector<std::pair<uintlen_t, uintlen_t>> st{};
        st.push_back({r, 0});
        bstarts.push_back(r);
        while (!st.empty()) {
          const uintlen_t b = st.back().first;
          uintlen_t &ci = st.back().second;
          if (ci < kids[b].size()) {
            const uintlen_t nx = kids[b][ci++];
            bstarts.push_back(nx);
            st.push_back({nx, 0});
            continue;
          }
          bends.push_back(b);
          st.pop_back();
        }
      }
      c.add(starts == bstarts);
      c.add(ends == bends);
      std::vector<uintlen_t> ewr_src{}, ewr_ev{}, ewr_blk{}, ewr_var{};
      for (uintlen_t b : bstarts)
        for (const pf_event_t &e : events[b])
          if (e.writes) {
            ewr_src.push_back(e.source);
            ewr_ev.push_back(uintlen_t(&e - events[b].data()));
            ewr_blk.push_back(b);
            ewr_var.push_back(e.var);
          }
      c.add(wr_src == ewr_src && wr_ev == ewr_ev && wr_blk == ewr_blk &&
            wr_var == ewr_var);
    }
    for (uintlen_t i = 0; i < rd_src.size(); ++i) {
      const bool ok_var = rd_blk[i] < n &&
                          rd_ev[i] < events[rd_blk[i]].size() &&
                          events[rd_blk[i]][rd_ev[i]].reads &&
                          events[rd_blk[i]][rd_ev[i]].source == rd_src[i] &&
                          events[rd_blk[i]][rd_ev[i]].var == rd_var[i];
      c.add(ok_var);
      c.add(rd_reach[i] == pf_oracle_reach(events, phis_of_block, source_count,
                                           bidoms, rd_blk[i], rd_ev[i],
                                           rd_var[i]));
    }
    for (uintlen_t i = 0; i < pe_phi.size(); ++i) {
      c.add(pe_var[i] == phis_of_block.get_edge_to(pe_phi[i]));
      c.add(pe_blk[i] < n &&
            pf_phi_of_var(phis_of_block, pe_blk[i], pe_var[i]) == pe_phi[i]);
      c.add(pe_reach[i] == pf_oracle_reach(events, phis_of_block, source_count,
                                           bidoms, pe_blk[i], 0, pe_var[i],
                                           false));
    }
    {
      uintlen_t expect_slots{};
      for (uintlen_t b : starts)
        for (const uintlen_t t : rows[b])
          expect_slots += uintlen_t(pf_row(phis_of_block, t).size());
      c.add(sl_phi.size() == expect_slots);
      uintlen_t none_reads{}, none_entries{}, none_slots{};
      for (uintlen_t x : rd_reach)
        none_reads += (x == uintlen_t(-1)) ? 1 : 0;
      for (uintlen_t x : pe_reach)
        none_entries += (x == uintlen_t(-1)) ? 1 : 0;
      for (uintlen_t x : sl_reach)
        none_slots += (x == uintlen_t(-1)) ? 1 : 0;
      for (uintlen_t i = 0; i < sl_phi.size(); ++i) {
        c.add(sl_var[i] == phis_of_block.get_edge_to(sl_phi[i]));
        c.add(sl_reach[i] ==
              pf_oracle_reach(events, phis_of_block, source_count, bidoms,
                              sl_from[i], uintlen_t(events[sl_from[i]].size()),
                              sl_var[i]));
      }
      const uintlen_t uninit = for_each_maybe_uninitialized_read(
          scratch, vars, source_count, write_count, idoms, dom_forest, succs,
          preds, succ_to_pred, phis_of_block, events,
          [&](uintlen_t, uintlen_t, uintlen_t, uintlen_t) noexcept {},
          [&](uintlen_t, bi_edge_id_t<>, uintlen_t, uintlen_t) noexcept {},
          [&](uintlen_t, uintlen_t, uintlen_t) noexcept {});
      c.add(uninit == none_reads + none_entries + none_slots);
      c.add(scratch == std::vector<uintlen_t>{31, 7});
    }
  }
}
inline int run_phiforge() {
  agent_b_factlog_t log{"phiforge"};
  const pf_analysis_t a = pf_analyze(pf_src_v);
  log.fact("source: 16 lines, 16 statements, 15 events (8 R, 7 W), 5 consts",
           a.prog.line_count == 16 && a.prog.stmt_count == 16 &&
               a.prog.source_count == 15 && a.prog.read_count == 8 &&
               a.prog.write_count == 7 && a.prog.const_count == 5);
  log.fact("5 vars, sorted-name ids: a=0 b=1 c=2 d=3 e=4",
           a.prog.var_count == 5);
  log.fact("6 blocks, 7 CFG edges, CSR is_graph() clean",
           a.prog.block_count == 6 && a.succs.edge_count() == 7 &&
               a.succs.is_graph());
  log.fact("b0 events W a0 W b1 R a2; b1 W a3; b2 W b4 W d5",
           a.prog.events[0].size() == 3 && a.prog.events[0][0].var == 0 &&
               a.prog.events[0][0].writes && a.prog.events[0][1].var == 1 &&
               a.prog.events[0][1].writes && a.prog.events[0][2].var == 0 &&
               a.prog.events[0][2].reads && a.prog.events[1].size() == 1 &&
               a.prog.events[1][0].var == 0 && a.prog.events[1][0].writes &&
               a.prog.events[2].size() == 2 && a.prog.events[2][0].var == 1 &&
               a.prog.events[2][0].writes && a.prog.events[2][1].var == 3 &&
               a.prog.events[2][1].writes);
  log.fact("b3 R a6 R b7 W c8 R c9; b4 R c10 W c11; b5 R c12 R b13 R e14",
           a.prog.events[3].size() == 4 && a.prog.events[3][0].var == 0 &&
               a.prog.events[3][0].reads && a.prog.events[3][2].var == 2 &&
               a.prog.events[3][2].writes && a.prog.events[4].size() == 2 &&
               a.prog.events[4][0].var == 2 && a.prog.events[4][0].reads &&
               a.prog.events[4][1].var == 2 && a.prog.events[4][1].writes &&
               a.prog.events[5].size() == 3 && a.prog.events[5][2].var == 4 &&
               a.prog.events[5][2].reads);
  log.fact(
      "succ rows: 0->{1,2} 1->{3} 2->{3} 3->{4,5} 4->{3} 5->{}",
      a.succs.get_row_of(0).size() == 2 && a.succs.get_row_of(0)[0] == 1 &&
          a.succs.get_row_of(0)[1] == 2 && a.succs.get_row_of(1).size() == 1 &&
          a.succs.get_row_of(1)[0] == 3 && a.succs.get_row_of(4).size() == 1 &&
          a.succs.get_row_of(4)[0] == 3 && a.succs.get_row_of(5).empty());
  log.fact("pred rows: b1<-{0} b2<-{0} b3<-{1,2,4} b4<-{3} b5<-{3}",
           pf_row(a.preds, 1) == std::vector<uintlen_t>{0} &&
               pf_row(a.preds, 2) == std::vector<uintlen_t>{0} &&
               pf_row(a.preds, 3) == std::vector<uintlen_t>{1, 2, 4} &&
               pf_row(a.preds, 4) == std::vector<uintlen_t>{3} &&
               pf_row(a.preds, 5) == std::vector<uintlen_t>{3});
  log.fact("succ->pred bijection is [0,1,2,3,5,6,4] (pred edges by target)",
           a.succ_to_pred == std::vector<uintlen_t>{0, 1, 2, 3, 5, 6, 4});
  log.fact("idoms = [0,0,0,0,3,3] (hand derived)",
           a.idoms == std::vector<uintlen_t>{0, 0, 0, 0, 3, 3});
  log.fact(
      "dom forest: kids[0]={1,2,3} kids[3]={4,5} rest empty",
      pf_row(a.dom_forest, 0) == std::vector<uintlen_t>{1, 2, 3} &&
          pf_row(a.dom_forest, 3) == std::vector<uintlen_t>{4, 5} &&
          pf_row(a.dom_forest, 1).empty() && pf_row(a.dom_forest, 2).empty() &&
          pf_row(a.dom_forest, 4).empty() && pf_row(a.dom_forest, 5).empty());
  log.fact("DF: DF(1)=DF(2)=DF(3)=DF(4)={3}, DF(0)=DF(5)={}, 4 entries",
           pf_row(a.df, 0).empty() &&
               pf_row(a.df, 1) == std::vector<uintlen_t>{3} &&
               pf_row(a.df, 2) == std::vector<uintlen_t>{3} &&
               pf_row(a.df, 3) == std::vector<uintlen_t>{3} &&
               pf_row(a.df, 4) == std::vector<uintlen_t>{3} &&
               pf_row(a.df, 5).empty() && a.df.edge_count() == 4);
  {
    bool asc = true;
    for (uintlen_t b = 0; b < 6; ++b) {
      const std::vector<uintlen_t> r = pf_row(a.df, b);
      for (uintlen_t i = 1; i < r.size(); ++i)
        asc = asc && r[i - 1] < r[i];
    }
    log.fact("every DF row comes out ascending (the make_inv discipline)", asc);
  }
  log.fact("write rows: a{0,1} b{0,2} c{3,4} d{2} e{}",
           pf_row(a.write_blocks, 0) == std::vector<uintlen_t>{0, 1} &&
               pf_row(a.write_blocks, 1) == std::vector<uintlen_t>{0, 2} &&
               pf_row(a.write_blocks, 2) == std::vector<uintlen_t>{3, 4} &&
               pf_row(a.write_blocks, 3) == std::vector<uintlen_t>{2} &&
               pf_row(a.write_blocks, 4).empty());
  log.fact("read rows: a{0,3} b{3,5} c{3,4,5} d{} e{5}",
           pf_row(a.read_blocks, 0) == std::vector<uintlen_t>{0, 3} &&
               pf_row(a.read_blocks, 1) == std::vector<uintlen_t>{3, 5} &&
               pf_row(a.read_blocks, 2) == std::vector<uintlen_t>{3, 4, 5} &&
               pf_row(a.read_blocks, 3).empty() &&
               pf_row(a.read_blocks, 4) == std::vector<uintlen_t>{5});
  log.fact("read_and_write rows are all empty (no single event is R and W)",
           pf_row(a.rw_blocks, 0).empty() && pf_row(a.rw_blocks, 1).empty() &&
               pf_row(a.rw_blocks, 2).empty() &&
               pf_row(a.rw_blocks, 3).empty() &&
               pf_row(a.rw_blocks, 4).empty());
  log.fact("read_xor_write rows (per event): a{0,0,1,3} b{0,2,3,5}",
           pf_row(a.rxw_blocks, 0) == std::vector<uintlen_t>{0, 0, 1, 3} &&
               pf_row(a.rxw_blocks, 1) == std::vector<uintlen_t>{0, 2, 3, 5});
  log.fact("read_xor_write rows: c{3,3,4,4,5} d{2} e{5} (one entry per event)",
           pf_row(a.rxw_blocks, 2) == std::vector<uintlen_t>{3, 3, 4, 4, 5} &&
               pf_row(a.rxw_blocks, 3) == std::vector<uintlen_t>{2} &&
               pf_row(a.rxw_blocks, 4) == std::vector<uintlen_t>{5});
  log.fact("IDF of the writes: a,b,c,d all answer {b3}, e answers {}",
           pf_row(a.blocks_of_phis, 0) == std::vector<uintlen_t>{3} &&
               pf_row(a.blocks_of_phis, 1) == std::vector<uintlen_t>{3} &&
               pf_row(a.blocks_of_phis, 2) == std::vector<uintlen_t>{3} &&
               pf_row(a.blocks_of_phis, 3) == std::vector<uintlen_t>{3} &&
               pf_row(a.blocks_of_phis, 4).empty());
  {
    std::vector<std::pair<uintlen_t, uintlen_t>> pairs{};
    const uintlen_t pc = for_each_phi_block_of_var(
        a.df, a.write_blocks, make_edgeless_view_of(a.write_blocks),
        [&](uintlen_t v, uintlen_t b) noexcept { pairs.push_back({v, b}); });
    log.fact("for_each_phi_block_of_var fires (a,3) (b,3) (c,3) (d,3)",
             pc == 4 && pairs.size() == 4 &&
                 pairs == std::vector<std::pair<uintlen_t, uintlen_t>>{
                              {0, 3}, {1, 3}, {2, 3}, {3, 3}});
  }
  log.fact("phis_of_block: b3 -> {a,b,c,d}; phi sources s15..s18; rest empty",
           pf_row(a.phis_of_block, 3) == std::vector<uintlen_t>{0, 1, 2, 3} &&
               a.phi_count == 4 && a.phis_of_block.get_edge_to(0) == 0 &&
               a.phis_of_block.get_edge_to(1) == 1 &&
               a.phis_of_block.get_edge_to(2) == 2 &&
               a.phis_of_block.get_edge_to(3) == 3 &&
               pf_row(a.phis_of_block, 0).empty() &&
               pf_row(a.phis_of_block, 1).empty() &&
               pf_row(a.phis_of_block, 2).empty() &&
               pf_row(a.phis_of_block, 4).empty() &&
               pf_row(a.phis_of_block, 5).empty());
  {
    const traversal_result_t<> cond = calculate_blocks_of_phis_scc_condensed(
        a.df, a.write_blocks, make_edgeless_view_of(a.write_blocks));
    bool eq = cond.node_count() == a.blocks_of_phis.node_count();
    for (uintlen_t v = 0; v < 5; ++v)
      eq = eq &&
           pf_sorted(pf_row(cond, v)) == pf_sorted(pf_row(a.blocks_of_phis, v));
    log.fact("the scc-condensed placement twin agrees on all 5 vars", eq);
  }
  log.fact("the unpack face: writes(a) + forced {b5} answers {b3, b5}",
           a.unpack_count == 2);
  log.fact("rename preorder [0,1,2,3,4,5], postorder [1,2,4,5,3,0]",
           a.starts == std::vector<uintlen_t>{0, 1, 2, 3, 4, 5} &&
               a.ends == std::vector<uintlen_t>{1, 2, 4, 5, 3, 0});
  log.fact("8 reads see reaches [0,15,16,8,8,8,16,-] in fire order",
           a.rd_src == std::vector<uintlen_t>{2, 6, 7, 9, 10, 12, 13, 14} &&
               a.rd_reach == std::vector<uintlen_t>{0, 15, 16, 8, 8, 8, 16,
                                                    uintlen_t(-1)});
  log.fact("7 write pushes at (b0 e0,e1) (b1 e0) (b2 e0,e1) (b3 e2) (b4 e1)",
           a.wr_src == std::vector<uintlen_t>{0, 1, 3, 4, 5, 8, 11} &&
               a.wr_blk == std::vector<uintlen_t>{0, 0, 1, 2, 2, 3, 4} &&
               a.wr_ev == std::vector<uintlen_t>{0, 1, 0, 0, 1, 2, 1} &&
               a.wr_var == std::vector<uintlen_t>{0, 1, 0, 1, 3, 2, 2});
  log.fact("phi entries: a->s0 b->s1 c->- d->-, sources 15..18 at b3",
           a.pe_src == std::vector<uintlen_t>{15, 16, 17, 18} &&
               a.pe_reach ==
                   std::vector<uintlen_t>{0, 1, uintlen_t(-1), uintlen_t(-1)} &&
               a.pe_var == std::vector<uintlen_t>{0, 1, 2, 3} &&
               a.pe_blk == std::vector<uintlen_t>{3, 3, 3, 3});
  {
    std::vector<uintlen_t> by_from[3]{};
    for (uintlen_t i = 0; i < a.sl_phi.size(); ++i) {
      uintlen_t idx = a.sl_from[i] == 1 ? 0 : (a.sl_from[i] == 2 ? 1 : 2);
      by_from[idx].push_back(a.sl_reach[i]);
    }
    log.fact("12 slots: b1 gives {3,1,-,-}, b2 {0,4,-,5}, b4 {15,16,11,18}",
             a.sl_phi.size() == 12 &&
                 by_from[0] == std::vector<uintlen_t>{3, 1, uintlen_t(-1),
                                                      uintlen_t(-1)} &&
                 by_from[1] == std::vector<uintlen_t>{0, 4, uintlen_t(-1), 5} &&
                 by_from[2] == std::vector<uintlen_t>{15, 16, 11, 18});
  }
  log.fact("the uninit walk reports 6 sites (3 operands, 2 entries, 1 read)",
           a.uninit_count == 6);
  {
    std::vector<uintlen_t> picks{};
    for (uintlen_t ph = 0; ph < a.phi_count; ++ph) {
      std::vector<uintlen_t> args{};
      for (const auto &pr : a.phi_args_of[ph])
        args.push_back(pr.second);
      picks.push_back(calculate_trivial_phi_picked(
          std::span<const uintlen_t>(args), 15 + ph));
    }
    log.fact("trivial-phi picks: a - , b - , c s11, d s5",
             picks ==
                 std::vector<uintlen_t>{uintlen_t(-1), uintlen_t(-1), 11, 5});
  }
  log.fact(
      "def-use args: s8{15,16} s11{8} pa{3,0,15} pb{1,4,16} pc{11} pd{5,18}",
      pf_row(a.args_of_def, 8) == std::vector<uintlen_t>{15, 16} &&
          pf_row(a.args_of_def, 11) == std::vector<uintlen_t>{8} &&
          pf_row(a.args_of_def, 15) == std::vector<uintlen_t>{3, 0, 15} &&
          pf_row(a.args_of_def, 16) == std::vector<uintlen_t>{1, 4, 16} &&
          pf_row(a.args_of_def, 17) == std::vector<uintlen_t>{11} &&
          pf_row(a.args_of_def, 18) == std::vector<uintlen_t>{5, 18});
  log.fact("11 defs total (7 writes + 4 phis)", a.def_count == 11);
  log.fact("roots {s0,s8,s15,s16}; live = {0,1,3,4,8,15,16}; 4 dead",
           a.roots == std::vector<uintlen_t>{0, 8, 15, 16} &&
               a.live == std::vector<uintlen_t>{0, 1, 3, 4, 8, 15, 16} &&
               a.live_count == 7 && a.dead_count == 4);
  log.fact("the dead set is exactly {s5, s11, s17, s18}",
           std::find(a.live.begin(), a.live.end(), 5) == a.live.end() &&
               std::find(a.live.begin(), a.live.end(), 11) == a.live.end() &&
               std::find(a.live.begin(), a.live.end(), 17) == a.live.end() &&
               std::find(a.live.begin(), a.live.end(), 18) == a.live.end());
  log.fact("the engine restores the client scratch after both walks",
           a.scratch_ok && a.scratch == std::vector<uintlen_t>(7, 777u));
  std::string frame{};
  bool frames_ok = true;
  for (uintlen_t f = 0; f <= pf_frames_v; ++f) {
    tui_phiforge_frame(f, frame);
    frames_ok = frames_ok && agent_b_csi_clean(frame);
  }
  log.fact("all TUI frames render CSI-clean at 24 lines x 80 columns",
           frames_ok);
  pf_counts_t fuzz{};
  pf_fuzz(fuzz);
  agent_b_fuzz_report("phiforge", fuzz.checks, fuzz.fails);
  const bool ok = log.finish() && fuzz.fails == 0;
  return ok ? 0 : 1;
}
inline std::string pf_src_line(uintlen_t i) {
  const char *p = pf_src_v;
  for (uintlen_t k = 0; k < i; ++k) {
    while (*p && *p != '\n')
      ++p;
    if (*p)
      ++p;
  }
  std::string s{};
  while (*p && *p != '\n')
    s.push_back(*p++);
  return s;
}
inline std::string pf_evt_line(const pf_analysis_t &a, uintlen_t b) {
  std::string s = pf_to_std(format(" b{} |"_fmt, b));
  for (const pf_event_t &e : a.prog.events[b]) {
    s += pf_to_std(format(" s{} {}{},"_fmt, e.source,
                          e.reads ? std::string{"R"} : std::string{"W"},
                          e.writes ? "W" : ""));
  }
  return s;
}
inline void tui_phiforge_frame(uintlen_t frame, std::string &out) {
  if (frame >= pf_frames_v)
    frame = pf_frames_v - 1;
  const pf_analysis_t a = pf_analyze(pf_src_v);
  std::vector<std::string> lines{};
  lines.push_back("+-----------------------------------------------------------"
                  "-------------------+");
  lines.push_back(pf_to_std(format(
      " phiforge [ frame {:>2} / {:>2} ]  mini-IR -> dominators -> frontiers -> phis"_fmt,
      frame + 1, pf_frames_v)));
  lines.push_back("+-----------------------------------------------------------"
                  "-------------------+");
  if (frame == 0) {
    lines.push_back(" source program (a 6-block mini-IR, 5 vars):");
    for (uintlen_t i = 0; i < 16; ++i)
      lines.push_back(pf_to_std(format("   {}"_fmt, pf_dview(pf_src_line(i)))));
    lines.push_back(pf_to_std(
        format(" census: {} stmts, {} events ({} R / {} W), {} consts"_fmt,
               a.prog.stmt_count, a.prog.source_count, a.prog.read_count,
               a.prog.write_count, a.prog.const_count)));
    lines.push_back(" vars a..e = 0..4. next: the event rows per block");
  } else if (frame == 1) {
    lines.push_back(" the event rows (source ordinal | kind | var):");
    for (uintlen_t b = 0; b < 6; ++b)
      lines.push_back(pf_evt_line(a, b));
    lines.push_back("");
    lines.push_back(" CFG edges (CSR ids):");
    const auto edge_rows = a.succs.edge_range();
    for (uintlen_t b = 0; b < a.succs.node_count(); ++b)
      for (auto e : edge_rows[b])
        lines.push_back(
            pf_to_std(format("   e{}  b{} -> b{}"_fmt, e.index, e.from, e.to)));
    lines.push_back(" 15 sources s0..s14, 7 are writes. next: dominance");
  } else if (frame == 2) {
    lines.push_back(" immediate dominators (Lengauer-Tarjan):");
    lines.push_back(pf_to_std(
        format("  idom row: {}"_fmt, std::span<const uintlen_t>(a.idoms))));
    lines.push_back("  b0 is the root; b1, b2, b3 hang off b0; b4, b5 off b3");
    lines.push_back(" dominator forest rows:");
    for (uintlen_t b = 0; b < 6; ++b)
      lines.push_back(pf_to_std(
          format("  kids[b{}] = {}"_fmt, b,
                 std::span<const uintlen_t>(pf_row(a.dom_forest, b)))));
    lines.push_back("");
    lines.push_back(" b3's preds (3 of them) and their pred slots:");
    lines.push_back("  from b1 = slot 0, from b2 = slot 1, from b4 = slot 2");
    lines.push_back(
        pf_to_std(format("  succ->pred bijection (by target block): {}"_fmt,
                         std::span<const uintlen_t>(a.succ_to_pred))));
    lines.push_back("");
    lines.push_back(" why scoping matters: b1 and b2 are dom-tree SIBLINGS");
    lines.push_back(" -- nothing defined down one arm is visible in the");
    lines.push_back(" other; b3 sees everything b0 defined.");
    lines.push_back(" next: the dominance frontiers");
  } else if (frame == 3) {
    lines.push_back(
        " dominance frontiers (the CHK runner up the idom chains):");
    for (uintlen_t b = 0; b < 6; ++b)
      lines.push_back(
          pf_to_std(format("  DF(b{}) = {}"_fmt, b,
                           std::span<const uintlen_t>(pf_row(a.df, b)))));
    lines.push_back(" 4 frontier entries in total; b3 is the only frontier");
    lines.push_back("");
    lines.push_back(" the runner rule: for every y, walk each pred p of y up");
    lines.push_back(" the idom chain, stopping at idom(y); every runner r on");
    lines.push_back(" that walk gets y in DF(r). b4's walk 4->3 puts b3 in");
    lines.push_back(" DF(b4) AND DF(b3): the loop header fronts itself.");
    lines.push_back("");
    lines.push_back(" iterated: IDF({b3,b4}) for var c = DF(b3) u DF(b4) =");
    lines.push_back(" {b3} -- the worklist walks b3 through its own row.");
    lines.push_back(" next: per-var write rows -> the phi answer");
  } else if (frame == 4) {
    lines.push_back(" ssa_events turns the rows into per-var block rows:");
    for (uintlen_t v = 0; v < 5; ++v)
      lines.push_back(pf_to_std(
          format("  {}: W{} R{} rw{}"_fmt, pf_dview(pf_vname(v)),
                 std::span<const uintlen_t>(pf_row(a.write_blocks, v)),
                 std::span<const uintlen_t>(pf_row(a.read_blocks, v)),
                 std::span<const uintlen_t>(pf_row(a.rw_blocks, v)))));
    lines.push_back("");
    lines.push_back(" the seven writes are the only def sites -- SSA wants");
    lines.push_back(" one name per def site: the rename engine pushes a");
    lines.push_back(" fresh def per write, plus a phi per var per frontier");
    lines.push_back(" block. phis land where a var's defs STOP dominating:");
    lines.push_back(" block b3. Even d -- written once in b2, never read");
    lines.push_back(" anywhere -- gets a phi at b3: placement is per-var");
    lines.push_back(" and liveness-blind (the dead-code story pays off");
    lines.push_back(" two frames from now).");
    lines.push_back(" next: the placement itself");
  } else if (frame == 5) {
    lines.push_back(" phi placement = iterated dominance frontier of writes:");
    for (uintlen_t v = 0; v < 5; ++v)
      lines.push_back(pf_to_std(
          format("  {}: IDF(W{}) = {}"_fmt, pf_dview(pf_vname(v)),
                 pf_dview(pf_vname(v)),
                 std::span<const uintlen_t>(pf_row(a.blocks_of_phis, v)))));
    lines.push_back(" for_each_phi_block_of_var fires 4 (var, block) pairs");
    lines.push_back(pf_to_std(
        format(" phis_of_block: b3 -> {}  -- the only phi block"_fmt,
               std::span<const uintlen_t>(pf_row(a.phis_of_block, 3)))));
    lines.push_back(" the scc-condensed twin places the same 4 (sets equal)");
    lines.push_back("");
    lines.push_back(" the unpack face (forced phis): writes(a) + unpack");
    lines.push_back(" {b5} answers IDF({b0,b1} u {b5}) u {b5} = {b3, b5}");
    lines.push_back(" -- the edge-defined-var seat of the same kernel.");
    lines.push_back(" next: the 12-callback Cytron rename walk");
  } else if (frame == 6) {
    lines.push_back(" the rename engine walks the dominator tree:");
    lines.push_back(pf_to_std(format("  starts (preorder): {}"_fmt,
                                     std::span<const uintlen_t>(a.starts))));
    lines.push_back(pf_to_std(format("  ends (postorder) : {}"_fmt,
                                     std::span<const uintlen_t>(a.ends))));
    lines.push_back(pf_to_std(
        format("  {} reads see their reaching def:"_fmt, a.rd_src.size())));
    for (uintlen_t i = 0; i < a.rd_src.size(); ++i)
      lines.push_back(pf_to_std(format(
          "  s{:>2} e{} b{} reads {} -> {}"_fmt, a.rd_src[i], a.rd_ev[i],
          a.rd_blk[i], pf_dview(pf_vname(a.rd_var[i])),
          a.rd_reach[i] == uintlen_t(-1) ? pf_dview(std::string{"NONE"})
                                         : pf_dview(pf_num(a.rd_reach[i])))));
    lines.push_back("");
    lines.push_back(" note s10: inside the loop body, the read of c sees");
    lines.push_back(" s8 (b3's c=a+b dominates b4) -- the phi at b3 is");
    lines.push_back(" never READ; only the back-edge slot feeds it.");
    lines.push_back(" next: the phi seats (entries + slots)");
  } else if (frame == 7) {
    lines.push_back(" phi entries fire when the walk enters b3:");
    for (uintlen_t i = 0; i < a.pe_src.size(); ++i)
      lines.push_back(pf_to_std(format(
          "  phi {} (s{}) reach {}"_fmt, pf_dview(pf_vname(a.pe_var[i])),
          a.pe_src[i],
          a.pe_reach[i] == uintlen_t(-1) ? pf_dview(std::string{"NONE"})
                                         : pf_dview(pf_num(a.pe_reach[i])))));
    lines.push_back("");
    lines.push_back(" the 12 slot seeds (per succ edge into b3):");
    {
      std::vector<uintlen_t> by_from[3]{};
      for (uintlen_t i = 0; i < a.sl_phi.size(); ++i) {
        const uintlen_t idx =
            a.sl_from[i] == 1 ? 0 : (a.sl_from[i] == 2 ? 1 : 2);
        by_from[idx].push_back(a.sl_reach[i]);
      }
      const char *names[3] = {"b1 (slot 0)", "b2 (slot 1)", "b4 (slot 2)"};
      for (uintlen_t k = 0; k < 3; ++k)
        lines.push_back(
            pf_to_std(format("  from {}: {}"_fmt, names[k],
                             std::span<const uintlen_t>(by_from[k]))));
    }
    lines.push_back("");
    lines.push_back(" the b4 column is the loop back-edge: a, b and d feed");
    lines.push_back(" their OWN phis; c carries s11, the c=c-1 decrement.");
    lines.push_back(" next: what the uninit walk reports");
  } else if (frame == 8) {
    lines.push_back(" for_each_maybe_uninitialized_read (engine reuse):");
    lines.push_back("  read       : s14 at b5 reads e -- no def on any path");
    lines.push_back("  phi entry  : phi c (s17) at b3 -- no c def above b3");
    lines.push_back("  phi entry  : phi d (s18) at b3 -- d lives only in b2");
    lines.push_back("  phi operand: phi c slot 0 (from b1) = NONE");
    lines.push_back("  phi operand: phi c slot 1 (from b2) = NONE");
    lines.push_back("  phi operand: phi d slot 0 (from b1) = NONE");
    lines.push_back(
        pf_to_std(format(" {} reports total (3+2+1)"_fmt, a.uninit_count)));
    lines.push_back("");
    lines.push_back(" trivial-phi picks (Briggs, the none/self skip):");
    for (uintlen_t ph = 0; ph < a.phi_count; ++ph) {
      std::vector<uintlen_t> args{};
      for (const auto &pr : a.phi_args_of[ph])
        args.push_back(pr.second);
      const uintlen_t pick = calculate_trivial_phi_picked(
          std::span<const uintlen_t>(args), 15 + ph);
      lines.push_back(pf_to_std(
          format("  phi {} args {} -> {}"_fmt, pf_dview(pf_vname(a.pe_var[ph])),
                 std::span<const uintlen_t>(args),
                 pick == uintlen_t(-1) ? pf_dview(std::string{"NONE (keep)"})
                                       : pf_dview(pf_num(pick)))));
    }
    lines.push_back(" next: liveness over the def-use forest");
  } else {
    lines.push_back(
        " def-use forest: 19 sources, 11 defs (7 writes + 4 phis):");
    lines.push_back("  s8 uses {s15,s16}; s11 uses {s8}; phi a {s3,s0,s15};");
    lines.push_back("  phi b {s1,s4,s16}; phi c {s11}; phi d {s5,s18}");
    lines.push_back(pf_to_std(format(" roots (what reads observe): {}"_fmt,
                                     std::span<const uintlen_t>(a.roots))));
    lines.push_back(
        pf_to_std(format(" live = {}  ({} defs)"_fmt,
                         std::span<const uintlen_t>(a.live), a.live_count)));
    lines.push_back(
        " dead = {s5 (d=7), s11 (c=c-1), s17 (phi c), s18 (phi d)}");
    lines.push_back("");
    lines.push_back(" the dead write d=7 and its dead phi s18 die together;");
    lines.push_back(" the loop-carried c=c-1 (s11) never reaches a print,");
    lines.push_back(" and neither does the phi (s17) that carried it.");
    lines.push_back("");
    lines.push_back(" pipeline: parse -> CSR -> dominators -> DF -> events");
    lines.push_back("  -> placement -> rename -> uninit -> live defs.");
    lines.push_back(" families: csr dom_dominators dom_forest idf_frontiers");
    lines.push_back("  idf_iterated ssa_events ssa_phi_placement ssa_rename");
    lines.push_back("  ssa_live. fuzz: 150 random programs vs brute oracles.");
  }
  lines.push_back("+-----------------------------------------------------------"
                  "-------------------+");
  agent_b_render(out, lines);
}
} // namespace phiforge_ns
using phiforge_ns::run_phiforge;
using phiforge_ns::tui_phiforge_frame;
} // namespace mjz::graph_ns::test_ns

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : int
// run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) with _ being / -- the
// cmake wrapper ( the generated tus/<slug>.cpp ) calls this face over
// this program 's own run entry ( the historical spelling stays ) .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int run_test_graph_users_tui_comp_agent_b_usage_phiforge(int argc,
                                                                char **argv) {
  (void)argc;
  (void)argv;
  return run_phiforge();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_TUI_COMP_agent_b_phiforge_FILE_
