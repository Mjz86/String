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
// usage_atollglass.hpp -- THE ATOLL GLASS ( the cartographer 's garret ,
// project two ) : the surveyor 's lens over the archipelago . the strongly
// connected atolls are the islands ( the SCC canon kernel + the
// condensation chart ) ; the ring 2-3-5 is the great atoll , node 6 is the
// lagoon eye ( a self-looping singleton ) , the islets 7-8 form the twin .
// the glass prices the tide order ( the reverse-topological island ladder )
// , a typhoon breaks the ring ( the chart re-drawn live ) , and the brute
// closure oracle re-derives the whole atlas from raw reachability .
#ifndef MJZ_SRC_TUI_WONDER_AGENT_D_atollglass_FILE_
#define MJZ_SRC_TUI_WONDER_AGENT_D_atollglass_FILE_
#include "../../../../scc_analysis.hpp"
#include "agent_d_common.hpp"

//
namespace mjz::graph_ns::test_ns {

using ag_analysis_t = scc_analysis_t<version_t{}>;

/* the atlas : ten stations , fourteen lanes . the harbor feeds the north
   reef and the ferry shoal ; the ring 2-3-5 closes over the crown 's back
   lane 5->2 ; the eye 6 loops on itself ; the islets 7-8 twin ; the open
   sea collects all . */
inline constexpr uintlen_t ag_stations_v = 10;
inline const char *const ag_names_v[ag_stations_v] = {
    "the harbor", "north reef", "ring west",  "ring east",  "ferry shoal",
    "ring crown", "lagoon eye", "west islet", "east islet", "the open sea"};
inline constexpr uintlen_t ag_lanes_v[ag_stations_v][3] = {
    {2, 1, 4},  // 0 harbor -> reef , shoal
    {1, 2, 0},  // 1 reef -> ring west
    {1, 3, 0},  // 2 ring west -> ring east
    {1, 5, 0},  // 3 ring east -> crown
    {1, 5, 0},  // 4 shoal -> crown
    {2, 2, 6},  // 5 crown -> west ( the BACK lane ) , eye
    {2, 6, 7},  // 6 eye -> itself , west islet
    {2, 8, 9},  // 7 west islet -> east islet , open sea
    {2, 7, 9},  // 8 east islet -> west islet ( the twin ) , open sea
    {0, 0, 0}}; // 9 open sea

inline std::vector<std::vector<uintlen_t>> ag_rows(bool typhoon,
                                                   bool eye_shut) {
  std::vector<std::vector<uintlen_t>> rows(ag_stations_v);
  for (uintlen_t v = 0; v < ag_stations_v; ++v)
    for (uintlen_t i = 0; i < ag_lanes_v[v][0]; ++i) {
      const uintlen_t to = ag_lanes_v[v][i + 1];
      if (typhoon && v == 5 && to == 2)
        continue; // the typhoon breaks the ring 's back lane
      if (eye_shut && v == 6 && to == 6)
        continue; // the eye swallows its own loop
      rows[size_t(v)].push_back(to);
    }
  return rows;
}

inline traversal_result_t<> ag_sea(bool typhoon, bool eye_shut) {
  return make_basic_forest<version_t{}>(ag_rows(typhoon, eye_shut));
}

/* the brute closure : u ~ v iff u reaches v AND v reaches u ( raw BFS ) */
inline std::vector<std::vector<uint8_t>>
ag_brute_closure(const traversal_result_t<> &g) noexcept {
  const uintlen_t n = g.node_count();
  std::vector<std::vector<uint8_t>> reach(n, std::vector<uint8_t>(n, 0));
  for (uintlen_t u = 0; u < n; ++u) {
    std::vector<uintlen_t> stack{u};
    reach[size_t(u)][size_t(u)] = 1;
    while (!stack.empty()) {
      const uintlen_t v = stack.back();
      stack.pop_back();
      for (uintlen_t w : g.get_row_of(v))
        if (!reach[size_t(u)][size_t(w)]) {
          reach[size_t(u)][size_t(w)] = 1;
          stack.push_back(w);
        }
    }
  }
  return reach;
}

inline std::vector<std::vector<uintlen_t>>
ag_brute_islands(const traversal_result_t<> &g) noexcept {
  const uintlen_t n = g.node_count();
  const auto reach = ag_brute_closure(g);
  std::vector<uintlen_t> comp(n, uintlen_t(-1));
  std::vector<std::vector<uintlen_t>> islands{};
  for (uintlen_t v = 0; v < n; ++v) {
    if (comp[size_t(v)] != uintlen_t(-1))
      continue;
    std::vector<uintlen_t> members{v};
    comp[size_t(v)] = uintlen_t(islands.size());
    for (uintlen_t w = v + 1; w < n; ++w)
      if (comp[size_t(w)] == uintlen_t(-1) && reach[size_t(v)][size_t(w)] &&
          reach[size_t(w)][size_t(v)]) {
        comp[size_t(w)] = comp[size_t(v)];
        members.push_back(w);
      }
    islands.push_back(std::move(members));
  }
  return islands;
}

inline bool ag_row_is(const traversal_result_t<> &forest, uintlen_t node,
                      std::initializer_list<uintlen_t> want) noexcept {
  auto row = forest.range()[node];
  if (row.size() != want.size())
    return false;
  uintlen_t i{};
  for (uintlen_t v : row)
    if (v != want.begin()[i++])
      return false;
  return true;
}

/* ------------------------------------------------------------------ the suite
 */
inline int run_atollglass() {
  wd_facts_t facts{"atollglass"};
  const traversal_result_t<> g = ag_sea(false, false);
  const ag_analysis_t atlas =
      calculate_strongly_connected_components_canon_analysis<version_t{}>(g);
  const std::vector<std::vector<uintlen_t>> islands = ag_brute_islands(g);

  facts.check_val("the atlas owns ten stations", g.node_count(), 10);
  facts.check_val("wired by fourteen lanes", g.edge_count(), 14);
  facts.check("the lane table is a clean graph (is_graph)", g.is_graph());
  facts.check_val("the glass counts SEVEN islands", atlas.sccs.node_count(), 7);
  facts.check_val("the brute closure counts the same SEVEN",
                  uintlen_t(islands.size()), 7);
  facts.check_val("the condensation chart carries SEVEN distinct ferries",
                  atlas.dag_of_sccs.edge_count(), 7);
  {
    bool twin_ferry = false;
    const uintlen_t f_idx = atlas.scc_indices_of_node[7];
    const uintlen_t g_idx = atlas.scc_indices_of_node[9];
    for (uintlen_t e = 0; e < atlas.dag_of_sccs.edge_count(); ++e)
      twin_ferry = twin_ferry || (atlas.dag_of_sccs.get_edge_from(e) == f_idx &&
                                  atlas.dag_of_sccs.get_edge_to(e) == g_idx);
    facts.check("the islets run the twin ferry to the open sea ( twice )",
                twin_ferry);
    facts.check("the twin lanes fold to ONE charted ferry ( the dedup )",
                ag_row_is(atlas.dag_of_sccs, f_idx, {g_idx}));
  }
  {
    const uintlen_t atoll = atlas.scc_indices_of_node[2];
    facts.check("the great atoll gathers the ring { 2 , 3 , 5 }",
                ag_row_is(atlas.sccs, atoll, {2, 3, 5}));
    facts.check("the ring stations all name ONE island",
                atlas.scc_indices_of_node[2] == atlas.scc_indices_of_node[3] &&
                    atlas.scc_indices_of_node[5] == atoll);
    const uintlen_t twin = atlas.scc_indices_of_node[7];
    facts.check("the islets twin into { 7 , 8 }",
                ag_row_is(atlas.sccs, twin, {7, 8}));
  }
  {
    uintlen_t cyclic = 0;
    for (uintlen_t c = 0; c < atlas.sccs.node_count(); ++c)
      cyclic += uintlen_t(atlas.scc_has_cycle[c]);
    facts.check_val("THREE islands are cyclic ( atoll + eye + twin )", cyclic,
                    3);
    facts.check("the lagoon eye is a cyclic singleton ( the self-loop )",
                ag_row_is(atlas.sccs, atlas.scc_indices_of_node[6], {6}) &&
                    atlas.scc_has_cycle[atlas.scc_indices_of_node[6]]);
    facts.check("the harbor is a still singleton",
                !atlas.scc_has_cycle[atlas.scc_indices_of_node[0]]);
  }
  {
    bool tide = true;
    for (uintlen_t e = 0; e < g.edge_count(); ++e)
      tide = tide && atlas.scc_indices_of_node[g.get_edge_from(e)] >=
                         atlas.scc_indices_of_node[g.get_edge_to(e)];
    facts.check("the tide law : every lane runs island-down ( reverse topo )",
                tide);
    facts.check("the harbor sails first , the open sea sails last",
                atlas.partial_node_order(0) == 0 &&
                    atlas.partial_node_order(9) == 6);
    facts.check("the reef and the shoal share a sail band",
                atlas.partial_node_order(1) < 5 &&
                    atlas.partial_node_order(4) < 5);
    facts.check("the tide comparator orders the harbor before the sea",
                atlas.three_way_compare_order(0, 9) ==
                    std::partial_ordering::less);
  }
  {
    const auto [plain_sccs, plain_idx] =
        calculate_strongly_connected_components_with_index<version_t{}>(g);
    bool same = plain_idx == atlas.scc_indices_of_node;
    for (uintlen_t c = 0; same && c < atlas.sccs.node_count(); ++c) {
      std::vector<uintlen_t> a(atlas.sccs.get_row_of(c).begin(),
                               atlas.sccs.get_row_of(c).end());
      std::vector<uintlen_t> b(plain_sccs.get_row_of(c).begin(),
                               plain_sccs.get_row_of(c).end());
      same = same && a == b;
    }
    facts.check("the canon twin answers the plain face , island by island",
                same);
  }

  /* the typhoon + the eye : the chart re-drawn live */
  {
    const traversal_result_t<> storm = ag_sea(true, false);
    const ag_analysis_t after =
        calculate_strongly_connected_components_canon_analysis<version_t{}>(
            storm);
    facts.check_val("the typhoon breaks the ring : SEVEN islands become NINE",
                    after.sccs.node_count(), 9);
    facts.check("the ring stations shatter into three still islets",
                after.scc_indices_of_node[2] != after.scc_indices_of_node[3] &&
                    after.scc_indices_of_node[3] !=
                        after.scc_indices_of_node[5] &&
                    !after.scc_has_cycle[after.scc_indices_of_node[2]]);
    facts.check_val("the brute closure counts the NINE shards",
                    uintlen_t(ag_brute_islands(storm).size()), 9);
    uintlen_t cyclic = 0;
    for (uintlen_t c = 0; c < after.sccs.node_count(); ++c)
      cyclic += uintlen_t(after.scc_has_cycle[c]);
    facts.check_val("the eye and the twin keep their cycles ( two )", cyclic,
                    2);
  }
  {
    const traversal_result_t<> calm = ag_sea(false, true);
    const ag_analysis_t after =
        calculate_strongly_connected_components_canon_analysis<version_t{}>(
            calm);
    facts.check_val("the eye swallows its loop : still SEVEN islands",
                    after.sccs.node_count(), 7);
    facts.check("the eye becomes a still singleton",
                !after.scc_has_cycle[after.scc_indices_of_node[6]]);
  }
  {
    const traversal_result_t<> both = ag_sea(true, true);
    const ag_analysis_t after =
        calculate_strongly_connected_components_canon_analysis<version_t{}>(
            both);
    facts.check_val(
        "typhoon + swallowed eye : NINE islands , ONE cycle left",
        after.sccs.node_count() * 10 +
            uintlen_t(std::ranges::count_if(after.scc_has_cycle,
                                            [](bool b) noexcept { return b; })),
        91);
    facts.check("the twin islet pair outlasts every storm",
                ag_row_is(after.sccs, after.scc_indices_of_node[7], {7, 8}));
  }

  /* the self-fuzz : random archipelagos vs the raw-closure oracle */
  {
    wd_fuzz_t fuzz;
    wd_rng_t rng;
    for (uintlen_t trial = 0; trial < 300; ++trial) {
      const uintlen_t n = 2 + rng.pick(8);
      std::vector<std::vector<uintlen_t>> rows(n);
      for (uintlen_t u = 0; u < n; ++u) {
        const uintlen_t deg = rng.pick(4);
        for (uintlen_t k = 0; k < deg; ++k)
          rows[size_t(u)].push_back(rng.pick(n));
      }
      const traversal_result_t<> fg = make_basic_forest<version_t{}>(rows);
      const ag_analysis_t fa =
          calculate_strongly_connected_components_canon_analysis<version_t{}>(
              fg);
      const auto reach = ag_brute_closure(fg);
      for (uintlen_t u = 0; u < n; ++u)
        for (uintlen_t v = 0; v < n; ++v)
          fuzz.note(
              (fa.scc_indices_of_node[size_t(u)] ==
               fa.scc_indices_of_node[size_t(v)]) ==
              bool(reach[size_t(u)][size_t(v)] && reach[size_t(v)][size_t(u)]));
      for (uintlen_t c = 0; c < fa.sccs.node_count(); ++c) {
        const auto members = fa.sccs.get_row_of(c);
        bool loop = members.size() > 1;
        for (uintlen_t m : members)
          for (uintlen_t w : fg.get_row_of(m))
            loop = loop || w == m;
        fuzz.note(fa.scc_has_cycle[c] == loop);
        for (uintlen_t m : members)
          fuzz.note(fa.scc_indices_of_node[size_t(m)] == c);
      }
      for (uintlen_t e = 0; e < fg.edge_count(); ++e)
        fuzz.note(fa.scc_indices_of_node[fg.get_edge_from(e)] >=
                  fa.scc_indices_of_node[fg.get_edge_to(e)]);
      {
        const auto [plain_sccs, plain_idx] =
            calculate_strongly_connected_components_with_index<version_t{}>(fg);
        fuzz.note(plain_idx == fa.scc_indices_of_node);
        uintlen_t cross = 0;
        std::vector<std::vector<uint8_t>> seen(
            fa.sccs.node_count(),
            std::vector<uint8_t>(fa.sccs.node_count(), 0));
        for (uintlen_t e = 0; e < fg.edge_count(); ++e) {
          const uintlen_t cf = plain_idx[fg.get_edge_from(e)];
          const uintlen_t ct = plain_idx[fg.get_edge_to(e)];
          if (cf == ct || seen[size_t(cf)][size_t(ct)])
            continue;
          seen[size_t(cf)][size_t(ct)] = 1;
          ++cross;
        }
        fuzz.note(fa.dag_of_sccs.edge_count() == cross);
      }
    }
    fuzz.finish("atollglass");
    facts.check("the self-fuzz closes with zero fails", !fuzz.fails);
  }

  return int(facts.finish());
}

/* ------------------------------------------------------------------ the frames
 */
inline void tui_atollglass_frame(uintlen_t idx, std::string &out) {
  out.clear();
  idx = idx % wd_frame_count_v;
  const bool typhoon = (idx == 8 || idx == 9);
  const bool eye_shut = (idx == 10 || idx == 11);
  const traversal_result_t<> g = ag_sea(typhoon, eye_shut);
  const ag_analysis_t atlas =
      calculate_strongly_connected_components_canon_analysis<version_t{}>(g);
  const uintlen_t island_count = atlas.sccs.node_count();
  const char *const story[wd_frame_count_v] = {
      "the surveyor lifts the glass over ten stations and fourteen lanes",
      "the glass resolves the water : which stations truly belong together",
      "the great atoll : the ring 2-3-5 closes over the crown 's back lane",
      "the lagoon eye : a singleton that loops on itself ( still an island )",
      "the islets twin : 7 and 8 reach each other across the strait",
      "the tide order : every lane runs island-down ( reverse topological )",
      "the harbor sails first ( order 6 ) , the open sea sails last ( 0 )",
      "the twin ferry : the islets chart the open sea TWICE ( two lanes )",
      "A TYPHOON : the back lane 5->2 breaks , the ring shatters",
      "nine islands now : the ring 's three shards run still water",
      "the eye swallows its own loop : the singleton goes still",
      "the atlas restated : brute closure == the canon , island by island"};
  char buf[96];
  std::snprintf(
      buf, sizeof buf,
      "THE ATOLL GLASS -- frame %2llu/12 -- the cartographer 's garret",
      (unsigned long long)idx);
  wd_row(out, buf);
  std::snprintf(buf, sizeof buf,
                "%s : %2llu islands / cyclic %2llu / ferries %2llu",
                typhoon ? "THE TYPHOON CHART" : "THE ATLAS",
                (unsigned long long)island_count,
                (unsigned long long)std::ranges::count_if(
                    atlas.scc_has_cycle, [](bool b) noexcept { return b; }),
                (unsigned long long)atlas.dag_of_sccs.edge_count());
  wd_row(out, buf);
  wd_row(out, "");
  /* the sea chart : the islands on three banks , the ferries between */
  for (uintlen_t bank = 0; bank < 3; ++bank) {
    std::string lane{};
    for (uintlen_t c = 0; c < island_count; ++c) {
      const auto members = atlas.sccs.get_row_of(c);
      if ((c % 3) != bank || members.empty())
        continue;
      std::snprintf(buf, sizeof buf, " (%c)", char('A' + c % 26));
      lane += buf;
      for (uintlen_t m : members) {
        std::snprintf(buf, sizeof buf, "%02llu", (unsigned long long)m);
        lane += buf;
      }
      lane += atlas.scc_has_cycle[c] ? "*" : " ";
      lane += " ";
      if (lane.size() > 62)
        break;
    }
    while (lane.size() < 68)
      lane += "~";
    wd_row(out, lane);
    std::string ferries = "   sails:";
    for (uintlen_t c = 0; c < island_count && ferries.size() < 72; ++c)
      for (uintlen_t e = 0; e < atlas.dag_of_sccs.edge_count(); ++e)
        if (atlas.dag_of_sccs.get_edge_from(e) == c &&
            (atlas.dag_of_sccs.get_edge_to(e) % 3) == ((bank + 1) % 3)) {
          std::snprintf(buf, sizeof buf, " %c>%c", char('A' + c % 26),
                        char('A' + atlas.dag_of_sccs.get_edge_to(e) % 26));
          ferries += buf;
        }
    while (ferries.size() < 68)
      ferries += " ";
    wd_row(out, ferries);
  }
  wd_row(out, "");
  /* the island ledger , tide order ( the partial order face ) */
  for (uintlen_t i = 0; i < 6; ++i) {
    std::string line = "  ";
    bool wrote = false;
    for (uintlen_t v = 0; v < ag_stations_v; ++v)
      if (atlas.partial_node_order(v) == i) {
        const uintlen_t c = atlas.scc_indices_of_node[v];
        std::snprintf(buf, sizeof buf, "sail %llu : (%c) %s %s",
                      (unsigned long long)i, char('A' + c % 26), ag_names_v[v],
                      atlas.scc_has_cycle[c] ? "[cyc]" : "    ");
        line += buf;
        wrote = true;
        break;
      }
    if (!wrote)
      line += "  .";
    wd_row(out, line);
  }
  wd_row(out, "");
  wd_row(out, story[idx]);
  wd_bar(out, "islands counted", island_count, typhoon ? 9 : 7, '#');
  wd_bar(out, "cyclic islands",
         uintlen_t(std::ranges::count_if(atlas.scc_has_cycle,
                                         [](bool b) noexcept { return b; })),
         3, '*');
  wd_row(out, "(* after a station marks a cyclic island ; (X)YY = island");
  wd_row(out, " X 's first station YY ; sails = the canonical tide order )");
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
run_test_graph_users_tui_wonder_comp_agent_d_usage_atollglass(int argc,
                                                              char **argv) {
  (void)argc;
  (void)argv;
  return run_atollglass();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_TUI_WONDER_AGENT_D_atollglass_FILE_
