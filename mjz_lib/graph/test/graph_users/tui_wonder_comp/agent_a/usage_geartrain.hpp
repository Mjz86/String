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
// usage_geartrain.hpp -- PROJECT 3 of agent_a THE CLOCKWORK ORRERY : the
// orrery itself . fourteen gears in six locked arbors + the lone barrel +
// the lone escape wheel ; the SCC kernel locks every arbor into ONE solid
// cluster , the condensation carries the drive , the acyclic toposort peels
// the waves ( the escape + the moon engage together on wave 4 -- the
// timekeeper + the calendar hand in glove ) , the BFS levels price every
// cluster 's drive depth , and the ratio table turns the planets .
#include "../../../../scc.hpp"
#include "../../../../search_breadth_first.hpp"
#include "../../../../toposort_acyclic.hpp"

#ifndef MJZ_GUARD_test_graph_users_tui_wonder_comp_agent_a_usage_geartrain_FILE_
#define MJZ_GUARD_test_graph_users_tui_wonder_comp_agent_a_usage_geartrain_FILE_

namespace mjz::graph_ns::test_ns {

using gt_forest_t = traversal_result_t<version_t{}>;

// the mechanism : 0 the barrel 's great wheel , the six arbors ( pinion
// then wheel , locked by mutual arcs ) , 5 the lone escape wheel , the
// drive arcs ride downstream only .
inline std::vector<std::vector<uintlen_t>> gt_rows() {
  return {{1},         // 0 the great barrel wheel ( the driver )
          {2},         // 1 arbor A pinion ( the center wheel )
          {1, 3},      // 2 arbor A wheel + drive to B
          {4},         // 3 arbor B pinion ( the third wheel )
          {3, 5, 6},   // 4 arbor B wheel + drives the escape + the moon
          {},          // 5 the escape wheel ( lone , ticks with the anchor )
          {7},         // 6 arbor C pinion ( the moon sphere )
          {6, 8},      // 7 arbor C wheel + drive to D
          {9},         // 8 arbor D pinion ( the hour wheel )
          {8, 10, 12}, // 9 arbor D wheel + drives E + F
          {11},        // 10 arbor E pinion ( jupiter )
          {10},        // 11 arbor E wheel
          {13},        // 12 arbor F pinion ( saturn )
          {12}};       // 13 arbor F wheel
}

// the teeth : the barrel wheel , then every pinion + wheel pair , the
// escape wheel , the planet arbors .
inline std::vector<uintlen_t> gt_teeth() {
  return {96, 12, 72, 12, 60, 15, 12, 60, 12, 60, 15, 64, 12, 80};
}

inline gt_forest_t gt_mechanism() {
  return make_basic_forest<version_t{}>(gt_rows());
}

// THE INDEPENDENT LOCK ORACLE : the author 's own closure -- every gear
// pair mutually reachable rides one solid cluster ( no kernel , no Tarasan
// stack , the plain reachability matrix ) .
inline std::vector<uintlen_t>
gt_brute_scc(const std::vector<std::vector<uintlen_t>> &rows) {
  const uintlen_t n = uintlen_t(rows.size());
  std::vector<std::vector<uint8_t>> reach(n, std::vector<uint8_t>(n, 0));
  for (uintlen_t u{}; u < n; ++u) {
    reach[size_t(u)][size_t(u)] = 1;
    std::vector<uintlen_t> stack{u};
    while (!stack.empty()) {
      const uintlen_t v = stack.back();
      stack.pop_back();
      for (uintlen_t w : rows[size_t(v)])
        if (!reach[size_t(u)][size_t(w)]) {
          reach[size_t(u)][size_t(w)] = 1;
          stack.push_back(w);
        }
    }
  }
  std::vector<uintlen_t> comp(n, uintlen_t(-1));
  uintlen_t ncomp{};
  for (uintlen_t u{}; u < n; ++u) {
    if (comp[size_t(u)] != uintlen_t(-1))
      continue;
    comp[size_t(u)] = ncomp;
    for (uintlen_t v = u + 1; v < n; ++v)
      if (comp[size_t(v)] == uintlen_t(-1) && reach[size_t(u)][size_t(v)] &&
          reach[size_t(v)][size_t(u)])
        comp[size_t(v)] = ncomp;
    ++ncomp;
  }
  return comp;
}

// THE INDEPENDENT PEEL ORACLE : the author 's own Kahn queue -- the
// zero-indegree gears in index order , the FIFO waves , the arcs ' row
// order ( the kernel 's own discipline , re-derived ) .
inline std::pair<std::vector<uintlen_t>, uintlen_t>
gt_brute_kahn(const std::vector<std::vector<uintlen_t>> &rows) {
  const uintlen_t n = uintlen_t(rows.size());
  std::vector<uintlen_t> indeg(n, 0);
  for (uintlen_t u{}; u < n; ++u)
    for (uintlen_t v : rows[size_t(u)])
      ++indeg[size_t(v)];
  std::vector<uintlen_t> order{};
  std::vector<uintlen_t> waves{};
  std::vector<uintlen_t> frontier{};
  for (uintlen_t u{}; u < n; ++u)
    if (!indeg[size_t(u)])
      frontier.push_back(u);
  while (!frontier.empty()) {
    waves.push_back(uintlen_t(frontier.size()));
    std::vector<uintlen_t> next{};
    for (uintlen_t u : frontier) {
      order.push_back(u);
      for (uintlen_t v : rows[size_t(u)])
        if (!--indeg[size_t(v)])
          next.push_back(v);
    }
    frontier = std::move(next);
  }
  return {order, uintlen_t(waves.size())};
}

inline int gt_fact(bool ok, const char *desc, int &total, int &failed) {
  ++total;
  if (!ok) {
    ++failed;
    std::printf("geartrain: %s ... FAIL\n", desc);
  } else {
    std::printf("geartrain: %s ... PASS\n", desc);
  }
  return ok ? 0 : 1;
}

inline int run_geartrain() {
  int total = 0;
  int failed = 0;

  const auto rows = gt_rows();
  const auto teeth = gt_teeth();
  const gt_forest_t mech = gt_mechanism();

  // the mechanism census
  gt_fact(mech.is_graph() && mech.node_count() == 14 && mech.edge_count() == 19,
          "the mechanism : 14 gears over 19 arcs ( 12 arbor + 7 drive )", total,
          failed);
  {
    const uintlen_t pairs[6][2] = {{1, 2}, {3, 4},   {6, 7},
                                   {8, 9}, {10, 11}, {12, 13}};
    bool arbors = true;
    for (const auto &pair : pairs) {
      const uintlen_t g = pair[0];
      const uintlen_t h = pair[1];
      bool fwd{}, back{};
      for (uintlen_t v : rows[size_t(g)])
        fwd = fwd || v == h;
      for (uintlen_t v : rows[size_t(h)])
        back = back || v == g;
      arbors = arbors && fwd && back;
    }
    gt_fact(arbors,
            "the arbor law : the six pinion-wheel pairs lock both ways ( six "
            "2-cycles )",
            total, failed);
  }

  // the SCC seat : the kernel 's clusters == the brute closure 's clusters
  const auto [sccs, scc_indices] =
      calculate_strongly_connected_components_with_index(mech);
  const std::vector<uintlen_t> brute_comp = gt_brute_scc(rows);
  {
    uintlen_t ncomp{};
    for (uintlen_t i{}; i < 14; ++i)
      if (scc_indices[i] + 1 > ncomp)
        ncomp = scc_indices[i] + 1;
    bool same = ncomp == 8;
    std::vector<uintlen_t> members(8, 0);
    for (uintlen_t i{}; i < 14; ++i)
      ++members[size_t(scc_indices[i])];
    bool partition = true;
    for (uintlen_t i{}; i < 14; ++i)
      for (uintlen_t j = i + 1; j < 14; ++j)
        partition =
            partition && (brute_comp[size_t(i)] == brute_comp[size_t(j)]) ==
                             (scc_indices[i] == scc_indices[j]);
    gt_fact(same && partition,
            "THE LOCK : the SCC kernel + the brute closure agree -- 8 solid "
            "clusters ( six arbors + the lone barrel + the lone escape )",
            total, failed);
    gt_fact(scc_indices[0] == 7 && scc_indices[1] == 6 && scc_indices[2] == 6 &&
                scc_indices[3] == 5 && scc_indices[4] == 5 &&
                scc_indices[5] == 0 && scc_indices[6] == 4 &&
                scc_indices[7] == 4 && scc_indices[8] == 3 &&
                scc_indices[9] == 3 && scc_indices[10] == 1 &&
                scc_indices[11] == 1 && scc_indices[12] == 2 &&
                scc_indices[13] == 2,
            "the pinned clusters : the barrel rides alone , the six arbors "
            "lock pairwise , the escape rides alone",
            total, failed);
    gt_fact(members[0] == 1 && members[7] == 1 && members[1] == 2 &&
                members[2] == 2 && members[3] == 2 && members[4] == 2 &&
                members[5] == 2 && members[6] == 2,
            "the cluster sizes : two singletons + six two-gear arbors", total,
            failed);
  }

  // the condensation : the drive over the clusters
  std::vector<std::vector<uintlen_t>> crows(8);
  for (uintlen_t u{}; u < 14; ++u)
    for (uintlen_t v : rows[size_t(u)])
      if (scc_indices[v] != scc_indices[u]) {
        bool have{};
        for (uintlen_t e : crows[size_t(scc_indices[u])])
          have = have || e == scc_indices[v];
        if (!have)
          crows[size_t(scc_indices[u])].push_back(scc_indices[v]);
      }
  const gt_forest_t drive = make_basic_forest<version_t{}>(crows);
  gt_fact(drive.node_count() == 8 && drive.edge_count() == 7,
          "the condensation : 8 clusters over 7 drive arcs", total, failed);
  {
    const std::vector<std::vector<uintlen_t>> want = {
        {},     // 0 the escape cluster
        {},     // 1 jupiter
        {},     // 2 saturn
        {1, 2}, // 3 the hour arbor drives the planets
        {3},    // 4 the moon arbor drives the hour
        {0, 4}, // 5 the third arbor drives the escape + the moon
        {5},    // 6 the center arbor drives the third
        {6}};   // 7 the barrel drives the center
    gt_fact(crows == want,
            "the pinned drive : barrel->center->third->{escape,moon}->hour->"
            "{jupiter,saturn}",
            total, failed);
  }

  // the toposort seat : the Kahn waves over the drive
  const auto [order, waves] =
      calculate_acyclic_graph_topological_sort_components(drive);
  {
    const std::vector<uintlen_t> want{7, 6, 5, 0, 4, 3, 1, 2};
    bool exact = waves == 6 && order.size() == 8;
    for (uintlen_t i{}; i < 8; ++i)
      exact = exact && order[i] == want[i];
    gt_fact(exact,
            "the peel : 6 Kahn waves , the order [barrel, center, third, "
            "{escape,moon}, hour, {jupiter,saturn}]",
            total, failed);
  }
  {
    const auto [border, bwaves] = gt_brute_kahn(crows);
    bool same = bwaves == waves && border.size() == order.size();
    for (uintlen_t i{}; i < order.size(); ++i)
      same = same && border[i] == order[i];
    gt_fact(same,
            "the brute peel : the author 's own Kahn queue answers the "
            "same waves + the same order",
            total, failed);
  }
  {
    bool valid = true;
    std::vector<uintlen_t> pos(8, uintlen_t(-1));
    for (uintlen_t i{}; i < 8; ++i)
      pos[size_t(order[i])] = i;
    for (uintlen_t u{}; u < 8; ++u)
      for (uintlen_t v : crows[size_t(u)])
        valid = valid && pos[size_t(u)] < pos[size_t(v)];
    gt_fact(valid, "the topological law : every drive arc peels forward", total,
            failed);
  }

  // the BFS levels over the drive : every cluster 's depth from the barrel
  std::vector<uintlen_t> level(8, 0), od(8, 0), pa(8, 0);
  const auto got = calculate_breadth_first_levels_and_parent(
      std::span(level), std::span(od), std::span(pa), drive,
      std::vector<uintlen_t>{scc_indices[0]}, dummy_lambda_t{},
      dummy_lambda_t{}, dummy_lambda_t{});
  {
    const std::vector<uintlen_t> want{4, 6, 6, 5, 4, 3, 2, 1};
    bool depth = got.first == 6 && got.second == 8;
    for (uintlen_t i{}; i < 8; ++i)
      depth = depth && level[i] == want[i];
    gt_fact(depth,
            "the drive depths : barrel 1 , center 2 , third 3 , hour 5 , "
            "jupiter + saturn 6 ( the planets crawl )",
            total, failed);
    gt_fact(level[0] == level[4] && level[0] == 4,
            "THE HAND-IN-GLOVE : the escape + the moon engage together on "
            "depth 4 ( the timekeeper + the calendar )",
            total, failed);
  }

  // the original mechanism : cyclic , only the barrel peels
  {
    const auto [oorder, owaves] =
        calculate_acyclic_graph_topological_sort_components(mech);
    bool cyclic = owaves == 1 && oorder.size() == 14 && oorder[0] == 0;
    for (uintlen_t i = 1; i < 14; ++i)
      cyclic = cyclic && oorder[i] == uintlen_t(-1);
    gt_fact(cyclic,
            "the mechanism itself is cyclic : Kahn peels ONLY the barrel , "
            "the 13 locked gears wait -- the condensation is the ordered face",
            total, failed);
  }
  {
    uintlen_t unreachable{};
    std::ignore =
        for_each_unreachable_block(mech, std::vector<uintlen_t>{0},
                                   [&](uintlen_t) noexcept { unreachable++; });
    gt_fact(unreachable == 0,
            "the barrel reaches all 14 gears ( the drive never strands )",
            total, failed);
  }

  // the ratio table : the almanac of the planets ( the teeth 's own
  // arithmetic , priced two independent ways )
  {
    std::vector<uintlen_t> ratio(8, 0);
    ratio[size_t(scc_indices[0])] = 1;
    for (uintlen_t i{}; i < 8; ++i) {
      const uintlen_t cu = order[i];
      for (uintlen_t u{}; u < 14; ++u) {
        if (scc_indices[u] != cu)
          continue;
        for (uintlen_t v : rows[size_t(u)]) {
          const uintlen_t cv = scc_indices[v];
          if (cv != cu && !ratio[size_t(cv)])
            ratio[size_t(cv)] =
                ratio[size_t(cu)] * teeth[size_t(u)] / teeth[size_t(v)];
        }
      }
    }
    const std::vector<uintlen_t> want{192, 4800, 6000, 1200, 240, 48, 8, 1};
    bool almanac = true;
    for (uintlen_t i{}; i < 8; ++i)
      almanac = almanac && ratio[i] == want[i];
    gt_fact(almanac,
            "the ratio almanac : center 8 , third 48 , escape 192 , moon 240 , "
            "hour 1200 , jupiter 4800 , saturn 6000 turns per barrel turn",
            total, failed);
    // the independent fraction climb : every planet 's turns re-derived as
    // one fraction over its drive path ( no intermediate division )
    bool frac = true;
    for (uintlen_t dst{}; dst < 8; ++dst) {
      if (dst == uintlen_t(scc_indices[0]))
        continue;
      std::vector<uintlen_t> path{};
      uintlen_t at = dst;
      while (at != uintlen_t(scc_indices[0]) && path.size() < 8) {
        uintlen_t par = uintlen_t(-1);
        for (uintlen_t u{}; u < 8; ++u)
          for (uintlen_t v : crows[size_t(u)])
            if (v == at)
              par = u;
        path.push_back(par);
        at = par;
      }
      uintlen_t numer = 1, denom = 1;
      uintlen_t child = dst;
      for (uintlen_t p : path) {
        // the arc p -> child rides the wheel of p over the pinion of child
        uintlen_t wg{}, pg{};
        for (uintlen_t u{}; u < 14; ++u)
          for (uintlen_t v : rows[size_t(u)])
            if (scc_indices[u] == p && scc_indices[v] == child) {
              wg = u;
              pg = v;
            }
        numer *= teeth[size_t(wg)];
        denom *= teeth[size_t(pg)];
        child = p;
      }
      frac = frac && numer % denom == 0 && numer / denom == ratio[size_t(dst)];
    }
    gt_fact(frac,
            "the fraction climb : every planet 's turns re-derive as one "
            "undivided fraction down its drive path",
            total, failed);
  }

  // the self-fuzz : the LCG mechanisms -- random arbors + random drive arcs ,
  // the kernel SCC vs the brute closure + the kernel peel vs the brute Kahn
  // + the kernel levels vs the brute BFS
  {
    uintlen_t checks = 0;
    uintlen_t fails = 0;
    uint64_t state = 20270219ull;
    const auto next = [&state]() noexcept {
      state = state * 6364136223846793005ull + 1442695040888963407ull;
      return state >> 33;
    };
    for (uintlen_t round{}; round < 350; ++round) {
      const uintlen_t n = 4 + uintlen_t(next() % 9);
      std::vector<std::vector<uintlen_t>> frows(n);
      for (uintlen_t u{}; u < n; ++u) {
        if (u && (next() % 3) == 0 && u + 1 < n) {
          // an arbor : the mutual pair ( u <-> u+1 )
          frows[size_t(u)].push_back(u + 1);
          frows[size_t(u + 1)].push_back(u);
          continue;
        }
        const uintlen_t arcs = uintlen_t(next() % 3);
        for (uintlen_t a{}; a < arcs; ++a) {
          const uintlen_t v = uintlen_t(next() % n);
          if (v != u) {
            bool have{};
            for (uintlen_t w : frows[size_t(u)])
              have = have || w == v;
            if (!have)
              frows[size_t(u)].push_back(v);
          }
        }
      }
      const auto f = make_basic_forest<version_t{}>(frows);
      const auto [fsccs, fidx] =
          calculate_strongly_connected_components_with_index(f);
      const std::vector<uintlen_t> bcomp = gt_brute_scc(frows);
      ++checks;
      bool partition = true;
      for (uintlen_t i{}; i < n; ++i)
        for (uintlen_t j = i + 1; j < n; ++j)
          partition = partition && (bcomp[size_t(i)] == bcomp[size_t(j)]) ==
                                       (fidx[i] == fidx[j]);
      if (!partition)
        ++fails;
      // the condensation + the peel + the levels
      uintlen_t ncomp{};
      for (uintlen_t i{}; i < n; ++i)
        if (fidx[i] + 1 > ncomp)
          ncomp = fidx[i] + 1;
      std::vector<std::vector<uintlen_t>> ccrows(ncomp);
      for (uintlen_t u{}; u < n; ++u)
        for (uintlen_t v : frows[size_t(u)])
          if (fidx[v] != fidx[u]) {
            bool have{};
            for (uintlen_t e : ccrows[size_t(fidx[u])])
              have = have || e == fidx[v];
            if (!have)
              ccrows[size_t(fidx[u])].push_back(fidx[v]);
          }
      const auto cf = make_basic_forest<version_t{}>(ccrows);
      const auto [forder, fwaves] =
          calculate_acyclic_graph_topological_sort_components(cf);
      ++checks;
      bool valid = forder.size() == ncomp;
      std::vector<uintlen_t> fpos(ncomp, uintlen_t(-1));
      for (uintlen_t i{}; i < forder.size(); ++i) {
        valid = valid && forder[i] < ncomp;
        if (forder[i] < ncomp)
          fpos[size_t(forder[i])] = i;
      }
      for (uintlen_t u{}; u < ncomp && valid; ++u) {
        if (fpos[size_t(u)] == uintlen_t(-1)) {
          valid = false;
          break;
        }
        for (uintlen_t v : ccrows[size_t(u)])
          valid = valid && fpos[size_t(u)] < fpos[size_t(v)];
      }
      if (!valid)
        ++fails;
      const auto [border, bwaves] = gt_brute_kahn(ccrows);
      ++checks;
      bool same = bwaves == fwaves && border.size() == forder.size();
      for (uintlen_t i{}; i < forder.size(); ++i)
        same = same && border[i] == forder[i];
      if (!same)
        ++fails;
      std::vector<uintlen_t> lv(ncomp, 0), ood(ncomp, 0), ppa(ncomp, 0);
      const uintlen_t root = fidx[0];
      const auto g = calculate_breadth_first_levels_and_parent(
          std::span(lv), std::span(ood), std::span(ppa), cf,
          std::vector<uintlen_t>{root}, dummy_lambda_t{}, dummy_lambda_t{},
          dummy_lambda_t{});
      ++checks;
      bool levels = g.second == 0 || lv[size_t(root)] == 1;
      // the brute BFS over the condensation from the root cluster
      std::vector<uintlen_t> bl(ncomp, 0);
      {
        std::vector<uintlen_t> que{root};
        bl[size_t(root)] = 1;
        for (uintlen_t head{}; head < que.size(); ++head) {
          const uintlen_t u = que[head];
          for (uintlen_t v : ccrows[size_t(u)])
            if (!bl[size_t(v)]) {
              bl[size_t(v)] = bl[size_t(u)] + 1;
              que.push_back(v);
            }
        }
      }
      for (uintlen_t i{}; i < ncomp; ++i)
        levels = levels && bl[size_t(i)] == lv[i];
      if (!levels)
        ++fails;
    }
    std::printf("geartrain self-fuzz: %u checks, %u fails\n", unsigned(checks),
                unsigned(fails));
    if (fails)
      ++failed;
  }

  std::printf("geartrain: %d facts, %d failed\n", total, failed);
  return failed == 0 ? 0 : 1;
}

// the frames : the orrery at work ( 24 lines x 80 cols ) .
inline void gt_line(std::string &out, const std::string &text) {
  std::string line = text;
  for (char &c : line)
    if (c < 32 || c > 126)
      c = '.';
  if (line.size() > 80)
    line.resize(80);
  line.append(80 - line.size(), ' ');
  out += line;
  out += '\n';
}

inline constexpr uintlen_t gt_frames = 12;

inline void tui_geartrain_frame(uintlen_t frame, std::string &out) {
  out.clear();
  frame = frame % gt_frames;
  const auto rows = gt_rows();
  const auto mech = gt_mechanism();
  const auto [sccs, scc_indices] =
      calculate_strongly_connected_components_with_index(mech);
  std::vector<std::vector<uintlen_t>> crows(8);
  for (uintlen_t u{}; u < 14; ++u)
    for (uintlen_t v : rows[size_t(u)])
      if (scc_indices[v] != scc_indices[u]) {
        bool have{};
        for (uintlen_t e : crows[size_t(scc_indices[u])])
          have = have || e == scc_indices[v];
        if (!have)
          crows[size_t(scc_indices[u])].push_back(scc_indices[v]);
      }
  const auto drive = make_basic_forest<version_t{}>(crows);
  const auto [order, waves] =
      calculate_acyclic_graph_topological_sort_components(drive);

  gt_line(out,
          "+----------------------------------------------------------------"
          "----------+");
  gt_line(out, "THE ORRERY -- fourteen gears , six locked arbors , the drive");
  const char *story[12] = {
      "the mechanism: the barrel turns, the train walks, the planets crawl",
      "wave 1: the barrel's great wheel peels alone (the drive's root)",
      "wave 2: the center arbor locks in (one turn per 8 barrel turns)",
      "wave 3: the third arbor takes the train's weight",
      "wave 4: THE ESCAPE + THE MOON engage together (hand in glove)",
      "wave 5: the hour arbor turns the calendar",
      "wave 6: jupiter + saturn crawl last (4800 and 6000 turns)",
      "the lock: the SCC kernel pairs every arbor into one solid cluster",
      "the mechanism itself is cyclic -- Kahn peels only the barrel",
      "the drive depths: the planets sit six waves out",
      "the almanac: every cluster's turns per barrel turn",
      "the orrery keeps the heavens -- the gears keep time"};
  gt_line(out, story[frame]);
  gt_line(out, "");

  // the sky band : the sun + the hands at the ratio speeds ( every frame
  // turns them by their own ratio )
  {
    std::string sky(80, ' ');
    const uintlen_t sun = 39;
    sky[sun] = '(';
    sky[sun + 1] = ')';
    const auto stamp = [&](uintlen_t ratio, char glyph) {
      const uintlen_t col = (ratio * (frame + 1)) % 78;
      if (col < 80)
        sky[col] = glyph;
    };
    stamp(8, '*');    // the minute hand ( the center arbor )
    stamp(192, 'e');  // the escape wheel 's face
    stamp(240, 'm');  // the moon sphere
    stamp(4800, 'J'); // jupiter
    stamp(6000, 'S'); // saturn
    gt_line(out, sky);
    gt_line(out, " the sky: ()=the barrel-sun , *=minute 8 , e=escape 192 , "
                 "m=moon 240");
    gt_line(out, "         J=jupiter 4800 , S=saturn 6000 turns per barrel "
                 "turn");
  }

  if (frame == 0) {
    gt_line(out, " the train:");
    gt_line(out, "   barrel(96) -> arbor A [12/72] -> arbor B [12/60]");
    gt_line(out, "        |                        |         |");
    gt_line(out, "        |                        v         v");
    gt_line(out, "        |                   escape(15)  arbor C [12/60]");
    gt_line(out, "        |                                      |");
    gt_line(out, "        |                                      v");
    gt_line(out, "        |                              arbor D [12/60]");
    gt_line(out, "        |                               /        \\");
    gt_line(out,
            "        |                    arbor E [15/64]   arbor F [12/80]");
    gt_line(out, "");
    gt_line(out,
            " 19 arcs : 12 arbor arcs ( six mutual pairs ) + 7 drive arcs .");
    gt_line(out, " the kernels : SCC ( the lock ) + the condensation +");
    gt_line(out, " the acyclic toposort ( the waves ) + the BFS levels .");
  } else if (frame <= 6) {
    const uintlen_t wave = frame;
    const char *names[8] = {"the escape wheel", "jupiter's arbor",
                            "saturn's arbor",   "the hour arbor",
                            "the moon arbor",   "the third arbor",
                            "the center arbor", "the barrel"};
    const uintlen_t depths[8] = {4, 6, 6, 5, 4, 3, 2, 1};
    const uintlen_t ratios[8] = {192, 4800, 6000, 1200, 240, 48, 8, 1};
    if (frame != 4)
      gt_line(out, " the peel ( the Kahn waves over the condensation ):");
    for (uintlen_t w{1}; w <= 6; ++w) {
      std::string line = "   wave " + std::to_string(w) + " : ";
      if (w < wave)
        line += "(done)";
      else if (w == wave)
        line += ">>> engaging now <<<";
      else
        line += "(waiting)";
      gt_line(out, line);
    }
    if (frame != 4)
      gt_line(out, "");
    for (uintlen_t i{}; i < 8; ++i) {
      const uintlen_t c = order[i];
      std::string line = std::string("   cluster ") + char('0' + c) + " : " +
                         names[c] + " -- depth " + std::to_string(depths[c]) +
                         " , " + std::to_string(ratios[c]) + " turns";
      if (i < waves && !crows[size_t(c)].empty())
        line += " ; drives cluster " + std::to_string(crows[size_t(c)].front());
      gt_line(out, line);
    }
    if (frame == 4)
      gt_line(out, " THE HAND-IN-GLOVE : cluster 0 ( the escape ) + cluster 4 "
                   "( the moon )");
    if (frame == 4)
      gt_line(out, " peel on the SAME wave -- the timekeeper + the calendar .");
  } else if (frame == 7) {
    gt_line(out, " calculate_strongly_connected_components_with_index :");
    gt_line(out, "   the six arbors collapse pairwise , the barrel + the");
    gt_line(out, "   escape ride alone -- 8 solid clusters .");
    gt_line(out, "");
    gt_line(out, "   the brute closure ( the reachability matrix ) agrees :");
    gt_line(out, "   every mutually-reachable pair lands in one cluster .");
    gt_line(out, "");
    gt_line(out, "   cluster 7 : {0}            the barrel 's great wheel");
    gt_line(out, "   cluster 6 : {1,2}          the center arbor");
    gt_line(out, "   cluster 5 : {3,4}          the third arbor");
    gt_line(out, "   cluster 0 : {5}             the escape wheel");
    gt_line(out, "   cluster 4 : {6,7}          the moon arbor");
    gt_line(out, "   cluster 3 : {8,9}          the hour arbor");
    gt_line(out, "   cluster 1 : {10,11}        jupiter 's arbor");
    gt_line(out, "   cluster 2 : {12,13}       saturn 's arbor");
  } else if (frame == 8) {
    gt_line(out, " the toposort on the MECHANISM ( not the condensation ) :");
    gt_line(out, "   wave 1 peels ONLY the barrel ( gear 0 ) .");
    gt_line(out, "   the 13 other gears carry in-degree through the arbor");
    gt_line(out, "   2-cycles -- the leftovers stay -1 .");
    gt_line(out, "");
    gt_line(out, "   the acyclic face is the condensation : 8 clusters ,");
    gt_line(out, "   7 drive arcs , 6 waves -- THE ORDERED FACE .");
    gt_line(out, "");
    gt_line(out, "   the brute Kahn queue ( the author 's own peel ) answers");
    gt_line(out, "   the same waves + the same order on every draw .");
  } else if (frame == 9) {
    gt_line(out, " the drive depths ( the BFS levels over the condensation ):");
    gt_line(out, "   depth 1 : the barrel");
    gt_line(out, "   depth 2 : the center arbor");
    gt_line(out, "   depth 3 : the third arbor");
    gt_line(out, "   depth 4 : the escape wheel + the moon arbor");
    gt_line(out, "   depth 5 : the hour arbor");
    gt_line(out, "   depth 6 : jupiter 's arbor + saturn 's arbor");
    gt_line(out, "");
    gt_line(out, " the planets sit SIX waves out -- the heavens crawl while");
    gt_line(out, " the escapement ticks on wave 4 . the barrel reaches all");
    gt_line(out, " 14 gears ( no strand ) , the drive is a lattice of waves .");
  } else if (frame == 10) {
    gt_line(out, " the ratio almanac ( turns per one barrel turn ) :");
    gt_line(out, "   the center arbor : 96/12           = 8");
    gt_line(out, "   the third arbor : 8 * 72/12        = 48");
    gt_line(out, "   the escape wheel : 48 * 60/15      = 192");
    gt_line(out, "   the moon arbor : 48 * 60/12        = 240");
    gt_line(out, "   the hour arbor : 240 * 60/12       = 1,200");
    gt_line(out, "   jupiter 's arbor : 1200 * 60/15    = 4,800");
    gt_line(out, "   saturn 's arbor : 1200 * 60/12     = 6,000");
    gt_line(out, "");
    gt_line(out, " the fraction climb : every planet re-derives as ONE");
    gt_line(out, " undivided fraction down its drive path -- the same turns .");
  } else {
    gt_line(out, " the scoreboard:");
    gt_line(out, "   gears          : 14");
    gt_line(out, "   arcs           : 19 ( 12 arbor + 7 drive )");
    gt_line(out, "   SCC clusters   : 8 ( six arbors + two singletons )");
    gt_line(out, "   drive arcs     : 7 over the condensation");
    gt_line(out, "   Kahn waves     : 6");
    gt_line(out, "   drive depths   : 1..6 ( the escape + moon at 4 )");
    gt_line(out, "   unreachable    : 0 of 14");
    gt_line(out, "");
    gt_line(out, " the brute faces : the closure , the peel , the BFS , the");
    gt_line(out, " fraction climb -- all agree with the kernels .");
  }
  // pad to 23 rows then the footer
  {
    std::size_t lines{};
    for (char c : out)
      lines += std::size_t(c == '\n');
    while (lines < 23) {
      gt_line(out, "");
      ++lines;
    }
  }
  gt_line(out, " [the orrery] frame " + std::to_string(frame + 1) +
                   "/12 | agent_a | THE CLOCKWORK ORRERY | project 3/4");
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
run_test_graph_users_tui_wonder_comp_agent_a_usage_geartrain(int argc,
                                                             char **argv) {
  (void)argc;
  (void)argv;
  return run_geartrain();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_GUARD_test_graph_users_tui_wonder_comp_agent_a_usage_geartrain_FILE_
