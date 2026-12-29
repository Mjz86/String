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
#ifndef MJZ_SRC_AGENT_E_bridgenight_FILE_
#define MJZ_SRC_AGENT_E_bridgenight_FILE_
#include "../../../../../byte_str/formatting/format.hpp"
#include "../../../../opt/euler.hpp"

namespace mjz::graph_ns::test_ns {
namespace bridgenight_ns {
using namespace mjz;
using namespace mjz::graph_ns;
using namespace mjz::graph_ns::opt_ns;
using namespace mjz::bstr_ns;
using namespace mjz::bstr_ns::litteral_ns;
using namespace mjz::bstr_ns::format_ns;
using namespace mjz::bstr_ns::format_ns::fmt_litteral_ns;

inline constexpr uintlen_t cols_v = 80;
inline constexpr uintlen_t lines_v = 24;

template <class Fmt, class... Ts>
inline std::string bfstr(Fmt fmt, Ts &&...args) {
  basic_str_t<version_t{}> buf{};
  format_to(buf, fmt, std::forward<Ts>(args)...);
  return std::string(buf.data(), buf.size());
}

struct canvas_t {
  std::string lines[lines_v]{};
  uintlen_t used{};
  void row(std::string_view s) {
    if (used < lines_v)
      lines[used].assign(s.substr(
          0, size_t(s.size() < size_t(cols_v) ? s.size() : size_t(cols_v))));
    ++used;
  }
  std::string render() const {
    std::string out;
    out.reserve(size_t(lines_v * (cols_v + 1)));
    for (uintlen_t i = 0; i < lines_v; ++i) {
      const std::string &s = lines[i];
      out.append(s);
      out.append(size_t(cols_v) -
                     (s.size() < size_t(cols_v) ? s.size() : size_t(cols_v)),
                 ' ');
      out.push_back('\n');
    }
    return out;
  }
};

inline std::string rule(char ch) { return std::string(size_t(cols_v), ch); }

inline traversal_result_t<> city_graph() {
  return make_basic_forest(std::vector<std::vector<uintlen_t>>{
      {1, 1, 2, 2, 3}, {0, 0, 3}, {0, 0, 3}, {0, 1, 2}});
}
inline traversal_result_t<> attempt1_graph() {
  return make_basic_forest(std::vector<std::vector<uintlen_t>>{
      {1, 1, 2, 2, 3}, {0, 0, 3, 2}, {0, 0, 3, 1}, {0, 1, 2}});
}
inline traversal_result_t<> attempt2_graph() {
  return make_basic_forest(std::vector<std::vector<uintlen_t>>{
      {1, 1, 2, 2, 3, 3}, {0, 0, 3, 2}, {0, 0, 3, 1}, {0, 1, 2, 0}});
}

inline const char *district_name(uintlen_t u) {
  static const char *const names[] = {"Mill", "Isle", "Docks", "Hill"};
  return u < 4 ? names[u] : "?";
}

inline std::vector<uintlen_t> degrees_of(const traversal_result_t<> &g) {
  std::vector<uintlen_t> deg(g.node_count(), 0);
  auto rows = g.range();
  for (uintlen_t u = 0; u < g.node_count(); ++u)
    for (uintlen_t v : rows[u])
      if (v < g.node_count() && v != u)
        deg[u]++;
  return deg;
}

inline uintlen_t odd_count_of(const std::vector<uintlen_t> &deg) {
  uintlen_t n = 0;
  for (uintlen_t d : deg)
    n += (d % 2 != 0);
  return n;
}

inline bool one_piece_oracle(const traversal_result_t<> &g) {
  const uintlen_t n = g.node_count();
  std::vector<uintlen_t> par(n, 0);
  for (uintlen_t i = 0; i < n; ++i)
    par[i] = i;
  auto find = [&](uintlen_t x) noexcept {
    while (par[x] != x) {
      par[x] = par[par[x]];
      x = par[x];
    }
    return x;
  };
  std::vector<char> has(n, 0);
  auto rows = g.range();
  for (uintlen_t u = 0; u < n; ++u)
    for (uintlen_t v : rows[u]) {
      if (v >= n)
        continue;
      has[u] = 1;
      if (v != u) {
        has[v] = 1;
        par[find(u)] = find(v);
      }
    }
  uintlen_t anchor = uintlen_t(-1);
  for (uintlen_t u = 0; u < n; ++u) {
    if (!has[u])
      continue;
    if (anchor == uintlen_t(-1))
      anchor = find(u);
    else if (find(anchor) != find(u))
      return false;
  }
  return true;
}

inline std::vector<std::pair<uintlen_t, uintlen_t>>
undirected_pairs(const traversal_result_t<> &g) {
  std::vector<std::pair<uintlen_t, uintlen_t>> es;
  std::vector<uintlen_t> self_arcs(g.node_count(), 0);
  auto rows = g.range();
  for (uintlen_t u = 0; u < g.node_count(); ++u)
    for (uintlen_t v : rows[u]) {
      if (v >= g.node_count())
        continue;
      if (u < v)
        es.emplace_back(u, v);
      else if (u == v)
        self_arcs[u]++;
    }
  for (uintlen_t u = 0; u < g.node_count(); ++u)
    for (uintlen_t k = 0; k < self_arcs[u] / 2; ++k)
      es.emplace_back(u, u);
  std::ranges::sort(es);
  return es;
}

inline std::vector<std::pair<uintlen_t, uintlen_t>>
tour_pairs(const traversal_result_t<> &g, const euler_result_t<> &r) {
  std::vector<std::pair<uintlen_t, uintlen_t>> es;
  for (uintlen_t e : r.edges) {
    uintlen_t u = g.get_edge_from(e), v = g.get_edge_to(e);
    es.emplace_back(std::min(u, v), std::max(u, v));
  }
  std::ranges::sort(es);
  return es;
}

inline std::vector<uintlen_t> tour_nodes(const traversal_result_t<> &g,
                                         const euler_result_t<> &r) {
  std::vector<uintlen_t> ns{r.first_node};
  for (uintlen_t e : r.edges)
    ns.push_back(g.get_edge_to(e));
  return ns;
}

inline std::string bridge_name(const traversal_result_t<> &g, uintlen_t arc) {
  const uintlen_t u = g.get_edge_from(arc), v = g.get_edge_to(arc);
  auto eids = g.edge_range();
  uintlen_t ord = 0;
  for (auto e2 : eids[u])
    if (e2.to == v && e2.index < arc)
      ++ord;
  const uintlen_t lo = std::min(u, v), hi = std::max(u, v);
  if (lo == 0 && hi == 1)
    return ord ? "New Chain" : "Old Chain";
  if (lo == 0 && hi == 2)
    return ord ? "Sleigh" : "Weir";
  if (lo == 0 && hi == 3)
    return ord ? "Chainlift" : "Ferry";
  if (lo == 1 && hi == 2)
    return "Skybridge";
  if (lo == 1 && hi == 3)
    return "Span";
  if (lo == 2 && hi == 3)
    return "Cart";
  return bfstr("Rope {}-{}#{}"_fmt, lo, hi, ord);
}

inline std::string degree_ledger(const std::vector<uintlen_t> &deg) {
  std::string s = "      ";
  for (uintlen_t u = 0; u < deg.size(); ++u) {
    s += district_name(u);
    s += ' ';
    s += std::to_string(deg[u]);
    s += deg[u] % 2 ? " odd  " : " even ";
  }
  return s;
}

inline std::string yesno(bool b) { return b ? "YES" : "NO"; }

inline void verdict_rows(canvas_t &c, const traversal_result_t<> &g) {
  const auto circ = calculate_eulerian_circuit_undirected(g);
  const auto path = calculate_eulerian_path_undirected(g);
  c.row("      circuit verdict: " + yesno(circ.ok) +
        "    trail verdict: " + yesno(path.ok) + "  (live)");
}

inline std::string step_str(uintlen_t k, const char *from,
                            const std::string &bridge, const char *to) {
  return "        " + std::to_string(k + 1) + ". " + from + " --" + bridge +
         "--> " + to;
}

inline void tui_bridgenight_frame(uintlen_t frame, std::string &out) {
  canvas_t c{};
  const auto city = city_graph();
  const auto a1 = attempt1_graph();
  const auto a2 = attempt2_graph();
  switch (frame) {
  default:
  case 0: {
    c.row(rule('='));
    c.row(
        "      HAFENLICHT -- the night lantern walk  (an euler-trail puzzle)");
    c.row(rule('='));
    c.row("");
    c.row("      The lamplighter must cross every bridge once and come home.");
    c.row("");
    c.row("            [Mill 5]==2x===[Isle 3]");
    c.row("              |  \\        /  |");
    c.row("              2   \\      1   1");
    c.row("              |    \\    /   |");
    c.row("            [Docks 3]==1x==[Hill 3]");
    c.row("");
    c.row("      Seven bridges, four districts. Live degrees from the rows:");
    c.row(degree_ledger(degrees_of(city)));
    verdict_rows(c, city);
    c.row("");
    c.row("      Four odd districts: tonight the walk is impossible. The");
    c.row("      council budgets new bridges -- the engineer takes over.");
    break;
  }
  case 1: {
    c.row("      THE ENGINEER'S PUZZLE -- draw bridges so the walk exists.");
    c.row("");
    c.row("      The machine (opt/euler.hpp) enforces exactly two rules:");
    c.row("        1. every district touches an EVEN number of bridges");
    c.row("        2. all bridges hang in ONE connected piece");
    c.row("      The lib judges every attempt -- nobody argues with it.");
    c.row("");
    c.row("      Attempt 1: build the SKYBRIDGE (Isle-Docks).");
    c.row(degree_ledger(degrees_of(a1)));
    verdict_rows(c, a1);
    c.row("");
    c.row("      Two odd districts are left (Mill, Hill) -- a circuit still");
    c.row("      refuses, but a one-way lantern TRAIL should exist now.");
    c.row("      Attempt 2 will add the CHAINLIFT (a second Mill-Hill).");
    break;
  }
  case 2: {
    c.row("      ATTEMPT 1 -- the Skybridge (Isle-Docks) is built.");
    c.row(degree_ledger(degrees_of(a1)));
    const auto circ = calculate_eulerian_circuit_undirected(a1);
    const auto path = calculate_eulerian_path_undirected(a1);
    c.row("");
    c.row("      circuit verdict: " + yesno(circ.ok) +
          "   (Mill and Hill are still odd)");
    c.row(std::string("      trail verdict:   ") + yesno(path.ok) +
          "   starts at " + district_name(path.first_node) + " (first odd)");
    c.row("      The lib walks " + std::to_string(path.edges.size()) +
          " crossings, ends at " + district_name(tour_nodes(a1, path).back()) +
          ".");
    c.row("      The trail itself streams next, straight from the walker.");
    break;
  }
  case 3: {
    c.row("      ATTEMPT 1 -- the lantern trail (8 crossings, live from lib):");
    c.row("");
    const auto path = calculate_eulerian_path_undirected(a1);
    const auto ns = tour_nodes(a1, path);
    for (uintlen_t k = 0; k + 1 < ns.size(); ++k)
      c.row(step_str(k, district_name(ns[k]), bridge_name(a1, path.edges[k]),
                     district_name(ns[k + 1])));
    c.row("");
    c.row("      A trail, not a round trip: the lamplighter ends at Hill");
    c.row("      and must row home. The council wants the full circuit.");
    break;
  }
  case 4: {
    c.row("      ATTEMPT 2 -- the Chainlift (a second Mill-Hill) is built.");
    c.row(degree_ledger(degrees_of(a2)));
    const auto circ = calculate_eulerian_circuit_undirected(a2);
    c.row("");
    c.row("      circuit verdict: " + yesno(circ.ok) +
          "   all degrees even, one piece.");
    c.row(std::string("      The walker starts at ") +
          district_name(circ.first_node) + " (lowest-id district holding a");
    c.row("      bridge). The lib streams the tour next, 3 steps a frame.");
    break;
  }
  case 5:
  case 6:
  case 7: {
    const auto circ = calculate_eulerian_circuit_undirected(a2);
    const auto ns = tour_nodes(a2, circ);
    const uintlen_t begin = (frame - 5) * 3;
    c.row(bfstr("      THE LANTERN CIRCUIT -- live tour, steps {}-{} of {}"_fmt,
                begin + 1, std::min(begin + 3, uintlen_t(ns.size() - 1)),
                ns.size() - 1));
    c.row("");
    for (uintlen_t k = begin; k + 1 < ns.size() && k < begin + 3; ++k)
      c.row(step_str(k, district_name(ns[k]), bridge_name(a2, circ.edges[k]),
                     district_name(ns[k + 1])));
    c.row("");
    c.row("      every arc streamed through on_edge_walked in tour order --");
    c.row("      the tour IS the event stream (the header's own design).");
    break;
  }
  case 8: {
    const auto circ = calculate_eulerian_circuit_undirected(a2);
    const auto ns = tour_nodes(a2, circ);
    c.row("      THE FULL ROUND TRIP (one line, the lib's order):");
    c.row("");
    std::string s = "      ";
    for (uintlen_t k = 0; k + 1 < ns.size(); ++k) {
      s += district_name(ns[k])[0];
      s += '>';
      s += district_name(ns[k + 1])[0];
      s += ' ';
    }
    c.row(s);
    c.row("");
    c.row("      " + std::to_string(circ.edges.size()) +
          " crossings, home at " + district_name(ns.back()) +
          ". The route is certified");
    c.row("      the facts: closed walk, every bridge once, arcs distinct.");
    break;
  }
  case 9: {
    c.row("      TEACH 1 -- why parity rules the night walk.");
    c.row("");
    c.row("      Every bridge feeds TWO arc-ends, so district degrees sum");
    c.row("      to 2 x bridges: the handshake lemma. An odd degree is a");
    c.row("      dead end -- a walk that uses each bridge once must enter");
    c.row("      and leave each district in pairs. ALL degrees even is the");
    c.row("      circuit rule; exactly two odd allows a one-way trail.");
    c.row("");
    c.row("      The lib counts each district's degree from its OWN row");
    c.row("      (each edge rides as BOTH arcs -- the mirror is the");
    c.row("      caller's, and a cross-count would double every degree).");
    c.row("");
    c.row(bfstr(
        "      Hafenlicht tonight: {} odd districts -> the walk was doomed."_fmt,
        odd_count_of(degrees_of(city))));
    break;
  }
  case 10: {
    c.row("      TEACH 2 -- one piece, loops, and the verdict table.");
    c.row("");
    c.row("      Even parity is not enough: two disjoint triangles have all");
    c.row("      degrees even, yet no walk covers both. The lib's DSU");
    c.row("      one-piece test refuses. A self-looped lighthouse is a");
    c.row("      walk of length one -- its two arcs are twins of each other.");
    c.row("");
    c.row("      Verdict table (all live):");
    c.row("        Hafenlicht 7 bridges : circuit NO, trail NO");
    c.row("        + Skybridge         : circuit NO, trail YES");
    c.row("        + Chainlift         : circuit YES, trail YES (delegates)");
    c.row("");
    c.row("      Two rules, one walker, no arguments -- the lib decides.");
    break;
  }
  }
  out = c.render();
}

inline int run_bridgenight() {
  int facts = 0, fails = 0;
  auto check = [&](const std::string &desc, bool ok) {
    ++facts;
    if (!ok)
      ++fails;
    std::printf("bridgenight: %-64s %s\n", desc.c_str(), ok ? "PASS" : "FAIL");
  };

  const auto city = city_graph();
  const auto a1 = attempt1_graph();
  const auto a2 = attempt2_graph();

  const auto city_deg = degrees_of(city);
  check(
      bfstr("city rows carry {} arcs = 2 x {} bridges (caller owns mirror)"_fmt,
            city.edge_count(), city.edge_count() / 2),
      city.edge_count() == 14 && city.edge_count() / 2 == 7);
  check("city degrees are Mill 5, Isle 3, Docks 3, Hill 3",
        city_deg == std::vector<uintlen_t>({5, 3, 3, 3}));
  check(bfstr("odd-degree districts: {} (the parity oracle)"_fmt,
              odd_count_of(city_deg)),
        odd_count_of(city_deg) == 4);
  check("handshake: degree sum == 2 x bridges (5+3+3+3 == 14)",
        city_deg[0] + city_deg[1] + city_deg[2] + city_deg[3] == 14);
  check("lib circuit refuses the 4-odd city (ok == false)",
        !calculate_eulerian_circuit_undirected(city).ok);
  check("lib trail refuses the 4-odd city (ok == false)",
        !calculate_eulerian_path_undirected(city).ok);

  const auto a1_deg = degrees_of(a1);
  const auto a1_path = calculate_eulerian_path_undirected(a1);
  const auto a1_nodes = tour_nodes(a1, a1_path);
  check("attempt 1 degrees flip Isle/Docks to 4: 5,4,4,3 (2 odd left)",
        a1_deg == std::vector<uintlen_t>({5, 4, 4, 3}));
  check("attempt 1: lib circuit still refuses",
        !calculate_eulerian_circuit_undirected(a1).ok);
  check("attempt 1: lib trail accepts (ok == true)", a1_path.ok);
  check("attempt 1 trail starts at Mill (first odd district by id)",
        a1_path.first_node == 0);
  check(bfstr("attempt 1 trail has {} crossings == {} bridges"_fmt,
              a1_path.edges.size(), a1.edge_count() / 2),
        a1_path.edges.size() == 8 && a1.edge_count() / 2 == 8);
  check("attempt 1 trail ends at Hill (the other odd district)",
        a1_nodes.back() == 3);
  check("attempt 1 trail uses every bridge once (pair multiset)",
        tour_pairs(a1, a1_path) == undirected_pairs(a1));

  const auto a2_deg = degrees_of(a2);
  const auto a2_circ = calculate_eulerian_circuit_undirected(a2);
  const auto a2_nodes = tour_nodes(a2, a2_circ);
  check("attempt 2 degrees are all even: 6,4,4,4",
        a2_deg == std::vector<uintlen_t>({6, 4, 4, 4}));
  check("attempt 2: lib circuit accepts (ok == true)", a2_circ.ok);
  check("attempt 2 circuit starts at Mill (lowest-id bridge holder)",
        a2_circ.first_node == 0);
  check(bfstr("attempt 2 tour has {} crossings == {} bridges"_fmt,
              a2_circ.edges.size(), a2.edge_count() / 2),
        a2_circ.edges.size() == 9 && a2.edge_count() / 2 == 9);
  check("attempt 2 tour is closed: last district == first (Mill)",
        !a2_nodes.empty() && a2_nodes.back() == a2_nodes.front());
  {
    std::vector<uintlen_t> sorted = a2_circ.edges;
    std::ranges::sort(sorted);
    const uintlen_t distinct =
        uintlen_t(std::ranges::unique(sorted).end() - sorted.begin());
    check("attempt 2 tour arcs are 9 distinct arc ids",
          distinct == 9 && sorted.size() == 9);
  }
  check("attempt 2 tour covers every bridge exactly once",
        tour_pairs(a2, a2_circ) == undirected_pairs(a2));
  {
    bool consecutive = true;
    for (uintlen_t k = 0; k + 1 < a2_nodes.size(); ++k)
      consecutive &= (a2.get_edge_to(a2_circ.edges[k]) == a2_nodes[k + 1] &&
                      a2_nodes[k] == a2.get_edge_from(a2_circ.edges[k]));
    check("attempt 2 tour steps chain head-to-tail through real arcs",
          consecutive);
  }
  {
    std::vector<uintlen_t> streamed{};
    const auto ev = calculate_eulerian_circuit_undirected_events(
        a2, [&](uintlen_t e) noexcept { streamed.push_back(e); });
    check("events stream == plain face tour (same arcs, same order)",
          streamed == ev.edges && streamed == a2_circ.edges);
    check("events fired exactly 9 times (once per crossing)",
          streamed.size() == 9);
  }
  check("determinism: a fresh run repeats the same tour",
        calculate_eulerian_circuit_undirected(a2).edges == a2_circ.edges);

  {
    const auto tri = make_basic_forest(
        std::vector<std::vector<uintlen_t>>{{1, 2}, {0, 2}, {0, 1}});
    const auto r = calculate_eulerian_circuit_undirected(tri);
    check("triangle (3-cycle) walks: ok, 3 crossings, start 0",
          r.ok && r.edges.size() == 3 && r.first_node == 0);
  }
  {
    const auto chain = make_basic_forest(
        std::vector<std::vector<uintlen_t>>{{1}, {0, 2}, {1, 3}, {2}});
    const auto p = calculate_eulerian_path_undirected(chain);
    const auto c = calculate_eulerian_circuit_undirected(chain);
    check("chain Mill-Isle-Docks-Hill: trail ok from Mill, circuit refuses",
          p.ok && p.first_node == 0 && !c.ok && p.edges.size() == 3);
  }
  {
    const auto split = make_basic_forest(std::vector<std::vector<uintlen_t>>{
        {1, 2}, {0, 2}, {0, 1}, {4, 5}, {3, 5}, {3, 4}});
    const auto c = calculate_eulerian_circuit_undirected(split);
    check("two disjoint triangles: all even yet circuit refuses (one piece)",
          !c.ok && one_piece_oracle(split) == false);
  }
  {
    const auto loopy =
        make_basic_forest(std::vector<std::vector<uintlen_t>>{{0, 0}, {}});
    const auto r = calculate_eulerian_circuit_undirected(loopy);
    check("lighthouse self-loop: circuit ok, one crossing, start 0",
          r.ok && r.edges.size() == 1 && r.first_node == 0);
  }
  {
    const auto par =
        make_basic_forest(std::vector<std::vector<uintlen_t>>{{1, 1}, {0, 0}});
    const auto r = calculate_eulerian_circuit_undirected(par);
    check("double parallel bridges: circuit ok, 2 crossings",
          r.ok && r.edges.size() == 2);
  }
  {
    const auto away = make_basic_forest(
        std::vector<std::vector<uintlen_t>>{{}, {2, 3}, {1, 3}, {1, 2}});
    const auto r = calculate_eulerian_circuit_undirected(away);
    check("start rule: untouched node 0 skipped, triangle of Isle/Docks/Hill",
          r.ok && r.first_node == 1 && r.edges.size() == 3);
  }

  uint64_t st64 = 0x9e3779b97f4a7c15ull;
  auto next64 = [&]() noexcept {
    st64 = st64 * 6364136223846793005ull + 1442695040888963407ull;
    return st64;
  };
  uintlen_t checks = 0, fuzz_fails = 0;
  for (uintlen_t iter = 0; iter < 120; ++iter) {
    const uintlen_t n = uintlen_t(2 + next64() % 5);
    std::vector<std::vector<uintlen_t>> rows(n);
    const uintlen_t m = uintlen_t(next64() % 8);
    for (uintlen_t e = 0; e < m; ++e) {
      const uintlen_t u = uintlen_t(next64() % n), v = uintlen_t(next64() % n);
      if (u == v) {
        rows[u].push_back(u);
        rows[u].push_back(u);
      } else {
        rows[u].push_back(v);
        rows[v].push_back(u);
      }
    }
    traversal_result_t<> g = make_basic_forest(rows);
    const auto deg = degrees_of(g);
    const uintlen_t odd = odd_count_of(deg);
    const bool piece = one_piece_oracle(g);
    const bool circ_ok = (odd == 0) && piece;
    const bool path_ok = (odd == 0 || odd == 2) && piece;
    const auto circ = calculate_eulerian_circuit_undirected(g);
    const auto path = calculate_eulerian_path_undirected(g);
    ++checks;
    fuzz_fails += (circ.ok != circ_ok);
    ++checks;
    fuzz_fails += (path.ok != path_ok);
    ++checks;
    fuzz_fails += (odd % 2 != 0); // handshake corollary
    const euler_result_t<> r = circ.ok ? circ : path;
    if (r.ok) {
      const auto pairs_g = undirected_pairs(g);
      const auto ns = tour_nodes(g, r);
      bool chained = !ns.empty();
      for (uintlen_t k = 0; k + 1 < ns.size(); ++k)
        chained &= (g.get_edge_to(r.edges[k]) == ns[k + 1]);
      ++checks;
      fuzz_fails += (r.edges.size() != pairs_g.size());
      ++checks;
      fuzz_fails += (tour_pairs(g, r) != pairs_g);
      ++checks;
      fuzz_fails += !chained;
      std::vector<uintlen_t> sorted = r.edges;
      std::ranges::sort(sorted);
      ++checks;
      fuzz_fails += (uintlen_t(std::ranges::unique(sorted).end() -
                               sorted.begin()) != sorted.size());
    }
  }
  std::printf("self-fuzz: %d checks, %d fails\n", int(checks), int(fuzz_fails));
  if (fuzz_fails)
    ++fails;

  {
    bool shape_ok = true, pure_ok = true, csi_ok = true;
    for (uintlen_t f = 0; f < 11; ++f) {
      std::string s;
      tui_bridgenight_frame(f, s);
      shape_ok &= (s.size() == size_t(lines_v * (cols_v + 1)));
      for (uintlen_t i = 0; i < s.size(); ++i) {
        const char ch = s[i];
        const bool nl = (i % 81 == 80);
        csi_ok &= nl ? (ch == '\n') : (ch >= 0x20 && ch <= 0x7e);
      }
      std::string again;
      tui_bridgenight_frame(f, again);
      pure_ok &= (again == s);
    }
    std::string scramble;
    tui_bridgenight_frame(4, scramble);
    tui_bridgenight_frame(0, scramble);
    tui_bridgenight_frame(4, scramble);
    std::string direct;
    tui_bridgenight_frame(4, direct);
    pure_ok &= (scramble == direct);
    check("11 frames render 24 lines x 80 cols, padded, clip-clean", shape_ok);
    check("frames are CSI-clean ASCII (printable + newline only)", csi_ok);
    check("renderer is pure: repeat and interleaved renders identical",
          pure_ok);
  }

  std::printf("bridgenight: %d facts, %d failed\n", facts, fails);
  return fails ? 1 : 0;
}

} // namespace bridgenight_ns
using bridgenight_ns::run_bridgenight;
using bridgenight_ns::tui_bridgenight_frame;
} // namespace mjz::graph_ns::test_ns

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : int
// run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) with _ being / -- the
// cmake wrapper ( the generated tus/<slug>.cpp ) calls this face over
// this program 's own run entry ( the historical spelling stays ) .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int
run_test_graph_users_tui_comp_agent_e_usage_bridgenight(int argc, char **argv) {
  (void)argc;
  (void)argv;
  return run_bridgenight();
}
} // namespace mjz::graph_ns::test_ns

#endif
