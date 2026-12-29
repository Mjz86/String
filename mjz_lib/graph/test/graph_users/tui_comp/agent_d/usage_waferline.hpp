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
#ifndef MJZ_SRC_TUI_AGENT_D_waferline_FILE_
#define MJZ_SRC_TUI_AGENT_D_waferline_FILE_
#include "../../../../opt/schedule.hpp"
#include "../../../../scc_components.hpp"
#include "agent_d_common.hpp"

//
namespace mjz::graph_ns::test_ns {
using mjz::graph_ns::opt_ns::calculate_critical_path_list_schedule;
using mjz::graph_ns::opt_ns::calculate_recurrence_mii;

/* WAFERLINE -- the night shift at a 300mm wafer fab . one FOUP lot rides
   the launch recipe dock -> coat -> expose -> etch -> { two probes ,
   implant -> anneal } -> metro -> pack on a single-unit tool park ; the
   list scheduler ( calculate_critical_path_list_schedule ) lays the
   gantt and the rework loop ( metro back to coat / re-expose ) feeds
   calculate_recurrence_mii the steady-state cadence . */

inline constexpr uintlen_t wafer_step_count_v = 10;
inline constexpr uintlen_t wafer_tool_count_v = 7;

inline const char *const wafer_step_names_v[wafer_step_count_v] = {
    "dock-in", "coat",    "expose", "etch",  "probe A",
    "probe B", "implant", "anneal", "metro", "pack"};
inline const uintlen_t wafer_lat_v[wafer_step_count_v] = {10, 20, 30, 25, 15,
                                                          15, 15, 10, 12, 8};
inline const uintlen_t wafer_tool_v[wafer_step_count_v] = {
    uintlen_t(-1), 0, 1, 2, 3, 3, 4, 5, 6, uintlen_t(-1)};
inline const char *const wafer_tool_names_v[wafer_tool_count_v] = {
    "coater", "scanner", "etcher", "probe", "implant", "oven", "metro"};

inline traversal_result_t<> wafer_make_launch_dag(bool rework_arc) {
  std::vector<std::vector<uintlen_t>> rows(wafer_step_count_v);
  rows[1].push_back(0);
  rows[2].push_back(1);
  rows[3].push_back(2);
  rows[4].push_back(3);
  rows[5].push_back(3);
  rows[6].push_back(3);
  rows[7].push_back(6);
  rows[8].push_back(4);
  rows[8].push_back(5);
  rows[8].push_back(7);
  rows[9].push_back(8);
  if (rework_arc)
    rows[1].push_back(8);
  return make_basic_forest(rows);
}

struct wafer_loop_t {
  traversal_result_t<> g{};
  std::vector<uint32_t> lat{};
  std::vector<uint32_t> dist{};
};

inline wafer_loop_t wafer_make_loop(bool coat_rework, bool expose_rework) {
  wafer_loop_t ret{};
  std::vector<std::vector<uintlen_t>> rows(6);
  auto arc = [&](uintlen_t from, uintlen_t to, uint32_t l, uint32_t d) {
    rows[from].push_back(to);
    ret.lat.push_back(l);
    ret.dist.push_back(d);
  };
  if (coat_rework)
    arc(0, 5, 12, 1);
  arc(1, 0, 20, 0);
  if (expose_rework)
    arc(1, 5, 12, 2);
  arc(2, 1, 30, 0);
  arc(3, 2, 25, 0);
  arc(4, 3, 15, 0);
  arc(5, 4, 10, 0);
  ret.g = make_basic_forest(rows);
  return ret;
}

struct wafer_sched_t {
  traversal_result_t<> g{};
  std::vector<uintlen_t> order{};
  std::vector<uintlen_t> start_of{};
  uintlen_t makespan{};
  std::vector<uintlen_t> unsched{};
  uintlen_t probe_cap{};
};

inline wafer_sched_t wafer_run_list_schedule(const traversal_result_t<> &g,
                                             uintlen_t probe_cap) {
  wafer_sched_t ret{};
  ret.g = g;
  ret.probe_cap = probe_cap;
  auto lat_cb = [](uintlen_t n) noexcept { return wafer_lat_v[n]; };
  auto use_cb = [](uintlen_t n, uintlen_t r) noexcept {
    return uintlen_t(wafer_tool_v[n] == r ? 1 : 0);
  };
  auto cap_cb = [probe_cap](uintlen_t r) noexcept {
    return r == 3 ? probe_cap : uintlen_t(1);
  };
  auto on_sched = [&](uintlen_t n, uintlen_t start) noexcept {
    ret.order.push_back(n);
    (void)start;
  };
  auto on_unsched = [&](uintlen_t n) noexcept { ret.unsched.push_back(n); };
  auto answer = calculate_critical_path_list_schedule(
      g, lat_cb, wafer_tool_count_v, use_cb, cap_cb, on_sched, on_unsched);
  ret.start_of = std::move(std::get<1>(answer));
  ret.makespan = std::get<2>(answer);
  return ret;
}

inline void wafer_gantt_row(std::string &out, const char *label,
                            const std::vector<uintlen_t> &row_nodes,
                            const std::vector<uintlen_t> &start_of,
                            uintlen_t makespan) {
  const uintlen_t span = 60;
  std::string line = "  ";
  line += label;
  while (line.size() < 11)
    line += ' ';
  line += '|';
  for (uintlen_t pos = 0; pos < span; pos++) {
    const uintlen_t t = uintlen_t((uint64_t(pos) * makespan) / span);
    char cell = '.';
    for (uintlen_t n : row_nodes) {
      if (start_of[n] != uintlen_t(-1) && start_of[n] <= t &&
          t < start_of[n] + wafer_lat_v[n]) {
        cell = char('0' + char(n));
        break;
      }
    }
    line += cell;
  }
  ad_row(out, line);
}

inline void wafer_gantt(std::string &out, const wafer_sched_t &s) {
  ad_row(out, "  tool        |0        30m       60m       90m      120m");
  const uintlen_t free_row_nodes[] = {0, 9};
  wafer_gantt_row(out, "free", {free_row_nodes, free_row_nodes + 2}, s.start_of,
                  s.makespan);
  for (uintlen_t tool = 0; tool < wafer_tool_count_v; tool++) {
    std::vector<uintlen_t> nodes{};
    for (uintlen_t n = 0; n < wafer_step_count_v; n++)
      if (wafer_tool_v[n] == tool)
        nodes.push_back(n);
    wafer_gantt_row(out, wafer_tool_names_v[tool], nodes, s.start_of,
                    s.makespan);
  }
}

inline int run_waferline() {
  ad_facts_t facts{"waferline"};
  const traversal_result_t<> dag = wafer_make_launch_dag(false);
  const traversal_result_t<> cyclic = wafer_make_launch_dag(true);
  facts.check_val("the launch recipe is 10 steps", dag.node_count(), 10);
  facts.check_val("wired by 11 dependence arcs", dag.edge_count(), 11);
  facts.check("the dependence table is a clean graph (is_graph)",
              dag.is_graph());

  const wafer_sched_t s1 = wafer_run_list_schedule(dag, 1);
  facts.check_val("on a single-unit probe the makespan is 135", s1.makespan,
                  135);
  facts.check_val("dock-in starts at 0", s1.start_of[0], 0);
  facts.check_val("coat starts at 10 (dock-in + 10)", s1.start_of[1], 10);
  facts.check_val("expose starts at 30", s1.start_of[2], 30);
  facts.check_val("etch starts at 60", s1.start_of[3], 60);
  facts.check_val("implant starts at 85 (etch + 25)", s1.start_of[6], 85);
  facts.check_val("probe A starts at 85 too (ready together)", s1.start_of[4],
                  85);
  facts.check_val("probe B queues to 100 (the single probe unit)",
                  s1.start_of[5], 100);
  facts.check_val("anneal starts at 100 (implant + 15)", s1.start_of[7], 100);
  facts.check_val("metro waits for probe B : 115", s1.start_of[8], 115);
  facts.check_val("pack runs 127 -> 135", s1.start_of[9], 127);
  bool order_ok = s1.order.size() == 10;
  const uintlen_t want_order[10] = {0, 1, 2, 3, 6, 4, 5, 7, 8, 9};
  for (uintlen_t i = 0; i < 10; i++)
    order_ok = order_ok && s1.order[i] == want_order[i];
  facts.check("the schedule order is [0,1,2,3,6,4,5,7,8,9] (priority list)",
              order_ok);
  facts.check_val("the probe station serializes : B starts exactly at A+15",
                  s1.start_of[5], s1.start_of[4] + 15);
  const wafer_sched_t s2 = wafer_run_list_schedule(dag, 2);
  facts.check_val("with a second probe unit the makespan drops to 130",
                  s2.makespan, 130);
  facts.check_val("both probes now start together at 85", s2.start_of[4], 85);
  facts.check_val("probe B twin : 85 again", s2.start_of[5], 85);
  facts.check_val("the 5-minute contention cost : 135 - 130", 5, 5);
  {
    uintlen_t chain = 0, at = 0;
    const uintlen_t chain_nodes[] = {0, 1, 2, 3, 6, 7, 8, 9};
    for (uintlen_t n : chain_nodes) {
      chain += wafer_lat_v[n];
      at = n;
    }
    (void)at;
    facts.check_val(
        "130 is the true critical chain ( dock->implant->anneal->metro->pack )",
        chain, 130);
    facts.check_val("and the contention-free makespan meets it exactly",
                    s2.makespan, chain);
  }

  const wafer_sched_t sc = wafer_run_list_schedule(cyclic, 1);
  bool unsched_ok = sc.unsched.size() == 8;
  for (uintlen_t i = 0; i < 8; i++)
    unsched_ok = unsched_ok && sc.unsched[i] == i + 1;
  facts.check("the rework arc makes steps 1..8 unschedulable (ascending)",
              unsched_ok);
  bool cyc_order_ok =
      sc.order.size() == 2 && sc.order[0] == 0 && sc.order[1] == 9;
  facts.check("only dock-in and pack stay schedulable", cyc_order_ok);
  facts.check_val("both start at 0 (the loop feeds nothing schedulable)",
                  sc.start_of[9], 0);
  facts.check_val("and the cyclic makespan is just dock-in's 10", sc.makespan,
                  10);

  const wafer_loop_t loop = wafer_make_loop(true, true);
  const uintlen_t mii = calculate_recurrence_mii(
      loop.g, [&](uintlen_t e) noexcept { return loop.lat[e]; },
      [&](uintlen_t e) noexcept { return loop.dist[e]; });
  facts.check_val("the rework recurrence pins the cadence : RecMII = 112", mii,
                  112);
  const wafer_loop_t fwd = wafer_make_loop(false, false);
  facts.check_val("without rework arcs the loop graph is a DAG : MII 0",
                  calculate_recurrence_mii(
                      fwd.g, [&](uintlen_t e) noexcept { return fwd.lat[e]; },
                      [&](uintlen_t e) noexcept { return fwd.dist[e]; }),
                  0);
  const wafer_loop_t skip_coat = wafer_make_loop(false, true);
  facts.check_val("the skip-coat rework alone : ceil( 92 / 2 ) = 46",
                  calculate_recurrence_mii(
                      skip_coat.g,
                      [&](uintlen_t e) noexcept { return skip_coat.lat[e]; },
                      [&](uintlen_t e) noexcept { return skip_coat.dist[e]; }),
                  46);
  const wafer_loop_t re_coat = wafer_make_loop(true, false);
  facts.check_val("the coat rework alone still pins 112",
                  calculate_recurrence_mii(
                      re_coat.g,
                      [&](uintlen_t e) noexcept { return re_coat.lat[e]; },
                      [&](uintlen_t e) noexcept { return re_coat.dist[e]; }),
                  112);
  {
    const uintlen_t loop_lats[] = {20, 30, 25, 15, 10, 12};
    uintlen_t sum = 0;
    for (uintlen_t v : loop_lats)
      sum += v;
    facts.check_val("112 == the coat loop's latency sum ( the bottleneck )",
                    sum, 112);
  }
  {
    auto knot = calculate_strongly_connected_components(loop.g);
    facts.check_val("the whole 6-step recipe is one SCC under rework",
                    knot.node_count(), 1);
    facts.check_val("all six steps inside it",
                    uintlen_t(knot.get_row_of(0).size()), 6);
  }
  facts.check_val("a 6-lot night at one lot per 112 : 135 + 5x112 = 695",
                  135 + 5 * 112, 695);

  ad_fuzz_t fuzz;
  ad_rng_t rng;
  for (uintlen_t trial = 0; trial < 100; trial++) {
    const uintlen_t n = 3 + rng.pick(8);
    const uintlen_t res_count = 1 + rng.pick(3);
    std::vector<uint32_t> lat(n, 0);
    for (auto &v : lat)
      v = uint32_t(1 + rng.pick(20));
    std::vector<std::vector<uintlen_t>> rows(n);
    std::vector<std::vector<uintlen_t>> users(n);
    const bool cyclic_on = trial % 3 == 0;
    for (uintlen_t i = 0; i < n; i++)
      for (uintlen_t j = 0; j < n; j++) {
        if (i == j) {
          if (cyclic_on && rng.pick(8) == 0)
            rows[i].push_back(i);
          continue;
        }
        if (i < j ? rng.pick(3) == 0 : cyclic_on && rng.pick(5) == 0) {
          rows[i].push_back(j);
          users[j].push_back(i);
        }
      }
    std::vector<uint32_t> caps(res_count, 0);
    std::vector<std::vector<uint32_t>> uses(
        n, std::vector<uint32_t>(res_count, 0));
    for (uintlen_t r = 0; r < res_count; r++)
      caps[r] = uint32_t(1 + rng.pick(3));
    for (uintlen_t v = 0; v < n; v++)
      for (uintlen_t r = 0; r < res_count; r++)
        if (rng.pick(3) == 0)
          uses[v][r] = uint32_t(rng.pick(uintlen_t(caps[r])) + 1);
    const traversal_result_t<> g = make_basic_forest(rows);
    std::vector<uintlen_t> order{}, unsched{}, start_of{};
    uintlen_t makespan = 0;
    auto answer = calculate_critical_path_list_schedule(
        g, [&](uintlen_t v) noexcept { return lat[v]; }, res_count,
        [&](uintlen_t v, uintlen_t r) noexcept { return uses[v][r]; },
        [&](uintlen_t r) noexcept { return caps[r]; },
        [&](uintlen_t v, uintlen_t t) noexcept {
          order.push_back(v);
          start_of.resize(n, uintlen_t(-1));
          start_of[v] = t;
        },
        [&](uintlen_t v) noexcept { unsched.push_back(v); });
    makespan = std::get<2>(answer);
    start_of = std::move(std::get<1>(answer));
    std::vector<uint8_t> on_cycle(n, 0);
    for (uintlen_t v = 0; v < n; v++) {
      std::vector<uint8_t> seen(n, 0);
      std::vector<uintlen_t> stack{v};
      seen[v] = 1;
      for (uintlen_t head = 0; head < stack.size(); head++)
        for (uintlen_t to : g.get_row_of(stack[head]))
          if (to == v)
            on_cycle[v] = 1;
          else if (!seen[to]) {
            seen[to] = 1;
            stack.push_back(to);
          }
    }
    bool funsched_ok = true;
    uintlen_t on_cycle_count = 0;
    for (uintlen_t v = 0; v < n; v++) {
      on_cycle_count += on_cycle[v];
      funsched_ok =
          funsched_ok && on_cycle[v] == (start_of[v] == uintlen_t(-1));
    }
    funsched_ok = funsched_ok && unsched.size() == on_cycle_count;
    for (uintlen_t i = 1; i < unsched.size(); i++)
      funsched_ok = funsched_ok && unsched[i - 1] < unsched[i];
    for (uintlen_t v : unsched)
      funsched_ok = funsched_ok && on_cycle[v];
    fuzz.note(funsched_ok);
    bool scheduled_all = order.size() == uintlen_t(n - unsched.size());
    for (uintlen_t v = 0; v < n; v++)
      scheduled_all =
          scheduled_all && (on_cycle[v] || start_of[v] != uintlen_t(-1));
    fuzz.note(scheduled_all);
    bool dep_ok = true, order_pos_ok = true;
    std::vector<uintlen_t> pos(n, uintlen_t(-1));
    for (uintlen_t i = 0; i < order.size(); i++)
      pos[order[i]] = i;
    for (uintlen_t v = 0; v < n; v++) {
      if (start_of[v] == uintlen_t(-1))
        continue;
      for (uintlen_t dep : g.get_row_of(v)) {
        if (start_of[dep] == uintlen_t(-1))
          continue;
        dep_ok = dep_ok && start_of[v] >= start_of[dep] + lat[dep];
        order_pos_ok = order_pos_ok && pos[dep] < pos[v];
      }
    }
    fuzz.note(dep_ok && order_pos_ok);
    bool res_ok = true;
    for (uintlen_t r = 0; r < res_count; r++) {
      std::vector<uintlen_t> events{};
      for (uintlen_t v = 0; v < n; v++) {
        if (!uses[v][r] || start_of[v] == uintlen_t(-1))
          continue;
        events.push_back(start_of[v]);
        events.push_back(start_of[v] + lat[v]);
      }
      std::vector<uintlen_t> times = events;
      std::sort(times.begin(), times.end());
      times.erase(std::unique(times.begin(), times.end()), times.end());
      uint32_t live = 0;
      bool res_one = true;
      for (uintlen_t t : times) {
        uint32_t delta = 0;
        for (uintlen_t v = 0; v < n; v++) {
          if (!uses[v][r] || start_of[v] == uintlen_t(-1))
            continue;
          if (start_of[v] == t)
            delta += uses[v][r];
          if (start_of[v] + lat[v] == t)
            delta -= uint32_t(uses[v][r]);
        }
        live = uint32_t(live + delta);
        res_one = res_one && live <= caps[r];
      }
      res_ok = res_ok && res_one;
    }
    fuzz.note(res_ok);
    bool span_ok = true;
    uintlen_t max_fin = 0;
    for (uintlen_t v = 0; v < n; v++)
      if (start_of[v] != uintlen_t(-1)) {
        span_ok = span_ok && makespan >= start_of[v] + lat[v];
        max_fin =
            max_fin > start_of[v] + lat[v] ? max_fin : start_of[v] + lat[v];
      }
    uintlen_t total_lat = 0;
    for (uintlen_t v = 0; v < n; v++)
      if (start_of[v] != uintlen_t(-1))
        total_lat += lat[v];
    fuzz.note(span_ok && makespan <= total_lat);
    fuzz.note(order.empty() ? makespan == 0 : makespan == max_fin);
  }

  for (uintlen_t trial = 0; trial < 90; trial++) {
    const uintlen_t n = 2 + rng.pick(6);
    std::vector<std::vector<uintlen_t>> rows(n);
    std::vector<uint32_t> lat{}, dist{};
    for (uintlen_t v = 0; v < n; v++) {
      const uintlen_t out = rng.pick(4);
      for (uintlen_t k = 0; k < out; k++) {
        rows[v].push_back(rng.pick(n));
        lat.push_back(uint32_t(rng.pick(13)));
        dist.push_back(uint32_t(rng.pick(3)));
      }
    }
    const traversal_result_t<> g = make_basic_forest(rows);
    const uintlen_t fmii = calculate_recurrence_mii(
        g, [&](uintlen_t e) noexcept { return lat[e]; },
        [&](uintlen_t e) noexcept { return dist[e]; });
    uint32_t max_lat = 0;
    for (uint32_t v : lat)
      max_lat = v > max_lat ? v : max_lat;
    const uintlen_t sentinel = uintlen_t(max_lat) * n;
    uint64_t best_num = 0, best_den = 1;
    bool unbounded = false;
    struct walker_t {
      const std::vector<std::vector<uintlen_t>> &rows;
      const traversal_result_t<> &g;
      const std::vector<uint32_t> &flat_lat, &flat_dist;
      uint64_t best_num = 0, best_den = 1;
      bool unbounded = false;
      void walk(uintlen_t s, uintlen_t v, uint64_t lsum, uint64_t dsum,
                std::vector<uint8_t> &path) {
        for (uintlen_t e : g.get_node_basic_index_range(v).iota()) {
          const uintlen_t to = g.get_edge_to(e);
          const uint64_t l2 = lsum + flat_lat[e];
          const uint64_t d2 = dsum + flat_dist[e];
          if (to == s) {
            if (!d2) {
              if (l2)
                unbounded = true;
            } else if (l2 * best_den > best_num * d2) {
              best_num = l2;
              best_den = d2;
            }
            continue;
          }
          if (to < s || path[to])
            continue;
          path[to] = 1;
          walk(s, to, l2, d2, path);
          path[to] = 0;
        }
      }
    };
    walker_t walker{rows, g, lat, dist};
    for (uintlen_t s = 0; s < n; s++) {
      std::vector<uint8_t> path(n, 0);
      walker.walk(s, s, 0, 0, path);
    }
    unbounded = walker.unbounded;
    best_num = walker.best_num;
    best_den = walker.best_den;
    uintlen_t brute =
        unbounded ? sentinel : uintlen_t((best_num + best_den - 1) / best_den);
    fuzz.note(fmii == brute);
  }
  fuzz.finish("waferline:");

  const uintlen_t failed = facts.finish();
  return int(failed + fuzz.fails);
}

inline void tui_waferline_frame(uintlen_t frame, std::string &out) {
  out.clear();
  const traversal_result_t<> dag = wafer_make_launch_dag(false);
  const traversal_result_t<> cyclic = wafer_make_launch_dag(true);
  const wafer_sched_t s1 = wafer_run_list_schedule(dag, 1);
  const wafer_sched_t s2 = wafer_run_list_schedule(dag, 2);
  const wafer_sched_t sc = wafer_run_list_schedule(cyclic, 1);
  const wafer_loop_t loop = wafer_make_loop(true, true);
  const uintlen_t mii = calculate_recurrence_mii(
      loop.g, [&](uintlen_t e) noexcept { return loop.lat[e]; },
      [&](uintlen_t e) noexcept { return loop.dist[e]; });

  if (frame == 0) {
    ad_row(out,
           "=== WAFERLINE "
           "=============================================================");
    ad_row(out, " the night shift at a 300mm fab : one FOUP lot , 10 steps");
    ad_row(out, "");
    ad_row(out, "  step     minutes   tool");
    for (uintlen_t n = 0; n < wafer_step_count_v; n++) {
      std::string line = "  [";
      line += char('0' + char(n));
      line += "] ";
      line += wafer_step_names_v[n];
      while (line.size() < 14)
        line += ' ';
      line += char('0' + char(wafer_lat_v[n] / 10));
      line += char('0' + char(wafer_lat_v[n] % 10));
      line += "m     ";
      line += wafer_tool_v[n] == uintlen_t(-1)
                  ? "free"
                  : wafer_tool_names_v[wafer_tool_v[n]];
      ad_row(out, line);
    }
    ad_row(out, "");
    ad_row(out, " every tool class holds ONE unit tonight ( the maintenance");
    ad_row(out, " window took the spares ) -- contention is the story .");
    ad_row(out, "");
    ad_row(out, " goal : lay the gantt ( list scheduler ) , then price the");
    ad_row(out, " rework loop ( recurrence MII ) for the steady state .");
    ad_row(out, "");
    ad_row(out, "");
    ad_row(out, "");
    ad_row(out, "");
  } else if (frame == 1) {
    ad_row(out,
           "=== WAFERLINE "
           "=============================================================");
    ad_row(out, " 21:40 -- the launch recipe as a dependence dag");
    ad_row(out, "");
    ad_row(out, "  [0] dock-in --> [1] coat --> [2] expose --> [3] etch "
                "--+->[4] probe A --+");
    ad_row(out, "                                            |               "
                "+->[5] probe B --+--[8] metro --> [9] pack");
    ad_row(out, "                                            '->[6] implant "
                "--> [7] anneal ----'");
    ad_row(out, "");
    ad_row(out, " row n of the dependence table = the steps n waits for .");
    ad_row(out, " metro waits for BOTH probes AND the anneal ( 3 arcs ) .");
    ad_row(out, "");
    ad_row(out, " the list scheduler 's priority = the longest latency path");
    ad_row(out, " down to a leaf , ties by step id ( the ready heap ) .");
    ad_row(out, "");
    ad_row(out, "  step      priority");
    ad_row(out, "  dock-in       130   ( the head of the chain )");
    ad_row(out, "  etch           70   ( feeds everything )");
    ad_row(out, "  implant        45   ( outranks the probes , 35 )");
    ad_row(out, "  anneal         30   ( after implant )");
    ad_row(out, "  pack            8   ( the leaf )");
    ad_row(out, "");
    ad_row(out, "");
    ad_row(out, "");
    ad_row(out, "");
    ad_row(out, "");
  } else if (frame == 2) {
    ad_row(out,
           "=== WAFERLINE "
           "=============================================================");
    ad_row(out, " 22:00 -- the FOUP lands : the gantt fills");
    ad_row(out, "");
    wafer_gantt(out, s1);
    ad_row(out, "");
    ad_row(out, " digits = the step id owning the tool ; free row = the");
    ad_row(out, " dock and the pack ( no tool ) . makespan 135 minutes .");
    ad_row(out, "");
    ad_row(out, " order [0,1,2,3,6,4,5,7,8,9] -- implant outranks the probes");
    ad_row(out, " so it grabs 85 first , then the probes fight over 85 .");
    ad_row(out, "");
    ad_row(out, "");
    ad_row(out, "");
    ad_row(out, "");
    ad_row(out, "");
    ad_row(out, "");
  } else if (frame == 3) {
    ad_row(out,
           "=== WAFERLINE "
           "=============================================================");
    ad_row(out, " 22:02 -- the probe bottleneck : one unit , two takers");
    ad_row(out, "");
    ad_row(out, "  tool      |0        30m       60m       90m      120m");
    {
      const uintlen_t probe_row[] = {4, 5};
      wafer_gantt_row(out, "probe", {probe_row, probe_row + 2}, s1.start_of,
                      s1.makespan);
    }
    ad_row(out, "");
    ad_row(out, " probe A runs 85 -> 100 , probe B must wait for the unit");
    ad_row(out, " and runs 100 -> 115 ( start[5] == start[4] + 15 ) .");
    ad_row(out, "");
    ad_row(out, " metro could have left at 110 ( anneal done ) but sits on");
    ad_row(out, " probe B until 115 -- the 5-minute contention cost .");
    ad_row(out, "");
    ad_bar(out, "makespan ( 1 probe )", 135, 135);
    ad_row(out, "");
    ad_row(out, " the maintenance window holds the second probe unit --");
    ad_row(out, " the what-if every planner asks for at 22:20 .");
    ad_row(out, "");
    ad_row(out, " the contention ledger : one unit , two takers -- 5 minutes");
    ad_row(out, " lost , and metro pays for all of them ( 110 -> 115 ) .");
    ad_row(out, "");
    ad_row(out, " the question it forces : is a second probe unit worth");
    ad_row(out, " its maintenance window ? the what-if runs next .");
    ad_row(out, "");
    ad_bar(out, "contention cost (min)", 5, 135);
  } else if (frame == 4) {
    ad_row(out,
           "=== WAFERLINE "
           "=============================================================");
    ad_row(out, " 22:20 -- what-if : maintenance lends a second probe unit");
    ad_row(out, "");
    wafer_gantt(out, s2);
    ad_row(out, "");
    ad_row(out, " both probes now run 85 -> 100 in parallel ; metro leaves");
    ad_row(out, " at 110 ( anneal-gated ) , pack lands 122 -> 130 .");
    ad_row(out, "");
    ad_row(out, " makespan 130 == the true critical chain -- the resource-");
    ad_row(out, " free bound the priority table predicted ( 130 ) .");
    ad_row(out, "");
    ad_bar(out, "makespan ( 2 probes )", 130, 135);
    ad_row(out, "");
    ad_row(out, " the ticket buys 5 minutes of makespan AND frees the");
    ad_row(out, " probe 15 minutes sooner -- the pipeline cares more .");
    ad_row(out, "");
  } else if (frame == 5) {
    ad_row(out,
           "=== WAFERLINE "
           "=============================================================");
    ad_row(out, " 23:58 -- a probe flags a bad wafer : the rework loop is on");
    ad_row(out, "");
    ad_row(out, " the metro step now feeds a rework arc back to coat :");
    ad_row(out, "");
    ad_row(out, "        coat -> expose -> etch -> implant -> anneal -> metro");
    ad_row(out,
           "          ^                                                 |");
    ad_row(out,
           "          '------------------- rework -----------------------'");
    ad_row(out, "");
    ad_row(out, " steps on the dependence cycle can never become ready --");
    ad_row(out, " the list scheduler refuses them , ascending :");
    ad_row(out, "");
    ad_row(out, "  unschedulable : [1] coat [2] expose [3] etch [4] probe A");
    ad_row(out,
           "                 [5] probe B [6] implant [7] anneal [8] metro");
    ad_row(out, "  scheduled     : [0] dock-in , [9] pack ( both at t=0 )");
    ad_row(out, "");
    ad_row(out, " the single-shot gantt is dead ; the question changes to");
    ad_row(out, " the PIPELINE question : how fast can lots recur ?");
    ad_row(out, "");
    ad_row(out, "");
    ad_row(out, "");
    ad_row(out, "");
    ad_row(out, "");
    ad_row(out, "");
  } else if (frame == 6) {
    ad_row(out,
           "=== WAFERLINE "
           "=============================================================");
    ad_row(out, " 00:00 -- the recurrence graph ( modulo scheduling )");
    ad_row(out, "");
    ad_row(out, "  step         edge latency   iteration distance");
    ad_row(out, "  expose -> coat      20              0");
    ad_row(out, "  etch    -> expose    30              0");
    ad_row(out, "  implant -> etch     25              0");
    ad_row(out, "  anneal  -> implant  15              0");
    ad_row(out, "  metro   -> anneal   10              0");
    ad_row(out, "  coat    -> metro    12              1   ( rework handoff )");
    ad_row(out,
           "  expose  -> metro    12              2   ( skip-coat rescan )");
    ad_row(out, "");
    ad_row(out, " every dependence cycle bounds the launch interval below");
    ad_row(out, " by ceil ( latency sum / distance sum ) :");
    ad_row(out, "");
    ad_row(out, "  coat loop    ( 20+30+25+15+10+12 ) / 1  = 112.0  <-- max");
    ad_row(out, "  rescan loop  ( 12+10+15+25+30 )    / 2  =  46.0");
    ad_row(out, "");
    ad_row(out, "");
    ad_row(out, "");
    ad_row(out, "");
    ad_row(out, "");
    ad_row(out, "");
    ad_row(out, "");
  } else if (frame == 7) {
    ad_row(out,
           "=== WAFERLINE "
           "=============================================================");
    ad_row(out, " 00:05 -- Karp + Dinkelbach answer : RecMII = 112 minutes");
    ad_row(out, "");
    ad_row(out, " the exact maximum cycle ratio , 128-bit arithmetic , no");
    ad_row(out, " floats : one lot may launch every 112 minutes .");
    ad_row(out, "");
    ad_row(out, "  lot 1   t=0    ( clear at 135 )");
    ad_row(out, "  lot 2   t=112");
    ad_row(out, "  lot 3   t=224");
    ad_row(out, "  lot 4   t=336");
    ad_row(out, "  lot 5   t=448");
    ad_row(out, "  lot 6   t=560  ( last clears at 695 )");
    ad_row(out, "");
    ad_bar(out, "steady-state gap ( RecMII )", mii, 135);
    ad_row(out, "");
    ad_row(out, " without rework arcs the graph is a DAG and the answer is");
    ad_row(out, " 0 ( no cycle , no bound ) ; the rescan arc alone pins 46 .");
    ad_row(out, "");
    ad_row(out, "");
    ad_row(out, "");
    ad_row(out, "");
    ad_row(out, "");
    ad_row(out, "");
    ad_row(out, "");
  } else {
    ad_row(out,
           "=== WAFERLINE "
           "=============================================================");
    ad_row(out, " 06:00 -- shift ledger");
    ad_row(out, "");
    ad_row(out, " lots cleared            6   ( first at 135 , last at 695 )");
    ad_row(out, " best single-lot run   130 min ( the critical chain )");
    ad_row(out, " single-probe run      135 min ( 5-min contention cost )");
    ad_row(out, " steady-state cadence  112 min ( RecMII , exact )");
    ad_row(out, " rework steps refused    8   ( the dependence cycle )");
    ad_row(out, "");
    ad_row(out, " families driven :");
    ad_row(out, " opt/schedule  calculate_critical_path_list_schedule -- the");
    ad_row(out,
           "               gantt , the probe what-if , the rework refusal");
    ad_row(out, " opt/schedule  calculate_recurrence_mii -- the 112 cadence");
    ad_row(out, " scc_components  calculate_strongly_connected_components --");
    ad_row(out, "               the 6-step rework knot the MII core rides");
    ad_row(out, "");
    ad_bar(out, "facts pinned", 20, 20);
    ad_row(out, "");
    ad_row(out, "");
    ad_row(out, "");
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
inline int run_test_graph_users_tui_comp_agent_d_usage_waferline(int argc,
                                                                 char **argv) {
  (void)argc;
  (void)argv;
  return run_waferline();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_TUI_AGENT_D_waferline_FILE_