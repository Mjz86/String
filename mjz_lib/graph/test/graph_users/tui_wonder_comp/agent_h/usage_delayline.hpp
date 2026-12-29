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
// usage_delayline.hpp -- the domino delay line : a brass run of dominoes
// wired as a topple graph , the wave scheduler reading the fall order , the
// scc sweep naming the eternal serpent the run can never settle .
#ifndef MJZ_TUI_WONDER_agent_h_delayline_FILE_
#define MJZ_TUI_WONDER_agent_h_delayline_FILE_
#include "../../../../scc.hpp"
#include "../../../../search.hpp"
#include "../../../../toposort.hpp"

namespace mjz::graph_ns::test_ns {
using namespace mjz;
using namespace mjz::graph_ns;

inline constexpr uintlen_t dl_tiles = 8;

inline std::vector<std::vector<uintlen_t>> dl_rows_() noexcept {
  return {{1, 2}, {3}, {3}, {4}, {5}, {6}, {5, 7}, {}};
}

inline std::array<const char *, dl_tiles> dl_names_() noexcept {
  return {"PUSH the trigger", "ARM west",  "ARM east",  "GATE the merge",
          "RUN the straight", "SERP head", "SERP tail", "TAIL shadow"};
}

inline traversal_result_t<> dl_board_() noexcept {
  return make_basic_forest<version_t{}>(dl_rows_());
}

inline void dl_fact_(const char *desc, bool ok, uintlen_t &pass,
                     uintlen_t &fail) noexcept {
  std::printf("delayline: %s ... %s\n", desc, ok ? "PASS" : "FAIL");
  if (ok)
    ++pass;
  else
    ++fail;
}

inline std::string dl_num_(std::uint64_t v) noexcept {
  char buf[24];
  std::snprintf(buf, sizeof(buf), "%llu", (unsigned long long)v);
  return std::string(buf);
}

inline void tui_delayline_frame(uintlen_t idx, std::string &out) noexcept;

// the brute : the museum 's own hand-turned kahn + closure scc .
inline std::vector<uintlen_t>
dl_brute_waves_(const std::vector<std::vector<uintlen_t>> &rows) noexcept {
  const uintlen_t n = uintlen_t(rows.size());
  std::vector<uintlen_t> indeg(n, 0);
  for (uintlen_t u = 0; u < n; ++u)
    for (uintlen_t v : rows[u])
      ++indeg[v];
  std::vector<uintlen_t> wave(n, uintlen_t(-1));
  std::vector<uintlen_t> live{};
  for (uintlen_t v = 0; v < n; ++v)
    if (!indeg[v])
      live.push_back(v);
  uintlen_t tick = 0;
  while (!live.empty()) {
    const std::vector<uintlen_t> now = live;
    live.clear();
    for (uintlen_t v : now)
      wave[v] = tick;
    for (uintlen_t v : now)
      for (uintlen_t w : rows[v])
        if (--indeg[w] == 0)
          live.push_back(w);
    ++tick;
  }
  return wave;
}

inline std::vector<uintlen_t>
dl_brute_scc_(const std::vector<std::vector<uintlen_t>> &rows) noexcept {
  const uintlen_t n = uintlen_t(rows.size());
  std::vector<std::vector<char>> adj(n, std::vector<char>(n, 0));
  for (uintlen_t u = 0; u < n; ++u)
    for (uintlen_t v : rows[u])
      adj[u][v] = 1;
  for (uintlen_t k = 0; k < n; ++k)
    for (uintlen_t i = 0; i < n; ++i)
      for (uintlen_t j = 0; j < n; ++j)
        adj[i][j] = char(adj[i][j] || (adj[i][k] && adj[k][j]));
  std::vector<uintlen_t> comp(n, uintlen_t(-1));
  uintlen_t next = 0;
  for (uintlen_t v = 0; v < n; ++v) {
    if (comp[v] != uintlen_t(-1))
      continue;
    comp[v] = next;
    for (uintlen_t u = v + 1; u < n; ++u)
      if (comp[u] == uintlen_t(-1) && adj[v][u] && adj[u][v])
        comp[u] = next;
    ++next;
  }
  return comp;
}

inline int run_delayline() noexcept {
  uintlen_t pass = 0, fail = 0;
  std::uint64_t fz = 0, fz_fail = 0;
  const auto g = dl_board_();

  // the fall order : the settled run , then the -1 tail the cycle blocks .
  {
    auto [order, waves] =
        calculate_acyclic_graph_topological_sort_components(g);
    dl_fact_("the settled order reads PUSH , both ARMs , the GATE , the RUN",
             order == std::vector<uintlen_t>{0, 1, 2, 3, 4, uintlen_t(-1),
                                             uintlen_t(-1), uintlen_t(-1)},
             pass, fail);
    dl_fact_("the scheduler rings four waves ( one per tick of delay )",
             waves == 4, pass, fail);
    bool ordered = true;
    const auto rows_now = dl_rows_();
    for (uintlen_t u = 0; u < dl_tiles; ++u)
      for (uintlen_t v : rows_now[u])
        if (order[u] != uintlen_t(-1) && order[v] != uintlen_t(-1))
          ordered = ordered && order[u] < order[v];
    dl_fact_("every topple edge points forward in the settled order", ordered,
             pass, fail);
  }

  // the waves : the fork ring falls together , the gate waits for both arms .
  {
    const auto wv = calculate_acyclic_graph_topological_sort_waves(g);
    dl_fact_("the wave table holds four rows [0] [1 2] [3] [4]",
             wv.node_count() == 4 &&
                 std::vector<uintlen_t>(wv.get_row_of(0).begin(),
                                        wv.get_row_of(0).end()) ==
                     std::vector<uintlen_t>{0} &&
                 std::vector<uintlen_t>(wv.get_row_of(1).begin(),
                                        wv.get_row_of(1).end()) ==
                     std::vector<uintlen_t>{1, 2} &&
                 std::vector<uintlen_t>(wv.get_row_of(2).begin(),
                                        wv.get_row_of(2).end()) ==
                     std::vector<uintlen_t>{3} &&
                 std::vector<uintlen_t>(wv.get_row_of(3).begin(),
                                        wv.get_row_of(3).end()) ==
                     std::vector<uintlen_t>{4},
             pass, fail);
    auto [seq, wc2] =
        calculate_acyclic_graph_topological_sort_sequenced_components(g);
    dl_fact_("the per-tile sequencer ticks 1,2,2,3,4 then never ( 1-based )",
             std::vector<uintlen_t>(seq.begin(), seq.begin() + 8) ==
                     std::vector<uintlen_t>{1, 2, 2, 3, 4, 0, 0, 0} &&
                 wc2 == 4,
             pass, fail);
  }

  // the serpent : the scc sweep names the cycle the wave can never settle .
  {
    auto [sccs, comp] = calculate_strongly_connected_components_with_index(g);
    const std::vector<uintlen_t> want = {6, 4, 5, 3, 2, 1, 1, 0};
    dl_fact_("the sweep cuts seven components , the serpent { SERP , SERP }",
             comp == want && sccs.node_count() == 7, pass, fail);
    uintlen_t cyclic = 0;
    for (const auto &row : sccs.cyclic_range())
      cyclic += uintlen_t(row.size() == 2);
    dl_fact_("the cyclic_range gate flags exactly one 2-tile serpent",
             cyclic == 1, pass, fail);
  }

  // the ripple : the impatient clock that walks through the serpent .
  {
    std::vector<uintlen_t> lvl(dl_tiles, 0);
    std::vector<uintlen_t> order(dl_tiles, 0);
    std::vector<uintlen_t> par(dl_tiles, 0);
    const auto [mx, hd] = calculate_breadth_first_levels_and_parent(
        lvl, order, par, g, std::views::iota(uintlen_t{}, dl_tiles),
        [](uintlen_t, uintlen_t, uintlen_t) noexcept {},
        [](edge_id_t<>) noexcept {}, [](edge_id_t<>) noexcept {});
    dl_fact_("the ripple reaches every tile in seven hops max",
             mx == 7 && hd == dl_tiles &&
                 lvl == std::vector<uintlen_t>{1, 2, 2, 3, 4, 5, 6, 7},
             pass, fail);
    dl_fact_("the ripple path threads PUSH ARM GATE RUN SERP SERP TAIL",
             par == std::vector<uintlen_t>{uintlen_t(-1), 0, 0, 1, 3, 4, 5, 6},
             pass, fail);
    bool agree = true;
    const auto bw = dl_brute_waves_(dl_rows_());
    for (uintlen_t v = 0; v < 5; ++v)
      agree = agree && bw[v] + 1 == lvl[v];
    dl_fact_("on the settled run the wave and the ripple ring the same ticks",
             agree, pass, fail);
    dl_fact_("past the gate the wave says NEVER while the ripple counts hops",
             bw[5] == uintlen_t(-1) && lvl[5] == 5 && lvl[7] == 7, pass, fail);
  }

  // the events : the wave entry snapshots , pinned as a stream .
  {
    std::vector<std::string> stream{};
    const auto [order, waves] = calculate_acyclic_graph_topological_sort_events(
        g,
        /*edge_found*/ [](edge_id_t<>, uintlen_t) noexcept { return false; },
        /*node_found*/ [](uintlen_t, uintlen_t) noexcept { return false; },
        /*node_entry*/ [](uintlen_t) noexcept { return false; },
        /*node_exit*/
        [](uintlen_t, bool) noexcept { return false; },
        /*edge_remove*/
        [](edge_id_t<>, uintlen_t) noexcept { return false; },
        /*wave_entry*/
        [&stream](uintlen_t w, std::span<const uintlen_t> sp) noexcept {
          std::string s = "wave ";
          s += dl_num_(w);
          s += " :";
          for (uintlen_t v : sp) {
            s += " ";
            s += dl_num_(v);
          }
          stream.push_back(s);
          return false;
        },
        /*wave_exit*/
        [](uintlen_t, std::span<const uintlen_t>, bool) noexcept {
          return false;
        });
    dl_fact_(
        "the event stream rings wave 1:0 , wave 2:1 2 , wave 3:3 , wave 4:4",
        stream == std::vector<std::string>{"wave 1 : 0", "wave 2 : 1 2",
                                           "wave 3 : 3", "wave 4 : 4"},
        pass, fail);
    (void)order;
    (void)waves;
  }

  // the self-fuzz : random topple graphs , kahn vs closure vs queue .
  {
    std::uint64_t st = 0x9e3779b97f4a7c15ull;
    const auto nxt = [&st]() noexcept {
      st = st * 6364136223846793005ull + 1442695040888963407ull;
      return st >> 33;
    };
    for (uintlen_t round = 0; round < 300; ++round) {
      const uintlen_t n = 3 + uintlen_t(nxt() % 7);
      std::vector<std::vector<uintlen_t>> rows(n);
      for (uintlen_t u = 0; u < n; ++u)
        for (uintlen_t v = 0; v < n; ++v)
          if (u != v && (nxt() % 100) < 24)
            rows[u].push_back(v);
      const auto graph = make_basic_forest<version_t{}>(rows);
      auto [seq, wc] =
          calculate_acyclic_graph_topological_sort_sequenced_components(graph);
      const std::vector<uintlen_t> bw = dl_brute_waves_(rows);
      ++fz;
      bool waves_ok = wc <= n; // the sequencer 's waves ring 1-based
      for (uintlen_t v = 0; v < n; ++v)
        waves_ok =
            waves_ok && seq[v] == (bw[v] == uintlen_t(-1) ? 0 : bw[v] + 1);
      if (!waves_ok)
        ++fz_fail;
      auto [sccs, comp] =
          calculate_strongly_connected_components_with_index(graph);
      const std::vector<uintlen_t> bs = dl_brute_scc_(rows);
      ++fz;
      bool scc_ok = true;
      for (uintlen_t a = 0; a < n; ++a)
        for (uintlen_t b = 0; b < n; ++b)
          scc_ok = scc_ok && ((comp[a] == comp[b]) == (bs[a] == bs[b]));
      if (!scc_ok)
        ++fz_fail;
      (void)sccs;
      std::vector<uintlen_t> bl(n, 0); // the brute roots at EVERY tile in
      for (uintlen_t root = 0; root < n; ++root) // index order , as the
        if (!bl[root]) { // visit-order multi-root BFS does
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
      std::vector<uintlen_t> lvl(n, 0), order(n, 0), par(n, 0);
      calculate_breadth_first_levels_and_parent(
          lvl, order, par, graph, std::views::iota(uintlen_t{}, n),
          [](uintlen_t, uintlen_t, uintlen_t) noexcept {},
          [](edge_id_t<>) noexcept {}, [](edge_id_t<>) noexcept {});
      ++fz;
      if (lvl != bl)
        ++fz_fail;
      auto [order_v, waves_v] =
          calculate_acyclic_graph_topological_sort_components(graph);
      ++fz;
      std::vector<uintlen_t> pos(n, uintlen_t(-1)); // order holds the NODE
      for (uintlen_t p = 0; p < n; ++p)             // per position -- invert it
        if (order_v[p] != uintlen_t(-1))
          pos[order_v[p]] = p;
      bool topo_ok = true;
      for (uintlen_t u = 0; u < n; ++u)
        for (uintlen_t v : rows[u])
          if (pos[u] != uintlen_t(-1) && pos[v] != uintlen_t(-1))
            topo_ok = topo_ok && pos[u] < pos[v];
      for (uintlen_t v = 0; v < n; ++v)
        topo_ok =
            topo_ok && ((bw[v] == uintlen_t(-1)) == (pos[v] == uintlen_t(-1)));
      if (!topo_ok || waves_v != wc)
        ++fz_fail;
    }
    std::printf("delayline: self-fuzz: %llu checks, %llu fails\n",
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
      tui_delayline_frame(k, out);
      if (out.size() != 24 * 81 || out.find('\n') == std::string::npos)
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
    dl_fact_("the twelve plaques carve 24 lines of 80 columns , all distinct",
             dims && distinct, pass, fail);
  }

  std::printf("delayline: %llu facts, %llu failed\n",
              (unsigned long long)(pass + fail), (unsigned long long)fail);
  return int(fail) + int(fz_fail != 0);
}

// the frames : the board , the sweeping wave , the spinning serpent .
inline void dl_pad_(std::string &line) noexcept {
  if (line.size() >= 80)
    line.resize(80);
  else
    line.append(80 - line.size(), ' ');
}

inline void dl_emit_(std::string &out,
                     const std::array<std::string, 24> &rows) noexcept {
  out.clear();
  for (const auto &raw : rows) {
    std::string line = raw;
    dl_pad_(line);
    out += line;
    out += '\n';
  }
}

inline void tui_delayline_frame(uintlen_t idx, std::string &out) noexcept {
  if (idx > 11)
    idx = 11;
  const auto g = dl_board_();
  const auto names = dl_names_();
  const auto bw = dl_brute_waves_(dl_rows_());
  auto [order, waves] = calculate_acyclic_graph_topological_sort_components(g);
  std::array<std::string, 24> rows{};

  const uintlen_t sweep = idx < 5 ? idx : 5; // the wave sweeping the board
  const char *act = idx == 0    ? "PLAQUE"
                    : idx < 5   ? "SWEEP"
                    : idx == 5  ? "SERPENT"
                    : idx == 6  ? "SERPENT"
                    : idx == 7  ? "SERPENT"
                    : idx == 8  ? "TAIL"
                    : idx == 9  ? "LEDGER"
                    : idx == 10 ? "TWO CLOCKS"
                                : "VERDICT";
  rows[0] = "DELAYLINE == the museum 's domino delay line";
  rows[1] = "a push , a fork , a gate , a serpent that never settles";
  rows[2] =
      std::string("act: ") + act + "  the brass timer : tick " + dl_num_(sweep);

  rows[3] = "+---- THE BOARD ( T = topples ) ----------------------------+";
  for (uintlen_t d = 0; d < dl_tiles; ++d) {
    std::string ln = " ";
    ln += dl_num_(d);
    ln += d < 10 ? "  " : " ";
    ln += names[d];
    while (ln.size() < 34)
      ln += " ";
    const bool settled = bw[d] != uintlen_t(-1);
    const bool fallen = settled && idx > 0 && sweep > bw[d];
    const bool falling = settled && idx > 0 && sweep == bw[d];
    ln += settled ? (fallen ? "FALLEN  \\_"
                            : (falling ? "FALLING \\ " : "STANDING |"))
                  : (d == 5 || d == 6 ? (idx & 1 ? "SPINNING /" : "SPINNING \\")
                                      : "WAITING |");
    while (ln.size() < 58)
      ln += " ";
    ln += settled ? "delay " + dl_num_(bw[d] + 1) + " ticks"
                  : (d == 5 || d == 6 ? "delay NEVER" : "blocked");
    rows[4 + d] = ln;
  }
  rows[12] = "+---- THE WIRE MAP --------------------------------------------+";
  rows[13] = " PUSH-->ARM_w   PUSH-->ARM_e   ARM_w-->GATE   ARM_e-->GATE";
  rows[14] = " GATE-->RUN    RUN-->SERP_h   SERP_h-->SERP_t  SERP_t-->SERP_h";
  rows[15] = " SERP_t-->TAIL ( the shadow tile waits on the serpent )";
  rows[16] = "+---- THE BRASS TIMER -----------------------------------------+";
  for (uintlen_t t = 0; t < 4; ++t) {
    std::string ln = " tick ";
    ln += dl_num_(t + 1);
    ln += " : ";
    for (uintlen_t d = 0; d < dl_tiles; ++d) {
      const bool settled = bw[d] != uintlen_t(-1);
      ln += settled ? (bw[d] < t ? 'o' : (bw[d] == t ? 'X' : '.'))
                    : ((d == 5 || d == 6) ? '~' : '?');
    }
    ln += "   ( X = falls now , o = fallen , ~ = spins )";
    rows[17 + t] = ln;
  }
  rows[21] = " the settled run rings " + dl_num_(waves) +
             " waves ; the serpent rings forever";
  rows[22] = " the SCC sweep names the serpent { SERP_h , SERP_t }";
  rows[23] = " plaque 7 of the museum of small machines -- [frame " +
             dl_num_(idx) + "/12]";
  (void)order;
  dl_emit_(out, rows);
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
run_test_graph_users_tui_wonder_comp_agent_h_usage_delayline(int argc,
                                                             char **argv) {
  (void)argc;
  (void)argv;
  return run_delayline();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_TUI_WONDER_agent_h_delayline_FILE_
