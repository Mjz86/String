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
#ifndef MJZ_SRC_TUI_COMP_agent_b_livepulse_FILE_
#define MJZ_SRC_TUI_COMP_agent_b_livepulse_FILE_
#include "../../../../../byte_str/formatting/format.hpp"
#include "../../../../../byte_str/formatting/range_formatters.hpp"
#include "../../../../csr.hpp"
#include "../../../../dom_dominators.hpp"
#include "../../../../dom_forest.hpp"
#include "../../../../opt/alias.hpp"
#include "../../../../opt/census.hpp"
#include "../../../../opt/mark.hpp"
#include "../../../../search_depth_first.hpp"
#include "agent_b_common.hpp"

namespace mjz::graph_ns::test_ns {
namespace livepulse_ns {
using namespace mjz::bstr_ns::format_ns;
using namespace mjz::bstr_ns::format_ns::fmt_litteral_ns;
using namespace mjz::graph_ns::opt_ns;

inline constexpr uintlen_t lp_frames_v = 10;
inline constexpr uintlen_t lp_nb_v = 7;
inline constexpr uintlen_t lp_nv_v = 11;
inline constexpr uintlen_t lp_ns_v = 13;

inline void tui_livepulse_frame(uintlen_t frame, std::string &out);

inline mjz::bstr_ns::dynamic_string_view_t<mjz::version_t{}>
    lp_dview(const std::string &s) noexcept {
  return {s.data(), s.length()};
}
template <class S> inline std::string lp_to_std(const S &s) {
  return std::string(s.data(), s.length());
}
inline std::string lp_num(uintlen_t x) {
  return lp_to_std(format("{}"_fmt, x));
}
inline std::vector<uintlen_t> lp_row(const traversal_result_t<> &f,
                                     uintlen_t i) {
  std::vector<uintlen_t> r{};
  for (uintlen_t v : f.range()[i])
    r.push_back(v);
  return r;
}
inline std::string lp_bits(const std::vector<char> &mask) {
  std::string bits{};
  for (char c : mask)
    bits.push_back(c ? '1' : '0');
  return bits;
}

struct lp_prog_t {
  std::vector<std::vector<uintlen_t>> succs{};
  std::vector<std::pair<uintlen_t, uintlen_t>> spans{};
  std::vector<uintlen_t> def_of_site{}, const_of_site{}, value_of_site{};
  std::vector<std::vector<uintlen_t>> args_of_site{};
  std::vector<uintlen_t> class_of_site{};
  std::vector<alias_def_t> adefs{};
  std::vector<uintlen_t> single0{};
  std::vector<uintlen_t> block_of{};
  uintlen_t nv{}, ns{}, nb{};
};

inline lp_prog_t lp_prog() {
  lp_prog_t p{};
  p.nb = lp_nb_v;
  p.nv = lp_nv_v;
  p.ns = lp_ns_v;
  p.succs = {{1}, {2, 6}, {3, 5}, {4}, {2}, {1, 6}, {}};
  p.spans = {{0, 2}, {2, 4}, {4, 6}, {6, 7}, {7, 9}, {9, 10}, {10, 13}};
  p.def_of_site = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, uintlen_t(-1), 10};
  p.const_of_site = {1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1};
  p.value_of_site = {4, 9, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
  p.args_of_site = {{},     {},  {0}, {2, 1}, {2, 0}, {3}, {4, 5},
                    {6, 1}, {7}, {0}, {3, 9}, {10},   {}};
  p.class_of_site = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 2};
  p.block_of = {0, 0, 1, 1, 2, 2, 3, 4, 4, 5, 6, 6, 6};
  p.adefs = {alias_def_t{2, alias_copy_v, 0, {}},
             alias_def_t{3, alias_other_v, 0, {}},
             alias_def_t{5, alias_copy_v, 3, {}},
             alias_def_t{7, alias_other_v, 0, {}},
             alias_def_t{8, alias_copy_v, 7, {}},
             alias_def_t{9, alias_copy_v, 0, {}},
             alias_def_t{10, alias_phi_v, 0, {3, 9}}};
  p.single0.assign(p.nv, uintlen_t(-1));
  p.single0[0] = 7;
  return p;
}

struct lp_analysis_t {
  lp_prog_t p{};
  traversal_result_t<> g{}, preds{}, domf{};
  std::vector<uintlen_t> idoms{};
  std::vector<uintlen_t> dfs_begin{}, dfs_end{}, dfs_parent{};
  uintlen_t timer{};
  std::vector<uintlen_t> tree_edges{}, back_edges{}, cross_edges{},
      forward_edges{}, back_pairs{};
  census_t cen{};
  std::vector<char> live_all{}, live_io{}, live_phi{}, live_mem{}, live_v6{};
  std::vector<char> region_inner{}, region_outer{}, defs_inner{}, defs_outer{};
  std::vector<uintlen_t> inner_members{}, outer_members{};
  std::vector<uintlen_t> inner_row{}, nest_row{}, headers{};
  std::vector<uintlen_t> single{};
};

inline bool lp_dominates(const std::vector<uintlen_t> &idom, uintlen_t x,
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

inline std::vector<uintlen_t> lp_loop_members(const traversal_result_t<> &g,
                                              const traversal_result_t<> &preds,
                                              uintlen_t h, uintlen_t t) {
  std::vector<char> in(g.node_count(), 0);
  in[h] = 1;
  std::vector<uintlen_t> work{};
  if (t != h && t < g.node_count()) {
    in[t] = 1;
    work.push_back(t);
  }
  for (uintlen_t qi = 0; qi < work.size(); ++qi)
    for (uintlen_t pr : preds.get_row_of(work[qi])) {
      if (pr < g.node_count() && !in[pr]) {
        in[pr] = 1;
        work.push_back(pr);
      }
    }
  std::vector<uintlen_t> out{};
  for (uintlen_t b = 0; b < g.node_count(); ++b)
    if (in[b])
      out.push_back(b);
  return out;
}

inline lp_analysis_t lp_analyze() {
  lp_analysis_t a{};
  a.p = lp_prog();
  a.g = make_basic_forest(a.p.succs);
  a.preds = a.g.make_inv();
  a.idoms = calculate_dominators_from_entry(uintlen_t(0), a.g, a.preds);
  a.domf = make_dominator_forest_given_dominators(a.idoms);
  a.dfs_begin.assign(a.g.node_count(), 0);
  a.dfs_end.assign(a.g.node_count(), 0);
  a.dfs_parent.assign(a.g.node_count(), 0);
  std::vector<uintlen_t> visit_order(a.g.node_count());
  for (uintlen_t i = 0; i < a.g.node_count(); ++i)
    visit_order[i] = i;
  a.timer = calculate_depth_first_intervals(
      std::span(a.dfs_begin), std::span(a.dfs_end), std::span(a.dfs_parent),
      a.g, std::span(visit_order),
      [](uintlen_t, uintlen_t, uintlen_t) noexcept {},
      [&](edge_id_t<> e) noexcept { a.tree_edges.push_back(e.index); },
      [&](edge_id_t<> e) noexcept { a.back_edges.push_back(e.index); },
      [&](edge_id_t<> e) noexcept { a.cross_edges.push_back(e.index); },
      [&](edge_id_t<> e) noexcept { a.forward_edges.push_back(e.index); },
      [](uintlen_t, uintlen_t, uintlen_t) noexcept {});
  for (uintlen_t e : a.back_edges) {
    a.back_pairs.push_back(a.g.get_edge_from(e));
    a.back_pairs.push_back(a.g.get_edge_to(e));
  }
  a.cen = calculate_census_tables(a.p.spans, a.p.def_of_site, a.p.const_of_site,
                                  a.p.value_of_site, a.p.nv);
  {
    std::vector<uintlen_t> all_roots{};
    for (uintlen_t s = 0; s < a.p.ns; ++s)
      all_roots.push_back(s);
    a.live_all =
        calculate_live_sites(a.cen.def_site, a.p.args_of_site, all_roots);
    a.live_io = calculate_live_sites(a.cen.def_site, a.p.args_of_site,
                                     std::vector<uintlen_t>{11});
    a.live_phi = calculate_live_sites(a.cen.def_site, a.p.args_of_site,
                                      std::vector<uintlen_t>{10});
    a.live_mem = calculate_live_sites(a.cen.def_site, a.p.args_of_site,
                                      std::vector<uintlen_t>{12});
    std::vector<uintlen_t> v6_roots{};
    for (uintlen_t s = 0; s < a.p.ns; ++s)
      if (a.p.def_of_site[s] == 6)
        v6_roots.push_back(s);
    a.live_v6 =
        calculate_live_sites(a.cen.def_site, a.p.args_of_site, v6_roots);
  }
  a.inner_members = lp_loop_members(a.g, a.preds, 2, 4);
  a.outer_members = lp_loop_members(a.g, a.preds, 1, 5);
  a.region_inner.assign(a.g.node_count(), 0);
  a.region_outer.assign(a.g.node_count(), 0);
  for (uintlen_t b : a.inner_members)
    a.region_inner[b] = 1;
  for (uintlen_t b : a.outer_members)
    a.region_outer[b] = 1;
  a.defs_inner = calculate_defs_in_region_mask(a.cen, a.region_inner);
  a.defs_outer = calculate_defs_in_region_mask(a.cen, a.region_outer);
  a.inner_row = {uintlen_t(-1), 1, 2, 2, 2, 1, uintlen_t(-1)};
  a.nest_row = {0, 1, 2, 2, 2, 1, 0};
  a.headers = calculate_innermost_first_headers(a.inner_row, a.nest_row);
  a.single = a.p.single0;
  resolve_single_ids(a.p.adefs, a.single, a.p.nv, 64);
  return a;
}

struct lp_counts_t {
  uintlen_t checks{}, fails{};
  void add(bool ok) {
    ++checks;
    if (!ok)
      ++fails;
  }
};

inline std::vector<char>
lp_brute_live(const std::vector<uintlen_t> &def_of_var,
              const std::vector<std::vector<uintlen_t>> &args_of_site,
              const std::vector<uintlen_t> &roots) {
  const uintlen_t nv = uintlen_t(def_of_var.size());
  const uintlen_t ns = uintlen_t(args_of_site.size());
  std::vector<char> live(ns, 0);
  std::vector<uintlen_t> stack{};
  for (uintlen_t r : roots)
    if (r < ns && !live[r]) {
      live[r] = 1;
      stack.push_back(r);
    }
  while (!stack.empty()) {
    const uintlen_t s = stack.back();
    stack.pop_back();
    for (uintlen_t v : args_of_site[s]) {
      if (v >= nv)
        continue;
      const uintlen_t d = def_of_var[v];
      if (d != uintlen_t(-1) && d < ns && !live[d]) {
        live[d] = 1;
        stack.push_back(d);
      }
    }
  }
  return live;
}

inline std::vector<uintlen_t>
lp_brute_headers(const std::vector<uintlen_t> &inner,
                 const std::vector<uintlen_t> &nest) {
  const uintlen_t n = uintlen_t(inner.size());
  std::vector<uintlen_t> headers{};
  for (uintlen_t h = 0; h < n; ++h)
    if (h < inner.size() && inner[h] == h)
      headers.push_back(h);
  std::sort(headers.begin(), headers.end(), [&](uintlen_t x, uintlen_t y) {
    const uintlen_t dx = x < nest.size() ? nest[x] : 0;
    const uintlen_t dy = y < nest.size() ? nest[y] : 0;
    if (dx != dy)
      return dx > dy;
    return x < y;
  });
  return headers;
}

inline void lp_fuzz(lp_counts_t &c) {
  uint64_t lcg = agent_b_seed_v;
  for (uintlen_t round = 0; round < 150; ++round) {
    const uintlen_t nb = 2 + uintlen_t(agent_b_lcg(lcg) % 7);
    const uintlen_t nv = 2 + uintlen_t(agent_b_lcg(lcg) % 10);
    std::vector<std::vector<uintlen_t>> succs(nb);
    for (uintlen_t b = 1; b < nb; ++b) {
      const uintlen_t spine = uintlen_t(agent_b_lcg(lcg) % b);
      if (std::find(succs[spine].begin(), succs[spine].end(), b) ==
          succs[spine].end())
        succs[spine].push_back(b);
    }
    const uintlen_t extra = uintlen_t(agent_b_lcg(lcg) % 4);
    for (uintlen_t e = 0; e < extra; ++e) {
      const uintlen_t from = uintlen_t(agent_b_lcg(lcg) % nb);
      const uintlen_t to = uintlen_t(agent_b_lcg(lcg) % nb);
      if (std::find(succs[from].begin(), succs[from].end(), to) ==
          succs[from].end())
        succs[from].push_back(to);
    }
    lp_prog_t p{};
    p.nb = nb;
    p.nv = nv;
    p.succs = succs;
    std::vector<uintlen_t> defs{};
    defs.assign(nv, uintlen_t(-1));
    uintlen_t used = 0;
    std::vector<std::pair<uintlen_t, uintlen_t>> spans{};
    std::vector<uintlen_t> def_of_site{}, const_of_site{}, value_of_site{};
    std::vector<std::vector<uintlen_t>> args_of_site{};
    for (uintlen_t b = 0; b < nb; ++b) {
      const uintlen_t begin = uintlen_t(def_of_site.size());
      const uintlen_t m = uintlen_t(agent_b_lcg(lcg) % 4);
      for (uintlen_t i = 0; i < m; ++i) {
        const uintlen_t roll = uintlen_t(agent_b_lcg(lcg) % 4);
        uintlen_t dst = uintlen_t(-1);
        if (roll != 0 && used < nv) {
          dst = used++;
          defs[dst] = uintlen_t(def_of_site.size());
        }
        def_of_site.push_back(dst);
        const uintlen_t is_const = uintlen_t(agent_b_lcg(lcg) % 3 == 0);
        const_of_site.push_back(is_const && dst != uintlen_t(-1) ? 1 : 0);
        value_of_site.push_back(agent_b_lcg(lcg) % 50);
        std::vector<uintlen_t> args{};
        const uintlen_t na = uintlen_t(agent_b_lcg(lcg) % 4);
        for (uintlen_t k = 0; k < na; ++k) {
          const uintlen_t roll2 = uintlen_t(agent_b_lcg(lcg) % 6);
          args.push_back(roll2 == 0 ? uintlen_t(-1)
                                    : uintlen_t(agent_b_lcg(lcg) % (nv + 2)));
        }
        args_of_site.push_back(args);
      }
      spans.push_back({begin, uintlen_t(def_of_site.size())});
    }
    p.ns = uintlen_t(def_of_site.size());
    p.spans = spans;
    p.def_of_site = def_of_site;
    p.const_of_site = const_of_site;
    p.value_of_site = value_of_site;
    p.args_of_site = args_of_site;
    const census_t cen = calculate_census_tables(
        p.spans, p.def_of_site, p.const_of_site, p.value_of_site, p.nv);
    {
      census_t want{};
      want.def_site.assign(nv, uintlen_t(-1));
      want.def_block.assign(nv, uintlen_t(-1));
      want.const_mask.assign(nv, 0);
      want.const_value.assign(nv, 0);
      for (uintlen_t b = 0; b < nb; ++b)
        for (uintlen_t i = spans[b].first; i < spans[b].second && i < p.ns;
             ++i) {
          const uintlen_t d = def_of_site[i];
          if (d >= nv)
            continue;
          want.def_site[d] = i;
          want.def_block[d] = b;
          want.const_mask[d] = const_of_site[i];
          want.const_value[d] = value_of_site[i];
        }
      c.add(cen.def_site == want.def_site);
      c.add(cen.def_block == want.def_block);
      c.add(cen.const_mask == want.const_mask);
      c.add(cen.const_value == want.const_value);
    }
    for (uintlen_t pol = 0; pol < 3; ++pol) {
      std::vector<uintlen_t> roots{};
      const uintlen_t nr = uintlen_t(agent_b_lcg(lcg) % (p.ns + 1));
      for (uintlen_t i = 0; i < nr; ++i)
        roots.push_back(uintlen_t(agent_b_lcg(lcg) % (p.ns + 2)));
      const std::vector<char> lib =
          calculate_live_sites(cen.def_site, args_of_site, roots);
      const std::vector<char> brute =
          lp_brute_live(cen.def_site, args_of_site, roots);
      c.add(lib == brute);
      const std::vector<char> again =
          calculate_live_sites(cen.def_site, args_of_site, roots);
      c.add(lib == again);
    }
    for (uintlen_t rr = 0; rr < 2; ++rr) {
      std::vector<char> region(nb, 0);
      for (uintlen_t b = 0; b < nb; ++b)
        region[b] = char(agent_b_lcg(lcg) % 2);
      const std::vector<char> mask = calculate_defs_in_region_mask(cen, region);
      std::vector<char> want(nv, 0);
      for (uintlen_t v = 0; v < nv; ++v) {
        const uintlen_t b = cen.def_block[v];
        if (b != uintlen_t(-1) && b < nb && region[b])
          want[v] = 1;
      }
      c.add(mask == want);
    }
    for (uintlen_t rr = 0; rr < 2; ++rr) {
      const uintlen_t n = nb;
      std::vector<uintlen_t> inner(n), nest(n);
      for (uintlen_t b = 0; b < n; ++b) {
        const uintlen_t roll = uintlen_t(agent_b_lcg(lcg) % 3);
        inner[b] =
            roll == 0 ? uintlen_t(-1) : uintlen_t(agent_b_lcg(lcg) % (n + 1));
        nest[b] = uintlen_t(agent_b_lcg(lcg) % 4);
      }
      const uintlen_t nh = 1 + uintlen_t(agent_b_lcg(lcg) % n);
      for (uintlen_t b = 0; b < n && b < nh; ++b)
        inner[b] = b;
      const std::vector<uintlen_t> lib =
          calculate_innermost_first_headers(inner, nest);
      const std::vector<uintlen_t> brute = lp_brute_headers(inner, nest);
      c.add(lib == brute);
    }
    {
      const uintlen_t nav = 2 + uintlen_t(agent_b_lcg(lcg) % 10);
      std::vector<alias_def_t> defs2{};
      std::vector<uintlen_t> single(nav, uintlen_t(-1));
      for (uintlen_t v = 0; v < nav; ++v)
        if (agent_b_lcg(lcg) % 3 == 0)
          single[v] = 1 + agent_b_lcg(lcg) % 5;
      const uintlen_t nd = 1 + uintlen_t(agent_b_lcg(lcg) % 12);
      for (uintlen_t i = 0; i < nd; ++i) {
        const uintlen_t var = uintlen_t(agent_b_lcg(lcg) % nav);
        const uintlen_t roll = uintlen_t(agent_b_lcg(lcg) % 6);
        alias_def_t d{};
        d.var = var;
        if (roll < 3) {
          d.kind = alias_other_v;
        } else if (roll < 5) {
          d.kind = alias_copy_v;
          d.src = uintlen_t(agent_b_lcg(lcg) % nav);
        } else {
          d.kind = alias_phi_v;
          const uintlen_t na = uintlen_t(agent_b_lcg(lcg) % 4);
          for (uintlen_t k = 0; k < na; ++k)
            d.args.push_back(uintlen_t(agent_b_lcg(lcg) % (nav + 2)));
        }
        defs2.push_back(d);
      }
      std::vector<uintlen_t> lib = single;
      resolve_single_ids(defs2, lib, nav, 64);
      std::vector<uintlen_t> mine = single;
      bool grew = true;
      for (uintlen_t guard = 0; grew && guard < 64; ++guard) {
        grew = false;
        for (const alias_def_t &d : defs2) {
          if (d.var >= nav)
            continue;
          if (d.kind == alias_copy_v) {
            if (d.src < nav && mine[d.var] != mine[d.src]) {
              mine[d.var] = mine[d.src];
              grew = true;
            }
          } else if (d.kind == alias_phi_v) {
            bool ok = !d.args.empty();
            uintlen_t want = uintlen_t(-1);
            for (uintlen_t k = 0; k < d.args.size() && ok; ++k) {
              const uintlen_t ar = d.args[k];
              if (ar >= nav || mine[ar] == uintlen_t(-1)) {
                ok = false;
                break;
              }
              if (k == 0)
                want = mine[ar];
              else
                ok &= (mine[ar] == want);
            }
            want = ok ? want : uintlen_t(-1);
            if (mine[d.var] != want) {
              mine[d.var] = want;
              grew = true;
            }
          }
        }
      }
      c.add(lib == mine);
      const bool quiet = !grew;
      if (quiet) {
        for (const alias_def_t &d : defs2) {
          if (d.var >= nav)
            continue;
          if (d.kind == alias_copy_v) {
            if (d.src < nav)
              c.add(lib[d.var] == lib[d.src]);
          } else if (d.kind == alias_phi_v) {
            bool ok = !d.args.empty();
            uintlen_t want = uintlen_t(-1);
            for (uintlen_t k = 0; k < d.args.size() && ok; ++k) {
              const uintlen_t ar = d.args[k];
              if (ar >= nav || lib[ar] == uintlen_t(-1)) {
                ok = false;
                break;
              }
              if (k == 0)
                want = lib[ar];
              else
                ok &= (lib[ar] == want);
            }
            want = ok ? want : uintlen_t(-1);
            c.add(lib[d.var] == want);
          }
        }
      }
    }
  }
}

inline int run_livepulse() {
  agent_b_factlog_t log{"livepulse"};
  const lp_analysis_t a = lp_analyze();
  log.fact("the program: 7 blocks, 9 CFG edges, 13 sites, 11 vars",
           a.g.node_count() == lp_nb_v && a.g.edge_count() == 9 &&
               a.p.ns == lp_ns_v && a.p.nv == lp_nv_v && a.g.is_graph());
  log.fact("DFS classes: 6 tree / 2 back / 0 cross / 1 forward arcs",
           a.tree_edges.size() == 6 && a.back_edges.size() == 2 &&
               a.cross_edges.size() == 0 && a.forward_edges.size() == 1);
  log.fact("b1->b6 is the forward arc (b6 sits inside b1's subtree via b2->b5)",
           a.forward_edges.size() == 1 &&
               a.g.get_edge_from(a.forward_edges[0]) == 1 &&
               a.g.get_edge_to(a.forward_edges[0]) == 6);
  log.fact("the back edges are b4->b2 and b5->b1 (the two loop closures)",
           a.back_pairs == std::vector<uintlen_t>{4, 2, 5, 1});
  log.fact("idoms are [0,0,1,2,3,2,1] (hand derived)",
           a.idoms == std::vector<uintlen_t>{0, 0, 1, 2, 3, 2, 1});
  log.fact("dom rows: kids[0]={1} kids[1]={2,6} kids[2]={3,5} kids[3]={4}",
           lp_row(a.domf, 0) == std::vector<uintlen_t>{1} &&
               lp_row(a.domf, 1) == std::vector<uintlen_t>{2, 6} &&
               lp_row(a.domf, 2) == std::vector<uintlen_t>{3, 5} &&
               lp_row(a.domf, 3) == std::vector<uintlen_t>{4} &&
               lp_row(a.domf, 4).empty() && lp_row(a.domf, 5).empty() &&
               lp_row(a.domf, 6).empty());
  log.fact(
      "the loops: inner {b2,b3,b4} from b4->b2, outer {b1..b5} from b5->b1",
      a.inner_members == std::vector<uintlen_t>{2, 3, 4} &&
          a.outer_members == std::vector<uintlen_t>{1, 2, 3, 4, 5});
  {
    bool dom_ok = true;
    for (uintlen_t m : a.inner_members)
      dom_ok = dom_ok && lp_dominates(a.idoms, 2, m);
    for (uintlen_t m : a.outer_members)
      dom_ok = dom_ok && lp_dominates(a.idoms, 1, m);
    log.fact("every loop member's idom chain passes through its header",
             dom_ok);
  }
  log.fact("census def_site: v10 answers s12, not s10 (LAST def wins)",
           a.cen.def_site ==
               std::vector<uintlen_t>{0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 12});
  log.fact("census def_block: [b0,b0,b1,b1,b2,b2,b3,b4,b4,b5,b6]",
           a.cen.def_block ==
               std::vector<uintlen_t>{0, 0, 1, 1, 2, 2, 3, 4, 4, 5, 6});
  log.fact(
      "census consts: v0=4, v1=9, v10=0 (the store); the other 8 not const",
      a.cen.const_mask == std::vector<char>{1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1} &&
          a.cen.const_value[0] == 4 && a.cen.const_value[1] == 9 &&
          a.cen.const_value[10] == 0);
  log.fact("policy ALL (every site observable): all 13 sites live",
           lp_bits(a.live_all) == std::string(13, '1'));
  {
    std::vector<char> want(13, 0);
    want[11] = 1;
    want[12] = 1;
    log.fact("policy IO (the print): live = {s11, s12}; the other 11 die",
             a.live_io == want && lp_bits(a.live_io).find('1') == 11);
    log.fact("the redefinition v10=0 AFTER the print orphans the whole chain:"
             " s10 (the phi) is invisible to the last-def census",
             a.cen.def_site[10] == 12 && a.live_io[10] == 0 &&
                 a.live_io[3] == 0 && a.live_io[9] == 0);
  }
  {
    std::vector<char> want(13, 0);
    want[0] = want[1] = want[2] = want[3] = want[9] = want[10] = 1;
    log.fact("policy PHI (watch s10): live = {s0,s1,s2,s3,s9,s10}, 7 dead",
             a.live_phi == want);
    log.fact("the inner-loop body s4..s8 dies under the phi probe",
             a.live_phi[4] == 0 && a.live_phi[5] == 0 && a.live_phi[6] == 0 &&
                 a.live_phi[7] == 0 && a.live_phi[8] == 0);
  }
  {
    std::vector<char> want(13, 0);
    want[12] = 1;
    log.fact("policy MEM (the store only): live = {s12}, 12 dead",
             a.live_mem == want);
  }
  {
    std::vector<char> want(13, 0);
    want[0] = want[1] = want[2] = want[3] = want[4] = want[5] = want[6] = 1;
    log.fact("policy v6 (watch the definer of v6): live = {s0..s6}, 6 dead",
             a.live_v6 == want);
    log.fact(
        "the reaction table: 13 / 2 / 6 / 1 / 7 live per policy",
        uintlen_t(std::count(a.live_all.begin(), a.live_all.end(), 1)) == 13 &&
            uintlen_t(std::count(a.live_io.begin(), a.live_io.end(), 1)) == 2 &&
            uintlen_t(std::count(a.live_phi.begin(), a.live_phi.end(), 1)) ==
                6 &&
            uintlen_t(std::count(a.live_mem.begin(), a.live_mem.end(), 1)) ==
                1 &&
            uintlen_t(std::count(a.live_v6.begin(), a.live_v6.end(), 1)) == 7);
  }
  log.fact("region {b2,b3,b4}: the vars defined inside are v4,v5,v6,v7,v8",
           a.defs_inner == std::vector<char>{0, 0, 0, 0, 1, 1, 1, 1, 1, 0, 0});
  log.fact("region {b1..b5}: adds v2,v3,v9 -- but NOT v10 (its last def"
           " sits in b6)",
           a.defs_outer == std::vector<char>{0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 0});
  log.fact("innermost-first headers answer [b2, b1] (depth 2 before 1)",
           a.headers == std::vector<uintlen_t>{2, 1});
  log.fact("the header walk reads inner[b]==b for b1,b2 and none_v elsewhere",
           a.inner_row == std::vector<uintlen_t>{uintlen_t(-1), 1, 2, 2, 2, 1,
                                                 uintlen_t(-1)});
  log.fact("allocation 7 rides the copy chain: single[v2]=single[v9]=7",
           a.single[2] == 7 && a.single[9] == 7 && a.single[0] == 7);
  log.fact("arithmetic breaks the chain: v3 (v2+v1) answers none",
           a.single[3] == uintlen_t(-1));
  log.fact("a copy of an unproven var stays none: v5=cp v3, v8=cp v7",
           a.single[5] == uintlen_t(-1) && a.single[8] == uintlen_t(-1));
  log.fact("the mixed phi fails closed: v10=phi(v3,v9) answers none"
           " (one obscure arg kills it)",
           a.single[10] == uintlen_t(-1) && a.single[3] == uintlen_t(-1) &&
               a.single[9] == 7);
  {
    const std::vector<uintlen_t> again = a.cen.def_site;
    std::vector<uintlen_t> all_roots{};
    for (uintlen_t s = 0; s < a.p.ns; ++s)
      all_roots.push_back(s);
    const std::vector<char> l1 =
        calculate_live_sites(a.cen.def_site, a.p.args_of_site, all_roots);
    const std::vector<char> l2 =
        calculate_live_sites(a.cen.def_site, a.p.args_of_site, all_roots);
    log.fact("mark-sweep is a pure function of its three tables"
             " (two runs identical)",
             l1 == l2 && again == a.cen.def_site);
  }
  std::string frame{};
  bool frames_ok = true;
  for (uintlen_t f = 0; f <= lp_frames_v; ++f) {
    tui_livepulse_frame(f, frame);
    frames_ok = frames_ok && agent_b_csi_clean(frame);
  }
  log.fact("all TUI frames render CSI-clean at 24 lines x 80 columns",
           frames_ok);
  lp_counts_t fuzz{};
  lp_fuzz(fuzz);
  agent_b_fuzz_report("livepulse", fuzz.checks, fuzz.fails);
  const bool ok = log.finish() && fuzz.fails == 0;
  return ok ? 0 : 1;
}

inline std::string lp_site_str(const lp_prog_t &p, uintlen_t s) {
  const uintlen_t d = p.def_of_site[s];
  if (p.class_of_site[s] == 1)
    return lp_to_std(format("s{:<2} print v{}"_fmt, s,
                            p.args_of_site[s].empty() ? uintlen_t(0)
                                                      : p.args_of_site[s][0]));
  if (d == uintlen_t(-1))
    return lp_to_std(format("s{:<2} (no def)"_fmt, s));
  std::string rhs{};
  if (p.const_of_site[s])
    rhs = lp_to_std(format("K{}"_fmt, p.value_of_site[s]));
  else if (s == 10)
    rhs = "phi(v3,v9)<-(1,5)";
  else if (p.args_of_site[s].size() == 2)
    rhs = lp_to_std(
        format("(v{}+v{})"_fmt, p.args_of_site[s][0], p.args_of_site[s][1]));
  else if (p.args_of_site[s].size() == 1)
    rhs = lp_to_std(format("cp v{}"_fmt, p.args_of_site[s][0]));
  else
    rhs = "?";
  std::string tail{};
  if (p.class_of_site[s] == 2)
    tail = " [store]";
  return lp_to_std(format("s{:<2} v{}={}"_fmt, s, d, lp_dview(rhs))) + tail;
}

inline void tui_livepulse_frame(uintlen_t frame, std::string &out) {
  if (frame >= lp_frames_v)
    frame = lp_frames_v - 1;
  const lp_analysis_t a = lp_analyze();
  std::vector<std::string> lines{};
  lines.push_back("+-----------------------------------------------------------"
                  "-------------------+");
  lines.push_back(lp_to_std(format(
      " livepulse [ frame {:>2} / {:>2} ]  probes -> mark-sweep -> census -> regions"_fmt,
      frame + 1, lp_frames_v)));
  lines.push_back("+-----------------------------------------------------------"
                  "-------------------+");
  if (frame == 0) {
    lines.push_back(" the program (13 sites; [store]/print are observable):");
    for (uintlen_t b = 0; b < lp_nb_v; ++b) {
      std::string row = lp_to_std(format("  b{} |"_fmt, b));
      for (uintlen_t s = a.p.spans[b].first; s < a.p.spans[b].second; ++s) {
        const std::string t = lp_site_str(a.p, s) + ";";
        if (row.size() + t.size() + 1 > 78 && row.size() > 7) {
          lines.push_back(row);
          row.assign(7, ' ');
        }
        row.push_back(' ');
        row += t;
      }
      lines.push_back(row);
    }
    lines.push_back("");
    lines.push_back(" nested loops: b4->b2 (inner), b5->b1 (outer); the");
    lines.push_back(" site stream is block-ordered -- the census face.");
    lines.push_back(" next: the census tables");
  } else if (frame == 1) {
    lines.push_back(" the census (ONE pass, LAST def wins):");
    lines.push_back(lp_to_std(format(
        "  def_site  : {}"_fmt, std::span<const uintlen_t>(a.cen.def_site))));
    lines.push_back(lp_to_std(format(
        "  def_block : {}"_fmt, std::span<const uintlen_t>(a.cen.def_block))));
    lines.push_back(lp_to_std(
        format("  const bits: {}"_fmt, lp_dview(lp_bits(a.cen.const_mask)))));
    lines.push_back(
        lp_to_std(format("  value row : {}"_fmt,
                         std::span<const uintlen_t>(a.cen.const_value))));
    lines.push_back("");
    lines.push_back(" v10 is written TWICE (s10 the phi, s12 the store):");
    lines.push_back(" the census answers def_site[v10]=s12 -- the s10 row");
    lines.push_back(" is invisible to every downstream mask. The print's");
    lines.push_back(" true feeding chain hides behind that choice.");
    lines.push_back("");
    lines.push_back(" const row: v0=4, v1=9, v10=0 (the store's constant).");
    lines.push_back(" next: the first probe");
  } else if (frame == 2) {
    lines.push_back(" probe ALL -- every site observable (roots = 13):");
    lines.push_back(lp_to_std(
        format("  live bits: {}"_fmt, lp_dview(lp_bits(a.live_all)))));
    lines.push_back("  everything is live: 13 of 13 sites.");
    lines.push_back("");
    lines.push_back(" the engine: calculate_live_sites walks the def/use");
    lines.push_back(" bipartite graph on a dedup worklist -- a site is live");
    lines.push_back(" iff it is a root or transitively feeds one; popping a");
    lines.push_back(" live site marks the DEFINER of each operand var");
    lines.push_back(" (def_of_var = the census's def_site row). The fixpoint");
    lines.push_back(" is order-independent: the mask is a pure function of");
    lines.push_back(" the three tables -- the DCE spine's own claim.");
    lines.push_back("");
    lines.push_back(" next: shrink the observability, watch the reaction");
  } else if (frame == 3) {
    lines.push_back(" probe IO -- only the print (roots = {s11}):");
    lines.push_back(
        lp_to_std(format("  live bits: {}"_fmt, lp_dview(lp_bits(a.live_io)))));
    lines.push_back("  2 live, 11 dead: the whole computation chain dies.");
    lines.push_back("");
    lines.push_back(" why: print v10 asks def_of_var[v10]; the census");
    lines.push_back(" answered s12 (the LAST def -- the store that runs");
    lines.push_back(" AFTER the print). The bipartite model is var-granular");
    lines.push_back(" and position-blind: the true feeding def s10 (the");
    lines.push_back(" phi) never enters the walk, and with it die s0..s10.");
    lines.push_back("");
    lines.push_back(" the redefinition made the program's whole arithmetic");
    lines.push_back(" unobservable under the last-def discipline.");
    lines.push_back(" next: a probe that resurrects it");
  } else if (frame == 4) {
    lines.push_back(" probe PHI -- watch the merge itself (roots = {s10}):");
    lines.push_back(lp_to_std(
        format("  live bits: {}"_fmt, lp_dview(lp_bits(a.live_phi)))));
    lines.push_back("  6 live: s10, s3, s9, s2, s1, s0. 7 dead.");
    lines.push_back("");
    lines.push_back(" the phi's incoming map is (v3 from b1, v9 from b5)");
    lines.push_back(" -- NOTHING from the inner loop. Watching the merge");
    lines.push_back(" proves the inner body s4..s8 feeds nothing it reads:");
    lines.push_back(" the whole inner loop is dead code under this probe.");
    lines.push_back("");
    lines.push_back(" (the print/store stay dead too -- no root reaches");
    lines.push_back(" them; mark-sweep never marks sideways.)");
    lines.push_back(" next: the remaining probes + the reaction table");
  } else if (frame == 5) {
    lines.push_back(" probe MEM (roots = {s12}) and probe v6 (roots = {s6}):");
    lines.push_back(lp_to_std(format("  MEM live : {}  (1 live, 12 dead)"_fmt,
                                     lp_dview(lp_bits(a.live_mem)))));
    lines.push_back(lp_to_std(format("  v6  live : {}  (7 live: s0..s6)"_fmt,
                                     lp_dview(lp_bits(a.live_v6)))));
    lines.push_back("");
    lines.push_back(" the reaction table -- same tables, five policies:");
    lines.push_back("  policy    roots        live");
    lines.push_back("  ALL       all 13        13");
    lines.push_back("  IO        {s11}          2   <- last-def cut");
    lines.push_back("  PHI       {s10}          6   <- inner loop dead");
    lines.push_back("  MEM       {s12}          1");
    lines.push_back("  v6        {s6}           7");
    lines.push_back("");
    lines.push_back(" no re-analysis needed between probes: the three");
    lines.push_back(" tables never changed -- only the roots did.");
    lines.push_back(" next: the region views over the same census");
  } else if (frame == 6) {
    lines.push_back(" the loops, from the graph families (no hardcoding):");
    lines.push_back(lp_to_std(format("  back edges: b{}->b{} , b{}->b{}"_fmt,
                                     a.back_pairs[0], a.back_pairs[1],
                                     a.back_pairs[2], a.back_pairs[3])));
    lines.push_back(
        lp_to_std(format("  inner members {}  outer members {}"_fmt,
                         std::span<const uintlen_t>(a.inner_members),
                         std::span<const uintlen_t>(a.outer_members))));
    lines.push_back("");
    lines.push_back(" calculate_defs_in_region_mask over each block mask:");
    lines.push_back(lp_to_std(format("  inner {{b2,b3,b4}} : {}"_fmt,
                                     lp_dview(lp_bits(a.defs_inner)))));
    lines.push_back(lp_to_std(format("  outer {{b1..b5}}  : {}"_fmt,
                                     lp_dview(lp_bits(a.defs_outer)))));
    lines.push_back("");
    lines.push_back(" v9 IS region-defined (its def sits in b5); v10 is");
    lines.push_back(" NOT -- the last-def rule moved v10's def_block to b6,");
    lines.push_back(" outside the loop it merges inside of.");
    lines.push_back(" every member is dominated by its header (idom walk).");
    lines.push_back(" next: the loop-nest order");
  } else if (frame == 7) {
    lines.push_back(" the nest order every loop pass opens with:");
    lines.push_back(lp_to_std(format("  inner row : {}"_fmt,
                                     std::span<const uintlen_t>(a.inner_row))));
    lines.push_back(lp_to_std(format("  nest row  : {}"_fmt,
                                     std::span<const uintlen_t>(a.nest_row))));
    lines.push_back(lp_to_std(format("  headers, innermost first: {}"_fmt,
                                     std::span<const uintlen_t>(a.headers))));
    lines.push_back("");
    lines.push_back(" b2 (depth 2) precedes b1 (depth 1): the stable sort");
    lines.push_back(" is (depth desc, id asc) -- the retired exchange sort");
    lines.push_back(" broke the tie order (the s70c counterexample), and");
    lines.push_back(" this is the O(H log H) face that fixed it.");
    lines.push_back("");
    lines.push_back(" licm/unroll/rotate walks used to re-roll this pair");
    lines.push_back(" five times; census.hpp states it once.");
    lines.push_back(" next: allocation identity across the copies");
  } else if (frame == 8) {
    lines.push_back(" alias: which vars provably hold THE one allocation 7?");
    lines.push_back("  seed single[v0]=7; the defs, in code order:");
    lines.push_back("   v2 = cp v0   -> 7      v3 = v2+v1    -> none (arith)");
    lines.push_back("   v5 = cp v3   -> none  v7 = v6+v1    -> none");
    lines.push_back("   v8 = cp v7   -> none  v9 = cp v0    -> 7");
    lines.push_back("   v10 = phi(v3, v9) -> none (one obscure arg)");
    lines.push_back("");
    {
      std::string yes = "  carries 7 :";
      std::string no = "  none      :";
      for (uintlen_t v = 0; v < a.p.nv; ++v) {
        if (a.single[v] == 7)
          yes += lp_to_std(format(" v{}"_fmt, v));
        else if (a.single[v] == uintlen_t(-1))
          no += lp_to_std(format(" v{}"_fmt, v));
      }
      lines.push_back(yes);
      lines.push_back(no);
    }
    lines.push_back("");
    lines.push_back(" the copy chain {v0, v2, v9} carries the id; arithmetic");
    lines.push_back(" breaks it; the phi fails closed -- an absent-or-");
    lines.push_back(" disagreeing argument answers none even though v9");
    lines.push_back(" alone is proven. Fail-closed IS the right posture.");
    lines.push_back(" next: the recap");
  } else {
    lines.push_back(" livepulse recap:");
    lines.push_back("  [1] program    7 blocks, 13 sites, 2 nested loops");
    lines.push_back("  [2] census     last-def-wins; v10's def moved to b6");
    lines.push_back("  [3] probes     ALL 13 / IO 2 / PHI 6 / MEM 1 / v6 7");
    lines.push_back("  [4] regions    inner {v4..v8}, outer {v2..v9}");
    lines.push_back("  [5] nest order [b2, b1] -- innermost first");
    lines.push_back("  [6] alias      {v0, v2, v9} carry allocation 7");
    lines.push_back("");
    lines.push_back(" graph families driven:");
    lines.push_back("  csr / search_depth_first / dom_dominators / dom_forest");
    lines.push_back(" opt families driven:");
    lines.push_back("  mark (calculate_live_sites) / census (3 faces) /");
    lines.push_back("  alias (resolve_single_ids)");
    lines.push_back("");
    lines.push_back(" self-fuzz: 150 random IRs; mark vs a plain-stack BFS,");
    lines.push_back(" census vs the naive rebuild, regions vs direct loops,");
    lines.push_back(" headers vs the spec sort, alias vs its fixpoint rules.");
  }
  lines.push_back("+-----------------------------------------------------------"
                  "-------------------+");
  agent_b_render(out, lines);
}
} // namespace livepulse_ns
using livepulse_ns::run_livepulse;
using livepulse_ns::tui_livepulse_frame;
} // namespace mjz::graph_ns::test_ns

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : int
// run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) with _ being / -- the
// cmake wrapper ( the generated tus/<slug>.cpp ) calls this face over
// this program 's own run entry ( the historical spelling stays ) .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int run_test_graph_users_tui_comp_agent_b_usage_livepulse(int argc,
                                                                 char **argv) {
  (void)argc;
  (void)argv;
  return run_livepulse();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_TUI_COMP_agent_b_livepulse_FILE_
