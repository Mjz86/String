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
// usage_ridgewatch.hpp -- THE RIDGE WATCH ( the cartographer 's garret ,
// project four ) : the watchman 's profile of the loop mountains . the
// natural loops are the massifs ( loop.hpp over the dominance intervals )
// : the great ridge nests the middle col , the middle col nests the cirque
// bowl -- three ranges , three latches , the gear ( the nesting count ) the
// climber carries . the avalanche breaks the middle lap 5->2 and the whole
// profile re-draws live , while the reverse-reachability brute re-climbs
// every massif from raw scratch .
#ifndef MJZ_SRC_TUI_WONDER_AGENT_D_ridgewatch_FILE_
#define MJZ_SRC_TUI_WONDER_AGENT_D_ridgewatch_FILE_
#include "../../../../dom_dominators.hpp"
#include "../../../../dom_forest.hpp"
#include "../../../../loop.hpp"
#include "../../../../search_dominance_intervals.hpp"
#include "agent_d_common.hpp"

//
namespace mjz::graph_ns::test_ns {

/* the range : nine stations , eleven lanes . the great ridge 1 loops its
   whole shoulder 7 back over itself , the middle col 2 laps via the
   shoulder 5 , the cirque bowl 3 laps via its floor latch 6 . */
inline constexpr uintlen_t rw_stations_v = 9;
inline const char *const rw_names_v[rw_stations_v] = {
    "the trailhead", "the great ridge", "the middle col",
    "cirque bowl",   "cirque floor",    "the shoulder",
    "cirque latch",  "ridge latch",     "the summit cairn"};
inline std::vector<std::vector<uintlen_t>> rw_succ_rows(bool avalanche) {
  std::vector<std::vector<uintlen_t>> rows{
      {1},       // 0 trailhead
      {2, 8},    // 1 great ridge ( the summit bypass arm )
      {3},       // 2 middle col
      {4},       // 3 cirque bowl
      {5, 6, 7}, // 4 cirque floor : the three latches fan out
      {2},       // 5 the shoulder : the MIDDLE lap 5->2
      {3},       // 6 cirque latch : the INNER lap 6->3
      {1},       // 7 ridge latch : the OUTER lap 7->1
      {}};       // 8 summit cairn
  if (avalanche)
    rows[5].clear(); // the avalanche shears the middle lap
  return rows;
}
inline traversal_result_t<> rw_range(bool avalanche) {
  return make_basic_forest<version_t{}>(rw_succ_rows(avalanche));
}

/* the raw-reach brute : dominators by dataflow ( the bitset snowplow ) ,
   the back edges by strict dominance , each massif by the definition
   ( { header } u reverse-reach( latch ) avoiding the header ) */
struct rw_brute_t {
  std::vector<std::vector<uintlen_t>> succ{};
  std::vector<std::vector<uintlen_t>> preds{};
  std::vector<std::vector<uint8_t>> dom{};
  std::vector<uintlen_t> idom{};
  std::vector<std::vector<uintlen_t>> loops{};
  std::vector<uintlen_t> inner{};
  uintlen_t n{};

