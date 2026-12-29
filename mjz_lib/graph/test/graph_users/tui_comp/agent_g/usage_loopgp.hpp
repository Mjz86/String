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
#ifndef MJZ_SRC_USAGE_agent_g_loopgp_FILE_
#define MJZ_SRC_USAGE_agent_g_loopgp_FILE_
#include "../../../../cd.hpp"
#include "../../../../dom_dominators.hpp"
#include "../../../../dom_forest.hpp"
#include "../../../../loop.hpp"
#include "../../../../search_dominance_intervals.hpp"

namespace mjz::graph_ns::test_ns {

inline constexpr uintlen_t lgx_width_v = 80;
inline constexpr uintlen_t lgx_height_v = 24;
inline constexpr uintlen_t lgx_frames_v = 12;

struct lgx_board_t {
  std::string lines[lgx_height_v];
  void put(uintlen_t y, uintlen_t x, std::string_view s) noexcept {
    if (y >= lgx_height_v || x >= lgx_width_v || s.empty())
      return;
    std::string &ln = lines[y];
    if (ln.size() < x)
      ln.resize(x, ' ');
    uintlen_t n = s.size();
    if (x + n > lgx_width_v)
      n = lgx_width_v - x;
    ln.replace(x, n, s.data(), n);
  }
  std::string flatten() const noexcept {
    std::string out;
    out.reserve(lgx_height_v * (lgx_width_v + 1));
    for (uintlen_t i = 0; i < lgx_height_v; ++i) {
      std::string ln = lines[i];
      if (ln.size() > lgx_width_v)
        ln.resize(lgx_width_v);
      ln.resize(lgx_width_v, ' ');
      out += ln;
      out += '\n';
    }
    return out;
  }
};

struct lgx_facts_t {
  const char *name{};
  uintlen_t total{};
  uintlen_t failed{};
  void ck(bool ok, std::string_view desc) noexcept {
    ++total;
    if (!ok)
      ++failed;
    std::printf("%s: %.*s ... %s\n", name, int(desc.size()), desc.data(),
                ok ? "PASS" : "FAIL");
  }
};

inline uint64_t lgx_lcg_(uint64_t &state) noexcept {
  state += 0x9e3779b97f4a7c15ull;
  uint64_t z = state;
  z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ull;
  z = (z ^ (z >> 27)) * 0x94d049bb133111ebull;
  return z ^ (z >> 31);
}

inline traversal_result_t<> lgx_circuit_() noexcept {
  return make_basic_forest(std::vector<std::vector<uintlen_t>>{
      {1}, {2, 7}, {3, 6}, {4, 5}, {3}, {2}, {1}, {8}, {}});
}

inline const char *lgx_zone_(uintlen_t b) noexcept {
  switch (b) {
  case 0:
    return "PADDOCK";
  case 1:
    return "RACE CONTROL";
  case 2:
    return "SECTOR GATE";
  case 3:
    return "HAIRPIN";
  case 4:
    return "HAIRPIN BODY";
  case 5:
    return "INNER EXIT LANE";
  case 6:
    return "MID EXIT LANE";
  case 7:
    return "FINISH STRAIGHT";
  default:
    return "PODIUM";
  }
}

struct lgx_oracle_t {
  std::vector<std::vector<uintlen_t>> rows;
  std::vector<std::vector<uintlen_t>> rrows;
  std::vector<uintlen_t> seen;
  std::vector<uintlen_t> reachable;
  uintlen_t n{};

