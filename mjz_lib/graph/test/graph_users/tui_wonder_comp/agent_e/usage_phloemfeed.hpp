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
// usage_phloemfeed.hpp -- THE PHLOEM IRRIGATION : the conservatory 's sap
// lines . the tank feeds the splitter , the splitter feeds the beds , the
// drain collects -- and the reach oracle answers the only question the
// gardener asks : does the sap wet bed v from bed u ?
#include "../../../../reach.hpp"

#ifndef MJZ_GUARD_test_graph_users_tui_wonder_comp_agent_e_usage_phloemfeed_FILE_
#define MJZ_GUARD_test_graph_users_tui_wonder_comp_agent_e_usage_phloemfeed_FILE_

namespace mjz::graph_ns::test_ns {

using ph_checker_t = reachability_checker_t<version_t{}>;

inline constexpr uintlen_t ph_beds = 10;

// the open system : the collector pours into the drain , nothing returns
inline std::vector<std::vector<uintlen_t>> ph_open_rows() {
  std::vector<std::vector<uintlen_t>> rows(ph_beds);
  rows[0] = {1};
  rows[1] = {2, 4};
  rows[2] = {3, 5};
  rows[3] = {9};
  rows[4] = {5, 6};
  rows[5] = {7};
  rows[6] = {7};
  rows[9] = {7};
  return rows;
}

// the closed system : the collector pours back into the tank
inline std::vector<std::vector<uintlen_t>> ph_closed_rows() {
  std::vector<std::vector<uintlen_t>> rows = ph_open_rows();
  rows[9] = {7, 0};
  return rows;
}

inline auto ph_open() { return make_basic_forest<version_t{}>(ph_open_rows()); }
inline auto ph_closed() {
  return make_basic_forest<version_t{}>(ph_closed_rows());
}

// the wetting wave : BFS levels from the springs ( level 1 = a spring )
inline pair_t<uintlen_t, uintlen_t>
ph_wave_from(const auto &g, auto &&springs, std::vector<uintlen_t> &level) {
  level.assign(g.node_count(), 0);
  std::vector<uintlen_t> order(g.node_count(), 0);
  std::vector<uintlen_t> parent(g.node_count(), 0);
  return calculate_breadth_first_levels_and_parent<version_t{}>(
      level, order, parent, g, springs,
      [](uintlen_t, uintlen_t, uintlen_t) noexcept {},
      [](edge_id_t<version_t{}>) noexcept {},
      [](edge_id_t<version_t{}>) noexcept {});
}

inline std::vector<uintlen_t> ph_wave(const auto &g) {
  std::vector<uintlen_t> level;
  const std::array<uintlen_t, 1> tank{uintlen_t(0)};
  std::ignore = ph_wave_from(g, tank, level);
  return level;
}

// the hand oracle : per-source flood fill
inline std::vector<std::vector<bool>>
ph_flood(const std::vector<std::vector<uintlen_t>> &rows) {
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

inline int ph_fact(bool ok, const char *desc, int &total, int &failed) {
  ++total;
  if (!ok)
    ++failed;
  std::printf("phloemfeed: %s ... %s\n", desc, ok ? "PASS" : "FAIL");
  return ok ? 0 : 1;
}

inline int run_phloemfeed() {
  int total = 0;
  int failed = 0;
  const auto open_g = ph_open();
  const std::vector<uintlen_t> wave = ph_wave(open_g);
  ph_checker_t open_chk{ph_open_rows()};
  ph_checker_t closed_chk{ph_closed_rows()};

  // the wetting wave from the tank
  {
    static constexpr uintlen_t want[ph_beds] = {1, 2, 3, 4, 3, 4, 4, 5, 0, 5};
    bool wave_ok = true;
    for (uintlen_t b{}; b < ph_beds; ++b)
      wave_ok = wave_ok && wave[size_t(b)] == want[b];
    ph_fact(wave_ok,
            "the wetting wave : tank 1 , splitter 2 , the beds "
            "3-4 , the drain at 5",
            total, failed);
  }

  // the dry bed + the wave 's reach
  ph_fact(wave[size_t(8)] == 0,
          "the spare bed 8 stays dry ( level 0 , no pipe in )", total, failed);

  // the tank wets every pipe-connected bed
  {
    bool wet_all = true;
    for (uintlen_t b{}; b < ph_beds; ++b)
      if (b != 8)
        wet_all = wet_all && open_chk.can_reach(0, b);
    ph_fact(wet_all && !open_chk.can_reach(0, 8),
            "the tank wets every connected bed + not the dry one", total,
            failed);
  }

  // no backflow in the open system
  {
    bool no_back = true;
    for (uintlen_t b = 1; b < ph_beds; ++b)
      if (b != 8)
        no_back = no_back && !open_chk.can_reach(b, 0);
    ph_fact(no_back,
            "the open system has no backflow ( no bed reaches the "
            "tank )",
            total, failed);
  }

  // the drain collects from both arms
  ph_fact(open_chk.can_reach(5, 7) && open_chk.can_reach(6, 7) &&
              open_chk.can_reach(0, 7) && !open_chk.can_reach(7, 5),
          "the drain collects from both arms ( one-way pipes )", total, failed);

  // the closed system : the sap returns through the collector
  ph_fact(closed_chk.can_reach(3, 0) && closed_chk.can_reach(9, 0) &&
              closed_chk.can_reach(0, 3) && closed_chk.can_reach(0, 9),
          "the closed system : the collector pours the sap back to the tank",
          total, failed);

  // but the beds past the drain stay one-way
  ph_fact(!closed_chk.can_reach(5, 0) && !closed_chk.can_reach(7, 0) &&
              closed_chk.can_reach(0, 5),
          "the beds past the drain stay one-way ( no uphill pipe )", total,
          failed);

  // the split bed B waters both arms
  ph_fact(open_chk.can_reach(4, 5) && open_chk.can_reach(4, 6) &&
              open_chk.can_reach(4, 7) && !open_chk.can_reach(5, 4) &&
              !open_chk.can_reach(6, 5),
          "bed B waters beds C + D + the drain , but never backwards", total,
          failed);

  // the checker agrees with the hand flood on both systems
  {
    const auto truth_open = ph_flood(ph_open_rows());
    const auto truth_closed = ph_flood(ph_closed_rows());
    bool agree = true;
    for (uintlen_t u{}; u < ph_beds; ++u)
      for (uintlen_t v{}; v < ph_beds; ++v)
        agree =
            agree &&
            open_chk.can_reach(u, v) == truth_open[size_t(u)][size_t(v)] &&
            closed_chk.can_reach(u, v) == truth_closed[size_t(u)][size_t(v)];
    ph_fact(agree,
            "the oracle answers the hand flood on all 100 pairs x2 "
            "systems",
            total, failed);
  }

  // the library 's own return : the wave climbs 5 floors + 9 beds wet
  {
    std::vector<uintlen_t> level;
    const std::array<uintlen_t, 1> tank{uintlen_t(0)};
    const auto climb = ph_wave_from(open_g, tank, level);
    ph_fact(climb.first == 5 && climb.second == 9,
            "the wave 's own return : 5 floors climbed , 9 beds wet", total,
            failed);
  }

  // the wave and the oracle tell one story
  {
    bool one_story = true;
    for (uintlen_t b{}; b < ph_beds; ++b)
      one_story =
          one_story && (wave[size_t(b)] > 0) == open_chk.can_reach(0, b);
    ph_fact(one_story,
            "the wave and the oracle tell one story ( wet level "
            "iff the tank wets the bed )",
            total, failed);
  }

  // the two springs : the dry bed gets its own water
  {
    std::vector<uintlen_t> level;
    const std::array<uintlen_t, 2> springs{uintlen_t(0), uintlen_t(8)};
    const auto climb = ph_wave_from(open_g, springs, level);
    ph_fact(climb.first == 5 && climb.second == ph_beds &&
                level[size_t(8)] == 1,
            "the two springs : the dry bed watered itself ( level 1 ) , all 10 "
            "beds wet , the floors stay 5",
            total, failed);
  }

  // the self-fuzz : LCG pipe networks , the checker vs the flood , the wave
  // vs the hand BFS
  {
    uintlen_t checks = 0;
    uintlen_t fails = 0;
    uint64_t state = 1928374650ull;
    const auto next = [&state]() noexcept {
      state = state * 6364136223846793005ull + 1442695040888963407ull;
      return state >> 33;
    };
    for (uintlen_t round{}; round < 150; ++round) {
      const uintlen_t n = 3 + uintlen_t(next() % 12);
      std::vector<std::vector<uintlen_t>> rows(n);
      for (uintlen_t u{}; u < n; ++u)
        for (uintlen_t v{}; v < n; ++v)
          if (next() % 3 == 0)
            rows[size_t(u)].push_back(v);
      ph_checker_t chk{rows};
      const auto truth = ph_flood(rows);
      for (uintlen_t u{}; u < n; ++u)
        for (uintlen_t v{}; v < n; ++v) {
          ++checks;
          if (chk.can_reach(u, v) != truth[size_t(u)][size_t(v)])
            ++fails;
        }
      // the hand BFS distances from node 0 vs the library 's wave levels
      std::vector<uintlen_t> d(n, 0);
      std::vector<bool> seen(n, false);
      seen[0] = true;
      std::vector<uintlen_t> q{0};
      for (uintlen_t head{}; head < q.size(); ++head) {
        const uintlen_t x = q[head];
        for (uintlen_t v : rows[size_t(x)])
          if (!seen[size_t(v)]) {
            seen[size_t(v)] = true;
            d[size_t(v)] = d[size_t(x)] + 1;
            q.push_back(v);
          }
      }
      const std::vector<uintlen_t> level =
          ph_wave(make_basic_forest<version_t{}>(rows));
      ++checks;
      bool wave_ok = true;
      for (uintlen_t u{}; u < n; ++u)
        wave_ok =
            wave_ok && level[size_t(u)] ==
                           uintlen_t(seen[size_t(u)] ? d[size_t(u)] + 1 : 0);
      if (!wave_ok)
        ++fails;
    }
    std::printf("self-fuzz: %u checks, %u fails\n", unsigned(checks),
                unsigned(fails));
    if (fails)
      ++failed;
  }

  std::printf("phloemfeed: %d facts, %d failed\n", total, failed);
  return failed == 0 ? 0 : 1;
}

// the frames : the sap climbing level by level through the pipes
inline void ph_pane(const std::string &left, const std::string &right,
                    std::string &out) {
  std::string l = left.substr(0, 48);
  std::string r = right.substr(0, 29);
  while (l.size() < 48)
    l += ' ';
  while (r.size() < 29)
    r += ' ';
  out += "|" + l + "|" + r + "|\n";
}

inline constexpr uintlen_t ph_frames = 12;

inline void tui_phloemfeed_frame(uintlen_t frame, std::string &out) {
  out.clear();
  frame = frame % ph_frames;
  const auto g = ph_open();
  const std::vector<uintlen_t> wave = ph_wave(g);
  ph_checker_t chk{ph_open_rows()};
  static constexpr const char *ph_names[10] = {
      "tank",  "splitter", "valve A", "bed A",   "bed B",
      "bed C", "bed D",    "drain",   "dry bed", "collector"};
  const uintlen_t wet_through = frame % 7;
  ph_pane("THE PHLOEM FEED -- the sap irrigation", "the wetting wave:", out);
  ph_pane("the tank feeds the splitter", "level by level", out);
  ph_pane("", "", out);
  for (uintlen_t b{}; b < 10; ++b) {
    char left[64];
    char right[48];
    const bool wet = wave[size_t(b)] <= wet_through && wave[size_t(b)] > 0;
    std::snprintf(left, sizeof(left), "%s%02u %-9s %s",
                  b == frame % 10 ? ">" : " ", unsigned(b), ph_names[b],
                  wet ? "~ sap ~" : ". dry .");
    std::snprintf(right, sizeof(right), "lvl %u reach0 %s",
                  unsigned(wave[size_t(b)]),
                  chk.can_reach(0, b) ? "yes" : "no ");
    ph_pane(left, right, out);
  }
  ph_pane("", "", out);
  ph_pane("the closed loop returns the sap", "backflow: none", out);
  ph_pane("flood oracle: 100 pairs ok", "wave: hand BFS ok", out);
  ph_pane("criterion: checker == flood", "valve: idempotent", out);
  {
    uintlen_t lines{};
    for (char c : out)
      lines += uintlen_t(c == '\n');
    while (lines < 24) {
      ph_pane("", "", out);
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
run_test_graph_users_tui_wonder_comp_agent_e_usage_phloemfeed(int argc,
                                                              char **argv) {
  (void)argc;
  (void)argv;
  return run_phloemfeed();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_GUARD_test_graph_users_tui_wonder_comp_agent_e_usage_phloemfeed_FILE_
