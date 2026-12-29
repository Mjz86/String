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
// usage_coinbrass.hpp -- the coin-sorting brass works : a hopper , brass
// rollers and chutes to two purses , max flow counting the coins per crank
// and the min cut naming the bottleneck pair that caps the works .
#ifndef MJZ_TUI_WONDER_agent_h_coinbrass_FILE_
#define MJZ_TUI_WONDER_agent_h_coinbrass_FILE_
#include "../../../../opt/flow.hpp"
#include "../../../../search.hpp"

namespace mjz::graph_ns::test_ns {
using namespace mjz;
using namespace mjz::graph_ns;
using namespace mjz::graph_ns::opt_ns;

inline constexpr uintlen_t cb_stations = 9;

inline std::vector<std::vector<uintlen_t>> cb_rows_() noexcept {
  return {{1, 2}, {3, 4}, {4, 5}, {6}, {6}, {7}, {8}, {8}, {}};
}

inline std::vector<uintlen_t> cb_caps_() noexcept {
  return {9, 8, 5, 4, 5, 3, 5, 4, 3, 5, 4};
}

inline std::array<const char *, cb_stations> cb_names_() noexcept {
  return {"HOPPER the crank", "ROLLER west",  "ROLLER east",
          "SORTER threep",    "SORTER fourp", "SORTER fivep",
          "PURSE sixp",       "PURSE sevenp", "TRAY the count"};
}

inline std::array<std::array<const char *, 2>, 11> cb_chutes_() noexcept {
  return {std::array<const char *, 2>{"HOPPER", "ROLLER_w"},
          {"HOPPER", "ROLLER_e"},
          {"ROLLER_w", "SORTER_3"},
          {"ROLLER_w", "SORTER_4"},
          {"ROLLER_e", "SORTER_4"},
          {"ROLLER_e", "SORTER_5"},
          {"SORTER_3", "PURSE_6"},
          {"SORTER_4", "PURSE_6"},
          {"SORTER_5", "PURSE_7"},
          {"PURSE_6", "TRAY"},
          {"PURSE_7", "TRAY"}};
}

inline traversal_result_t<> cb_works_() noexcept {
  return make_basic_forest<version_t{}>(cb_rows_());
}

inline void cb_fact_(const char *desc, bool ok, uintlen_t &pass,
                     uintlen_t &fail) noexcept {
  std::printf("coinbrass: %s ... %s\n", desc, ok ? "PASS" : "FAIL");
  if (ok)
    ++pass;
  else
    ++fail;
}

inline std::string cb_num_(std::uint64_t v) noexcept {
  char buf[24];
  std::snprintf(buf, sizeof(buf), "%llu", (unsigned long long)v);
  return std::string(buf);
}

inline void tui_coinbrass_frame(uintlen_t idx, std::string &out) noexcept;

// the brute : the museum 's own edmonds-karp , a queue per augmentation .
inline uintlen_t cb_brute_flow_(const std::vector<std::vector<uintlen_t>> &rows,
                                const std::vector<uintlen_t> &caps,
                                uintlen_t src, uintlen_t snk) noexcept {
  const uintlen_t n = uintlen_t(rows.size());
  struct arc_t_ {
    uintlen_t to{};
    uintlen_t cap{};
  };
  std::vector<arc_t_> arcs{};
  std::vector<std::vector<uintlen_t>> adj(n);
  for (uintlen_t u = 0; u < n; ++u)
    for (uintlen_t k = 0; k < rows[u].size(); ++k) {
      const uintlen_t v = rows[u][k];
      const uintlen_t fwd = uintlen_t(arcs.size());
      arcs.push_back({v, caps[fwd / 2]});
      arcs.push_back({u, 0});
      adj[u].push_back(fwd);
      adj[v].push_back(fwd + 1);
    }
  uintlen_t flow = 0;
  for (;;) {
    std::vector<uintlen_t> par(n, uintlen_t(-1));
    std::vector<uintlen_t> queue{src};
    par[src] = src;
    for (uintlen_t head = 0; head < queue.size(); ++head) {
      const uintlen_t u = queue[head];
      if (u == snk)
        break;
      for (uintlen_t a : adj[u])
        if (arcs[a].cap && par[arcs[a].to] == uintlen_t(-1)) {
          par[arcs[a].to] = a;
          queue.push_back(arcs[a].to);
        }
    }
    if (par[snk] == uintlen_t(-1))
      return flow;
    uintlen_t push = uintlen_t(-1);
    for (uintlen_t v = snk; v != src;) {
      const uintlen_t a = par[v];
      push = std::min(push, arcs[a].cap);
      v = arcs[a ^ 1].to;
    }
    for (uintlen_t v = snk; v != src;) {
      const uintlen_t a = par[v];
      arcs[a].cap -= push;
      arcs[a ^ 1].cap += push;
      v = arcs[a ^ 1].to;
    }
    flow += push;
  }
}

inline int run_coinbrass() noexcept {
  uintlen_t pass = 0, fail = 0;
  std::uint64_t fz = 0, fz_fail = 0;
  const auto g = cb_works_();
  const auto caps = cb_caps_();
  const auto mf = calculate_maximum_flow(uintlen_t(0), uintlen_t(8), g, caps);
  const auto mc = calculate_st_min_cut(uintlen_t(0), uintlen_t(8), g, caps);

  // the crank : eight coins per turn , capped by the bottleneck pair .
  cb_fact_("the works crank eight coins per turn", mf.flow == 8, pass, fail);
  cb_fact_("the ledger pins the per-chute coin flow 5,3,5,0,0,3,5,0,3,5,3",
           mf.edge_flow ==
               std::vector<uintlen_t>{5, 3, 5, 0, 0, 3, 5, 0, 3, 5, 3},
           pass, fail);
  {
    bool cons = true;
    uintlen_t idle = 0;
    for (uintlen_t v = 1; v < 8; ++v) {
      uintlen_t in = 0, out = 0;
      for (uintlen_t e = 0; e < g.edge_count(); ++e) {
        in += uintlen_t(g.get_edge_to(e) == v) * mf.edge_flow[e];
        out += uintlen_t(g.get_edge_from(e) == v) * mf.edge_flow[e];
      }
      cons = cons && in == out;
      idle += uintlen_t(!in);
    }
    cb_fact_(
        "every sorter and purse conserves its coins ( one sorter idles at 0 )",
        cons && idle == 1, pass, fail);
  }
  cb_fact_(
      "the min cut is the bottleneck pair { SORTER5->PURSE7 , PURSE6->TRAY }",
      mc.cut_edges == std::vector<uintlen_t>{5, 9} && mc.weight == 8, pass,
      fail);
  {
    uintlen_t cut_caps = 0;
    for (uintlen_t e : mc.cut_edges)
      cut_caps += caps[e];
    bool cut_sat = true; // the cut chutes run full ( the converse need not )
    for (uintlen_t e : mc.cut_edges)
      cut_sat = cut_sat && mf.edge_flow[e] == caps[e];
    cb_fact_("max-flow == min-cut : the cut caps sum to the flow , the cut "
             "chutes run full",
             cut_caps == mf.flow && mc.weight == mf.flow && cut_sat, pass,
             fail);
  }
  cb_fact_("the source side holds the hopper , the sink side the tray",
           mc.source_side[0] && !mc.source_side[8] &&
               mf.cut_side == mc.source_side,
           pass, fail);
  cb_fact_("the sorter fivep sits on the SINK side ( its chute IS the cut )",
           !mc.source_side[5] && mc.source_side[4], pass, fail);

  // the stream : the augmentations pile into the flow value .
  {
    std::vector<uintlen_t> augments{};
    const auto mf2 = calculate_maximum_flow_events(
        uintlen_t(0), uintlen_t(8), g,
        [&](uintlen_t e) noexcept { return caps[e]; },
        [&](uintlen_t amt) noexcept { augments.push_back(amt); });
    uintlen_t sum = 0;
    for (uintlen_t a : augments)
      sum += a;
    cb_fact_("the augmentation stream piles into the same eight coins",
             mf2.flow == 8 && sum == 8 && !augments.empty() &&
                 mf2.edge_flow == mf.edge_flow,
             pass, fail);
  }

  // the hops : the shortest coin run from hopper to tray .
  {
    std::vector<uintlen_t> lvl(cb_stations, 0);
    std::vector<uintlen_t> order(cb_stations, 0);
    std::vector<uintlen_t> par(cb_stations, 0);
    const auto [mx, hd] = calculate_breadth_first_levels_and_parent(
        lvl, order, par, g, std::views::iota(uintlen_t{}, cb_stations),
        [](uintlen_t, uintlen_t, uintlen_t) noexcept {},
        [](edge_id_t<>) noexcept {}, [](edge_id_t<>) noexcept {});
    cb_fact_("every station hears the crank , the tray sits four hops down",
             mx == 5 && hd == cb_stations &&
                 lvl == std::vector<uintlen_t>{1, 2, 2, 3, 3, 3, 4, 4, 5},
             pass, fail);
    bool four_hop_run = false;
    for (uintlen_t e = 0; e < g.edge_count(); ++e)
      four_hop_run = four_hop_run ||
                     (g.get_edge_from(e) == 0 && lvl[g.get_edge_to(e)] == 2);
    cb_fact_("the hopper feeds both rollers on the two-hop shelf", four_hop_run,
             pass, fail);
  }

  // the self-fuzz : random brass networks , edmonds-karp vs dinic .
  {
    std::uint64_t st = 0x6a09e667f3bcc909ull;
    const auto nxt = [&st]() noexcept {
      st = st * 6364136223846793005ull + 1442695040888963407ull;
      return st >> 33;
    };
    for (uintlen_t round = 0; round < 300; ++round) {
      const uintlen_t n = 3 + uintlen_t(nxt() % 6);
      std::vector<std::vector<uintlen_t>> rows(n);
      std::vector<uintlen_t> fcaps{};
      for (uintlen_t u = 0; u + 1 < n; ++u)
        for (uintlen_t v = u + 1; v < n; ++v)
          if ((nxt() % 100) < 40) {
            rows[u].push_back(v);
            fcaps.push_back(uintlen_t(nxt() % 10));
          }
      const auto graph = make_basic_forest<version_t{}>(rows);
      const auto lib =
          calculate_maximum_flow(uintlen_t(0), n - 1, graph, fcaps);
      const auto cut = calculate_st_min_cut(uintlen_t(0), n - 1, graph, fcaps);
      const uintlen_t brute = cb_brute_flow_(rows, fcaps, 0, n - 1);
      ++fz;
      if (lib.flow != brute)
        ++fz_fail;
      ++fz;
      bool cons = true;
      for (uintlen_t v = 1; v + 1 < n; ++v) {
        uintlen_t in = 0, out = 0;
        for (uintlen_t e = 0; e < graph.edge_count(); ++e) {
          in += uintlen_t(graph.get_edge_to(e) == v) * lib.edge_flow[e];
          out += uintlen_t(graph.get_edge_from(e) == v) * lib.edge_flow[e];
        }
        cons = cons && in == out;
      }
      if (!cons || lib.edge_flow.size() != fcaps.size())
        ++fz_fail;
      ++fz;
      uintlen_t cut_caps = 0;
      for (uintlen_t e : cut.cut_edges)
        cut_caps += fcaps[e];
      if (cut.weight != lib.flow || cut_caps != lib.flow ||
          cut.source_side[0] != 1 || cut.source_side[n - 1] != 0)
        ++fz_fail;
      ++fz;
      std::vector<uintlen_t> lvl(n, 0), order(n, 0), par(n, 0);
      calculate_breadth_first_levels_and_parent(
          lvl, order, par, graph, std::views::iota(uintlen_t{}, n),
          [](uintlen_t, uintlen_t, uintlen_t) noexcept {},
          [](edge_id_t<>) noexcept {}, [](edge_id_t<>) noexcept {});
      std::vector<uintlen_t> bl(n, 0);
      for (uintlen_t root = 0; root < n; ++root)
        if (!bl[root]) {
          std::vector<uintlen_t> queue{root};
          bl[root] = 1;
          for (uintlen_t head = 0; head < queue.size(); ++head) {
            const uintlen_t u = queue[head];
            for (uintlen_t v : rows[u])
              if (!bl[v]) {
                bl[v] = bl[u] + 1;
                queue.push_back(v);
              }
          }
        }
      if (lvl != bl)
        ++fz_fail;
    }
    std::printf("coinbrass: self-fuzz: %llu checks, %llu fails\n",
                (unsigned long long)fz, (unsigned long long)fz_fail);
    if (fz_fail)
      ++fail;
  }

  // the frames : 24 lines x 80 columns , twelve distinct plaques .
  {
    bool dims = true, distinct = true;
    std::array<std::string, 12> seen{};
    for (uintlen_t k = 0; k < 12; ++k) {
      std::string out;
      tui_coinbrass_frame(k, out);
      if (out.size() != 24 * 81)
        dims = false;
      uintlen_t lines = 0;
      for (char c : out)
        lines += uintlen_t(c == '\n');
      if (lines != 24)
        dims = false;
      for (uintlen_t ln = 0; ln < 24 && dims; ++ln)
        if (out.substr(ln * 81, 80).size() != 80)
          dims = false;
      seen[k] = out;
      for (uintlen_t j = 0; j < k; ++j)
        if (seen[j] == out)
          distinct = false;
    }
    cb_fact_("the twelve plaques carve 24 lines of 80 columns , all distinct",
             dims && distinct, pass, fail);
  }

  std::printf("coinbrass: %llu facts, %llu failed\n",
              (unsigned long long)(pass + fail), (unsigned long long)fail);
  return int(fail) + int(fz_fail != 0);
}

// the frames : the works cutaway , the streaming coins , the bottleneck pair .
inline void cb_pad_(std::string &line) noexcept {
  if (line.size() >= 80)
    line.resize(80);
  else
    line.append(80 - line.size(), ' ');
}

inline void cb_emit_(std::string &out,
                     const std::array<std::string, 24> &rows) noexcept {
  out.clear();
  for (const auto &raw : rows) {
    std::string line = raw;
    cb_pad_(line);
    out += line;
    out += '\n';
  }
}

inline void tui_coinbrass_frame(uintlen_t idx, std::string &out) noexcept {
  if (idx > 11)
    idx = 11;
  const auto g = cb_works_();
  const auto caps = cb_caps_();
  const auto chutes = cb_chutes_();
  const auto names = cb_names_();
  const auto mf = calculate_maximum_flow(uintlen_t(0), uintlen_t(8), g, caps);
  const auto mc = calculate_st_min_cut(uintlen_t(0), uintlen_t(8), g, caps);
  std::array<std::string, 24> rows{};

  const uintlen_t delivered = idx == 0 ? 0 : idx > 9 ? 8 : idx - 1;
  const char *act = idx == 0    ? "PLAQUE"
                    : idx < 9   ? "CRANK"
                    : idx == 9  ? "STREAM"
                    : idx == 10 ? "CUT"
                                : "VERDICT";
  rows[0] = "COINBRASS == the museum 's coin-sorting brass works [f " +
            cb_num_(idx) + "/12]";
  rows[1] = "a hopper , two rollers , three sorters , two purses , one tray";
  rows[2] = std::string("act: ") + act +
            "   delivered : " + cb_num_(delivered) + " of 8 coins";
  for (uintlen_t e = 0; e < 11; ++e) {
    std::string ln = " e";
    ln += cb_num_(e);
    ln += " ";
    ln += chutes[e][0];
    while (ln.size() < 24)
      ln += " ";
    ln += "---> ";
    ln += chutes[e][1];
    while (ln.size() < 46)
      ln += " ";
    ln += "[";
    ln += cb_num_(mf.edge_flow[e]);
    ln += "/";
    ln += cb_num_(caps[e]);
    ln += "]";
    while (ln.size() < 56)
      ln += " ";
    const bool cut =
        mc.source_side[g.get_edge_from(e)] && !mc.source_side[g.get_edge_to(e)];
    ln += cut ? (idx >= 10 ? "== THE BOTTLENECK ==" : "the bottleneck")
              : (mf.edge_flow[e] == caps[e] ? "full" : "room");
    rows[3 + e] = ln;
  }
  rows[14] =
      "+---- THE STATIONS + the verdict : 8 == cut 3+5 -----------------+";
  for (uintlen_t v = 0; v < cb_stations; ++v) {
    std::string ln = " ";
    ln += cb_num_(v);
    ln += " ";
    ln += names[v];
    while (ln.size() < 30)
      ln += " ";
    uintlen_t inn = 0, outf = 0;
    for (uintlen_t e = 0; e < g.edge_count(); ++e) {
      inn += uintlen_t(g.get_edge_to(e) == v) * mf.edge_flow[e];
      outf += uintlen_t(g.get_edge_from(e) == v) * mf.edge_flow[e];
    }
    ln += v == 0   ? std::string("cranks out ") + cb_num_(outf)
          : v == 8 ? std::string("trays in ") + cb_num_(inn)
                   : std::string("in ") + cb_num_(inn) + "  out " +
                         cb_num_(outf) + "  ( conserved )";
    while (ln.size() < 60)
      ln += " ";
    ln += mc.source_side[v] ? "SRC-side" : "SNK-side";
    rows[15 + v] = ln;
  }
  cb_emit_(out, rows);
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
run_test_graph_users_tui_wonder_comp_agent_h_usage_coinbrass(int argc,
                                                             char **argv) {
  (void)argc;
  (void)argv;
  return run_coinbrass();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_TUI_WONDER_agent_h_coinbrass_FILE_