  explicit rw_brute_t(
      const std::vector<std::vector<uintlen_t>> &succ_rows) noexcept
      : succ(succ_rows), n(uintlen_t(succ_rows.size())) {
    preds.assign(n, {});
    for (uintlen_t v = 0; v < n; ++v)
      for (uintlen_t s : succ[size_t(v)])
        preds[size_t(s)].push_back(v);
    dom.assign(n, std::vector<uint8_t>(n, 1));
    for (uintlen_t x = 0; x < n; ++x)
      dom[0][size_t(x)] = uint8_t(x == 0);
    for (bool go = true; go;) {
      go = false;
      for (uintlen_t v = 1; v < n; ++v) {
        std::vector<uint8_t> d(n, 1);
        bool any = false;
        for (uintlen_t p : preds[size_t(v)]) {
          any = true;
          for (uintlen_t x = 0; x < n; ++x)
            d[size_t(x)] = uint8_t(d[size_t(x)] & dom[size_t(p)][size_t(x)]);
        }
        d[size_t(v)] = 1;
        if (any && d != dom[size_t(v)]) {
          dom[size_t(v)] = d;
          go = true;
        }
      }
    }
    idom.assign(n, 0);
    for (uintlen_t v = 0; v < n; ++v) {
      uintlen_t best = v, cnt = 0;
      for (uintlen_t x = 0; x < n; ++x) {
        if (x == v || !dom[size_t(v)][size_t(x)])
          continue;
        uintlen_t c = 0;
        for (uintlen_t y = 0; y < n; ++y)
          c += uintlen_t(dom[size_t(x)][size_t(y)]);
        if (c >= cnt) {
          cnt = c;
          best = x;
        }
      }
      idom[size_t(v)] = best;
    }
    loops.assign(n, {});
    for (uintlen_t h = 0; h < n; ++h) {
      std::vector<uint8_t> in(n, 0);
      for (uintlen_t u : preds[size_t(h)]) {
        if (u == h) { // the self-loop : the degenerate one-station massif
          in[size_t(h)] = 1;
          continue;
        }
        if (dom[size_t(u)][size_t(h)] && !dom[size_t(h)][size_t(u)]) {
          // a true back edge : the header strictly dominates its latch
          std::vector<uintlen_t> stack{u};
          in[size_t(h)] = 1;
          in[size_t(u)] = 1;
          while (!stack.empty()) {
            const uintlen_t w = stack.back();
            stack.pop_back();
            for (uintlen_t p : preds[size_t(w)])
              if (!in[size_t(p)] && p != h) {
                in[size_t(p)] = 1;
                stack.push_back(p);
              }
          }
        }
      }
      for (uintlen_t v = 0; v < n; ++v)
        if (in[size_t(v)])
          loops[size_t(h)].push_back(v);
    }
    inner.assign(n, uintlen_t(-1));
    for (uintlen_t v = 0; v < n; ++v) {
      uintlen_t best = uintlen_t(-1), best_sz = uintlen_t(-1);
      for (uintlen_t h = 0; h < n; ++h)
        if (loops[size_t(h)].size() &&
            std::binary_search(loops[size_t(h)].begin(), loops[size_t(h)].end(),
                               v))
          if (loops[size_t(h)].size() < best_sz) {
            best_sz = uintlen_t(loops[size_t(h)].size());
            best = h;
          }
      inner[size_t(v)] = best;
    }
  }