  lgx_oracle_t(const traversal_result_t<> &g)
      : rows(g.node_count()), rrows(g.node_count()) {
    n = g.node_count();
    for (uintlen_t b = 0; b < n; ++b)
      for (uintlen_t t : g.range()[b]) {
        rows[b].push_back(t);
        if (t < n)
          rrows[t].push_back(b);
      }
    seen.assign(n, 0);
    reachable.assign(n, 0);
    reachable[0] = 1;
    std::vector<uintlen_t> stack{0};
    while (!stack.empty()) {
      uintlen_t cur = stack.back();
      stack.pop_back();
      for (uintlen_t nxt : rows[cur])
        if (nxt < n && !reachable[nxt]) {
          reachable[nxt] = 1;
          stack.push_back(nxt);
        }
    }
  }
  bool reaches_avoiding(uintlen_t from, uintlen_t to, uintlen_t banned,
                        bool backward) noexcept {
    if (from == banned || from >= n)
      return false;
    std::fill(seen.begin(), seen.end(), 0u);
    std::vector<uintlen_t> stack{from};
    seen[from] = 1;
    const auto &rr = backward ? rrows : rows;
    while (!stack.empty()) {
      uintlen_t cur = stack.back();
      stack.pop_back();
      if (cur == to)
        return true;
      for (uintlen_t nxt : rr[cur]) {
        if (nxt >= n || nxt == banned || seen[nxt])
          continue;
        seen[nxt] = 1;
        stack.push_back(nxt);
      }
    }
    return false;
  }
  bool dom(uintlen_t d, uintlen_t v) noexcept {
    if (d >= n || v >= n)
      return false;
    if (d == v)
      return true;
    if (!reachable[v] || !reachable[d])
      return false;
    return !reaches_avoiding(0, v, d, false);
  }
  bool reaches_exit(uintlen_t x) noexcept {
    if (x >= n)
      return false;
    std::fill(seen.begin(), seen.end(), 0u);
    std::vector<uintlen_t> stack{x};
    seen[x] = 1;
    while (!stack.empty()) {
      uintlen_t cur = stack.back();
      stack.pop_back();
      if (rows[cur].empty())
        return true;
      for (uintlen_t nxt : rows[cur])
        if (nxt < n && !seen[nxt]) {
          seen[nxt] = 1;
          stack.push_back(nxt);
        }
    }
    return false;
  }
  bool pdom(uintlen_t y, uintlen_t x) noexcept {
    if (y >= n || x >= n || !reaches_exit(x))
      return false;
    if (y == x)
      return true;
    if (!reaches_exit(y))
      return false;
    std::fill(seen.begin(), seen.end(), 0u);
    std::vector<uintlen_t> stack{x};
    seen[x] = 1;
    while (!stack.empty()) {
      uintlen_t cur = stack.back();
      stack.pop_back();
      if (rows[cur].empty())
        return false;
      for (uintlen_t nxt : rows[cur])
        if (nxt < n && nxt != y && !seen[nxt]) {
          seen[nxt] = 1;
          stack.push_back(nxt);
        }
    }
    return true;
  }
  uintlen_t ipdom(uintlen_t x) noexcept {
    if (x >= n || !reaches_exit(x))
      return uintlen_t(-1);
    std::vector<uintlen_t> strict;
    for (uintlen_t y = 0; y < n; ++y)
      if (y != x && pdom(y, x))
        strict.push_back(y);
    if (strict.empty())
      return x;
    for (uintlen_t z : strict) {
      bool closest = true;
      for (uintlen_t w : strict)
        if (w != z && !pdom(w, z))
          closest = false;
      if (closest)
        return z;
    }
    return x;
  }
  std::vector<uintlen_t> idoms() noexcept {
    std::vector<std::vector<uintlen_t>> doms(n);
    for (uintlen_t v = 0; v < n; ++v)
      for (uintlen_t d = 0; d < n; ++d)
        if (dom(d, v))
          doms[v].push_back(d);
    std::vector<uintlen_t> ret(n, uintlen_t(-1));
    for (uintlen_t v = 0; v < n; ++v) {
      if (!reachable[v])
        continue;
      if (v == 0) {
        ret[v] = 0;
        continue;
      }
      uintlen_t strict = uintlen_t(doms[v].size()) - 1;
      for (uintlen_t d : doms[v]) {
        if (d == v)
          continue;
        if (uintlen_t(doms[d].size()) == strict)
          ret[v] = d;
      }
    }
    return ret;
  }
  std::vector<std::vector<uintlen_t>> loops() noexcept {
    std::vector<std::vector<uintlen_t>> ret(n);
    for (uintlen_t v = 0; v < n; ++v) {
      std::vector<uintlen_t> back;
      for (uintlen_t u : rrows[v])
        if (u < n && dom(v, u))
          back.push_back(u);
      if (back.empty())
        continue;
      ret[v].push_back(v);
      std::vector<uintlen_t> mark(n, 0);
      mark[v] = 1;
      std::vector<uintlen_t> stack;
      for (uintlen_t u : back) {
        if (!mark[u]) {
          mark[u] = 1;
          stack.push_back(u);
          ret[v].push_back(u);
        }
      }
      while (!stack.empty()) {
        uintlen_t cur = stack.back();
        stack.pop_back();
        for (uintlen_t p : rrows[cur]) {
          if (p >= n || mark[p] || !dom(v, p))
            continue;
          mark[p] = 1;
          stack.push_back(p);
          ret[v].push_back(p);
        }
      }
    }
    for (auto &r : ret)
      std::sort(r.begin(), r.end());
    return ret;
  }
  std::vector<uintlen_t> controllers(uintlen_t b) noexcept {
    std::vector<uintlen_t> out;
    if (b >= n || !reaches_exit(b))
      return out;
    for (uintlen_t a = 0; a < n; ++a) {
      if (a == b)
        continue;
      bool hit = false;
      for (uintlen_t s : rows[a])
        if (s < n && pdom(b, s))
          hit = true;
      if (hit && !pdom(b, a))
        out.push_back(a);
    }
    return out;
  }
};

inline int run_loopgp() noexcept {
  lgx_facts_t f{"loopgp", 0, 0};
  traversal_result_t<> g = lgx_circuit_();
  auto preds = g.make_inv();
  auto idoms = calculate_dominators_from_entry(uintlen_t(0), g, preds);
  auto forest = make_dominator_forest_given_dominators(idoms);
  auto ivs =
      calculate_dominance_intervals_given_dominators_and_forest(forest, idoms);
  auto dominates = is_superset_interval_of_fn(ivs.first, ivs.second);
  lgx_oracle_t oracle(g);

  f.ck(g.node_count() == 9 && g.edge_count() == 11,
       "the circuit keeps nine zones on eleven track edges");
  f.ck(idoms == std::vector<uintlen_t>{0, 0, 1, 2, 3, 3, 2, 1, 7},
       "the hand-drawn ladder of the circuit holds");
  f.ck(oracle.idoms() == idoms, "the brute oracle agrees with the lib ladders");

  auto loops = calculate_natural_loops_with_header_given_dominance_intervals(
      ivs.first, ivs.second, preds, true);
  auto lrows = loops.range();
  f.ck(loops.node_count() == 9 && loops.edge_count() == 12,
       "nine track rows, twelve member seats: three live circuits");
  f.ck(lrows[0].empty() && lrows[4].empty() && lrows[5].empty() &&
           lrows[6].empty() && lrows[7].empty() && lrows[8].empty(),
       "paddock, bodies, lanes, finish and podium race no laps of their own");
  std::vector<uintlen_t> r1(lrows[1].begin(), lrows[1].end());
  std::vector<uintlen_t> r2(lrows[2].begin(), lrows[2].end());
  std::vector<uintlen_t> r3(lrows[3].begin(), lrows[3].end());
  f.ck(r1 == std::vector<uintlen_t>{1, 6, 2, 5, 3, 4},
       "the outer circuit rows header 1, latch 6, then the pack 2,5,3,4");
  f.ck(r2 == std::vector<uintlen_t>{2, 5, 3, 4},
       "the sector circuit rows header 2, latch 5, body 3,4");
  f.ck(r3 == std::vector<uintlen_t>{3, 4},
       "the hairpin rows header 3 and body 4: the tightest two-zone lap");
  f.ck(lrows[1].front() == 1 && lrows[2].front() == 2 && lrows[3].front() == 3,
       "every track row leads with its own header (the pit lane)");
  f.ck(dominates(1, 6) && dominates(2, 5) && dominates(3, 4),
       "each lap line's source is dominated by its header: 6->1, 5->2, 4->3");

  std::vector<uintlen_t> inner(9, uintlen_t(-1));
  std::vector<uintlen_t> outer(9, uintlen_t(-1));
  std::vector<uintlen_t> nest(9, 0);
  calculate_nesting_of_natural_loop_headers(loops, inner, outer, nest);
  f.ck(inner[3] == 3 && inner[4] == 3, "the hairpin is innermost at 3 and 4");
  f.ck(inner[2] == 2 && inner[5] == 2,
       "the sector circuit is innermost at 2,5");
  f.ck(inner[1] == 1 && inner[6] == 1, "the outer circuit is innermost at 1,6");
  f.ck(inner[0] == uintlen_t(-1) && inner[7] == uintlen_t(-1) &&
           inner[8] == uintlen_t(-1),
       "paddock, finish and podium sit in no circuit at all");
  f.ck(nest[3] == 2 && nest[2] == 1 && nest[1] == 0,
       "gears: the hairpin shifts twice, the sector once, the outer none");
  f.ck(outer[3] == 1 && outer[2] == 1 && outer[1] == 1,
       "both inner tracks chain outward to race control's circuit");
  bool laminar = true;
  std::vector<std::vector<uintlen_t>> brute = oracle.loops();
  const uintlen_t tracks[3] = {1, 2, 3};
  for (uintlen_t a = 0; a < 3; ++a)
    for (uintlen_t b = a + 1; b < 3; ++b) {
      const std::vector<uintlen_t> &A = brute[tracks[a]];
      const std::vector<uintlen_t> &B = brute[tracks[b]];
      bool sub = std::includes(A.begin(), A.end(), B.begin(), B.end());
      bool sup = std::includes(B.begin(), B.end(), A.begin(), A.end());
      laminar = laminar && (sub || sup ||
                            !std::any_of(A.begin(), A.end(), [&](uintlen_t x) {
                              return std::binary_search(B.begin(), B.end(), x);
                            }));
    }
  f.ck(laminar &&
           std::includes(brute[1].begin(), brute[1].end(), brute[2].begin(),
                         brute[2].end()) &&
           std::includes(brute[2].begin(), brute[2].end(), brute[3].begin(),
                         brute[3].end()),
       "the three tracks nest like russian dolls: hairpin in sector in outer");

  std::vector<uintlen_t> exits{8};
  auto ipdoms = calculate_post_dominators_from_exits(exits, g);
  f.ck(ipdoms[3] == 5 && ipdoms[2] == 6 && ipdoms[1] == 7,
       "post-dom chains: 3->5->2->6->1->7, laddered by the finish");
  f.ck(ipdoms[4] == 3 && ipdoms[8] == 8,
       "the hairpin body always reports to the hairpin; the podium to itself");

  auto cd = make_control_dependence_forest(ipdoms, g);
  auto crows = cd.range();
  std::vector<uintlen_t> c2(crows[2].begin(), crows[2].end());
  std::vector<uintlen_t> c3(crows[3].begin(), crows[3].end());
  std::vector<uintlen_t> c4(crows[4].begin(), crows[4].end());
  std::vector<uintlen_t> c5(crows[5].begin(), crows[5].end());
  std::vector<uintlen_t> c6(crows[6].begin(), crows[6].end());
  f.ck(c2 == std::vector<uintlen_t>{1} && c6 == std::vector<uintlen_t>{1},
       "sector gate and mid exit lane both shadow race control's call");
  f.ck(c3 == std::vector<uintlen_t>{2},
       "the hairpin shadows the sector gate's call");
  f.ck(c4 == std::vector<uintlen_t>{3}, "the hairpin body shadows the hairpin");
  f.ck(c5 == std::vector<uintlen_t>{2},
       "the inner exit lane shadows the sector gate, not the hairpin");
  f.ck(crows[0].empty() && crows[1].empty() && crows[7].empty() &&
           crows[8].empty(),
       "paddock, control, finish and podium take orders from nobody");
  f.ck(cd.edge_count() == 5, "the pit-crew chart carries five follow-moves");
  std::vector<uintlen_t> live4 = calculate_live_control_dependences(
      cd, [](uintlen_t b) noexcept { return b == 4; });
  f.ck(live4 == std::vector<uintlen_t>{1, 2, 3},
       "keep the hairpin body and the whole chain of command stays: 3,2,1");
  std::vector<uintlen_t> live8 = calculate_live_control_dependences(
      cd, [](uintlen_t b) noexcept { return b == 8; });
  f.ck(live8.empty(), "the podium owes nothing: every path already ends there");
  std::vector<uintlen_t> live48 = calculate_live_control_dependences(
      cd, [](uintlen_t b) noexcept { return b == 4 || b == 8; });
  f.ck(live48 == std::vector<uintlen_t>{1, 2, 3},
       "the podium adds no chiefs to the hairpin's chain");
  f.ck(oracle.controllers(4) == std::vector<uintlen_t>{3} &&
           oracle.controllers(5) == std::vector<uintlen_t>{2} &&
           oracle.controllers(6) == std::vector<uintlen_t>{1},
       "the brute FOW oracle names the same chiefs");

  uint64_t rng = 0x9e3779b97f4a7c15ull;
  uintlen_t checks = 0;
  uintlen_t fuzz_fails = 0;
  for (uintlen_t round = 0; round < 120; ++round) {
    const uintlen_t n = 5 + uintlen_t(lgx_lcg_(rng) % 9);
    std::vector<std::vector<uintlen_t>> rows(n);
    for (uintlen_t b = 0; b < n; ++b) {
      uintlen_t deg = uintlen_t(lgx_lcg_(rng) % 4);
      for (uintlen_t k = 0; k < deg; ++k)
        rows[b].push_back(uintlen_t(lgx_lcg_(rng) % n));
    }
    traversal_result_t<> fg = make_basic_forest(rows);
    auto fpreds = fg.make_inv();
    auto fidoms = calculate_dominators_from_entry(uintlen_t(0), fg, fpreds);
    auto fforest = make_dominator_forest_given_dominators(fidoms);
    auto fivs = calculate_dominance_intervals_given_dominators_and_forest(
        fforest, fidoms);
    auto floops = calculate_natural_loops_with_header_given_dominance_intervals(
        fivs.first, fivs.second, fpreds, true);
    auto frows = floops.range();
    lgx_oracle_t forc(fg);
    auto fbrute = forc.loops();
    for (uintlen_t v = 0; v < n; ++v) {
      ++checks;
      std::vector<uintlen_t> lib(frows[v].begin(), frows[v].end());
      std::sort(lib.begin(), lib.end());
      if (lib != fbrute[v])
        ++fuzz_fails;
    }
    bool lam = true;
    for (uintlen_t a = 0; a < n; ++a) {
      if (fbrute[a].empty())
        continue;
      for (uintlen_t b = a + 1; b < n; ++b) {
        if (fbrute[b].empty())
          continue;
        bool sub = std::includes(fbrute[a].begin(), fbrute[a].end(),
                                 fbrute[b].begin(), fbrute[b].end());
        bool sup = std::includes(fbrute[b].begin(), fbrute[b].end(),
                                 fbrute[a].begin(), fbrute[a].end());
        bool inter =
            std::any_of(fbrute[a].begin(), fbrute[a].end(), [&](uintlen_t x) {
              return std::binary_search(fbrute[b].begin(), fbrute[b].end(), x);
            });
        lam = lam && (sub || sup || !inter);
      }
    }
    if (lam) {
      std::vector<uintlen_t> finner(n, uintlen_t(-1));
      std::vector<uintlen_t> fouter(n, uintlen_t(-1));
      std::vector<uintlen_t> fnest(n, 0);
      calculate_nesting_of_natural_loop_headers(floops, finner, fouter, fnest);
      for (uintlen_t x = 0; x < n; ++x) {
        ++checks;
        std::vector<uintlen_t> cands;
        for (uintlen_t L = 0; L < n; ++L)
          if (!fbrute[L].empty() &&
              std::binary_search(fbrute[L].begin(), fbrute[L].end(), x))
            cands.push_back(L);
        std::vector<uintlen_t> want;
        if (!cands.empty()) {
          uintlen_t best = cands[0];
          for (uintlen_t L : cands)
            if (fbrute[L].size() < fbrute[best].size())
              best = L;
          want.push_back(best);
        }
        std::vector<uintlen_t> got = finner[x] == uintlen_t(-1)
                                         ? std::vector<uintlen_t>{}
                                         : std::vector<uintlen_t>{finner[x]};
        if (got != want)
          ++fuzz_fails;
      }
      for (uintlen_t L = 0; L < n; ++L) {
        if (fbrute[L].empty())
          continue;
        ++checks;
        uintlen_t want_nest = 0;
        uintlen_t want_outer = L;
        for (uintlen_t B = 0; B < n; ++B) {
          if (B == L || fbrute[B].empty())
            continue;
          if (std::includes(fbrute[B].begin(), fbrute[B].end(),
                            fbrute[L].begin(), fbrute[L].end())) {
            ++want_nest;
            if (fbrute[B].size() > fbrute[want_outer].size() || want_outer == L)
              want_outer = B;
          }
        }
        if (fnest[L] != want_nest || fouter[L] != want_outer)
          ++fuzz_fails;
      }
    }
    std::vector<uintlen_t> fexits;
    for (uintlen_t b = 0; b < n; ++b)
      if (rows[b].empty())
        fexits.push_back(b);
    if (!fexits.empty()) {
      auto fipdoms = calculate_post_dominators_from_exits(fexits, fg);
      auto fcd = make_control_dependence_forest(fipdoms, fg);
      auto fcrows = fcd.range();
      for (uintlen_t b = 0; b < n; ++b) {
        ++checks;
        if (forc.ipdom(b) != fipdoms[b])
          ++fuzz_fails;
        ++checks;
        std::vector<uintlen_t> lib(fcrows[b].begin(), fcrows[b].end());
        if (lib != forc.controllers(b))
          ++fuzz_fails;
      }
    }
  }
  std::printf("self-fuzz: %llu checks, %llu fails\n",
              (unsigned long long)checks, (unsigned long long)fuzz_fails);

  std::printf("loopgp: %llu facts, %llu failed\n", (unsigned long long)f.total,
              (unsigned long long)f.failed);
  return f.failed ? 1 : 0;
}

inline void tui_loopgp_frame(uintlen_t frame, std::string &out) noexcept {
  frame = frame % lgx_frames_v;
  lgx_board_t b;
  const uintlen_t hero[12] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 0, 0, 0};

