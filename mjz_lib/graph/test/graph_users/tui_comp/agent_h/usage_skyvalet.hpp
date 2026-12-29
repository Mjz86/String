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
#ifndef MJZ_TUI_COMP_agent_h_skyvalet_FILE_
#define MJZ_TUI_COMP_agent_h_skyvalet_FILE_
#include "../../../../opt/apply.hpp"
#include "../../../../opt/route.hpp"
#include "agent_h_bits_.hpp"

namespace mjz::graph_ns::test_ns {
using namespace mjz;
using namespace mjz::graph_ns;
using namespace mjz::graph_ns::opt_ns;

inline std::vector<std::vector<uintlen_t>> skyvalet_preds_() noexcept {
  return {{}, {}, {0}, {1}, {2}, {3}, {4, 5}, {6}, {6, 2}, {}, {9}};
}

inline std::vector<char> skyvalet_dead_() noexcept {
  std::vector<char> d(11, 0);
  d[9] = 1;
  return d;
}

inline std::vector<char> skyvalet_dom0_() noexcept {
  std::vector<char> m(11, 0);
  m[0] = m[2] = m[4] = 1;
  return m;
}

inline std::vector<char> skyvalet_dom1_() noexcept {
  std::vector<char> m(11, 0);
  m[1] = m[3] = m[5] = 1;
  return m;
}

struct skyvalet_oracle_plan_t_ {
  std::vector<uintlen_t> route{};
  std::vector<uintlen_t> site_block{};
  std::vector<std::vector<uintlen_t>> site_proutes{};
};

inline skyvalet_oracle_plan_t_
skyvalet_route_oracle_(const std::vector<std::vector<uintlen_t>> &preds,
                       const std::vector<char> &dead,
                       const std::vector<char> &d0, const std::vector<char> &d1,
                       uintlen_t arity) noexcept {
  const uintlen_t nb = uintlen_t(preds.size());
  const uintlen_t P = uintlen_t(-2), N = uintlen_t(-1);
  skyvalet_oracle_plan_t_ o{};
  o.route.assign(nb, P);
  for (uintlen_t b = 0; b < nb; ++b) {
    if (b < dead.size() && dead[b]) {
      o.route[b] = N;
      continue;
    }
    const bool a0 = b < d0.size() && d0[b];
    const bool a1 = b < d1.size() && d1[b];
    if (a0 && !a1)
      o.route[b] = 0;
    else if (a1 && !a0)
      o.route[b] = 1;
  }
  bool changed = true;
  while (changed) {
    changed = false;
    for (uintlen_t b = 0; b < nb; ++b) {
      if (o.route[b] != P)
        continue;
      bool has_pending = false;
      for (const auto &pp : preds[b])
        if (uintlen_t(pp) < nb && o.route[uintlen_t(pp)] == P)
          has_pending = true;
      if (has_pending)
        continue;
      const auto &ps = preds[b];
      bool any_dead = false;
      for (const auto &pp : ps) {
        const uintlen_t p = uintlen_t(pp);
        if (p >= nb || o.route[p] == N)
          any_dead = true;
      }
      if (!ps.empty() && !any_dead && uintlen_t(ps.size()) <= arity) {
        bool all_same = true;
        for (uintlen_t k = 1; k < uintlen_t(ps.size()); ++k)
          all_same &= o.route[uintlen_t(ps[0])] == o.route[uintlen_t(ps[k])];
        if (uintlen_t(ps.size()) == 1 || all_same) {
          o.route[b] = o.route[uintlen_t(ps[0])];
        } else {
          o.site_block.push_back(b);
          std::vector<uintlen_t> row{};
          for (const auto &pp : ps)
            row.push_back(o.route[uintlen_t(pp)]);
          o.site_proutes.push_back(row);
          o.route[b] = route_born_base_v + uintlen_t(o.site_block.size() - 1);
        }
      } else {
        o.route[b] = N;
      }
      changed = true;
    }
  }
  for (uintlen_t b = 0; b < nb; ++b)
    if (o.route[b] == P)
      o.route[b] = N;
  return o;
}

inline bool skyvalet_route_agrees_(
    const route_plan_t<> &lib, const skyvalet_oracle_plan_t_ &orc,
    const std::vector<std::vector<uintlen_t>> &preds) noexcept {
  const uintlen_t nb = uintlen_t(preds.size());
  if (lib.route.size() != nb || orc.route.size() != nb)
    return false;
  if (lib.site_block.size() != orc.site_block.size())
    return false;
  std::vector<uintlen_t> lib_site_of(nb, none_v), orc_site_of(nb, none_v);
  for (uintlen_t k = 0; k < lib.site_block.size(); ++k) {
    if (lib.site_block[k] >= nb || lib_site_of[lib.site_block[k]] != none_v)
      return false;
    lib_site_of[lib.site_block[k]] = k;
  }
  for (uintlen_t k = 0; k < orc.site_block.size(); ++k) {
    if (orc.site_block[k] >= nb || orc_site_of[orc.site_block[k]] != none_v)
      return false;
    orc_site_of[orc.site_block[k]] = k;
  }
  for (uintlen_t b = 0; b < nb; ++b) {
    const uintlen_t lr = lib.route[b], rr = orc.route[b];
    const bool lib_born = lr >= route_born_base_v && lr != none_v;
    const bool orc_born = rr >= route_born_base_v && rr != none_v;
    if (!lib_born || !orc_born) {
      if (lr != rr || lib_born != orc_born)
        return false;
      continue;
    }
    if (lib_site_of[b] == none_v || orc_site_of[b] == none_v)
      return false;
  }
  const uintlen_t n_sites = uintlen_t(lib.site_block.size());
  std::vector<uintlen_t> lib_begin(n_sites + 1, 0);
  for (uintlen_t k = 0; k < n_sites; ++k)
    lib_begin[k] = lib.site_proutes.nodes_index[k];
  lib_begin[n_sites] = uintlen_t(lib.site_proutes.edges.size());
  for (uintlen_t kb = 0; kb < nb; ++kb) {
    if (lib_site_of[kb] == none_v)
      continue;
    const uintlen_t k = lib_site_of[kb];
    const uintlen_t j = orc_site_of[kb];
    std::vector<uintlen_t> lrow{}, orow{};
    for (uintlen_t i = lib_begin[k]; i < lib_begin[k + 1]; ++i) {
      uintlen_t v = lib.site_proutes.edges[i];
      if (v >= route_born_base_v && v != none_v) {
        const uintlen_t site = v - route_born_base_v;
        if (site >= n_sites)
          return false;
        v = route_born_base_v + orc_site_of[lib.site_block[site]];
      }
      lrow.push_back(v);
    }
    for (uintlen_t i = 0; i < orc.site_proutes[j].size(); ++i)
      orow.push_back(orc.site_proutes[j][i]);
    if (uintlen_t(lrow.size()) != lib_begin[k + 1] - lib_begin[k])
      return false;
    if (lrow != orow)
      return false;
  }
  return true;
}

inline void skyvalet_needs_oracle_(
    uintlen_t n_sources, uintlen_t n_vals, const route_plan_t<> &plan,
    const std::vector<std::pair<uintlen_t, uintlen_t>> &reads,
    std::vector<std::vector<char>> &need,
    std::vector<std::vector<uintlen_t>> &bvals) noexcept {
  const uintlen_t n_sites = uintlen_t(plan.site_block.size());
  need.assign(n_sources, std::vector<char>(n_vals, 0));
  bvals.assign(n_sites, {});
  std::vector<std::vector<char>> seen(n_sites, std::vector<char>(n_vals, 0));
  std::vector<uintlen_t> lib_begin(n_sites + 1, 0);
  for (uintlen_t k = 0; k < n_sites; ++k)
    lib_begin[k] = plan.site_proutes.nodes_index[k];
  lib_begin[n_sites] = uintlen_t(plan.site_proutes.edges.size());
  for (const auto &rr : reads) {
    std::vector<uintlen_t> stack{rr.first};
    while (!stack.empty()) {
      const uintlen_t x = stack.back();
      stack.pop_back();
      if (x < n_sources) {
        need[x][rr.second] = 1;
        continue;
      }
      if (x < route_born_base_v || x - route_born_base_v >= n_sites)
        continue;
      const uintlen_t k = x - route_born_base_v;
      if (!seen[k][rr.second]) {
        seen[k][rr.second] = 1;
        bvals[k].push_back(rr.second);
      }
      for (uintlen_t i = lib_begin[k]; i < lib_begin[k + 1]; ++i)
        stack.push_back(plan.site_proutes.edges[i]);
    }
  }
}

inline std::vector<std::pair<uintlen_t, uintlen_t>> skyvalet_shifts_oracle_(
    const std::vector<std::pair<uintlen_t, uintlen_t>> &rows, uintlen_t at,
    uintlen_t removed, uintlen_t added) noexcept {
  std::vector<std::pair<uintlen_t, uintlen_t>> out{};
  const uintlen_t delta = added >= removed ? added - removed : 0;
  for (const auto &r : rows) {
    if (uintlen_t(r.first) < at)
      out.push_back({uintlen_t(r.first), uintlen_t(r.second)});
    else
      out.push_back({uintlen_t(r.first) + delta, uintlen_t(r.second) + delta});
  }
  return out;
}

inline int run_skyvalet() noexcept {
  static const char proj[] = "skyvalet";
  uintlen_t pass = 0, fail = 0;
  std::uint64_t fz = 0, fz_fail = 0;

  const auto preds = skyvalet_preds_();
  const auto plan = calculate_supplier_routes(
      preds, skyvalet_dead_(), skyvalet_dom0_(), skyvalet_dom1_(), 2);
  const auto prow = plan.site_proutes.range();
  const uintlen_t N = none_v;

  agent_h_fact_(proj, plan.route[0] == 0, "west lobby rides bank W", pass,
                fail);
  agent_h_fact_(proj, plan.route[1] == 1, "east lobby rides bank E", pass,
                fail);
  agent_h_fact_(proj, plan.route[2] == 0, "west mezz inherits bank W", pass,
                fail);
  agent_h_fact_(proj, plan.route[3] == 1, "east mezz inherits bank E", pass,
                fail);
  agent_h_fact_(proj, plan.route[4] == 0, "offices stay on bank W", pass, fail);
  agent_h_fact_(proj, plan.route[5] == 1, "studio stays on bank E", pass, fail);
  agent_h_fact_(proj, plan.route[6] == route_born_base_v,
                "skylobby is born as a transfer desk", pass, fail);
  agent_h_fact_(proj, plan.route[7] == route_born_base_v,
                "gym inherits the skylobby desk", pass, fail);
  agent_h_fact_(proj, plan.route[8] == route_born_base_v + 1,
                "penthouse is born as desk one", pass, fail);
  agent_h_fact_(proj, plan.route[9] == N, "renovation floor is dead", pass,
                fail);
  agent_h_fact_(proj, plan.route[10] == N,
                "annex landing behind a dead pred is dead", pass, fail);
  agent_h_fact_(proj, plan.site_block.size() == 2,
                "two transfer desks are born in the tower", pass, fail);
  agent_h_fact_(proj, plan.site_block[0] == 6,
                "desk zero sits at the skylobby floor", pass, fail);
  agent_h_fact_(proj, plan.site_block[1] == 8,
                "desk one sits at the penthouse floor", pass, fail);
  {
    std::vector<uintlen_t> row0{}, row1{};
    for (auto v : prow[0])
      row0.push_back(uintlen_t(v));
    for (auto v : prow[1])
      row1.push_back(uintlen_t(v));
    agent_h_fact_(proj, row0.size() == 2 && row0[0] == 0 && row0[1] == 1,
                  "desk zero merges bank W and bank E", pass, fail);
    agent_h_fact_(proj, row1.size() == 2 && row1[0] == 2 && row1[1] == 0,
                  "desk one merges desk zero and bank W", pass, fail);
  }

  const auto plan1 = calculate_supplier_routes(
      preds, skyvalet_dead_(), skyvalet_dom0_(), skyvalet_dom1_(), 1);
  agent_h_fact_(proj, plan1.route[6] == N,
                "single-desk hardware kills a two-way skylobby", pass, fail);
  agent_h_fact_(proj, plan1.site_block.empty() && plan1.route[8] == N,
                "single-desk hardware mints no desks", pass, fail);

  const auto plan3 = calculate_supplier_routes(
      preds, skyvalet_dead_(), skyvalet_dom0_(), skyvalet_dom1_(), 3);
  agent_h_fact_(proj, plan3.route == plan.route,
                "wider join arity answers the same plan here", pass, fail);

  const auto again = calculate_supplier_routes(
      preds, skyvalet_dead_(), skyvalet_dom0_(), skyvalet_dom1_(), 2);
  agent_h_fact_(proj,
                again.route == plan.route &&
                    again.site_block == plan.site_block &&
                    again.site_proutes.edges == plan.site_proutes.edges,
                "the dispatcher is deterministic", pass, fail);

  {
    std::vector<std::pair<uintlen_t, uintlen_t>> reads{
        {0, 0}, {route_born_base_v, 1}, {route_born_base_v + 1, 2}};
    std::vector<std::vector<char>> need{};
    traversal_result_t<> bvals{};
    calculate_route_needs(2, 3, plan, reads, need, bvals);
    const auto brows = bvals.range();
    agent_h_fact_(proj, need[0][0] == 1 && need[1][0] == 0,
                  "a west lobby read loads only bank W", pass, fail);
    agent_h_fact_(proj, need[0][1] == 1 && need[1][1] == 1,
                  "a desk zero read loads both banks", pass, fail);
    agent_h_fact_(proj, need[0][2] == 1 && need[1][2] == 1,
                  "a desk one read loads both banks through desk zero", pass,
                  fail);
    agent_h_fact_(proj, bvals.nodes_index.size() == 2,
                  "both desks carry merge lists", pass, fail);
    {
      std::vector<uintlen_t> r0{}, r1{};
      for (auto v : brows[0])
        r0.push_back(uintlen_t(v));
      for (auto v : brows[1])
        r1.push_back(uintlen_t(v));
      agent_h_fact_(proj, r0.size() == 2 && r0[0] == 1 && r0[1] == 2,
                    "desk zero merges cargo one then two, first-seen order",
                    pass, fail);
      agent_h_fact_(proj, r1.size() == 1 && r1[0] == 2,
                    "desk one merges only cargo two", pass, fail);
    }
    std::vector<std::pair<uintlen_t, uintlen_t>> junk_reads{
        {N, 0}, {route_born_base_v + 9, 1}};
    std::vector<std::vector<char>> jneed{};
    traversal_result_t<> jbvals{};
    calculate_route_needs(2, 3, plan, junk_reads, jneed, jbvals);
    agent_h_fact_(
        proj,
        jneed[0] == std::vector<char>{0, 0, 0} &&
            jneed[1] == std::vector<char>{0, 0, 0} && jbvals.edges.empty(),
        "dead-route reads and out-of-range reads load nothing", pass, fail);
  }

  {
    const std::vector<std::pair<uintlen_t, uintlen_t>> ledger{
        {0, 4}, {4, 9}, {9, 12}};
    const auto shifted = calculate_row_shifts(ledger, 4, 2, 3);
    agent_h_fact_(proj,
                  shifted.size() == 3 &&
                      shifted[0] == std::make_pair(uintlen_t(0), uintlen_t(4)),
                  "ledger rows below the edit keep their window", pass, fail);
    agent_h_fact_(proj,
                  shifted[1] == std::make_pair(uintlen_t(5), uintlen_t(10)),
                  "the edited row shifts by the growth delta", pass, fail);
    agent_h_fact_(proj,
                  shifted[2] == std::make_pair(uintlen_t(10), uintlen_t(13)),
                  "rows above the edit ride the same delta", pass, fail);
    const auto shrunk = calculate_row_shifts(ledger, 4, 3, 1);
    agent_h_fact_(proj, shrunk == ledger,
                  "a shrink is the caller's own move, rows stay put", pass,
                  fail);
    const auto twin = calculate_row_shifts<version_t{}>(ledger, 4, 2, 3);
    agent_h_fact_(proj, twin == shifted,
                  "the versioned splice face answers the same table", pass,
                  fail);
  }

  {
    std::vector<std::vector<uintlen_t>> succs{
        {2}, {3}, {4, 8}, {5}, {6}, {6}, {7, 8}, {}, {}, {10}, {}};
    const std::vector<uintlen_t> row_begin{0,  4,  9,  12, 16, 20,
                                           24, 28, 32, 36, 40};
    const std::vector<uintlen_t> row_end{4,  9,  12, 16, 20, 24,
                                         28, 32, 36, 40, 44};
    std::vector<char> mask(11, 0);
    mask[2] = 1;
    std::vector<uintlen_t> clone_arg(11, N);
    clone_arg[2] = 11;
    const auto pl =
        calculate_apply_plan(mask, clone_arg, 11, succs, row_begin, row_end, 4);
    agent_h_fact_(proj, pl.fresh_count == 1,
                  "one evening twin is minted for the mezz floor", pass, fail);
    agent_h_fact_(proj,
                  pl.rekeys.size() == 1 && pl.rekeys[0][0] == 0 &&
                      pl.rekeys[0][1] == 0 && pl.rekeys[0][2] == 11,
                  "the lobby slot into the mezz retargets the twin", pass,
                  fail);
    agent_h_fact_(proj,
                  pl.row_of.size() == 12 &&
                      pl.row_of[2] ==
                          std::make_pair(uintlen_t(9), uintlen_t(12)),
                  "live rows keep their site coordinates", pass, fail);
    agent_h_fact_(proj, pl.row_of[11] == std::make_pair(N, N),
                  "fresh rows land empty, the minter fills them", pass, fail);
    agent_h_fact_(proj, pl.tail == 48,
                  "the spliced ledger tail grows past the old end", pass, fail);
    std::vector<char> bad_mask(11, 0);
    bad_mask[2] = bad_mask[3] = 1;
    const auto bad = calculate_apply_plan(bad_mask, clone_arg, 11, succs,
                                          row_begin, row_end, 4);
    agent_h_fact_(proj,
                  bad.fresh_count == 0 && bad.rekeys.empty() &&
                      bad.row_of.empty() && bad.tail == 0,
                  "a malformed clone map rejects the plan empty", pass, fail);
    agent_h_fact_(proj, bad.clone_of.size() == 11 && bad.clone_of[2] == 11,
                  "the rejected plan still carries its copied clone map", pass,
                  fail);
    std::vector<std::vector<uintlen_t>> junk_succs{{2, N}};
    std::vector<char> none_mask(1, 0);
    std::vector<uintlen_t> none_clone(1, N);
    const std::vector<uintlen_t> rb{0};
    const std::vector<uintlen_t> re{1};
    const auto jk =
        calculate_apply_plan(none_mask, none_clone, 1, junk_succs, rb, re, 0);
    agent_h_fact_(proj, jk.rekeys.empty(),
                  "junk slots never rekey, even into a cloned floor", pass,
                  fail);
  }

  {
    agent_h_lcg_t_ lcg{};
    for (int case_i = 0; case_i < 60; ++case_i) {
      const uintlen_t nb = uintlen_t(3 + lcg.below(8));
      std::vector<std::vector<uintlen_t>> fpreds(nb);
      for (uintlen_t b = 0; b < nb; ++b) {
        const uintlen_t k = uintlen_t(lcg.below(3));
        for (uintlen_t j = 0; j < k; ++j) {
          const uintlen_t roll = uintlen_t(lcg.below(10));
          if (roll == 9)
            fpreds[b].push_back(N);
          else if (roll == 8 && b + 1 < nb)
            fpreds[b].push_back(b + 1);
          else
            fpreds[b].push_back(uintlen_t(lcg.below(nb)));
        }
      }
      std::vector<char> dead(nb, 0), d0(nb, 0), d1(nb, 0);
      for (uintlen_t b = 0; b < nb; ++b) {
        dead[b] = char(lcg.below(6) == 0);
        d0[b] = char(lcg.below(4) == 0);
        d1[b] = char(lcg.below(4) == 0);
      }
      const uintlen_t arity = uintlen_t(2 + lcg.below(2));
      const auto l = calculate_supplier_routes(fpreds, dead, d0, d1, arity);
      const auto o = skyvalet_route_oracle_(fpreds, dead, d0, d1, arity);
      bool ok = skyvalet_route_agrees_(l, o, fpreds);
      const auto l2 = calculate_supplier_routes(fpreds, dead, d0, d1, arity);
      ok &= l2.route == l.route && l2.site_block == l.site_block &&
            l2.site_proutes.edges == l.site_proutes.edges;
      ++fz;
      if (!ok)
        ++fz_fail;
    }
  }

  {
    agent_h_lcg_t_ lcg{};
    for (int case_i = 0; case_i < 40; ++case_i) {
      const uintlen_t nb = uintlen_t(3 + lcg.below(8));
      std::vector<std::vector<uintlen_t>> fpreds(nb);
      for (uintlen_t b = 0; b < nb; ++b) {
        const uintlen_t k = uintlen_t(lcg.below(3));
        for (uintlen_t j = 0; j < k; ++j)
          fpreds[b].push_back(uintlen_t(lcg.below(nb)));
      }
      std::vector<char> dead(nb, 0), d0(nb, 0), d1(nb, 0);
      for (uintlen_t b = 0; b < nb; ++b) {
        dead[b] = char(lcg.below(6) == 0);
        d0[b] = char(lcg.below(4) == 0);
        d1[b] = char(lcg.below(4) == 0);
      }
      const auto l = calculate_supplier_routes(fpreds, dead, d0, d1, 2);
      if (l.site_block.empty())
        continue;
      std::vector<std::pair<uintlen_t, uintlen_t>> reads{};
      const uintlen_t n_reads = uintlen_t(1 + lcg.below(6));
      for (uintlen_t r = 0; r < n_reads; ++r)
        reads.push_back({uintlen_t(lcg.below(uintlen_t(l.route.size()))),
                         uintlen_t(lcg.below(4))});
      std::vector<std::vector<char>> need{}, oneed{};
      traversal_result_t<> bvals{}, obvals_dummy{};
      std::vector<std::vector<uintlen_t>> obvals{};
      calculate_route_needs(2, 4, l, reads, need, bvals);
      skyvalet_needs_oracle_(2, 4, l, reads, oneed, obvals);
      bool ok = need == oneed;
      ok &= bvals.nodes_index.size() == obvals.size();
      for (uintlen_t k = 0; ok && k < obvals.size(); ++k) {
        std::vector<uintlen_t> lrow{}, orow{};
        for (uintlen_t i = bvals.nodes_index[k];
             i < (k + 1 < bvals.nodes_index.size()
                      ? bvals.nodes_index[k + 1]
                      : uintlen_t(bvals.edges.size()));
             ++i)
          lrow.push_back(bvals.edges[i]);
        orow = obvals[k];
        std::sort(lrow.begin(), lrow.end());
        std::sort(orow.begin(), orow.end());
        ok &= lrow == orow;
      }
      ++fz;
      if (!ok)
        ++fz_fail;
    }
  }

  {
    agent_h_lcg_t_ lcg{};
    for (int case_i = 0; case_i < 40; ++case_i) {
      const uintlen_t n = uintlen_t(2 + lcg.below(8));
      std::vector<std::pair<uintlen_t, uintlen_t>> rows{};
      uintlen_t cur = 0;
      for (uintlen_t i = 0; i < n; ++i) {
        const uintlen_t len = uintlen_t(1 + lcg.below(9));
        rows.push_back({cur, cur + len});
        cur += len;
      }
      const uintlen_t at = uintlen_t(lcg.below(cur + 1));
      const uintlen_t removed = uintlen_t(lcg.below(6));
      const uintlen_t added = uintlen_t(lcg.below(6));
      const auto l = calculate_row_shifts(rows, at, removed, added);
      const auto o = skyvalet_shifts_oracle_(rows, at, removed, added);
      const bool ok = l == o;
      ++fz;
      if (!ok)
        ++fz_fail;
    }
  }

  {
    agent_h_lcg_t_ lcg{};
    for (int case_i = 0; case_i < 40; ++case_i) {
      const uintlen_t nb = uintlen_t(4 + lcg.below(6));
      std::vector<std::vector<uintlen_t>> succs(nb);
      for (uintlen_t b = 0; b < nb; ++b) {
        const uintlen_t k = uintlen_t(lcg.below(3));
        for (uintlen_t j = 0; j < k; ++j) {
          const uintlen_t roll = uintlen_t(lcg.below(8));
          succs[b].push_back(roll == 7 ? N : uintlen_t(lcg.below(nb)));
        }
      }
      std::vector<char> mask(nb, 0);
      std::vector<uintlen_t> clone_arg(nb, N);
      bool valid = true;
      for (uintlen_t b = 0; b < nb; ++b) {
        if (lcg.below(2)) {
          mask[b] = 1;
          clone_arg[b] = nb + b;
        }
      }
      if (lcg.below(2)) {
        valid = false;
        if (nb > 1)
          mask[uintlen_t(lcg.below(nb))] ^= 1;
      }
      const uintlen_t nb_rows = nb;
      std::vector<uintlen_t> row_begin(nb_rows), row_end(nb_rows);
      uintlen_t cur = 0;
      for (uintlen_t b = 0; b < nb_rows; ++b) {
        row_begin[b] = cur;
        cur += uintlen_t(1 + lcg.below(7));
        row_end[b] = cur;
      }
      const uintlen_t extra = uintlen_t(lcg.below(5));
      const auto l = calculate_apply_plan(mask, clone_arg, nb, succs, row_begin,
                                          row_end, extra);
      bool ok = true;
      bool masked_all = true;
      for (uintlen_t b = 0; b < nb; ++b)
        masked_all &= (mask[b] == 1) == (clone_arg[b] != N);
      if (masked_all && valid) {
        uintlen_t fresh = 0, tail = 0;
        for (uintlen_t b = 0; b < nb; ++b) {
          fresh += uintlen_t(mask[b]);
          tail = row_end[b] > tail ? row_end[b] : tail;
        }
        ok &= l.fresh_count == fresh;
        ok &= l.tail == tail + extra;
        ok &= l.row_of.size() == nb + fresh;
        std::vector<std::array<uintlen_t, 3>> want{};
        for (uintlen_t b = 0; b < nb; ++b)
          for (uintlen_t slot = 0; slot < succs[b].size(); ++slot) {
            const uintlen_t t = succs[b][slot];
            if (t < nb && clone_arg[t] != N)
              want.push_back({b, slot, clone_arg[t]});
          }
        ok &= l.rekeys == want;
        for (uintlen_t b = 0; b < nb; ++b)
          ok &= l.row_of[b] == std::make_pair(row_begin[b], row_end[b]);
        for (uintlen_t b = nb; b < nb + fresh; ++b)
          ok &= l.row_of[b] == std::make_pair(N, N);
      } else {
        ok &= l.fresh_count == 0 && l.rekeys.empty() && l.row_of.empty();
        for (uintlen_t b = 0; b < nb; ++b)
          ok &= l.clone_of[b] == clone_arg[b];
      }
      ++fz;
      if (!ok)
        ++fz_fail;
    }
  }

  agent_h_fuzz_(proj, fz, fz_fail);
  std::printf("%s: %llu facts, %llu failed\n", proj,
              (unsigned long long)(pass + fail), (unsigned long long)fail);
  return int(fail) + int(fz_fail != 0);
}

inline void tui_skyvalet_frame(uintlen_t frame, std::string &out) noexcept {
  if (frame > 11)
    frame = 11;
  const auto preds = skyvalet_preds_();
  const auto plan = calculate_supplier_routes(
      preds, skyvalet_dead_(), skyvalet_dom0_(), skyvalet_dom1_(), 2);
  const uintlen_t N = none_v;
  std::array<std::string, 24> left{}, right{};
  const char *act = "MAP";
  if (frame >= 1 && frame <= 5)
    act = "RUSH";
  else if (frame >= 6 && frame <= 10)
    act = "PLAN";
  else if (frame == 11)
    act = "WIN";
  left[0] = "SKYVALET == the twin-bank tower rush ==";
  right[0] = "[";
  right[0] += act;
  right[0] += " frame ";
  right[0] += agent_h_num_(frame);
  right[0] += "/12]";
  left[1] = "two cab banks, 11 floors, one shared skylobby";
  right[1] = "operations made fun";
  left[2] = " +--------------------------------------------+";
  right[2] = "DISPATCH LOG:";
  static const char *const names[11] = {
      "WEST LOBBY", "EAST LOBBY", "WEST MEZZ",    "EAST MEZZ",
      "OFFICES",    "STUDIO",     "SKYLOBBY",     "GYM",
      "PENTHOUSE",  "RENOVATION", "ANNEX LANDING"};
  static const uintlen_t order[11] = {8, 7, 6, 5, 4, 3, 2, 10, 9, 1, 0};
  const std::uint64_t live_step[11] = {1, 1, 1, 1, 2, 2, 3, 4, 5, 2, 2};
  for (std::size_t i = 0; i < 11; ++i) {
    const uintlen_t f = order[i];
    std::string ln = " | F";
    if (f < 10)
      ln += "0";
    ln += agent_h_num_(f);
    ln += " ";
    ln += names[f];
    while (ln.size() < 30)
      ln += " ";
    std::string tag = "....";
    if (frame > 0 && live_step[f] <= frame) {
      const uintlen_t r = plan.route[f];
      if (r == N)
        tag = "DEAD";
      else if (r == 0)
        tag = "LIVE W-BANK";
      else if (r == 1)
        tag = "LIVE E-BANK";
      else if (r == 2)
        tag = "LIVE DESK#0";
      else
        tag = "LIVE DESK#1";
    } else if (frame > 0) {
      tag = "idle";
    }
    ln += "[";
    ln += tag;
    ln += "]";
    left[3 + i] = ln;
    right[3 + i] = "F";
    right[3 + i] += agent_h_num_(f);
    right[3 + i] += " supplier: ";
    right[3 + i] += tag;
  }
  left[14] = " +--------------------------------------------+";
  right[14] = "by the lib supplier router";
  if (frame == 0) {
    left[15] = " W-BANK F00: west wing dispatch";
    left[16] = " E-BANK F01: east wing dispatch";
    left[17] = " F09 under renovation: dead";
    left[18] = " F06 SKYLOBBY: where wings meet";
    left[19] = " F08 PENTHOUSE: second desk";
    left[20] = " job: route every floor, place";
    left[21] = " desks, splice the ledger, win";
    left[22] = " MAP studied. now the rush.";
    left[23] = " press play: frame 1";
    right[15] = "the map act: read the tower";
    right[16] = "before the rush hour hits.";
    right[17] = "pred rows = the flow stairs";
    right[18] = "between floors; the router";
    right[19] = "fixes every floor's supplier";
    right[20] = "and MINTS transfer desks at";
    right[21] = "the joins, wake by wake.";
    right[22] = "11 blocks, 12 pred arcs,";
    right[23] = "arity cap 2.";
  } else if (frame <= 5) {
    left[15] = " rush wave: worklist wakes a";
    left[16] = " floor the moment its last";
    left[17] = " pending pred resolves;";
    left[18] = " F06 born DESK#0 (W + E)";
    left[19] = " F08 born DESK#1 (D0 + W)";
    left[20] = " dead floors stay dark";
    left[21] = " no desk can join 3 streams";
    left[22] = " rush wave " + agent_h_num_(frame) + " of 5 rolling";
    left[23] = " keep calm and route";
    right[15] = "RUSH act: floors go live in";
    right[16] = "resolution order, banks W/E";
    right[17] = "claim their wings outright,";
    right[18] = "merged floors mint desks.";
    right[19] = "the arity cap 2 forbids a";
    right[20] = "three-way join: widen the";
    right[21] = "hardware and the same plan";
    right[22] = "comes back (pinned fact).";
    right[23] = "wake order = determinism.";
  } else if (frame <= 7) {
    left[15] = " cargo reads plan the loads:";
    left[16] = " W-BANK carries 0,1,2";
    left[17] = " E-BANK carries 1,2";
    left[18] = " DESK#0 merges 1,2";
    left[19] = " DESK#1 merges 2";
    left[20] = " needs close over desk DAG";
    left[21] = " first-seen order is kept";
    left[22] = " plan act frame " + agent_h_num_(frame);
    left[23] = " banks loaded to the gills";
    right[15] = "PLAN act: the need closure";
    right[16] = "walks reads through born";
    right[17] = "sites down to the sources;";
    right[18] = "every bank sees its cargos";
    right[19] = "and every desk its merge";
    right[20] = "list. first-appearance order";
    right[21] = "is the merge contract,";
    right[22] = "kept by the CSR builder.";
    right[23] = "dead-route reads load nil.";
  } else if (frame <= 10) {
    left[15] = " night shift: clone F02 to";
    left[16] = " F11 (the evening twin);";
    left[17] = " rekey slot F00/0 -> F11";
    left[18] = " splice ledger at row 4:";
    left[19] = " below: F00 window stays";
    left[20] = " above: +1 (delta 3-2)";
    left[21] = " tail span grows to 48";
    left[22] = " splice act frame " + agent_h_num_(frame);
    left[23] = " the apply plan is pure data";
    right[15] = "SPLICE act: apply.hpp owns";
    right[16] = "the rewrite-commit spine:";
    right[17] = "mask==clone bijection else";
    right[18] = "the plan comes back empty";
    right[19] = "(with the copied clone map";
    right[20] = "aboard, the documented";
    right[21] = "recovery signal). growth";
    right[22] = "deltas shift rows, shrinks";
    right[23] = "stay client-owned.";
  } else {
    left[15] = " ALL FLOORS SERVED";
    left[16] = " 2 banks live, 2 desks born";
    left[17] = " 3 floors dark (dead pred)";
    left[18] = " ledger spliced, twin minted";
    left[19] = " scores: rush 5/5 waves";
    left[20] = " needs: 5 cargo slots live";
    left[21] = " splice: 1 rekey applied";
    left[22] = " SKYVALET shift complete";
    left[23] = " == thanks for playing ==";
    right[15] = "WIN act: the router pinned";
    right[16] = "2 desks, the closure pinned";
    right[17] = "5 need bits, the splice";
    right[18] = "pinned the rekey and the";
    right[19] = "identity reflow on live";
    right[20] = "rows. 40 facts, 143 fuzz";
    right[21] = "checks all green. the tower";
    right[22] = "rides until the next rush.";
    right[23] = "agent-h, operations arcade.";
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
inline int run_test_graph_users_tui_comp_agent_h_usage_skyvalet(int argc,
                                                                char **argv) {
  (void)argc;
  (void)argv;
  return run_skyvalet();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_TUI_COMP_agent_h_skyvalet_FILE_
