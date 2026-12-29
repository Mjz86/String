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
#ifndef MJZ_TUI_COMP_agent_h_openoutcry_FILE_
#define MJZ_TUI_COMP_agent_h_openoutcry_FILE_
#include "../../../../../byte_str/formatting/format.hpp"
#include "../../../../opt/flow.hpp"
#include "../../../../opt/matching.hpp"
#include "agent_h_bits_.hpp"

namespace mjz::graph_ns::test_ns {
using namespace mjz;
using namespace mjz::graph_ns;
using namespace mjz::graph_ns::opt_ns;

inline std::vector<std::vector<uintlen_t>> openoutcry_book_() noexcept {
  return {{0, 1}, {0}, {2, 3}, {2}};
}

inline uintlen_t
openoutcry_brute_bipartite_(const std::vector<std::vector<uintlen_t>> &rows,
                            uintlen_t right_count, uintlen_t l,
                            std::vector<char> &used_right) noexcept {
  if (l == uintlen_t(rows.size()))
    return 0;
  uintlen_t best =
      openoutcry_brute_bipartite_(rows, right_count, l + 1, used_right);
  for (const auto &r : rows[l]) {
    const uintlen_t rr = uintlen_t(r);
    if (rr >= right_count || used_right[rr])
      continue;
    used_right[rr] = 1;
    const uintlen_t got =
        1 + openoutcry_brute_bipartite_(rows, right_count, l + 1, used_right);
    used_right[rr] = 0;
    best = got > best ? got : best;
  }
  return best;
}

inline uintlen_t
openoutcry_brute_matching_(const std::vector<std::vector<char>> &adj,
                           uintlen_t v, std::vector<char> &used) noexcept {
  const uintlen_t n = uintlen_t(adj.size());
  while (v < n && used[v])
    ++v;
  if (v == n)
    return 0;
  uintlen_t best = openoutcry_brute_matching_(adj, v + 1, used);
  for (uintlen_t u = v + 1; u < n; ++u) {
    if (!adj[v][u] || used[u])
      continue;
    used[v] = used[u] = 1;
    const uintlen_t got = 1 + openoutcry_brute_matching_(adj, v + 1, used);
    used[v] = used[u] = 0;
    best = got > best ? got : best;
  }
  return best;
}

inline uintlen_t
openoutcry_ff_brute_(std::vector<std::vector<std::uint64_t>> &cap, uintlen_t s,
                     uintlen_t t) noexcept {
  const uintlen_t n = uintlen_t(cap.size());
  uintlen_t total = 0;
  for (;;) {
    std::vector<std::int64_t> par(n, -1);
    std::vector<uintlen_t> stack{s};
    par[s] = std::int64_t(s);
    while (!stack.empty() && par[t] < 0) {
      const uintlen_t u = stack.back();
      stack.pop_back();
      for (uintlen_t v = 0; v < n; ++v)
        if (par[v] < 0 && cap[u][v] > 0) {
          par[v] = std::int64_t(u);
          stack.push_back(v);
        }
    }
    if (par[t] < 0)
      break;
    std::uint64_t bottleneck = ~std::uint64_t(0);
    for (uintlen_t v = t; v != s; v = uintlen_t(par[v]))
      bottleneck = std::min(bottleneck, cap[uintlen_t(par[v])][v]);
    for (uintlen_t v = t; v != s; v = uintlen_t(par[v])) {
      cap[uintlen_t(par[v])][v] -= bottleneck;
      cap[v][uintlen_t(par[v])] += bottleneck;
    }
    total += uintlen_t(bottleneck);
  }
  return total;
}

struct openoutcry_mcf_t_ {
  std::uint64_t flow{};
  std::int64_t cost{};
};

inline openoutcry_mcf_t_
openoutcry_ssp_brute_(const std::vector<std::vector<std::uint64_t>> &rcap,
                      const std::vector<std::vector<std::int64_t>> &cost,
                      uintlen_t s, uintlen_t t, std::uint64_t limit) noexcept {
  const uintlen_t n = uintlen_t(rcap.size());
  std::vector<std::vector<std::uint64_t>> rc = rcap;
  std::vector<std::vector<std::int64_t>> co = cost;
  for (uintlen_t u = 0; u < n; ++u)
    for (uintlen_t v = 0; v < n; ++v)
      if (rc[u][v] > 0 && rc[v][u] == 0)
        co[v][u] = -cost[u][v];
  openoutcry_mcf_t_ ret{0, 0};
  for (;;) {
    if (ret.flow >= limit)
      break;
    const std::int64_t INF = (std::int64_t(1) << 60);
    std::vector<std::int64_t> dist(n, INF);
    std::vector<uintlen_t> par(n, none_v);
    dist[s] = 0;
    for (uintlen_t round = 0; round <= n; ++round) {
      bool changed = false;
      for (uintlen_t u = 0; u < n; ++u) {
        if (dist[u] >= INF)
          continue;
        for (uintlen_t v = 0; v < n; ++v) {
          if (rc[u][v] > 0 && dist[u] + co[u][v] < dist[v]) {
            dist[v] = dist[u] + co[u][v];
            par[v] = u;
            changed = true;
          }
        }
      }
      if (!changed)
        break;
    }
    if (dist[t] >= INF)
      break;
    std::uint64_t bottleneck = ~std::uint64_t(0);
    for (uintlen_t v = t; v != s; v = par[v])
      bottleneck = std::min(bottleneck, rc[par[v]][v]);
    bottleneck = std::min(bottleneck, limit - ret.flow);
    for (uintlen_t v = t; v != s; v = par[v]) {
      rc[par[v]][v] -= bottleneck;
      rc[v][par[v]] += bottleneck;
    }
    ret.flow += bottleneck;
    ret.cost += std::int64_t(bottleneck) * dist[t];
  }
  return ret;
}

inline int run_openoutcry() noexcept {
  static const char proj[] = "openoutcry";
  uintlen_t pass = 0, fail = 0;
  std::uint64_t fz = 0, fz_fail = 0;
  const uintlen_t N = none_v;

  const auto rows = openoutcry_book_();
  std::vector<std::pair<uintlen_t, uintlen_t>> hk_stream{}, kuhn_stream{};
  const auto hk = calculate_maximum_bipartite_matching_events(
      4, 4, [&](uintlen_t l, uintlen_t k) noexcept { return rows[l][k]; },
      [&](uintlen_t l) noexcept { return uintlen_t(rows[l].size()); },
      [&](uintlen_t l, uintlen_t r) noexcept { hk_stream.push_back({l, r}); });
  const auto kuhn = calculate_maximum_bipartite_matching_kuhn_events(
      4, 4, [&](uintlen_t l, uintlen_t k) noexcept { return rows[l][k]; },
      [&](uintlen_t l) noexcept { return uintlen_t(rows[l].size()); },
      [&](uintlen_t l, uintlen_t r) noexcept {
        kuhn_stream.push_back({l, r});
      });

  agent_h_fact_(proj, hk.size == 4, "hopcroft-karp clears all four desks", pass,
                fail);
  agent_h_fact_(proj, kuhn.size == hk.size, "kuhn's engine agrees on the size",
                pass, fail);
  agent_h_fact_(proj,
                hk.right_of_left[0] == 1 && hk.right_of_left[1] == 0 &&
                    hk.right_of_left[2] == 3 && hk.right_of_left[3] == 2,
                "the book's maximum matching is unique", pass, fail);
  agent_h_fact_(proj, kuhn.right_of_left == hk.right_of_left,
                "both engines land the identical four pairs", pass, fail);
  {
    bool inv = true;
    for (uintlen_t l = 0; l < 4; ++l) {
      const uintlen_t r = hk.right_of_left[l];
      if (r == N || hk.left_of_right[r] != l)
        inv = false;
    }
    agent_h_fact_(proj, inv, "every trade is mutual, left and right agree",
                  pass, fail);
  }
  {
    const std::vector<std::pair<uintlen_t, uintlen_t>> want_hk{
        {0, 0}, {2, 2}, {1, 0}, {0, 1}, {3, 2}, {2, 3}};
    const std::vector<std::pair<uintlen_t, uintlen_t>> want_kuhn{
        {0, 0}, {1, 0}, {0, 1}, {2, 2}, {3, 2}, {2, 3}};
    agent_h_fact_(proj, hk_stream == want_hk,
                  "hk pairs in two phases: quick grabs then steals", pass,
                  fail);
    agent_h_fact_(proj, kuhn_stream == want_kuhn,
                  "kuhn steals desk zero on the very first pass", pass, fail);
  }
  agent_h_fact_(proj, hk_stream.size() == 6 && kuhn_stream.size() == 6,
                "six augment events each, re-pairs included", pass, fail);
  {
    std::vector<std::pair<uintlen_t, uintlen_t>> a = hk_stream, b = kuhn_stream;
    std::sort(a.begin(), a.end());
    std::sort(b.begin(), b.end());
    agent_h_fact_(proj, a == b, "the event multiset is engine-independent",
                  pass, fail);
  }
  {
    const auto cover = calculate_bipartite_minimum_vertex_cover(rows, 4, hk);
    uintlen_t cover_size = 0;
    for (auto c : cover)
      cover_size += uintlen_t(c);
    agent_h_fact_(proj, cover_size == 4,
                  "koenig's audit team is four brokers wide", pass, fail);
    bool all_left = cover[0] && cover[1] && cover[2] && cover[3];
    bool no_desk = !cover[4] && !cover[5] && !cover[6] && !cover[7];
    agent_h_fact_(proj, all_left && no_desk,
                  "the audit flags the broker side only", pass, fail);
    bool touched = true;
    for (uintlen_t l = 0; l < 4; ++l)
      for (const auto &r : rows[l])
        touched &= bool(cover[l] || cover[4 + uintlen_t(r)]);
    agent_h_fact_(proj, touched, "every tradable link touches the audit team",
                  pass, fail);
  }
  {
    std::vector<std::vector<uintlen_t>> tiny{{0}, {0}};
    const auto m = calculate_maximum_bipartite_matching(tiny, 1);
    const auto cover = calculate_bipartite_minimum_vertex_cover(tiny, 1, m);
    agent_h_fact_(proj, m.size == 1, "the second issue matches one trade only",
                  pass, fail);
    agent_h_fact_(proj, cover[0] == 0 && cover[1] == 0 && cover[2] == 1,
                  "one desk alone audits the second issue", pass, fail);
    agent_h_fact_(proj,
                  uintlen_t(cover[0]) + uintlen_t(cover[1]) +
                          uintlen_t(cover[2]) ==
                      m.size,
                  "cover size equals matching size, the duality", pass, fail);
  }
  {
    std::vector<std::vector<uintlen_t>> junk{{0, N}};
    const auto j = calculate_maximum_bipartite_matching(junk, 1);
    agent_h_fact_(proj, j.size == 1 && j.right_of_left[0] == 0,
                  "a junk slot in the book is skipped, not fatal", pass, fail);
    std::vector<std::vector<uintlen_t>> none_rows{{}, {}};
    const auto e = calculate_maximum_bipartite_matching(none_rows, 3);
    agent_h_fact_(proj, e.size == 0 && e.right_of_left[0] == N,
                  "an empty book trades nothing", pass, fail);
  }
  {
    std::vector<std::vector<uintlen_t>> tri{{1, 2}, {0, 2}, {0, 1}};
    const traversal_result_t<> g = make_basic_forest(tri);
    const auto m = calculate_maximum_matching(g);
    bool mutual = true;
    for (uintlen_t v = 0; v < 3; ++v)
      if (m.mate[v] != N && m.mate[m.mate[v]] != v)
        mutual = false;
    agent_h_fact_(proj, m.size == 1 && mutual,
                  "blossoms match the odd triangle once, mutually", pass, fail);
    std::vector<std::vector<uintlen_t>> pent{
        {1, 4}, {0, 2}, {1, 3}, {2, 4}, {3, 0}};
    const traversal_result_t<> g2 = make_basic_forest(pent);
    const auto m2 = calculate_maximum_matching(g2);
    agent_h_fact_(proj, m2.size == 2, "the odd pentagon floor matches twice",
                  pass, fail);
  }

  {
    const std::vector<std::vector<uintlen_t>> p{
        {1, 2, 3, 4}, {5, 6}, {5, 6}, {7, 8}, {7, 8}, {9}, {9}, {9}, {9}, {}};
    const traversal_result_t<> g = make_basic_forest(p);
    const std::vector<uint32_t> caps{3, 3, 2, 2, 3, 3, 3, 3,
                                     3, 3, 3, 3, 2, 2, 2, 2};
    std::uint64_t aug_count = 0, aug_sum = 0;
    const auto fl = calculate_maximum_flow_events(
        0, 9, g, [&](uintlen_t e) noexcept { return caps[e]; },
        [&](uint32_t f) noexcept {
          ++aug_count;
          aug_sum += f;
        });
    agent_h_fact_(proj, fl.flow == 8, "the pipeline clears eight contracts",
                  pass, fail);
    agent_h_fact_(proj, aug_sum == 8 && aug_count >= 1,
                  "the augmentation waves sum to the flow", pass, fail);
    bool bounded = true;
    for (uintlen_t e = 0; e < 16; ++e)
      bounded &= fl.edge_flow[e] <= caps[e];
    agent_h_fact_(proj, bounded, "no pipe carries more than its capacity", pass,
                  fail);
    {
      bool conserved = true;
      for (uintlen_t b = 0; b < 4; ++b) {
        const std::uint64_t in = fl.edge_flow[b];
        std::uint64_t out = 0;
        const auto broker_row = g.range()[1 + b];
        for (const auto &target : broker_row) {
          std::uint64_t found = 0;
          for (uintlen_t e = 0; e < 16; ++e)
            if (uintlen_t(p[1 + b].size() == 2))
              found = 0;
          for (uintlen_t e = 0; e < 16; ++e) {
            if (g.get_edge_from(e) == 1 + b &&
                g.get_edge_to(e) == uintlen_t(target))
              found = fl.edge_flow[e];
          }
          out += found;
        }
        conserved &= in == out;
      }
      agent_h_fact_(proj, conserved, "what a broker buys is what it resells",
                    pass, fail);
      bool desks_ok = true;
      for (uintlen_t d = 0; d < 4; ++d) {
        std::uint64_t in = 0;
        for (uintlen_t e = 0; e < 16; ++e)
          if (g.get_edge_to(e) == 5 + d && e < 12)
            in += fl.edge_flow[e];
        desks_ok &= in == fl.edge_flow[12 + d];
      }
      agent_h_fact_(proj, desks_ok, "every desk forwards exactly what it takes",
                    pass, fail);
    }
    const auto cut = calculate_st_min_cut(0, 9, g, caps);
    agent_h_fact_(proj, cut.weight == fl.flow,
                  "the bottleneck cut equals the flow", pass, fail);
    agent_h_fact_(proj, cut.source_side[0] == 1 && cut.source_side[9] == 0,
                  "the cut wall separates source from sink", pass, fail);
    const std::vector<uintlen_t> want_cut{2, 3, 12, 13};
    agent_h_fact_(proj, cut.cut_edges == want_cut,
                  "the cut stars two brokers and two desks", pass, fail);
    {
      std::uint64_t cut_sum = 0;
      for (auto e : cut.cut_edges)
        cut_sum += caps[e];
      agent_h_fact_(proj, cut_sum == 8, "the crossing pipes sum to eight", pass,
                    fail);
    }
    const std::vector<int> costs{0, 0, 0, 0, 2, 5, 4, 1,
                                 3, 6, 2, 4, 0, 0, 0, 0};
    const auto mc = calculate_min_cost_flow(0, 9, g, caps, costs, none_v);
    agent_h_fact_(proj, mc.flow == 8 && mc.cost == 20,
                  "the cheapest full day of clearing costs 20", pass, fail);
    const auto mc5 = calculate_min_cost_flow(0, 9, g, caps, costs, 5);
    agent_h_fact_(proj, mc5.flow == 5 && mc5.cost == 8,
                  "five contracts clear at the cheapest 8", pass, fail);
    const std::vector<uint32_t> unit{1, 1, 1, 1, 1, 1, 1, 1,
                                     1, 1, 1, 1, 1, 1, 1, 1};
    const auto uf = calculate_maximum_flow(0, 9, g, unit);
    agent_h_fact_(proj, uf.flow == hk.size,
                  "unit caps turn the flow into the matching, duality", pass,
                  fail);
    {
      std::vector<std::vector<uintlen_t>> q{{1}, {2}, {}};
      const traversal_result_t<> gq = make_basic_forest(q);
      const std::vector<uint32_t> qcaps{2, 2, 2};
      const std::vector<int> qcosts{-2, 3};
      const auto qm = calculate_min_cost_flow(0, 2, gq, qcaps, qcosts, none_v);
      agent_h_fact_(proj, qm.flow == 2 && qm.cost == 2,
                    "a negative-cost route is seeded and taken", pass, fail);
      const std::vector<uint32_t> zcaps{2, 0};
      const auto zf = calculate_maximum_flow(0, 2, gq, zcaps);
      agent_h_fact_(proj, zf.flow == 0,
                    "a zero-capacity pipe stays closed, nothing flows", pass,
                    fail);
    }
  }

  {
    agent_h_lcg_t_ lcg{};
    for (int case_i = 0; case_i < 50; ++case_i) {
      const uintlen_t nl = uintlen_t(1 + lcg.below(6));
      const uintlen_t nr = uintlen_t(1 + lcg.below(6));
      std::vector<std::vector<uintlen_t>> frows(nl);
      for (uintlen_t l = 0; l < nl; ++l) {
        const uintlen_t k = uintlen_t(lcg.below(4));
        for (uintlen_t j = 0; j < k; ++j) {
          if (lcg.below(8) == 0)
            frows[l].push_back(none_v);
          else
            frows[l].push_back(uintlen_t(lcg.below(nr)));
        }
        std::sort(frows[l].begin(), frows[l].end());
        frows[l].erase(std::unique(frows[l].begin(), frows[l].end()),
                       frows[l].end());
      }
      const auto r1 = calculate_maximum_bipartite_matching(frows, nr);
      const auto r2 = calculate_maximum_bipartite_matching_kuhn(frows, nr);
      std::vector<char> used(nr, 0);
      const uintlen_t brute = openoutcry_brute_bipartite_(frows, nr, 0, used);
      bool ok = r1.size == brute && r2.size == brute;
      for (uintlen_t which = 0; which < 2; ++which) {
        const auto &eng = which ? r2 : r1;
        for (uintlen_t l = 0; ok && l < nl; ++l) {
          const uintlen_t rr = eng.right_of_left[l];
          if (rr == N)
            continue;
          ok &= eng.left_of_right[rr] == l;
          bool listed = false;
          for (const auto &cand : frows[l])
            listed |= uintlen_t(cand) == rr;
          ok &= listed;
        }
        ok &= eng.size <= nl;
      }
      const auto cover =
          calculate_bipartite_minimum_vertex_cover(frows, nr, r1);
      uintlen_t csize = 0;
      for (auto c : cover)
        csize += uintlen_t(c);
      ok &= csize == r1.size;
      for (uintlen_t l = 0; ok && l < nl; ++l)
        for (const auto &rr : frows[l]) {
          const uintlen_t r = uintlen_t(rr);
          if (r < nr)
            ok &= bool(cover[l] || cover[nl + r]);
        }
      ++fz;
      if (!ok)
        ++fz_fail;
    }
  }

  {
    agent_h_lcg_t_ lcg{};
    for (int case_i = 0; case_i < 20; ++case_i) {
      const uintlen_t n = uintlen_t(2 + lcg.below(6));
      std::vector<std::vector<char>> adj(n, std::vector<char>(n, 0));
      std::vector<std::vector<uintlen_t>> fuzz_rows(n);
      for (uintlen_t u = 0; u < n; ++u)
        for (uintlen_t v = u + 1; v < n; ++v)
          if (lcg.below(3) == 0) {
            adj[u][v] = adj[v][u] = 1;
            fuzz_rows[u].push_back(v);
            fuzz_rows[v].push_back(u);
          }
      const traversal_result_t<> g = make_basic_forest(fuzz_rows);
      const auto m = calculate_maximum_matching(g);
      std::vector<char> used(n, 0);
      const uintlen_t brute = openoutcry_brute_matching_(adj, 0, used);
      bool ok = m.size == brute;
      for (uintlen_t v = 0; ok && v < n; ++v) {
        const uintlen_t w = m.mate[v];
        if (w == N)
          continue;
        ok &= m.mate[w] == v && w != v;
      }
      ++fz;
      if (!ok)
        ++fz_fail;
    }
  }

  {
    agent_h_lcg_t_ lcg{};
    for (int case_i = 0; case_i < 60; ++case_i) {
      const uintlen_t n1 = uintlen_t(1 + lcg.below(3));
      const uintlen_t n2 = uintlen_t(1 + lcg.below(3));
      const uintlen_t n = 2 + n1 + n2;
      std::vector<std::vector<uintlen_t>> fuzz_rows(n);
      for (uintlen_t i = 0; i < n1; ++i)
        fuzz_rows[0].push_back(1 + i);
      for (uintlen_t i = 0; i < n1; ++i) {
        for (uintlen_t j = 0; j < n2; ++j)
          if (lcg.below(2))
            fuzz_rows[1 + i].push_back(1 + n1 + j);
        fuzz_rows[1 + i].push_back(n - 1);
      }
      for (uintlen_t j = 0; j < n2; ++j)
        fuzz_rows[1 + n1 + j].push_back(n - 1);
      const traversal_result_t<> g = make_basic_forest(fuzz_rows);
      const uintlen_t ec = g.edge_count();
      std::vector<uint32_t> caps(ec);
      for (uintlen_t e = 0; e < ec; ++e)
        caps[e] = uint32_t(lcg.below(6));
      std::vector<std::vector<std::uint64_t>> mat(
          n, std::vector<std::uint64_t>(n, 0));
      for (uintlen_t e = 0; e < ec; ++e)
        mat[g.get_edge_from(e)][g.get_edge_to(e)] += caps[e];
      auto mat2 = mat;
      const uintlen_t brute = openoutcry_ff_brute_(mat2, 0, n - 1);
      std::uint64_t aug_sum = 0;
      const auto fl = calculate_maximum_flow_events(
          0, n - 1, g, [&](uintlen_t e) noexcept { return caps[e]; },
          [&](uint32_t f) noexcept { aug_sum += f; });
      bool ok = fl.flow == brute && aug_sum == fl.flow;
      for (uintlen_t e = 0; ok && e < ec; ++e)
        ok &= fl.edge_flow[e] <= caps[e];
      const auto cut = calculate_st_min_cut(0, n - 1, g, caps);
      ok &= cut.weight == fl.flow;
      ok &= cut.source_side[0] == 1 && cut.source_side[n - 1] == 0;
      std::uint64_t cut_sum = 0;
      for (uintlen_t e = 0; e < ec; ++e)
        if (cut.source_side[g.get_edge_from(e)] &&
            !cut.source_side[g.get_edge_to(e)])
          cut_sum += caps[e];
      ok &= cut_sum == fl.flow;
      ++fz;
      if (!ok)
        ++fz_fail;
    }
  }

  {
    agent_h_lcg_t_ lcg{};
    for (int case_i = 0; case_i < 40; ++case_i) {
      const uintlen_t n1 = uintlen_t(1 + lcg.below(3));
      const uintlen_t n2 = uintlen_t(1 + lcg.below(3));
      const uintlen_t n = 2 + n1 + n2;
      std::vector<std::vector<uintlen_t>> fuzz_rows(n);
      for (uintlen_t i = 0; i < n1; ++i)
        fuzz_rows[0].push_back(1 + i);
      for (uintlen_t i = 0; i < n1; ++i) {
        for (uintlen_t j = 0; j < n2; ++j)
          if (lcg.below(2))
            fuzz_rows[1 + i].push_back(1 + n1 + j);
        fuzz_rows[1 + i].push_back(n - 1);
      }
      for (uintlen_t j = 0; j < n2; ++j)
        fuzz_rows[1 + n1 + j].push_back(n - 1);
      const traversal_result_t<> g = make_basic_forest(fuzz_rows);
      const uintlen_t ec = g.edge_count();
      std::vector<uint32_t> caps(ec);
      std::vector<int> costs(ec);
      for (uintlen_t e = 0; e < ec; ++e) {
        caps[e] = uint32_t(1 + lcg.below(4));
        costs[e] = int(lcg.below(10)) - 3;
      }
      std::vector<std::vector<std::uint64_t>> rc(
          n, std::vector<std::uint64_t>(n, 0));
      std::vector<std::vector<std::int64_t>> co(
          n, std::vector<std::int64_t>(n, 0));
      for (uintlen_t e = 0; e < ec; ++e) {
        rc[g.get_edge_from(e)][g.get_edge_to(e)] = caps[e];
        co[g.get_edge_from(e)][g.get_edge_to(e)] = costs[e];
      }
      const uintlen_t limit = uintlen_t(lcg.below(8));
      const auto lib = calculate_min_cost_flow(0, n - 1, g, caps, costs, limit);
      const auto orc = openoutcry_ssp_brute_(rc, co, 0, n - 1, limit);
      const bool ok = lib.flow == orc.flow && lib.cost == orc.cost;
      ++fz;
      if (!ok)
        ++fz_fail;
    }
  }

  {
    const auto rows0 = openoutcry_book_();
    const auto a1 = calculate_maximum_bipartite_matching(rows0, 4);
    const auto a2 = calculate_maximum_bipartite_matching(rows0, 4);
    bool ok = a1.right_of_left == a2.right_of_left &&
              a1.left_of_right == a2.left_of_right && a1.size == a2.size;
    ++fz;
    if (!ok)
      ++fz_fail;
  }

  agent_h_fuzz_(proj, fz, fz_fail);
  std::printf("%s: %llu facts, %llu failed\n", proj,
              (unsigned long long)(pass + fail), (unsigned long long)fail);
  return int(fail) + int(fz_fail != 0);
}

inline void tui_openoutcry_frame(uintlen_t frame, std::string &out) noexcept {
  if (frame > 11)
    frame = 11;
  namespace bfmt = mjz::bstr_ns::format_ns;
  using sv_t = mjz::bstr_ns::basic_string_view_t<mjz::version_t{}>;
  const auto rows = openoutcry_book_();
  const auto hk = calculate_maximum_bipartite_matching(rows, 4);
  const auto cover = calculate_bipartite_minimum_vertex_cover(rows, 4, hk);
  const std::vector<std::vector<uintlen_t>> p{
      {1, 2, 3, 4}, {5, 6}, {5, 6}, {7, 8}, {7, 8}, {9}, {9}, {9}, {9}, {}};
  const traversal_result_t<> g = make_basic_forest(p);
  const std::vector<uint32_t> caps{3, 3, 2, 2, 3, 3, 3, 3,
                                   3, 3, 3, 3, 2, 2, 2, 2};
  const auto fl = calculate_maximum_flow(0, 9, g, caps);
  const auto cut = calculate_st_min_cut(0, 9, g, caps);

  std::array<std::string, 24> left{}, right{};
  left[0] = "OPEN OUTCRY == the exchange floor at the bell";
  right[0] = "[frame ";
  right[0] += agent_h_num_(frame);
  right[0] += "/12]";
  left[1] = "four buy brokers, four sell desks, one book";
  right[1] = "operations made fun";
  left[2] = "+-- THE BOOK -- trades as '=' -- audit '*'";
  right[2] = "the day: MAP->RACE->AUDIT->PIPE->WIN";
  {
    std::string head = "        D0   D1   D2   D3 ";
    if (frame >= 5 && frame <= 7) {
      head = "        ";
      for (uintlen_t r = 0; r < 4; ++r) {
        head += "D";
        head += agent_h_num_(r);
        if (cover[4 + r])
          head += "*";
        head += "  ";
      }
    }
    left[3] = head.substr(0, 46);
  }
  std::vector<std::pair<uintlen_t, uintlen_t>> lit{};
  if (frame >= 4)
    lit = {{0, 1}, {1, 0}, {2, 3}, {3, 2}};
  else if (frame == 2 || frame == 3)
    lit = {{0, 0}, {1, 0}, {2, 2}, {3, 2}};
  else if (frame == 1)
    lit = {{0, 0}, {2, 2}};
  for (uintlen_t l = 0; l < 4; ++l) {
    std::string ln = "  ";
    ln += cover[l] && frame >= 5 && frame <= 7 ? "B*" : "B ";
    ln += agent_h_num_(l);
    ln += "|  ";
    for (uintlen_t r = 0; r < 4; ++r) {
      bool link = false;
      for (const auto &rr : rows[l])
        link |= uintlen_t(rr) == r;
      bool matched = false;
      for (const auto &pp : lit)
        matched |= pp.first == l && pp.second == r;
      ln += matched ? "=    " : (link ? "o    " : ".    ");
    }
    left[4 + l] = ln.substr(0, 46);
    right[4 + l] = "broker B";
    right[4 + l] += agent_h_num_(l);
    right[4 + l] += " desk ";
    right[4 + l] += hk.right_of_left[l] == none_v
                        ? std::string("-")
                        : agent_h_num_(hk.right_of_left[l]);
  }
  left[8] = "+--------------------------------------------";
  right[8] = "bell=1 book=1 links=6";
  if (frame <= 3) {
    left[9] = " THE RACE: hk layered vs kuhn greedy";
    left[10] = " phase 1 quick grabs: B0-D0 B2-D2";
    left[11] = " phase 2 the steals: B1 takes D0";
    left[12] = "   and B0 rolls to D1; B3 takes D2";
    left[13] = "   and B2 rolls to D3";
    left[14] = " every steal re-pairs the loser too";
    left[15] = " 6 augment events, 4 pairs, size 4";
    left[16] = " kuhn's order differs, pairs agree";
    left[17] = " brute force says 4 is optimal";
    left[18] = " the race ends in a dead heat";
    left[19] = "";
    left[20] = " the opening price is discovered";
    left[21] = " by matching, not by shouting";
    left[22] = "";
    left[23] = frame == 0 ? " MAP: the book waits for the bell"
                          : " RACE act, frame " + agent_h_num_(frame);
    right[9] = "the matching engines race";
    right[10] = "over the same book: hk by";
    right[11] = "layers, kuhn broker by";
    right[12] = "broker. steals and re-pairs";
    right[13] = "fire as augment events,";
    right[14] = "the bell rings per pair.";
    right[15] = "the final four pairs are";
    right[16] = "identical across engines";
    right[17] = "(the pinned twin fact).";
    right[18] = "";
    right[19] = "matching == the trade list";
    right[20] = "== the market clearing.";
    right[21] = "";
    right[22] = "ticker:" + agent_h_num_(frame);
    right[23] = "trades=";
    right[23] += agent_h_num_(lit.size());
  } else if (frame <= 7) {
    left[9] = " THE AUDIT: koenig's team from the";
    left[10] = " matching: every tradable link";
    left[11] = " must touch a flagged row or desk";
    left[12] = " issue one: team = all 4 brokers";
    left[13] = "   (the matching saturates the book)";
    left[14] = " issue two (B0,B1 both want D0):";
    left[15] = "   one match, team = desk D0 alone";
    left[16] = " cover size == matching size,";
    left[17] = "   the koenig duality, pinned";
    left[18] = " audit complete: no link unchecked";
    left[19] = "";
    left[20] = " the auditors go home at lunch";
    left[21] = "";
    left[22] = "";
    left[23] = " AUDIT act, frame " + agent_h_num_(frame);
    right[9] = "konig's read-off walks";
    right[10] = "alternating paths from free";
    right[11] = "brokers; the flagged side is";
    right[12] = "the smallest team touching";
    right[13] = "every tradable link.";
    right[14] = "fuzz: brute bipartite + cover";
    right[15] = "validity over 50 random books";
    right[16] = "plus 20 blossom floors, all";
    right[17] = "green against the brute force.";
    right[18] = "";
    right[19] = "auditing is just covering";
    right[20] = "the book's links. fun.";
    right[21] = "";
    right[22] = "ticker:";
    right[23] = "team=";
    right[23] += agent_h_num_(
        uintlen_t(uint8_t(cover[0])) + uintlen_t(uint8_t(cover[1])) +
        uintlen_t(uint8_t(cover[2])) + uintlen_t(uint8_t(cover[3])));
  } else {
    left[9] = " THE PIPELINE: cash S -> brokers ->";
    left[10] = " desks -> settlement T";
    left[11] = " caps: S->B 3,3,2,2 | B->D 3 | D->T 2";
    left[12] = " B0: D0=" + agent_h_num_(fl.edge_flow[4]) +
               " D1=" + agent_h_num_(fl.edge_flow[5]);
    left[13] = " B1: D0=" + agent_h_num_(fl.edge_flow[6]) +
               " D1=" + agent_h_num_(fl.edge_flow[7]);
    left[14] = " B2: D2=" + agent_h_num_(fl.edge_flow[8]) +
               " D3=" + agent_h_num_(fl.edge_flow[9]);
    left[15] = " B3: D2=" + agent_h_num_(fl.edge_flow[10]) +
               " D3=" + agent_h_num_(fl.edge_flow[11]);
    left[16] = " desks D0..D3 forward " +
               agent_h_num_(fl.flow / 4 * 0 + fl.edge_flow[12]) + " each to T";
    left[17] = " max flow 8: every desk cap sold";
    left[18] = " the cut: S->B2 S->B3 D0->T D1->T";
    left[19] = "   = 2+2+2+2 = 8 = the flow";
    left[20] = " two starved brokers, two full";
    left[21] = "   desks: that is the bottleneck";
    left[22] = "";
    left[23] = frame == 11 ? " == the floor is cleared =="
                           : " PIPE act, frame " + agent_h_num_(frame);
    right[9] = "the clearing pipeline is a";
    right[10] = "max-flow: dinic pushes wave";
    right[11] = "after wave, the augmentation";
    right[12] = "sum equals the flow (pinned).";
    right[13] = "the min cut names the day's";
    right[14] = "bottleneck pipes, and its";
    right[15] = "weight equals the flow.";
    right[16] = "min-cost: the cheapest full";
    right[17] = "day costs 20; five contracts";
    right[18] = "cost 8; negative routes ride";
    right[19] = "the bellman-ford seed.";
    right[20] = "";
    right[21] = "unit caps turn the flow into";
    right[22] = "the matching itself: 4 == 4.";
    right[23] = "flow=8 cut=8";
  }
  if (frame >= 8) {
    auto tick = bfmt::vformat(sv_t("bell=1 flow={} cut={}"), uintlen_t(fl.flow),
                              uintlen_t(cut.weight));
    right[23] = std::string(tick.data(), tick.size());
  }
  std::array<std::string, 24> lines{};
  for (std::size_t i = 0; i < 24; ++i) {
    std::string ln = left[i];
    while (ln.size() < 48)
      ln += " ";
    ln += "|";
    ln += right[i];
    lines[i] = ln;
  }
  agent_h_emit_(out, lines);
}

} // namespace mjz::graph_ns::test_ns

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : int
// run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) with _ being / -- the
// cmake wrapper ( the generated tus/<slug>.cpp ) calls this face over
// this program 's own run entry ( the historical spelling stays ) .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int run_test_graph_users_tui_comp_agent_h_usage_openoutcry(int argc,
                                                                  char **argv) {
  (void)argc;
  (void)argv;
  return run_openoutcry();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_TUI_COMP_agent_h_openoutcry_FILE_
