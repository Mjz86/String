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
// usage_quenchwave.hpp -- PROJECT 4 : THE QUENCH TANK . the hot ingot
// plunges at the entry slot and the quench wave ripples the rack graph
// with the breadth-first kernel : every band is one BFS level ( the wave
// front ) , every wet slot keeps its tree parent ( the runner it wetted
// from ) , the cross edges are the eddies -- and the brute is a plain
// queue BFS that re-derives the whole bath on every draw .
#include "../../../../search.hpp"

#ifndef MJZ_GUARD_test_graph_users_tui_wonder_comp_agent_f_usage_quenchwave_FILE_
#define MJZ_GUARD_test_graph_users_tui_wonder_comp_agent_f_usage_quenchwave_FILE_

namespace mjz::graph_ns::test_ns {

using qw_forest_t = traversal_result_t<version_t{}>;

inline constexpr uintlen_t qw_slots = 12;

// the rack : the plunge q0 , then the paired rings -- every band one
// level wider until the far wall q11 .
inline std::vector<std::vector<uintlen_t>> qw_rows() {
  return {{1, 2},  // q00 the plunge
          {3},     // q01
          {3, 4},  // q02
          {5},     // q03
          {5, 6},  // q04
          {7},     // q05
          {7, 8},  // q06
          {9},     // q07
          {9, 10}, // q08
          {11},    // q09
          {11},    // q10
          {}};     // q11 the far wall
}

inline qw_forest_t qw_tank() {
  return make_basic_forest<version_t{}>(qw_rows());
}

// the kernel 's wave : the levels + the parents + the order + the
// counts .
inline auto qw_wave(const qw_forest_t &g, std::vector<uintlen_t> &level,
                    std::vector<uintlen_t> &parent,
                    std::vector<uintlen_t> &order) noexcept {
  const uintlen_t n = g.node_count();
  level.assign(n, uintlen_t());
  parent.assign(n, uintlen_t(-1));
  order.assign(n, uintlen_t());
  uintlen_t tree_edges{};
  uintlen_t visited_edges{};
  auto ret = calculate_breadth_first_levels_and_parent<version_t{}>(
      std::span<uintlen_t>(level), std::span<uintlen_t>(order),
      std::span<uintlen_t>(parent), g, std::views::iota(uintlen_t(), n),
      [](uintlen_t, uintlen_t, uintlen_t) noexcept {},
      [&](edge_id_t<version_t{}>) noexcept { ++tree_edges; },
      [&](edge_id_t<version_t{}>) noexcept { ++visited_edges; });
  return std::tuple(ret.first, ret.second, tree_edges, visited_edges);
}

// the independent brute : a plain queue BFS -- the same visit order rule
// ( every unvisited slot in turn starts its own ripple ) .
inline void qw_brute_wave(const std::vector<std::vector<uintlen_t>> &rows,
                          std::vector<uintlen_t> &level,
                          std::vector<uintlen_t> &parent) noexcept {
  const uintlen_t n = uintlen_t(rows.size());
  level.assign(n, uintlen_t());
  parent.assign(n, uintlen_t(-1));
  std::vector<uintlen_t> queue{};
  for (uintlen_t root{}; root < n; ++root) {
    if (level[size_t(root)])
      continue;
    level[size_t(root)] = 1;
    queue.push_back(root);
    uintlen_t head{};
    while (head < queue.size()) {
      const uintlen_t x = queue[size_t(head)];
      ++head;
      for (uintlen_t w : rows[size_t(x)]) {
        if (level[size_t(w)])
          continue;
        parent[size_t(w)] = x;
        level[size_t(w)] = level[size_t(x)] + 1;
        queue.push_back(w);
      }
    }
  }
}

inline int qw_fact(bool ok, const char *desc, int &total, int &failed) {
  ++total;
  if (!ok) {
    ++failed;
    std::printf("quenchwave: %s ... FAIL\n", desc);
  } else {
    std::printf("quenchwave: %s ... PASS\n", desc);
  }
  return ok ? 0 : 1;
}

inline int run_quenchwave() {
  int total = 0;
  int failed = 0;
  const qw_forest_t g = qw_tank();
  std::vector<uintlen_t> level{};
  std::vector<uintlen_t> parent{};
  std::vector<uintlen_t> order{};
  const auto [max_level, reached, tree_edges, visited_edges] =
      qw_wave(g, level, parent, order);

  // the bands : seven wave fronts , the plunge alone + the paired rings
  // + the far wall alone .
  qw_fact(max_level == 7, "the wave breaks into 7 bands ( the max level )",
          total, failed);
  {
    std::vector<std::vector<uintlen_t>> bands(max_level + 1);
    for (uintlen_t s{}; s < qw_slots; ++s)
      bands[size_t(level[size_t(s)])].push_back(s);
    qw_fact(bands[1].size() == 1 && bands[1][0] == 0,
            "band 1 holds the plunge alone ( q00 )", total, failed);
    bool pairs = true;
    for (uintlen_t b = 2; b < 7; ++b)
      pairs = pairs && bands[size_t(b)].size() == 2;
    qw_fact(pairs, "bands 2..6 hold the paired rings ( two slots each )", total,
            failed);
    qw_fact(bands[7].size() == 1 && bands[7][0] == 11,
            "band 7 holds the far wall alone ( q11 )", total, failed);
    qw_fact(level[3] == 3 && level[6] == 4 && level[9] == 6,
            "the slot seats : q03 rides band 3 , q06 band 4 , q09 band 6",
            total, failed);
  }

  // the wetting : every slot wet , the tree runners + the eddies .
  qw_fact(reached == qw_slots, "all 12 slots wet ( the whole rack soaks )",
          total, failed);
  qw_fact(tree_edges == 11,
          "the tree carries 11 runners ( every wet slot one parent )", total,
          failed);
  qw_fact(visited_edges == 5,
          "the cross edges count 5 eddies ( the second runners into q03 , "
          "q05 , q07 , q09 + q11 )",
          total, failed);

  // the parents : the first runner wins the slot .
  qw_fact(parent[0] == uintlen_t(-1),
          "the plunge itself rides no runner ( parent -1 )", total, failed);
  qw_fact(parent[3] == 1 && parent[4] == 2 && parent[11] == 9,
          "the first runner wins : q03 <- q01 , q04 <- q02 , q11 <- q09", total,
          failed);
  {
    bool outward = true;
    for (uintlen_t s{}; s < qw_slots; ++s)
      outward = outward && order[size_t(s)] == s;
    qw_fact(outward,
            "the wave 's own order runs the plunge outward ( q00 , "
            "q01 , ... , q11 )",
            total, failed);
  }

  // the independent brute : the plain queue BFS re-derives the bath .
  {
    std::vector<uintlen_t> brute_level{};
    std::vector<uintlen_t> brute_parent{};
    qw_brute_wave(qw_rows(), brute_level, brute_parent);
    qw_fact(brute_level == level && brute_parent == parent,
            "the brute : the plain queue BFS wets the same bands + the "
            "same parents",
            total, failed);
  }

  // the self-fuzz : LCG tanks -- the brute wave ( bands + parents + the
  // runner counts ) on every draw .
  {
    uintlen_t checks = 0;
    uintlen_t fails = 0;
    uint64_t state = 12261229ull;
    const auto next = [&state]() noexcept {
      state = state * 6364136223846793005ull + 1442695040888963407ull;
      return state >> 33;
    };
    for (uintlen_t round{}; round < 300; ++round) {
      const uintlen_t n = 4 + uintlen_t(next() % 10);
      std::vector<std::vector<uintlen_t>> rows(n);
      uintlen_t edge_count{};
      for (uintlen_t v{}; v < n; ++v) {
        const uintlen_t outc = uintlen_t(next() % 4);
        for (uintlen_t e{}; e < outc; ++e)
          rows[size_t(v)].push_back(uintlen_t(next() % n));
        std::ranges::sort(rows[size_t(v)]);
        rows[size_t(v)].erase(
            std::unique(rows[size_t(v)].begin(), rows[size_t(v)].end()),
            rows[size_t(v)].end());
        edge_count += uintlen_t(rows[size_t(v)].size());
      }
      const auto tank = make_basic_forest<version_t{}>(rows);
      std::vector<uintlen_t> klevel{};
      std::vector<uintlen_t> kparent{};
      std::vector<uintlen_t> korder{};
      const auto [kmax, kreached, ktree, kvisited] =
          qw_wave(tank, klevel, kparent, korder);
      std::vector<uintlen_t> blevel{};
      std::vector<uintlen_t> bparent{};
      qw_brute_wave(rows, blevel, bparent);
      ++checks;
      if (blevel != klevel || bparent != kparent) {
        ++fails;
        continue;
      }
      uintlen_t roots{};
      for (uintlen_t v{}; v < n; ++v)
        roots += uintlen_t(klevel[size_t(v)] == 1);
      uintlen_t brute_max{};
      uintlen_t brute_reached{};
      for (uintlen_t v{}; v < n; ++v) {
        brute_reached += uintlen_t(blevel[size_t(v)] != 0);
        brute_max = std::max(brute_max, blevel[size_t(v)]);
      }
      ++checks;
      if (kmax != brute_max || kreached != brute_reached)
        ++fails;
      ++checks;
      if (ktree != brute_reached - roots || kvisited + ktree != edge_count)
        ++fails;
    }
    std::printf("self-fuzz: %u checks, %u fails\n", unsigned(checks),
                unsigned(fails));
    if (fails)
      ++failed;
  }

  std::printf("quenchwave: %d facts, %d failed\n", total, failed);
  return failed == 0 ? 0 : 1;
}

// the frames : the quench -- the plunge , the rings , the steam , the
// stamp .
inline void qw_pane(const std::string &left, const std::string &right,
                    std::string &out) {
  std::string l = left.substr(0, 48);
  std::string r = right.substr(0, 29);
  while (l.size() < 48)
    l += ' ';
  while (r.size() < 29)
    r += ' ';
  out += "|" + l + "|" + r + "|\n";
}

inline constexpr uintlen_t qw_frames = 12;

inline void tui_quenchwave_frame(uintlen_t frame, std::string &out) {
  out.clear();
  frame = frame % qw_frames;
  const qw_forest_t g = qw_tank();
  std::vector<uintlen_t> level{};
  std::vector<uintlen_t> parent{};
  std::vector<uintlen_t> order{};
  const auto [max_level, reached, tree_edges, visited_edges] =
      qw_wave(g, level, parent, order);
  const uintlen_t bath = 60 - frame * 3;
  char buf[64];

  std::snprintf(buf, sizeof(buf), "bath %u C", unsigned(bath));
  qw_pane("QUENCHWAVE -- the quench tank", buf, out);
  {
    const uintlen_t band = frame + 1;
    std::snprintf(buf, sizeof(buf), "wave at band %02u",
                  band <= 7 ? unsigned(band) : 7u);
    qw_pane("rack: 12 slots , 7 bands", buf, out);
  }

  for (uintlen_t b = 1; b <= 7; ++b) {
    const bool active = frame + 1 == b;
    std::string art(38, ' ');
    for (uintlen_t s{}; s < qw_slots; ++s)
      if (level[size_t(s)] == b) {
        const uintlen_t col = 1 + s * 3;
        art.replace(size_t(col), size_t(3),
                    "q" + (s < 10
                               ? std::string("0") + std::to_string(unsigned(s))
                               : std::to_string(unsigned(s))));
      }
    char left[64];
    std::snprintf(left, sizeof(left), "%s band %u : %s", active ? "~" : " ",
                  unsigned(b), art.c_str());
    qw_pane(active ? std::string(left) + "  ~~~" : left,
            active ? "the wave front" : "settled", out);
  }

  for (uintlen_t s{}; s < qw_slots; ++s) {
    const bool wet = frame + 1 >= level[size_t(s)];
    char left[64];
    char right[48];
    std::snprintf(left, sizeof(left), "%sq%02u %-6s %s",
                  s == frame % 12 ? ">" : " ", unsigned(s),
                  s ? "slot" : "plunge", wet ? "wet  " : "dry  ");
    std::snprintf(right, sizeof(right), "band %02u p %02u",
                  unsigned(level[size_t(s)]),
                  unsigned(parent[size_t(s)] == uintlen_t(-1)
                               ? 99u
                               : unsigned(parent[size_t(s)])));
    qw_pane(left, right, out);
  }

  {
    std::string gauge = "bath [";
    for (uintlen_t i{}; i < 16; ++i)
      gauge += i <= 12 - frame ? '#' : '.';
    gauge += ']';
    qw_pane(gauge, "brute: queue BFS", out);
  }
  {
    char counts[64];
    std::snprintf(counts, sizeof(counts), "runners: %u tree , %u eddies",
                  unsigned(tree_edges), unsigned(visited_edges));
    char reach[48];
    std::snprintf(reach, sizeof(reach), "reached %u of 12", unsigned(reached));
    qw_pane(counts, reach, out);
  }
  qw_pane(frame >= 10 ? "the stamp: QUENCHED" : "the stamp: cooling",
          frame >= 10 ? "the rack is calm" : "the rack sings", out);

  {
    uintlen_t lines{};
    for (char c : out)
      lines += uintlen_t(c == '\n');
    while (lines < 24) {
      qw_pane("", "", out);
      ++lines;
    }
  }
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
run_test_graph_users_tui_wonder_comp_agent_f_usage_quenchwave(int argc,
                                                              char **argv) {
  (void)argc;
  (void)argv;
  return run_quenchwave();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_GUARD_test_graph_users_tui_wonder_comp_agent_f_usage_quenchwave_FILE_