  bool dominates(uintlen_t x, uintlen_t y) const noexcept {
    return dom[size_t(y)][size_t(x)] != 0;
  }
};

inline bool rw_set_is(const std::vector<uintlen_t> &got,
                      std::initializer_list<uintlen_t> want) noexcept {
  std::vector<uintlen_t> a = got;
  std::vector<uintlen_t> b = want;
  std::ranges::sort(a);
  std::ranges::sort(b);
  return a == b;
}

inline bool rw_row_set(const traversal_result_t<> &loops, uintlen_t header,
                       std::initializer_list<uintlen_t> want) noexcept {
  auto row = loops.get_row_of(header);
  std::vector<uintlen_t> a(row.begin(), row.end());
  return rw_set_is(a, want);
}

/* ------------------------------------------------------------------ the suite
 */
inline int run_ridgewatch() {
  wd_facts_t facts{"ridgewatch"};
  const traversal_result_t<> g = rw_range(false);
  const traversal_result_t<> preds = g.make_inv();
  const std::vector<uintlen_t> idoms =
      calculate_dominators_from_entry<version_t{}>(0, g, preds);
  const rw_brute_t brute(rw_succ_rows(false));

  facts.check_val("the range owns nine stations", g.node_count(), 9);
  facts.check_val("wired by eleven lanes", g.edge_count(), 11);
  facts.check("the lane table is a clean graph (is_graph)", g.is_graph());
  facts.check("the watchman 's ladder ( idoms ) == hand",
              idoms == std::vector<uintlen_t>({0, 0, 1, 2, 3, 4, 4, 4, 1}));
  facts.check("the brute snowplow draws the same ladder", brute.idom == idoms);

  const auto forest = make_dominator_forest_given_dominators(idoms);
  const auto ivs =
      calculate_dominance_intervals_given_dominators_and_forest(forest, idoms);
  const auto dominates = is_superset_interval_of_fn(ivs.first, ivs.second);
  facts.check("the interval face agrees with the brute dominance", [&] {
    for (uintlen_t x = 0; x < rw_stations_v; ++x)
      for (uintlen_t y = 0; y < rw_stations_v; ++y)
        if (dominates(x, y) != brute.dominates(x, y))
          return false;
    return true;
  }());
  facts.check("each latch hangs from its own header ( the lap law )",
              dominates(1, 7) && dominates(2, 5) && dominates(3, 6));

  const traversal_result_t<> loops =
      calculate_natural_loops_with_header_given_dominance_intervals(
          ivs.first, ivs.second, preds, true);
  facts.check_val("nine loop rows , FIFTEEN member seats", loops.edge_count(),
                  15);
  facts.check("THREE massifs live above the tree line",
              !loops.get_row_of(1).empty() && !loops.get_row_of(2).empty() &&
                  !loops.get_row_of(3).empty());
  facts.check("the great ridge gathers the whole shoulder ( 7 stations )",
              rw_row_set(loops, 1, {1, 2, 3, 4, 5, 6, 7}));
  facts.check("the middle col nests five stations",
              rw_row_set(loops, 2, {2, 3, 4, 5, 6}));
  facts.check("the cirque bowl keeps its tight three",
              rw_row_set(loops, 3, {3, 4, 6}));
  facts.check("the non-headers keep empty rows",
              loops.get_row_of(0).empty() && loops.get_row_of(4).empty() &&
                  loops.get_row_of(5).empty() && loops.get_row_of(6).empty() &&
                  loops.get_row_of(7).empty() && loops.get_row_of(8).empty());
  facts.check("every massif row leads with its own header",
              loops.get_row_of(1).front() == 1 &&
                  loops.get_row_of(2).front() == 2 &&
                  loops.get_row_of(3).front() == 3);
  {
    bool ok = true;
    for (uintlen_t h = 0; h < rw_stations_v; ++h) {
      auto row = loops.get_row_of(h);
      std::vector<uintlen_t> a(row.begin(), row.end());
      std::vector<uintlen_t> b = brute.loops[size_t(h)];
      std::ranges::sort(a);
      std::ranges::sort(b);
      ok = ok && a == b;
    }
    facts.check("the reverse-reach brute re-climbs every massif", ok);
  }

  std::vector<uintlen_t> inner(rw_stations_v, uintlen_t(-1));
  std::vector<uintlen_t> outer(rw_stations_v, uintlen_t(-1));
  std::vector<uintlen_t> nest(rw_stations_v, 0);
  calculate_nesting_of_natural_loop_headers(loops, inner, outer, nest);
  facts.check("the innermost map : the cirque holds the floor and latch",
              inner[3] == 3 && inner[4] == 3 && inner[6] == 3);
  facts.check("the innermost map : the shoulder rides the middle col",
              inner[2] == 2 && inner[5] == 2);
  facts.check("the innermost map : the ridge latch rides the great ridge",
              inner[1] == 1 && inner[7] == 1);
  facts.check("the trailhead and the summit sit under no massif",
              inner[0] == uintlen_t(-1) && inner[8] == uintlen_t(-1));
  facts.check_val("the gear : the cirque needs two , the col one , the ridge",
                  nest[3] * 100 + nest[2] * 10 + nest[1], 210);
  facts.check("the outermost chain : both cols hang off the great ridge",
              outer[3] == 1 && outer[2] == 1 && outer[1] == 1);
  {
    bool ok = true;
    for (uintlen_t v = 0; v < rw_stations_v; ++v)
      ok = ok && inner[v] == brute.inner[size_t(v)];
    facts.check("the brute 's innermost map agrees", ok);
  }

  /* THE AVALANCHE : the middle lap 5->2 sheared off , live re-draw */
  {
    const traversal_result_t<> g2 = rw_range(true);
    const traversal_result_t<> preds2 = g2.make_inv();
    const std::vector<uintlen_t> idoms2 =
        calculate_dominators_from_entry<version_t{}>(0, g2, preds2);
    const auto forest2 = make_dominator_forest_given_dominators(idoms2);
    const auto ivs2 = calculate_dominance_intervals_given_dominators_and_forest(
        forest2, idoms2);
    const traversal_result_t<> loops2 =
        calculate_natural_loops_with_header_given_dominance_intervals(
            ivs2.first, ivs2.second, preds2, true);
    facts.check_val("the avalanche leaves TWO massifs",
                    uintlen_t(!loops2.get_row_of(1).empty()) +
                        uintlen_t(!loops2.get_row_of(2).empty()) +
                        uintlen_t(!loops2.get_row_of(3).empty()),
                    2);
    facts.check("the middle col is no longer a header ( its row empties )",
                loops2.get_row_of(2).empty());
    facts.check("the great ridge sheds the shoulder",
                rw_row_set(loops2, 1, {1, 2, 3, 4, 6, 7}));
    facts.check("the cirque bowl survives untouched",
                rw_row_set(loops2, 3, {3, 4, 6}));
    std::vector<uintlen_t> inner2(rw_stations_v, uintlen_t(-1));
    std::vector<uintlen_t> outer2(rw_stations_v, uintlen_t(-1));
    std::vector<uintlen_t> nest2(rw_stations_v, 0);
    calculate_nesting_of_natural_loop_headers(loops2, inner2, outer2, nest2);
    facts.check_val("the gear drops : the cirque now needs one , ridge none",
                    nest2[3] * 10 + nest2[1], 10);
    facts.check("the shoulder now rides no massif at all ( its lap is gone )",
                inner2[5] == uintlen_t(-1) && inner2[4] == 3);
  }

  /* the self-fuzz : random ranges vs the reverse-reach brute */
  {
    wd_fuzz_t fuzz;
    wd_rng_t rng;
    for (uintlen_t trial = 0; trial < 300; ++trial) {
      const uintlen_t n = 3 + rng.pick(7);
      std::vector<std::vector<uintlen_t>> rows(n);
      for (uintlen_t v = 0; v + 1 < n; ++v) {
        rows[size_t(v)].push_back(v + 1); // the spine keeps all climbable
        const uintlen_t extra = rng.pick(3);
        for (uintlen_t k = 0; k < extra; ++k)
          rows[size_t(v)].push_back(rng.pick(n));
        std::ranges::sort(rows[size_t(v)]);
        rows[size_t(v)].erase(
            std::unique(rows[size_t(v)].begin(), rows[size_t(v)].end()),
            rows[size_t(v)].end());
      }
      const traversal_result_t<> fg = make_basic_forest<version_t{}>(rows);
      const traversal_result_t<> fpreds = fg.make_inv();
      const std::vector<uintlen_t> fidoms =
          calculate_dominators_from_entry<version_t{}>(0, fg, fpreds);
      const auto fforest = make_dominator_forest_given_dominators(fidoms);
      const auto fivs =
          calculate_dominance_intervals_given_dominators_and_forest(fforest,
                                                                    fidoms);
      const auto fdominates =
          is_superset_interval_of_fn(fivs.first, fivs.second);
      const traversal_result_t<> floops =
          calculate_natural_loops_with_header_given_dominance_intervals(
              fivs.first, fivs.second, fpreds, true);
      const rw_brute_t fbrute(rows);
      for (uintlen_t v = 0; v < n; ++v)
        for (uintlen_t x = 0; x < n; ++x)
          fuzz.note(fdominates(x, v) == fbrute.dominates(x, v));
      for (uintlen_t h = 0; h < n; ++h) {
        auto row = floops.get_row_of(h);
        std::vector<uintlen_t> a(row.begin(), row.end());
        std::vector<uintlen_t> b = fbrute.loops[size_t(h)];
        std::ranges::sort(a);
        std::ranges::sort(b);
        fuzz.note(a == b);
        if (!b.empty())
          fuzz.note(row.front() == h); // the header leads its own row
      }
      {
        std::vector<uintlen_t> finner(n, uintlen_t(-1));
        std::vector<uintlen_t> fouter(n, uintlen_t(-1));
        std::vector<uintlen_t> fnest(n, 0);
        calculate_nesting_of_natural_loop_headers(floops, finner, fouter,
                                                  fnest);
        for (uintlen_t v = 0; v < n; ++v)
          fuzz.note(finner[size_t(v)] == fbrute.inner[size_t(v)]);
      }
    }
    fuzz.finish("ridgewatch");
    facts.check("the self-fuzz closes with zero fails", !fuzz.fails);
  }

  return int(facts.finish());
}

/* ------------------------------------------------------------------ the frames
 */
inline void tui_ridgewatch_frame(uintlen_t idx, std::string &out) {
  out.clear();
  idx = idx % wd_frame_count_v;
  const bool avalanche = (idx == 8 || idx == 9);
  const traversal_result_t<> g = rw_range(avalanche);
  const traversal_result_t<> preds = g.make_inv();
  const std::vector<uintlen_t> idoms =
      calculate_dominators_from_entry<version_t{}>(0, g, preds);
  const auto forest = make_dominator_forest_given_dominators(idoms);
  const auto ivs =
      calculate_dominance_intervals_given_dominators_and_forest(forest, idoms);
  const traversal_result_t<> loops =
      calculate_natural_loops_with_header_given_dominance_intervals(
          ivs.first, ivs.second, preds, true);
  std::vector<uintlen_t> inner(rw_stations_v, uintlen_t(-1));
  std::vector<uintlen_t> outer(rw_stations_v, uintlen_t(-1));
  std::vector<uintlen_t> nest(rw_stations_v, 0);
  calculate_nesting_of_natural_loop_headers(loops, inner, outer, nest);
  const char *const story[wd_frame_count_v] = {
      "the watchman takes the ridge at dawn : three massifs on the horizon",
      "the great ridge 1 loops its whole shoulder 7 back over itself",
      "the middle col 2 laps via the shoulder ( the middle lap 5->2 )",
      "the cirque bowl 3 laps via its floor latch ( the tight three )",
      "the ladders : every latch hangs from its own header",
      "the huts : one on each header , the members the massif gathers",
      "the gear : the cirque needs two , the col one , the ridge none",
      "the profile : three nested ranges above the tree line",
      "AN AVALANCHE shears the middle lap : the col is no header now",
      "after the fall : TWO massifs , the gear drops , the cirque survives",
      "the summit cairn sits clear of every lap ( the bypass arm )",
      "the watchman sleeps : every massif re-climbed by the brute"};
  char buf[96];
  std::snprintf(
      buf, sizeof buf,
      "THE RIDGE WATCH -- frame %2llu/12 -- the cartographer 's garret",
      (unsigned long long)idx);
  wd_row(out, buf);
  std::snprintf(buf, sizeof buf, "the range : 9 stations / %2llu lanes / %s",
                (unsigned long long)g.edge_count(),
                avalanche ? "THE AVALANCHE PROFILE" : "THREE MASSIFS");
  wd_row(out, buf);
  wd_row(out, "");
  /* the profile : the nested massif bands , wide to tight */
  {
    const uintlen_t headers[3] = {1, 2, 3};
    for (uintlen_t m = 0; m < 3; ++m) {
      const uintlen_t h = headers[m];
      const auto row = loops.get_row_of(h);
      const uintlen_t width = row.size();
      std::string line = "  ";
      for (uintlen_t i = 0; i < 40; ++i)
        line += char(i < width + 6 && i >= 3 ? '^' : ' ');
      std::snprintf(buf, sizeof buf, "  %s (%2llu stn , gear %llu)",
                    rw_names_v[h], (unsigned long long)width,
                    (unsigned long long)nest[h]);
      line += buf;
      wd_row(out, line);
    }
  }
  wd_row(out, "");
  /* the hut table : every header 's membership */
  for (uintlen_t h = 1; h < 4; ++h) {
    std::snprintf(buf, sizeof buf, "  hut on %-14s : ", rw_names_v[h]);
    std::string line = buf;
    const auto row = loops.get_row_of(h);
    if (row.empty())
      line += avalanche && h == 2 ? "( the col is bare rock now )"
                                  : "( no massif , bare rock )";
    for (uintlen_t v : row) {
      std::snprintf(buf, sizeof buf, "%02llu ", (unsigned long long)v);
      line += buf;
    }
    wd_row(out, line);
  }
  wd_row(out, "");
  /* the climber 's card : the innermost massif per station */
  for (uintlen_t v = 0; v < rw_stations_v; v += 3) {
    std::string line = "  ";
    for (uintlen_t k = 0; k < 3 && v + k < rw_stations_v; ++k) {
      const uintlen_t iv = inner[size_t(v + k)];
      std::snprintf(
          buf, sizeof buf, "%-12s rides %2llu  ", rw_names_v[v + k],
          (unsigned long long)(iv == uintlen_t(-1) ? uintlen_t(0) : iv + 1));
      line += buf;
    }
    wd_row(out, line);
  }
  wd_row(out, "");
  wd_row(out, story[idx]);
  wd_bar(out, "member seats ( massifs )", loops.edge_count(),
         avalanche ? 9 : 15, '^');
  wd_bar(out, "the gear of the cirque ( nest )", nest[3], 2, '>');
  wd_row(out, "hut = the loop row of its header ; gear = the nesting count ;");
  wd_row(out, "rides = the innermost massif ( 0 = under no massif at all )");
  while (std::ranges::count(out, '\n') < int(wd_frame_rows_v))
    wd_row(out, "");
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
run_test_graph_users_tui_wonder_comp_agent_d_usage_ridgewatch(int argc,
                                                              char **argv) {
  (void)argc;
  (void)argv;
  return run_ridgewatch();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_TUI_WONDER_AGENT_D_ridgewatch_FILE_
