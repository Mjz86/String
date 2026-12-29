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
// usage_bloomwheel.hpp -- THE BLOOMING-CYCLE ALMANAC : the conservatory 's
// recurring blooms . the plants that trade pollen in cycles close into one
// clump ( a strongly connected bed ) , and the almanac numbers the clumps
// in REVERSE topological order -- the later bloomers numbered first , so
// every pollen edge climbs to a lower clump number .
#include "../../../../scc.hpp"

#ifndef MJZ_GUARD_test_graph_users_tui_wonder_comp_agent_e_usage_bloomwheel_FILE_
#define MJZ_GUARD_test_graph_users_tui_wonder_comp_agent_e_usage_bloomwheel_FILE_

namespace mjz::graph_ns::test_ns {

using bw_forest_t = traversal_result_t<version_t{}>;

inline constexpr uintlen_t bw_plants = 8;

// the seasonal wheel : spring-summer-autumn-winter return , the side clump
// trades pollen among itself , the loner annual waits .
inline std::vector<std::vector<uintlen_t>> bw_wheel_rows() {
  return {{1}, {2}, {3}, {0, 4}, {5}, {6}, {4, 7}, {}};
}

// the twin wheels : two cycles sharing the loner
inline std::vector<std::vector<uintlen_t>> bw_twin_rows() {
  return {{1}, {0, 2}, {3}, {2, 4}, {5}, {4}, {}};
}

// the annuals : a pure DAG of one-season plants
inline std::vector<std::vector<uintlen_t>> bw_dag_rows() {
  return {{1, 2}, {3}, {3}, {}, {5}, {6}, {}};
}

// the mirror pair : two plants trading pollen back and forth
inline std::vector<std::vector<uintlen_t>> bw_mirror_rows() {
  return {{1}, {0}, {3}, {2, 4}, {}};
}

inline auto bw_forest(const std::vector<std::vector<uintlen_t>> &rows) {
  return make_basic_forest<version_t{}>(rows);
}

// the hand almanac : per-source flood fill ( mutual wet = one clump )
inline std::vector<std::vector<bool>>
bw_flood(const std::vector<std::vector<uintlen_t>> &rows) {
  const uintlen_t n = uintlen_t(rows.size());
  std::vector<std::vector<bool>> wet(n, std::vector<bool>(n, false));
  for (uintlen_t u{}; u < n; ++u) {
    wet[size_t(u)][size_t(u)] = true;
    std::vector<uintlen_t> stack{u};
    while (!stack.empty()) {
      const uintlen_t x = stack.back();
      stack.pop_back();
      for (uintlen_t v : rows[size_t(x)])
        if (!wet[size_t(u)][size_t(v)]) {
          wet[size_t(u)][size_t(v)] = true;
          stack.push_back(v);
        }
    }
  }
  return wet;
}

inline int bw_fact(bool ok, const char *desc, int &total, int &failed) {
  ++total;
  if (!ok)
    ++failed;
  std::printf("bloomwheel: %s ... %s\n", desc, ok ? "PASS" : "FAIL");
  return ok ? 0 : 1;
}

inline int run_bloomwheel() {
  int total = 0;
  int failed = 0;

  // the wheel : three clumps , the memberships pinned
  {
    const auto [sccs, idx] =
        calculate_strongly_connected_components_with_index<version_t{}>(
            bw_forest(bw_wheel_rows()));
    bw_fact(sccs.node_count() == 3, "the wheel closes THREE clumps", total,
            failed);
    bool members = true;
    for (uintlen_t m : sccs.get_row_of(0))
      members = members && m == 7;
    for (uintlen_t m : sccs.get_row_of(1))
      members = members && (m == 4 || m == 5 || m == 6);
    for (uintlen_t m : sccs.get_row_of(2))
      members = members && m < 4;
    bw_fact(members,
            "the clumps : the seasons { 0 1 2 3 } , the side bed "
            "{ 4 5 6 } , the loner { 7 }",
            total, failed);
    static constexpr uintlen_t want[bw_plants] = {2, 2, 2, 2, 1, 1, 1, 0};
    bool numbers = true;
    for (uintlen_t p{}; p < bw_plants; ++p)
      numbers = numbers && idx[size_t(p)] == want[p];
    bw_fact(numbers, "the almanac numbers : 2 2 2 2 1 1 1 0", total, failed);
  }

  // the reverse-topo law : every pollen edge climbs to a lower clump number
  {
    const auto g = bw_forest(bw_wheel_rows());
    const auto [sccs, idx] =
        calculate_strongly_connected_components_with_index<version_t{}>(g);
    std::ignore = sccs;
    bool law = true;
    for (uintlen_t u{}; u < g.node_count(); ++u)
      for (uintlen_t v : g.get_row_of(u))
        if (idx[size_t(u)] != idx[size_t(v)])
          law = law && idx[size_t(v)] < idx[size_t(u)];
    bw_fact(law,
            "the almanac 's order : every cross-clump pollen edge "
            "climbs to a LOWER number",
            total, failed);
  }

  // the clump law : same clump iff mutual wet
  {
    const auto [sccs, idx] =
        calculate_strongly_connected_components_with_index<version_t{}>(
            bw_forest(bw_wheel_rows()));
    std::ignore = sccs;
    const auto wet = bw_flood(bw_wheel_rows());
    bool clumps = true;
    for (uintlen_t u{}; u < bw_plants; ++u)
      for (uintlen_t v{}; v < bw_plants; ++v)
        clumps = clumps &&
                 (idx[size_t(u)] == idx[size_t(v)]) ==
                     (wet[size_t(u)][size_t(v)] && wet[size_t(v)][size_t(u)]);
    bw_fact(clumps,
            "the clump law : same clump iff the pollen wets both "
            "ways ( 64 pairs )",
            total, failed);
  }

  // the partition law : every plant sits in exactly one clump
  {
    const auto [sccs, idx] =
        calculate_strongly_connected_components_with_index<version_t{}>(
            bw_forest(bw_wheel_rows()));
    std::ignore = idx;
    uintlen_t sum{};
    for (uintlen_t c{}; c < sccs.node_count(); ++c)
      sum += uintlen_t(std::ranges::size(sccs.get_row_of(c)));
    bw_fact(sum == bw_plants,
            "the partition law : the clumps cover all 8 "
            "plants exactly once",
            total, failed);
  }

  // the twin wheels : two cycles + the loner between them
  {
    const auto [sccs, idx] =
        calculate_strongly_connected_components_with_index<version_t{}>(
            bw_forest(bw_twin_rows()));
    bw_fact(sccs.node_count() == 4, "the twin wheels close FOUR clumps", total,
            failed);
    static constexpr uintlen_t want[7] = {2, 2, 1, 1, 0, 0, 3};
    bool numbers = true;
    for (uintlen_t p{}; p < 7; ++p)
      numbers = numbers && idx[size_t(p)] == want[p];
    bw_fact(numbers,
            "the twins : { 0 1 } and { 2 3 } and { 4 5 } trade "
            "pollen , the loner 6 numbered last",
            total, failed);
  }

  // the annuals : a pure DAG , every plant its own clump
  {
    const auto [sccs, idx] =
        calculate_strongly_connected_components_with_index<version_t{}>(
            bw_forest(bw_dag_rows()));
    std::ignore = idx;
    bool annuals = sccs.node_count() == 7;
    for (uintlen_t c{}; c < sccs.node_count(); ++c)
      annuals =
          annuals && uintlen_t(std::ranges::size(sccs.get_row_of(c))) == 1;
    bw_fact(annuals,
            "the annuals : no cycles , every plant its own clump "
            "( 7 singles )",
            total, failed);
  }

  // the mirror pair + the self loop : the tightest cycles
  {
    const auto [sccs, idx] =
        calculate_strongly_connected_components_with_index<version_t{}>(
            bw_forest(bw_mirror_rows()));
    std::ignore = idx;
    bw_fact(sccs.node_count() == 3 &&
                uintlen_t(std::ranges::size(sccs.get_row_of(0))) == 2,
            "the mirror pair : two plants trading pollen close ONE clump",
            total, failed);
    const std::vector<std::vector<uintlen_t>> rows{
        {0, 1}, {0}, {3}, {2, 4}, {}};
    const auto [sccs2, idx2] =
        calculate_strongly_connected_components_with_index<version_t{}>(
            bw_forest(rows));
    std::ignore = sccs2;
    bw_fact(idx2[0] == idx2[1] && idx2[2] == idx2[3],
            "the self loop : a plant pollenating itself closes with its "
            "neighbour",
            total, failed);
  }

  // the self-fuzz : LCG almanacs , the clump law + the order law
  {
    uintlen_t checks = 0;
    uintlen_t fails = 0;
    uint64_t state = 246813579ull;
    const auto next = [&state]() noexcept {
      state = state * 6364136223846793005ull + 1442695040888963407ull;
      return state >> 33;
    };
    for (uintlen_t round{}; round < 200; ++round) {
      const uintlen_t n = 3 + uintlen_t(next() % 12);
      std::vector<std::vector<uintlen_t>> rows(n);
      for (uintlen_t u{}; u < n; ++u)
        for (uintlen_t v{}; v < n; ++v)
          if (next() % 3 == 0)
            rows[size_t(u)].push_back(v);
      const auto g = make_basic_forest<version_t{}>(rows);
      const auto [sccs, idx] =
          calculate_strongly_connected_components_with_index<version_t{}>(g);
      const auto wet = bw_flood(rows);
      for (uintlen_t u{}; u < n; ++u)
        for (uintlen_t v{}; v < n; ++v) {
          ++checks;
          if ((idx[size_t(u)] == idx[size_t(v)]) !=
              (wet[size_t(u)][size_t(v)] && wet[size_t(v)][size_t(u)]))
            ++fails;
        }
      bool law = true;
      for (uintlen_t u{}; u < n; ++u)
        for (uintlen_t v : g.get_row_of(u))
          if (idx[size_t(u)] != idx[size_t(v)])
            law = law && idx[size_t(v)] < idx[size_t(u)];
      ++checks;
      if (!law)
        ++fails;
      uintlen_t sum{};
      for (uintlen_t c{}; c < sccs.node_count(); ++c)
        sum += uintlen_t(std::ranges::size(sccs.get_row_of(c)));
      ++checks;
      if (sum != n)
        ++fails;
      // the solo law : a plant blooms alone iff it trades pollen with nobody
      bool solo_law = true;
      for (uintlen_t u{}; u < n; ++u) {
        bool trades = false;
        for (uintlen_t v{}; v < n; ++v)
          trades = trades || (v != u && wet[size_t(u)][size_t(v)] &&
                              wet[size_t(v)][size_t(u)]);
        solo_law = solo_law && (uintlen_t(std::ranges::size(sccs.get_row_of(
                                    idx[size_t(u)]))) == 1) == !trades;
      }
      ++checks;
      if (!solo_law)
        ++fails;
    }
    std::printf("self-fuzz: %u checks, %u fails\n", unsigned(checks),
                unsigned(fails));
    if (fails)
      ++failed;
  }

  std::printf("bloomwheel: %d facts, %d failed\n", total, failed);
  return failed == 0 ? 0 : 1;
}

// the frames : the wheel turning through the twelve months
inline void bw_pane(const std::string &left, const std::string &right,
                    std::string &out) {
  std::string l = left.substr(0, 48);
  std::string r = right.substr(0, 29);
  while (l.size() < 48)
    l += ' ';
  while (r.size() < 29)
    r += ' ';
  out += "|" + l + "|" + r + "|\n";
}

inline constexpr uintlen_t bw_frames = 12;

inline void tui_bloomwheel_frame(uintlen_t frame, std::string &out) {
  out.clear();
  frame = frame % bw_frames;
  const auto [sccs, idx] =
      calculate_strongly_connected_components_with_index<version_t{}>(
          bw_forest(bw_wheel_rows()));
  static constexpr const char *bw_months[12] = {"jan", "feb", "mar", "apr",
                                                "may", "jun", "jul", "aug",
                                                "sep", "oct", "nov", "dec"};
  static constexpr const char *bw_names[8] = {"spring", "summer",    "autumn",
                                              "winter", "roses",     "ferns",
                                              "mosses", "the annual"};
  const uintlen_t month = frame;
  const uintlen_t on_clump = idx[size_t((month * 8) / 12)];
  bw_pane("THE BLOOM WHEEL -- the cycle almanac",
          "month: " + std::string(bw_months[month]), out);
  bw_pane("the seasons return , the side bed blooms", "clumps: 3", out);
  bw_pane("", "", out);
  for (uintlen_t p{}; p < 8; ++p) {
    char left[64];
    char right[48];
    std::snprintf(
        left, sizeof(left), "%s%02u %-10s %s",
        idx[size_t(p)] == on_clump ? ">" : " ", unsigned(p), bw_names[p],
        uintlen_t(std::ranges::size(sccs.get_row_of(idx[size_t(p)]))) > 1
            ? "cycle"
            : "solo");
    std::snprintf(right, sizeof(right), "clump %u season %s",
                  unsigned(idx[size_t(p)]), (month / 3) == p % 4 ? "*" : ".");
    bw_pane(left, right, out);
  }
  bw_pane("", "", out);
  bw_pane("order: successors numbered low", "clumps cover all 8", out);
  bw_pane("same clump iff mutual wet", "annuals: 7 singles", out);
  bw_pane("the mirror pair closes 1", "self loop closes 2", out);
  {
    uintlen_t lines{};
    for (char c : out)
      lines += uintlen_t(c == '\n');
    while (lines < 24) {
      bw_pane("", "", out);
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
run_test_graph_users_tui_wonder_comp_agent_e_usage_bloomwheel(int argc,
                                                              char **argv) {
  (void)argc;
  (void)argv;
  return run_bloomwheel();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_GUARD_test_graph_users_tui_wonder_comp_agent_e_usage_bloomwheel_FILE_
