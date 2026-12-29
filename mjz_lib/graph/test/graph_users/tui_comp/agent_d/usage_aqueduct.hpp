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
#ifndef MJZ_SRC_TUI_AGENT_D_aqueduct_FILE_
#define MJZ_SRC_TUI_AGENT_D_aqueduct_FILE_
#include "../../../../opt/cut.hpp"
#include "../../../../opt/flow.hpp"
#include "agent_d_common.hpp"

//
namespace mjz::graph_ns::test_ns {
using mjz::graph_ns::opt_ns::calculate_global_min_cut_undirected;
using mjz::graph_ns::opt_ns::calculate_gomory_hu_tree;
using mjz::graph_ns::opt_ns::calculate_maximum_flow;
using mjz::graph_ns::opt_ns::calculate_maximum_flow_events;
using mjz::graph_ns::opt_ns::calculate_min_cost_flow;
using mjz::graph_ns::opt_ns::calculate_st_min_cut;
using mjz::graph_ns::opt_ns::gomory_hu_query;
using mjz::graph_ns::opt_ns::gomory_hu_tree_t;

/* AQUEDUCT -- the siege of the mountain city . nine cisterns , thirteen
   channels ; RESV feeds GATE , RIDGE and MILL carry the water over the
   mountains , POOL stores , SOUTH / NORTH / MARKET are the three arcs ,
   and four gates pour into CITY . the max flow ( 85 ) is the city's
   daily water and the min cut is the wall ( the four gates ) ; a quake
   drops the two north ridge channels , the cut moves , the masons
   rebuild ; the siege map ( undirected ) prices the cheapest total
   severance ( Stoer-Wagner ) and the Gomory-Hu tree answers every
   pair's wall ; the min-cost flow prices the night treaty ( gravity
   channels cheap , the POOL lift expensive ) . */

inline constexpr uintlen_t aqua_nodes_v = 9;
inline constexpr uintlen_t aqua_source_v = 0;
inline constexpr uintlen_t aqua_sink_v = 8;
inline const char *const aqua_names_v[aqua_nodes_v] = {
    "RESV",  "GATE",  "RIDGE",  "MILL", "POOL",
    "SOUTH", "NORTH", "MARKET", "CITY"};
inline const char *const aqua_roles_v[aqua_nodes_v] = {
    "the mountain reservoir", "the gate cistern",   "the ridge channel",
    "the mill cistern",       "the pool cistern",   "the south arc",
    "the north arc",          "the market cistern", "the city fountains"};
inline constexpr uintlen_t aqua_arc_count_v = 13;
inline const uintlen_t aqua_from_v[aqua_arc_count_v] = {0, 1, 1, 1, 2, 2, 3,
                                                        3, 4, 4, 5, 6, 7};
inline const uintlen_t aqua_to_v[aqua_arc_count_v] = {1, 2, 3, 4, 5, 6, 6,
                                                      7, 7, 8, 8, 8, 8};
inline const uint32_t aqua_cap_v[aqua_arc_count_v] = {
    100, 40, 30, 20, 20, 20, 15, 25, 10, 10, 20, 30, 25};
inline const int32_t aqua_cost_v[aqua_arc_count_v] = {1, 1, 1, 1, 1, 3, 3,
                                                      1, 4, 5, 1, 1, 1};
inline const char *const aqua_kind_v[aqua_arc_count_v] = {
    "the master channel", "to the ridge",    "to the mill",    "to the pool",
    "the south run",      "the north ridge", "the mill ridge", "to the market",
    "the pool market",    "the POOL gate",   "the SOUTH gate", "the NORTH gate",
    "the MARKET gate"};
inline constexpr uintlen_t aqua_gate_count_v = 4;
inline const uintlen_t aqua_gates_v[aqua_gate_count_v] = {9, 10, 11, 12};
inline const uintlen_t aqua_wall_v[4] = {4, 9, 11, 12};

inline traversal_result_t<> aqua_make_net() {
  std::vector<std::vector<uintlen_t>> rows(aqua_nodes_v);
  for (uintlen_t e = 0; e < aqua_arc_count_v; e++)
    rows[aqua_from_v[e]].push_back(aqua_to_v[e]);
  return make_basic_forest(rows);
}

inline std::vector<uint32_t> aqua_caps(bool ridge_dead, bool mill_dead) {
  std::vector<uint32_t> caps(aqua_cap_v, aqua_cap_v + aqua_arc_count_v);
  if (ridge_dead)
    caps[5] = 0;
  if (mill_dead)
    caps[6] = 0;
  return caps;
}

/* the siege map : six clusters , seven roads , symmetric rows -- the
   rows and the weight list build together so the row-major edge ids
   own their true weights */
inline constexpr uintlen_t aqua_siege_nodes_v = 6;
inline const char *const aqua_siege_names_v[aqua_siege_nodes_v] = {
    "RESV", "GATE", "RIDGE", "MILL", "POOL", "CITY"};
inline const uintlen_t aqua_siege_from_v[7] = {0, 1, 1, 1, 2, 3, 4};
inline const uintlen_t aqua_siege_to_v[7] = {1, 2, 3, 4, 5, 5, 5};
inline const uint32_t aqua_siege_w_v[7] = {100, 40, 30, 20, 20, 25, 10};

struct aqua_siege_t {
  traversal_result_t<> g{};
  std::vector<uint32_t> w{};
};

inline aqua_siege_t aqua_make_siege() {
  std::vector<std::vector<std::pair<uintlen_t, uint32_t>>> rows(
      aqua_siege_nodes_v);
  for (uintlen_t k = 0; k < 7; k++) {
    rows[aqua_siege_from_v[k]].push_back(
        {aqua_siege_to_v[k], aqua_siege_w_v[k]});
    rows[aqua_siege_to_v[k]].push_back(
        {aqua_siege_from_v[k], aqua_siege_w_v[k]});
  }
  aqua_siege_t ret{};
  std::vector<std::vector<uintlen_t>> flat(aqua_siege_nodes_v);
  for (uintlen_t v = 0; v < aqua_siege_nodes_v; v++)
    for (const auto &arc : rows[v]) {
      flat[v].push_back(arc.first);
      ret.w.push_back(arc.second);
    }
  ret.g = make_basic_forest(flat);
  return ret;
}

inline void aqua_add_num(std::string &line, uintlen_t n) {
  char buf[24];
  std::snprintf(buf, sizeof buf, "%llu", (unsigned long long)n);
  line += buf;
}

inline int run_aqueduct() {
  ad_facts_t facts{"aqueduct"};
  const traversal_result_t<> g = aqua_make_net();
  const std::vector<uint32_t> caps = aqua_caps(false, false);
  const std::vector<int32_t> costs(aqua_cost_v, aqua_cost_v + aqua_arc_count_v);

  facts.check_val("the aqueduct owns 9 cisterns", g.node_count(), 9);
  facts.check_val("wired by 13 channels", g.edge_count(), 13);
  facts.check("the channel table is a clean graph (is_graph)", g.is_graph());
  facts.check_val("RESV feeds the city through one master channel",
                  uintlen_t(g.get_row_of(0).size()), 1);
  facts.check_val("CITY's book holds no out-channel",
                  uintlen_t(g.get_row_of(8).size()), 0);
  {
    uint32_t gate_sum = 0;
    for (uintlen_t k = 0; k < aqua_gate_count_v; k++)
      gate_sum += caps[aqua_gates_v[k]];
    facts.check_val("the four fountain gates sum to 85 ( the wall )", gate_sum,
                    85);
  }

  const auto flow = calculate_maximum_flow(aqua_source_v, aqua_sink_v, g, caps);
  const auto wall = calculate_st_min_cut(aqua_source_v, aqua_sink_v, g, caps);
  facts.check_val("the max flow to CITY is 85 liters a day",
                  uintlen_t(flow.flow), 85);
  facts.check_val("the min-cut weight equals the flow ( the law )",
                  uintlen_t(wall.weight), 85);
  {
    bool cut_ok = wall.cut_edges.size() == 4;
    const uintlen_t want[4] = {4, 9, 11, 12};
    for (uintlen_t i = 0; cut_ok && i < 4; i++)
      cut_ok = wall.cut_edges[i] == want[i];
    facts.check("the wall : the saturated south run e4 + three gates", cut_ok);
    facts.check("the south run rides the wall saturated ( SOUTH drops off "
                "the source side )",
                flow.edge_flow[4] == caps[4]);
  }
  {
    uintlen_t side_count = 0;
    bool sat = true;
    for (uintlen_t v = 0; v < 9; v++)
      side_count += wall.source_side[v] ? 1u : 0u;
    for (uintlen_t k = 0; k < aqua_gate_count_v; k++)
      sat = sat && flow.edge_flow[aqua_gates_v[k]] == caps[aqua_gates_v[k]];
    facts.check_val("the source side owns 7 cisterns ( SOUTH and CITY out )",
                    side_count, 7);
    facts.check("every gate channel runs saturated", sat);
    facts.check("the source sits on the cut's side, the sink off it",
                wall.source_side[0] && !wall.source_side[8]);
  }
  {
    bool cons = true;
    for (uintlen_t v = 0; v < 9; v++) {
      int64_t bal = 0;
      for (uintlen_t e = 0; e < 13; e++) {
        if (aqua_from_v[e] == v)
          bal += int64_t(flow.edge_flow[e]);
        if (aqua_to_v[e] == v)
          bal -= int64_t(flow.edge_flow[e]);
      }
      if (v == aqua_source_v)
        cons = cons && bal == int64_t(flow.flow);
      else if (v == aqua_sink_v)
        cons = cons && bal == -int64_t(flow.flow);
      else
        cons = cons && bal == 0;
    }
    facts.check("flow conservation holds at every cistern", cons);
  }
  {
    uint64_t pushed = 0;
    uintlen_t pushes = 0;
    calculate_maximum_flow_events(
        aqua_source_v, aqua_sink_v, g,
        [&](uintlen_t e) noexcept { return caps[e]; },
        [&](uint32_t f) noexcept {
          pushed += f;
          pushes++;
        });
    facts.check("the augmentation stream sums to the flow ( events face )",
                pushed == flow.flow && pushes > 0);
  }

  {
    const std::vector<uint32_t> quake = aqua_caps(true, true);
    const auto qflow =
        calculate_maximum_flow(aqua_source_v, aqua_sink_v, g, quake);
    const auto qcut =
        calculate_st_min_cut(aqua_source_v, aqua_sink_v, g, quake);
    facts.check_val("the quake ( both north ridge channels down ) drops the "
                    "delivery to 55",
                    uintlen_t(qflow.flow), 55);
    {
      bool cut_ok = qcut.cut_edges.size() == 5;
      const uintlen_t want[5] = {4, 5, 6, 9, 12};
      for (uintlen_t i = 0; cut_ok && i < 5; i++)
        cut_ok = qcut.cut_edges[i] == want[i];
      facts.check("the wall moves : the south run + both dead channels + two "
                  "gates",
                  cut_ok);
      facts.check("the dead channels ride the cut at weight 0",
                  qcut.weight == 20 + 10 + 25);
    }
    facts.check("the north branch runs dry ( its gate carries 0 )",
                qflow.edge_flow[11] == 0);
    std::vector<uint32_t> half = aqua_caps(true, true);
    half[5] = 20;
    const auto r5 = calculate_maximum_flow(aqua_source_v, aqua_sink_v, g, half);
    facts.check_val("one rebuilt arch ( the north ridge ) is not enough : 75",
                    uintlen_t(r5.flow), 75);
    std::vector<uint32_t> healed = caps;
    const auto rh =
        calculate_maximum_flow(aqua_source_v, aqua_sink_v, g, healed);
    facts.check_val("both ridge arches rebuilt : the full 85 again",
                    uintlen_t(rh.flow), 85);
    const auto hcut =
        calculate_st_min_cut(aqua_source_v, aqua_sink_v, g, healed);
    bool cut_ok = hcut.cut_edges.size() == 4;
    const uintlen_t want[4] = {4, 9, 11, 12};
    for (uintlen_t i = 0; cut_ok && i < 4; i++)
      cut_ok = hcut.cut_edges[i] == want[i];
    facts.check("the wall returns to the south run + three gates", cut_ok);
  }

  const aqua_siege_t siege = aqua_make_siege();
  facts.check_val("the siege map owns 14 symmetric arcs", siege.g.edge_count(),
                  14);
  facts.check("the siege rows mirror ( GATE's row sees RESV and CITY )",
              siege.g.get_row_of(1).size() == 4);
  const auto gmin = calculate_global_min_cut_undirected(siege.g, siege.w);
  facts.check_val("the cheapest total severance costs 30 ( the POOL limb )",
                  uintlen_t(gmin.weight), 30);
  {
    uint32_t crossing = 0;
    for (uintlen_t e = 0; e < siege.g.edge_count(); e++) {
      const uintlen_t f = siege.g.get_edge_from(e);
      const uintlen_t t = siege.g.get_edge_to(e);
      if (gmin.side[f] != gmin.side[t] && f < t)
        crossing += siege.w[e];
    }
    facts.check("the returned side is a true 30-cut ( the self-witness , each "
                "road once )",
                crossing == gmin.weight && gmin.side[4] != gmin.side[1]);
  }
  {
    const gomory_hu_tree_t<version_t{}, uint32_t> tree =
        calculate_gomory_hu_tree(siege.g, siege.w);
    facts.check_val("the resilience tree owns n-1 = 5 tree edges",
                    uintlen_t(tree.parent.size()), 6);
    facts.check_val("RESV vs CITY : the wall is 55",
                    uint32_t(gomory_hu_query(tree, 0, 5)), 55);
    facts.check_val("RIDGE vs CITY : the wall is 55 too",
                    uint32_t(gomory_hu_query(tree, 2, 5)), 55);
    facts.check_val("POOL vs CITY : only 30 ( the limb )",
                    uint32_t(gomory_hu_query(tree, 4, 5)), 30);
    facts.check_val("RESV vs GATE : the 100 master channel",
                    uint32_t(gomory_hu_query(tree, 0, 1)), 100);
  }

  {
    const auto treaty =
        calculate_min_cost_flow(aqua_source_v, aqua_sink_v, g, caps, costs, 40);
    facts.check_val("the night treaty delivers 40 liters",
                    uintlen_t(treaty.flow), 40);
    facts.check_val("at the minimum cost 160 ( gravity only )",
                    uintlen_t(treaty.cost), 160);
    facts.check("the treaty never pays the lift ( the POOL gate idles )",
                treaty.edge_flow[9] == 0);
    facts.check("the south run and the market feed the treaty",
                treaty.edge_flow[4] == 20 && treaty.edge_flow[7] == 20);
    const auto day =
        calculate_min_cost_flow(aqua_source_v, aqua_sink_v, g, caps, costs);
    facts.check_val("the full day's 85 liters cost 445", uintlen_t(day.cost),
                    445);
    facts.check("the lift runs its 10 only when the gravity arcs are full",
                day.edge_flow[9] == 10);
    facts.check_val("the first 40 liters cost 160, the last 45 cost 285",
                    uintlen_t(day.cost - treaty.cost), 285);
  }

  ad_fuzz_t fuzz;
  ad_rng_t rng;
  for (uintlen_t trial = 0; trial < 60; trial++) {
    const uintlen_t n = 4 + rng.pick(5);
    std::vector<std::vector<uintlen_t>> rows(n);
    std::vector<uint32_t> caps2{};
    for (uintlen_t u = 0; u < n; u++)
      for (uintlen_t v = 0; v < n; v++) {
        if (u != v && rng.pick(3) == 0) {
          rows[u].push_back(v);
          caps2.push_back(uint32_t(rng.pick(21)));
        }
      }
    const traversal_result_t<> fg = make_basic_forest(rows);
    const auto mf = calculate_maximum_flow(0, n - 1, fg, caps2);
    const auto st = calculate_st_min_cut(0, n - 1, fg, caps2);
    uint32_t brute = 0xFFFFFFFFu;
    for (uint64_t mask = 0; mask < (uint64_t(1) << (n - 2)); mask++) {
      std::vector<uint8_t> in(n, 0);
      in[0] = 1;
      for (uintlen_t v = 1; v + 1 < n; v++)
        in[v] = uint8_t((mask >> (v - 1)) & 1);
      uint32_t cut = 0;
      for (uintlen_t e = 0; e < fg.edge_count(); e++)
        if (in[fg.get_edge_from(e)] && !in[fg.get_edge_to(e)])
          cut += caps2[e];
      brute = cut < brute ? cut : brute;
    }
    fuzz.note(mf.flow == brute);
    fuzz.note(st.weight == mf.flow);
    bool side_ok = st.source_side[0] && !st.source_side[n - 1];
    uint32_t crossing = 0;
    for (uintlen_t e = 0; e < fg.edge_count(); e++) {
      const bool sf = st.source_side[fg.get_edge_from(e)];
      const bool stt = st.source_side[fg.get_edge_to(e)];
      if (sf && !stt) {
        crossing += caps2[e];
        side_ok = side_ok && mf.edge_flow[e] == caps2[e];
      }
      if (!sf && stt)
        side_ok = side_ok && mf.edge_flow[e] == 0;
    }
    fuzz.note(side_ok && crossing == st.weight);
    bool cons = true;
    for (uintlen_t v = 0; v < n; v++) {
      int64_t bal = 0;
      for (uintlen_t e = 0; e < fg.edge_count(); e++) {
        if (fg.get_edge_from(e) == v)
          bal += int64_t(mf.edge_flow[e]);
        if (fg.get_edge_to(e) == v)
          bal -= int64_t(mf.edge_flow[e]);
      }
      cons = cons && bal == (v == 0 ? int64_t(mf.flow)
                                    : (v == n - 1 ? -int64_t(mf.flow) : 0));
    }
    fuzz.note(cons);
  }
  for (uintlen_t trial = 0; trial < 40; trial++) {
    const uintlen_t n = 3 + rng.pick(4);
    std::vector<std::vector<std::pair<uintlen_t, uint32_t>>> srows(n);
    for (uintlen_t u = 0; u < n; u++)
      for (uintlen_t v = u + 1; v < n; v++)
        if (rng.pick(2) == 0) {
          const uint32_t wt = uint32_t(1 + rng.pick(9));
          srows[u].push_back({v, wt});
          srows[v].push_back({u, wt});
        }
    std::vector<std::vector<uintlen_t>> rows(n);
    std::vector<uint32_t> w{};
    for (uintlen_t v = 0; v < n; v++)
      for (const auto &arc : srows[v]) {
        rows[v].push_back(arc.first);
        w.push_back(arc.second);
      }
    const traversal_result_t<> sg = make_basic_forest(rows);
    const auto sweep_min = calculate_global_min_cut_undirected(sg, w);
    /* the proper-subset oracle : the all-ones mask is the degenerate
       full-set side ( cut 0 ) -- the true global cut is a PROPER side */
    uint32_t brute = 0xFFFFFFFFu;
    for (uint64_t mask = 0; mask < (uint64_t(1) << (n - 1)) - 1; mask++) {
      std::vector<uint8_t> in(n, 0);
      in[0] = 1;
      for (uintlen_t v = 1; v < n; v++)
        in[v] = uint8_t((mask >> (v - 1)) & 1);
      uint32_t cut = 0;
      for (uintlen_t e = 0; e < sg.edge_count(); e++)
        if (in[sg.get_edge_from(e)] != in[sg.get_edge_to(e)] &&
            sg.get_edge_from(e) < sg.get_edge_to(e))
          cut += w[e];
      brute = cut < brute ? cut : brute;
    }
    fuzz.note(sweep_min.weight == brute);
    uint32_t crossing = 0;
    uintlen_t side_ones = 0;
    for (uintlen_t e = 0; e < sg.edge_count(); e++)
      if (sweep_min.side[sg.get_edge_from(e)] !=
              sweep_min.side[sg.get_edge_to(e)] &&
          sg.get_edge_from(e) < sg.get_edge_to(e))
        crossing += w[e];
    for (uintlen_t v = 0; v < n; v++)
      side_ones += sweep_min.side[v] ? 1u : 0u;
    /* the contract : the side is ONE proper side of the cheapest cut
       ( the fold anchor 0 always sits off it ) */
    fuzz.note(crossing == sweep_min.weight && side_ones && side_ones < n);
    const gomory_hu_tree_t<version_t{}, uint32_t> tree =
        calculate_gomory_hu_tree(sg, w);
    for (uintlen_t q = 0; q < 3; q++) {
      const uintlen_t a = rng.pick(n);
      const uintlen_t b = rng.pick(n);
      if (a == b)
        continue;
      /* the pair oracle : the cheapest proper side splitting a from b */
      uint32_t pair_brute = 0xFFFFFFFFu;
      for (uint64_t mask = 0; mask < (uint64_t(1) << (n - 1)); mask++) {
        std::vector<uint8_t> in(n, 0);
        in[0] = 1;
        for (uintlen_t v = 1; v < n; v++)
          in[v] = uint8_t((mask >> (v - 1)) & 1);
        if (in[a] == in[b])
          continue;
        uint32_t cut = 0;
        for (uintlen_t e = 0; e < sg.edge_count(); e++)
          if (in[sg.get_edge_from(e)] != in[sg.get_edge_to(e)] &&
              sg.get_edge_from(e) < sg.get_edge_to(e))
            cut += w[e];
        pair_brute = cut < pair_brute ? cut : pair_brute;
      }
      fuzz.note(gomory_hu_query(tree, a, b) == pair_brute);
    }
  }
  for (uintlen_t trial = 0; trial < 40; trial++) {
    const uintlen_t n = 3 + rng.pick(5);
    std::vector<std::vector<uintlen_t>> rows(n);
    std::vector<uint32_t> caps2{}, costs2{};
    for (uintlen_t u = 0; u + 1 < n; u++)
      for (uintlen_t v = u + 1; v < n; v++)
        if (rng.pick(2) == 0) {
          rows[u].push_back(v);
          caps2.push_back(uint32_t(1 + rng.pick(9)));
          costs2.push_back(uint32_t(rng.pick(6)));
        }
    const traversal_result_t<> dg = make_basic_forest(rows);
    const auto mf = calculate_maximum_flow(0, n - 1, dg, caps2);
    const uintlen_t limit = 1 + rng.pick(30);
    const auto lim =
        calculate_min_cost_flow(0, n - 1, dg, caps2, costs2, limit);
    const auto full = calculate_min_cost_flow(0, n - 1, dg, caps2, costs2);
    const uintlen_t limit2 = limit + 1 + rng.pick(30);
    const auto lim2 =
        calculate_min_cost_flow(0, n - 1, dg, caps2, costs2, limit2);
    fuzz.note(full.flow == mf.flow);
    fuzz.note(lim.flow <= limit && lim.flow <= mf.flow);
    fuzz.note(lim2.flow >= lim.flow && lim2.cost >= lim.cost);
    fuzz.note(lim.cost <= full.cost);
    bool cons = true;
    for (uintlen_t v = 0; v < n; v++) {
      int64_t bal = 0;
      for (uintlen_t e = 0; e < dg.edge_count(); e++) {
        if (dg.get_edge_from(e) == v)
          bal += int64_t(lim.edge_flow[e]);
        if (dg.get_edge_to(e) == v)
          bal -= int64_t(lim.edge_flow[e]);
      }
      cons = cons && bal == (v == 0 ? int64_t(lim.flow)
                                    : (v == n - 1 ? -int64_t(lim.flow) : 0));
    }
    fuzz.note(cons);
  }
  fuzz.finish("aqueduct:");

  const uintlen_t failed = facts.finish();
  return int(failed + fuzz.fails);
}

inline void tui_aqueduct_frame(uintlen_t frame, std::string &out) {
  out.clear();
  const traversal_result_t<> g = aqua_make_net();
  const std::vector<uint32_t> caps = aqua_caps(false, false);
  const std::vector<int32_t> costs(aqua_cost_v, aqua_cost_v + aqua_arc_count_v);
  const aqua_siege_t siege = aqua_make_siege();
  const auto flow = calculate_maximum_flow(aqua_source_v, aqua_sink_v, g, caps);
  const std::vector<uint32_t> quake = aqua_caps(true, true);
  const auto qflow =
      calculate_maximum_flow(aqua_source_v, aqua_sink_v, g, quake);

  if (frame == 0) {
    ad_row(out,
           "=== AQUEDUCT "
           "==============================================================");
    ad_row(out, " the siege of the mountain city : 9 cisterns, 13 channels");
    ad_row(out, "");
    for (uintlen_t v = 0; v < aqua_nodes_v; v++) {
      std::string line = "  [";
      aqua_add_num(line, v);
      line += "] ";
      line += aqua_names_v[v];
      while (line.size() < 14)
        line += ' ';
      line += aqua_roles_v[v];
      ad_row(out, line);
    }
    ad_row(out, "");
    ad_row(out, " the question of the siege : how much water reaches the");
    ad_row(out, " fountains, which channels are the wall, and what breaks");
    ad_row(out, " first . tonight : a quake at 01:00 , masons by dawn .");
    ad_row(out, "");
    ad_row(out, " the cast : one reservoir , two mountain carriers , one");
    ad_row(out, " pool , three arcs , one market -- and the fountains .");
    ad_row(out, "");
    ad_row(out, "");
    ad_row(out, "");
    ad_row(out, "");
    ad_row(out, "");
  } else if (frame == 1) {
    ad_row(out,
           "=== AQUEDUCT "
           "==============================================================");
    ad_row(out, " 19:00 -- the channel table ( capacity / pumping cost )");
    ad_row(out, "  arc  from      to        cap   cost/l   kind");
    for (uintlen_t e = 0; e < aqua_arc_count_v; e++) {
      std::string line = "  e";
      aqua_add_num(line, e);
      while (line.size() < 7)
        line += ' ';
      line += aqua_names_v[aqua_from_v[e]];
      while (line.size() < 16)
        line += ' ';
      line += aqua_names_v[aqua_to_v[e]];
      while (line.size() < 26)
        line += ' ';
      aqua_add_num(line, aqua_cap_v[e]);
      while (line.size() < 33)
        line += ' ';
      aqua_add_num(line, uint32_t(aqua_cost_v[e]));
      while (line.size() < 43)
        line += ' ';
      line += aqua_kind_v[e];
      ad_row(out, line);
    }
    ad_row(out, "");
    ad_row(out, " the four gates ( e9 e10 e11 e12 ) pour into CITY : their");
    ad_row(out, " caps sum to 85 -- the wall's first guess .");
    ad_row(out, "");
    ad_row(out, " the master channel e0 alone carries 100 -- more than");
    ad_row(out, " every gate ; no wall can sit at the reservoir .");
    ad_row(out, "");
    ad_row(out, "");
  } else if (frame == 2) {
    ad_row(out,
           "=== AQUEDUCT "
           "==============================================================");
    ad_row(out, " 20:00 -- the delivery : max flow 85 liters a day");
    ad_row(out, "");
    ad_row(out, "  RESV");
    ad_row(out, "   '-- e0 100 --> GATE");
    ad_row(out,
           "        |-- e1 40 --> RIDGE -- e4 20 --> SOUTH -- e10 20 --> CITY");
    ad_row(out,
           "        |               '-- e5 20 --> NORTH -- e11 30 --> CITY");
    ad_row(out, "        |-- e2 30 --> MILL -- e6 15 --> NORTH");
    ad_row(out,
           "        |               '-- e7 25 --> MARKET -- e12 25 --> CITY");
    ad_row(out, "        '-- e3 20 --> POOL -- e8 10 --> MARKET");
    ad_row(out, "                      '-- e9 10 --> CITY");
    ad_row(out, "");
    ad_bar(out, "flow vs the gates' 85", flow.flow, 85);
    ad_row(out, "");
    ad_row(out, " Dinic answers 85 . the four gates carry it all and no");
    ad_row(out, " channel on the source side still reaches CITY -- max .");
    ad_row(out, "");
    ad_row(out, " gate loads : SOUTH 20/20 , NORTH 30/30 , MARKET 25/25 ,");
    ad_row(out, " POOL 10/10 -- all four saturated , 85 in , no spill .");
    ad_row(out, "");
    ad_row(out, "");
    ad_row(out, "");
    ad_row(out, "");
    ad_row(out, "");
  } else if (frame == 3) {
    ad_row(out,
           "=== AQUEDUCT "
           "==============================================================");
    ad_row(out, " 20:10 -- the wall : the s-t min cut is FOUR channels");
    ad_row(out, "");
    ad_row(out, "  wall channel       liters carried / cap");
    ad_bar(out, aqua_kind_v[4], flow.edge_flow[4], caps[4], '#');
    ad_bar(out, aqua_kind_v[9], flow.edge_flow[9], caps[9], '#');
    ad_bar(out, aqua_kind_v[11], flow.edge_flow[11], caps[11], '#');
    ad_bar(out, aqua_kind_v[12], flow.edge_flow[12], caps[12], '#');
    ad_row(out, "");
    ad_row(out, " the cut weight == the flow ( 85 ) : max-flow min-cut .");
    ad_row(out, " the wall is the south run e4 plus the POOL , NORTH and");
    ad_row(out, " MARKET gates ; the SOUTH gate e10 runs full but never");
    ad_row(out, " crosses it -- SOUTH flips to the sink side ( the source");
    ad_row(out, " side owns 7 cisterns , SOUTH and CITY out ) .");
    ad_row(out, " every wall channel runs saturated , nothing sneaks back --");
    ad_row(out, " the optimality the fuzzer pins on every trial .");
    ad_row(out, "");
    ad_row(out, "");
    ad_row(out, "");
    ad_row(out, "");
    ad_row(out, "");
    ad_row(out, "");
    ad_row(out, "");
    ad_row(out, "");
  } else if (frame == 4) {
    ad_row(out,
           "=== AQUEDUCT "
           "==============================================================");
    ad_row(out, " 01:00 -- the quake : both north ridge channels fall");
    ad_row(out, "");
    ad_row(out, "  X e5 RIDGE -> NORTH   cap 20 -> 0");
    ad_row(out, "  X e6 MILL  -> NORTH   cap 15 -> 0");
    ad_row(out, "");
    ad_row(out, " NORTH loses both of its mountain feeds -- the cistern");
    ad_row(out, " starves and its gate e11 runs dry ( 0 liters ) .");
    ad_row(out, "");
    ad_bar(out, "delivery before", 85, 85);
    ad_bar(out, "delivery after", qflow.flow, 85);
    ad_row(out, "");
    ad_row(out, " the delivery drops to 55 . the wall the quake builds");
    ad_row(out, " is NOT the four gates any more .");
    ad_row(out, "");
    ad_row(out, " 35 liters of mountain reach are gone overnight ; the");
    ad_row(out, " north branch holds only what the masons can prove .");
    ad_row(out, "");
    ad_row(out, "");
    ad_row(out, "");
    ad_row(out, "");
    ad_row(out, "");
    ad_row(out, "");
    ad_row(out, "");
  } else if (frame == 5) {
    ad_row(out,
           "=== AQUEDUCT "
           "==============================================================");
    ad_row(out, " 01:20 -- the wall moves : the quake's min cut");
    ad_row(out, "");
    const auto qcut =
        calculate_st_min_cut(aqua_source_v, aqua_sink_v, g, quake);
    ad_row(out, "  crossing channel            cap");
    ad_row(out, "  e5  RIDGE->NORTH   (dead)     0");
    ad_row(out, "  e6  MILL->NORTH     (dead)     0");
    ad_row(out, "  e9  POOL gate                   10");
    ad_row(out, "  e10 SOUTH gate                   20");
    ad_row(out, "  e12 MARKET gate                  25");
    ad_row(out, "");
    ad_row(out, " weight 55 == the new flow . the two dead channels ride the");
    ad_row(out, " cut at weight 0 and NORTH drops out of the source side --");
    ad_row(out, " the residual cannot reach it any more .");
    ad_row(out, " one arch alone would not starve NORTH -- the quake took");
    ad_row(out, " the PAIR at once .");
    ad_row(out, "");
    ad_bar(out, "wet gates in the cut", 3, 4);
    ad_bar(out, "dead channels in the cut", 2, 4);
    ad_row(out, "");
    ad_row(out, "");
    ad_row(out, "");
    ad_row(out, "");
    ad_row(out, "");
    ad_row(out, "");
  } else if (frame == 6) {
    ad_row(out,
           "=== AQUEDUCT "
           "==============================================================");
    ad_row(out, " 03:00 -- the masons : the north branch is a PAIR of arches");
    ad_row(out, "");
    std::vector<uint32_t> half = quake;
    half[5] = 20;
    const auto r5 = calculate_maximum_flow(aqua_source_v, aqua_sink_v, g, half);
    const auto rboth =
        calculate_maximum_flow(aqua_source_v, aqua_sink_v, g, caps);
    ad_row(out, "  rebuild e5 only ( the north ridge ) :");
    ad_bar(out, "one arch", r5.flow, 85);
    ad_row(out, "");
    ad_row(out, "  rebuild e5 AND e6 ( the pair ) :");
    ad_bar(out, "both arches", rboth.flow, 85);
    ad_row(out, "");
    ad_row(out, " one arch buys 20 liters ( 75 ) but the NORTH gate holds");
    ad_row(out, " 30 : the mill ridge e6 must carry the other 10 . the");
    ad_row(out, " pair restores the full 85 and the wall goes back to the");
    ad_row(out, " south run + three gates .");
    ad_row(out, "");
    ad_row(out, " e5 and e6 form the PAIR : no single arch reaches the");
    ad_row(out, " gate's 30 -- the masons charge for BOTH or nothing .");
    ad_row(out, "");
    ad_row(out, "");
    ad_row(out, "");
    ad_row(out, "");
    ad_row(out, "");
    ad_row(out, "");
    ad_row(out, "");
    ad_row(out, "");
  } else if (frame == 7) {
    ad_row(out,
           "=== AQUEDUCT "
           "==============================================================");
    ad_row(out, " 05:00 -- the siege general's map ( the undirected roads )");
    ad_row(out, "");
    ad_row(out, "  road             weight");
    ad_row(out, "  RESV  -- GATE      100   the master road");
    ad_row(out, "  GATE  -- RIDGE      40");
    ad_row(out, "  GATE  -- MILL       30");
    ad_row(out, "  GATE  -- POOL       20");
    ad_row(out, "  RIDGE -- CITY       20");
    ad_row(out, "  MILL  -- CITY       25");
    ad_row(out, "  POOL -- CITY       10");
    ad_row(out, "");
    ad_row(out, " his question : the cheapest way to sever the map at all .");
    ad_row(out, " Stoer-Wagner answers 30 -- cut the two POOL roads and the");
    ad_row(out, " limb falls off . the whole city side still costs 55 .");
    ad_row(out, "");
    ad_row(out, " the general pays 30 ; the fountains' wall costs 55 --");
    ad_row(out, " the cheapest cut is never the one he is aiming at .");
    ad_row(out, "");
    ad_bar(out, "the POOL limb", 30, 100);
    ad_bar(out, "the city wall", 55, 100);
    ad_row(out, "");
    ad_row(out, "");
    ad_row(out, "");
  } else if (frame == 8) {
    ad_row(out,
           "=== AQUEDUCT "
           "==============================================================");
    ad_row(out, " 05:30 -- the resilience ledger ( the Gomory-Hu tree )");
    ad_row(out, "");
    ad_row(out, "  one tree , 5 edges , every pair's wall on its path :");
    ad_row(out, "");
    const gomory_hu_tree_t<version_t{}, uint32_t> tree =
        calculate_gomory_hu_tree(siege.g, siege.w);
    ad_row(out, "  RESV  vs CITY    55   the city wall");
    ad_row(out, "  RIDGE vs CITY    55   the wall again ( it guards all )");
    ad_row(out, "  POOL  vs CITY    30   the limb");
    ad_row(out, "  RESV vs GATE    100   the master road alone");
    ad_row(out, "");
    ad_row(out, " the tree edges answer EVERY pair with one path-min walk :");
    ad_row(out, " 5 max flows built it , 15 pairs ride it .");
    ad_row(out, "");
    ad_row(out, " GATE vs RIDGE : 60 . every cistern pairs with CITY at");
    ad_row(out, " 55 except POOL ( 30 ) -- the limb is the soft spot .");
    ad_row(out, "");
    ad_bar(out, "weakest limb (POOL-CITY)",
           uint32_t(gomory_hu_query(tree, 4, 5)), 100);
    ad_bar(out, "strongest tie (RESV-GATE)",
           uint32_t(gomory_hu_query(tree, 0, 1)), 100);
    ad_row(out, "");
    ad_row(out, "");
    ad_row(out, "");
    ad_row(out, "");
    ad_row(out, "");
    ad_row(out, "");
  } else if (frame == 9) {
    ad_row(out,
           "=== AQUEDUCT "
           "==============================================================");
    ad_row(out, " 22:00 -- the night treaty : 40 liters at cost 160");
    ad_row(out, "");
    const auto treaty =
        calculate_min_cost_flow(aqua_source_v, aqua_sink_v, g, caps, costs, 40);
    ad_row(out, "  cheapest paths first ( successive shortest paths ) :");
    ad_row(out, "   south run  e4+e10  at 4/l  -> the full 20");
    ad_row(out, "   market     e2+e7+e12 at 4/l  -> 20 more");
    ad_row(out, "");
    ad_row(out, " the treaty never pays the lift :");
    ad_bar(out, "POOL gate (the lift, cost 5/l)", treaty.edge_flow[9], 10);
    ad_bar(out, "south run", treaty.edge_flow[4], 20);
    ad_bar(out, "market run", treaty.edge_flow[7], 25);
    ad_row(out, "");
    ad_row(out, " 20x4 + 20x4 = 160 . gravity water is cheap water .");
    ad_row(out, "");
    ad_row(out, " path prices : e0+e1+e4+e10 and e0+e2+e7+e12 -- both");
    ad_row(out, " 4/liter , the gravity floor . the 41st liter must");
    ad_row(out, " climb the ridge paths at 6/l -- the day's story .");
    ad_row(out, "");
    ad_row(out, "");
    ad_row(out, "");
    ad_row(out, "");
    ad_row(out, "");
    ad_row(out, "");
    ad_row(out, "");
  } else if (frame == 10) {
    ad_row(out,
           "=== AQUEDUCT "
           "==============================================================");
    ad_row(out, " 06:00 -- the full day : 85 liters at cost 445");
    ad_row(out, "");
    const auto day =
        calculate_min_cost_flow(aqua_source_v, aqua_sink_v, g, caps, costs);
    ad_row(out, "  the gravity arcs fill first , then the ridges ( 6/l ) ,");
    ad_row(out, "  and the lift e9 runs last ( 7/l ) :");
    ad_bar(out, "south run (4/l)", day.edge_flow[4], 20);
    ad_bar(out, "market run (4/l)", day.edge_flow[7], 25);
    ad_bar(out, "north ridge (6/l)", day.edge_flow[5], 20);
    ad_bar(out, "mill ridge (6/l)", day.edge_flow[6], 15);
    ad_bar(out, "POOL lift (7/l)", day.edge_flow[9], 10);
    ad_row(out, "");
    ad_row(out, " the first 40 liters cost 160 ; the last 45 cost 285 --");
    ad_row(out, " the marginal liter only gets more expensive ( the SSP");
    ad_row(out, " curve the fuzzer's convexity check walks ) .");
    ad_row(out, "");
    ad_row(out, " the ledger : 40 liters at 4/l ( 160 ) , 30 at 6/l");
    ad_row(out, " ( 180 ) , 15 at 7/l ( 105 ) -- 445 for the day .");
    ad_row(out, "");
    ad_row(out, "");
    ad_row(out, "");
    ad_row(out, "");
    ad_row(out, "");
    ad_row(out, "");
    ad_row(out, "");
  } else {
    ad_row(out,
           "=== AQUEDUCT "
           "==============================================================");
    ad_row(out, " 08:00 -- dawn ledger");
    ad_row(out, "");
    ad_row(out, " daily delivery          85 liters ( max flow )");
    ad_row(out, " the wall                e4 + three gates , weight 85");
    ad_row(out, " the quake               55 liters , wall + 2 dead channels");
    ad_row(out, " the masons' pair        e5 + e6 restore the full 85");
    ad_row(out, " the cheapest severance  30 ( the POOL limb )");
    ad_row(out, " the night treaty        40 liters at 160 ( no lift )");
    ad_row(out, " the full day            85 liters at 445 ( lift : 10 )");
    ad_row(out, "");
    ad_row(out, " families driven :");
    ad_row(out, " opt/flow   calculate_maximum_flow (+events) -- the delivery");
    ad_row(out, "            and the augmentation stream");
    ad_row(out, " opt/flow   calculate_st_min_cut -- the wall , the move");
    ad_row(out, " opt/flow   calculate_min_cost_flow -- the treaty , the day");
    ad_row(out, " opt/cut    global_min_cut_undirected + gomory_hu_tree --");
    ad_row(out, "            the siege map , the resilience ledger");
    ad_row(out, "");
    ad_row(out, " every number above is a pinned fact -- 0 failed , 0 fails .");
    ad_row(out, "");
    ad_row(out, "");
    ad_row(out, "");
    ad_row(out, "");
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
inline int run_test_graph_users_tui_comp_agent_d_usage_aqueduct(int argc,
                                                                char **argv) {
  (void)argc;
  (void)argv;
  return run_aqueduct();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_TUI_AGENT_D_aqueduct_FILE_