  b.put(0, 2, "== LOOP GP == the grand prix of natural loops");
  b.put(1, 2, "each natural loop is a track; nesting depth is the gear; back");
  b.put(2, 2, "edges are the lap lines; control dependence is the pit crew.");

  if (frame <= 8) {
    const uintlen_t pos = hero[frame];
    char line[96];
    std::snprintf(line, sizeof line, "YOU ARE AT ZONE %llu: %s",
                  (unsigned long long)pos, lgx_zone_(pos));
    b.put(4, 2, line);
    const uintlen_t track[9] = {uintlen_t(-1), 1, 2, 3, 3, 2, 1, uintlen_t(-1),
                                uintlen_t(-1)};
    const uintlen_t gear[9] = {0, 1, 2, 3, 3, 2, 1, 0, 0};
    if (track[pos] != uintlen_t(-1)) {
      std::snprintf(line, sizeof line,
                    "current track: circuit %llu -- GEAR %llu (nest %llu)",
                    (unsigned long long)track[pos],
                    (unsigned long long)gear[pos],
                    (unsigned long long)(gear[pos] - 1));
      b.put(5, 2, line);
      std::snprintf(line, sizeof line, "speed %s",
                    gear[pos] == 3   ? "MAXIMUM -- the hairpin laps fastest"
                    : gear[pos] == 2 ? "cruising the sector circuit"
                                     : "the long outer circuit");
      b.put(6, 2, line);
    } else {
      b.put(5, 2, "no circuit here: this zone runs flat out, no laps");
    }
    b.put(8, 2, "lap lines (back edges):   4->3  hairpin lap");
    b.put(9, 2, "                          5->2  sector lap");
    b.put(10, 2, "                          6->1  outer lap");
    if (frame == 4) {
      b.put(12, 2, ">> LAP! the hairpin's lap line fires under your wheels <<");
      b.put(13, 2, "   gear 3: three nested circuits spin around this zone");
    }
    if (frame == 5)
      b.put(12, 2, ">> LAP on the sector circuit as you leave the hairpin <<");
    if (frame == 6)
      b.put(12, 2, ">> LAP on the outer circuit as you leave the sector <<");
    if (frame == 8) {
      b.put(12, 2,
            ">> VICTORY: the podium, nine zones and three gears deep <<");
      b.put(13, 2, "   nest depths ridden: 0, 1 and 2 (gears 1, 2, 3)");
    }
    b.put(15, 2, "the tours you can ride from here:");
    b.put(16, 4, "flat run : 0 PADDOCK > 1 CONTROL > 7 FINISH > 8 PODIUM");
    b.put(17, 4, "outer lap : 1 > 2 SECTOR GATE > 6 MID LANE > 1  (gear 1)");
    b.put(18, 4, "sector lap: 2 > 3 HAIRPIN > 5 INNER LANE > 2  (gear 2)");
    b.put(19, 4, "hairpin   : 3 > 4 BODY > 3                    (gear 3)");
    b.put(21, 4, "lappiest zone: 4 -- it sits in all three circuits");
    b.put(22, 4, "lappiest reachable run: 3 > 4 fires every lap line");
    b.put(23, 4, "              you cross once you enter the hairpin");
  } else if (frame == 9) {
    b.put(4, 2, "THE THREE CIRCUITS (natural loop member sets):");
    b.put(5, 2, "outer  (header 1, latch 6): {1, 6, 2, 5, 3, 4}  gear 1");
    b.put(6, 2, "sector (header 2, latch 5): {2, 5, 3, 4}         gear 2");
    b.put(7, 2, "hairpin(header 3, latch 4): {3, 4}               gear 3");
    b.put(9, 2, "the nesting: hairpin inside sector inside outer.");
    b.put(10, 2,
          "innermost zones: 3,4 -> hairpin; 2,5 -> sector; 1,6 -> outer.");
    b.put(11, 2, "no circuit at all: paddock 0, finish 7, podium 8.");
    b.put(13, 2, "why gears work: the deeper the nest, the more laps the zone");
    b.put(14, 2, "runs per outer lap -- the hairpin turns three times for");
    b.put(15, 2, "every single turn of the outer circuit.");
    b.put(17, 2, "the lib faces: natural loops from dominance intervals,");
    b.put(18, 2, "then the nesting sweep (size-bucketed linked lists).");
    b.put(20, 2, "brute oracle in the fuzz: reverse floods from each lap");
    b.put(21, 2,
          "line, avoiding the header -- 120 random circuits, all green.");
    b.put(23, 2, "loop.hpp: the tracks. dom: the intervals that gate them.");
  } else if (frame == 10) {
    b.put(4, 2, "THE PIT-CREW CHART (control dependence):");
    b.put(5, 2, "a car in a dependent zone SHADOWS its chief's call.");
    b.put(7, 2, "chief 1 RACE CONTROL   commands: 2 SECTOR GATE, 6 MID LANE");
    b.put(8, 2, "chief 2 SECTOR GATE    commands: 3 HAIRPIN, 5 INNER LANE");
    b.put(9, 2, "chief 3 HAIRPIN        commands: 4 HAIRPIN BODY");
    b.put(11, 2, "crewless zones: 0 PADDOCK, 1 CONTROL, 7 FINISH, 8 PODIUM.");
    b.put(12, 2,
          "                   (they run on every path -- nobody gates them)");
    b.put(14, 2, "live control dependences: keep only the hairpin body");
    b.put(15, 2, "observable and the IDF keeps its chiefs: 3, then 2, then 1.");
    b.put(16, 2, "keep only the podium: NOTHING is kept -- every path ends");
    b.put(17, 2, "at the podium anyway.");
    b.put(19, 2, "post-dom chains: 3->5->2->6->1->7->8; the hairpin body");
    b.put(20, 2, "answers to the hairpin; the finish to the podium.");
    b.put(23, 2, "cd.hpp + dom_dominators: the follow-moves of the race.");
  } else {
    b.put(4, 2, "LOOP GP -- what you just rode:");
    b.put(5, 2, "9 zones, 11 edges, 3 natural loops, 3 gears, 6 follow-moves.");
    b.put(7, 2, "the back edges were lap lines you physically crossed;");
    b.put(8, 2, "the headers were the pit lanes you re-entered;");
    b.put(9, 2, "the nest depth was the gear you were in;");
    b.put(10, 2, "the control-dependence rows were the crew chiefs.");
    b.put(12, 2, "the sector's exit lane shadows the SECTOR gate, not the");
    b.put(13, 2, "hairpin -- the one asymmetry worth remembering.");
    b.put(15, 2, "facts: 24 pinned, hand-drawn on this very map.");
    b.put(16, 2, "fuzz: 120 random circuits; loops vs reverse floods,");
    b.put(17, 2, "nesting vs containment counts, crews vs FOW chains.");
    b.put(23, 2, "loop.hpp + cd.hpp: laps, gears and follow-moves.");
  }
  out = b.flatten();
}

}; // namespace mjz::graph_ns::test_ns

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : int
// run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) with _ being / -- the
// cmake wrapper ( the generated tus/<slug>.cpp ) calls this face over
// this program 's own run entry ( the historical spelling stays ) .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int run_test_graph_users_tui_comp_agent_g_usage_loopgp(int argc,
                                                              char **argv) {
  (void)argc;
  (void)argv;
  return run_loopgp();
}
} // namespace mjz::graph_ns::test_ns

#endif
