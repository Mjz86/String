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
#ifndef MJZ_TUICOMP_usage_rumormill_FILE_
#define MJZ_TUICOMP_usage_rumormill_FILE_
#include "../../../../scc_analysis.hpp"
#include "../../../../scc_components.hpp"
#include "../../../../toposort_acyclic.hpp"
#include "../../../../toposort_scc.hpp"
#include "agent_a_common.hpp"
namespace mjz::graph_ns::test_ns {

inline const std::vector<std::vector<uintlen_t>> &rumormill_rows() noexcept {
  static const std::vector<std::vector<uintlen_t>> rows{
      {1}, /*A*/ {2},  /*B*/ {0, 3}, /*C*/ {4, 5}, /*D*/
      {5}, /*E*/ {6},  /*F*/ {5, 7}, /*G*/ {8},    /*H*/
      {9}, /*I*/ {10}, /*J*/ {9},    /*K*/ {0}};   /*L*/
  return rows;
}

inline const std::array<char, 12> &rumormill_names() noexcept {
  static const std::array<char, 12> names{'A', 'B', 'C', 'D', 'E', 'F',
                                          'G', 'H', 'I', 'J', 'K', 'L'};
  return names;
}

inline std::vector<std::vector<uint8_t>>
rumormill_reach(const std::vector<std::vector<uintlen_t>> &rows) noexcept {
  const uintlen_t n = uintlen_t(rows.size());
  std::vector<std::vector<uint8_t>> reach(n, std::vector<uint8_t>(n, 0));
  for (uintlen_t s{}; s < n; ++s) {
    std::vector<uintlen_t> stack{s};
    reach[s][s] = 1;
    while (!stack.empty()) {
      uintlen_t u = stack.back();
      stack.pop_back();
      for (uintlen_t v : rows[u])
        if (!reach[s][v]) {
          reach[s][v] = 1;
          stack.push_back(v);
        }
    }
  }
  return reach;
}

inline int run_rumormill_fuzz() noexcept {
  lcg_t rng{};
  uintlen_t checks{};
  uintlen_t fails{};
  for (int iter{}; iter < 120; ++iter) {
    const uintlen_t n = uintlen_t(2 + rng.below(8));
    std::vector<std::vector<uintlen_t>> rows(n);
    for (uintlen_t u{}; u < n; ++u) {
      std::vector<uintlen_t> row{};
      for (uintlen_t v{}; v < n; ++v)
        if (u != v && 0 == rng.below(4))
          row.push_back(v);
      std::ranges::sort(row);
      row.erase(std::unique(row.begin(), row.end()), row.end());
      rows[u] = std::move(row);
    }
    traversal_result_t<> g = make_basic_forest(rows);
    auto reach = rumormill_reach(rows);
    uintlen_t class_count{};
    std::vector<uintlen_t> klass(n, uintlen_t(-1));
    for (uintlen_t u{}; u < n; ++u) {
      for (uintlen_t w{}; w <= u; ++w)
        if (reach[u][w] && reach[w][u]) {
          klass[u] = w;
          break;
        }
    }
    std::vector<uintlen_t> dense_of_rep(n, uintlen_t(-1));
    for (uintlen_t u{}; u < n; ++u)
      if (klass[u] == u)
        dense_of_rep[u] = class_count++;
    std::vector<uintlen_t> cls(n, uintlen_t(-1));
    for (uintlen_t u{}; u < n; ++u)
      cls[u] = dense_of_rep[klass[u]];
    auto [sccs, scc_of] = calculate_strongly_connected_components_with_index(g);
    bool partition_ok = (sccs.node_count() == class_count);
    for (uintlen_t u{}; partition_ok && u < n; ++u)
      for (uintlen_t v{}; v < n; ++v)
        if ((scc_of[u] == scc_of[v]) != (klass[u] == klass[v])) {
          partition_ok = false;
          break;
        }
    ++checks;
    fails += !partition_ok;
    std::vector<uintlen_t> class_indeg(class_count, 0);
    std::vector<std::vector<uintlen_t>> class_rows(class_count);
    for (uintlen_t u{}; u < n; ++u)
      for (uintlen_t v : rows[u])
        if (cls[u] != cls[v]) {
          class_rows[cls[u]].push_back(cls[v]);
          ++class_indeg[cls[v]];
        }
    std::vector<uintlen_t> wave(class_count, uintlen_t(-1));
    std::vector<uintlen_t> queue{};
    for (uintlen_t c{}; c < class_count; ++c)
      if (!class_indeg[c])
        queue.push_back(c);
    uintlen_t oracle_waves{};
    for (; !queue.empty(); ++oracle_waves) {
      std::vector<uintlen_t> next{};
      for (uintlen_t c : queue) {
        wave[c] = oracle_waves;
        for (uintlen_t d : class_rows[c])
          if (0 == --class_indeg[d])
            next.push_back(d);
      }
      queue = std::move(next);
    }
    auto [waves_per_node, map_compl, scc_order, lib_waves] =
        calculate_graph_sequenced_components_tuple(sccs, g);
    ++checks;
    fails += !(uintlen_t(lib_waves) == oracle_waves);
    std::vector<uintlen_t> cyclic(class_count, 0);
    for (uintlen_t u{}; u < n; ++u) {
      uintlen_t members{};
      for (uintlen_t v{}; v < n; ++v)
        members += (klass[v] == klass[u]);
      if (1 < members)
        cyclic[cls[u]] = 1;
      for (uintlen_t v : rows[u])
        if (v == u)
          cyclic[cls[u]] = 1;
    }
    std::vector<uint8_t> blocked_class(class_count, 0);
    std::vector<uintlen_t> blocked_stack{};
    for (uintlen_t c{}; c < class_count; ++c)
      if (cyclic[c] && !blocked_class[c]) {
        blocked_class[c] = 1;
        blocked_stack.push_back(c);
        while (!blocked_stack.empty()) {
          uintlen_t d = blocked_stack.back();
          blocked_stack.pop_back();
          for (uintlen_t e : class_rows[d])
            if (!blocked_class[e]) {
              blocked_class[e] = 1;
              blocked_stack.push_back(e);
            }
        }
      }
    std::vector<uint8_t> blocked_oracle(n, 0);
    for (uintlen_t u{}; u < n; ++u)
      blocked_oracle[u] = blocked_class[cls[u]];
    auto [order, wave_count] =
        calculate_acyclic_graph_topological_sort_components(g);
    std::vector<uint8_t> blocked_lib(n, 1);
    std::vector<uintlen_t> pos(n, uintlen_t(-1));
    uintlen_t sorted{};
    for (uintlen_t i{}; i < n; ++i)
      if (order[i] != uintlen_t(-1)) {
        pos[order[i]] = i;
        blocked_lib[order[i]] = 0;
        ++sorted;
      }
    bool blocked_ok = (order.size() == n);
    for (uintlen_t u{}; blocked_ok && u < n; ++u)
      blocked_ok = (blocked_oracle[u] == blocked_lib[u]);
    for (uintlen_t u{}; blocked_ok && u < n; ++u)
      if (pos[u] != uintlen_t(-1))
        for (uintlen_t v : rows[u])
          if (pos[v] != uintlen_t(-1))
            blocked_ok = blocked_ok && pos[u] < pos[v];
    blocked_ok = blocked_ok && (sorted + 0 == n - [&] {
                   uintlen_t b{};
                   for (uintlen_t u{}; u < n; ++u)
                     b += blocked_oracle[u];
                   return b;
                 }());
    ++checks;
    fails += !blocked_ok;
    bool compl_ok = true;
    for (uintlen_t u{}; u < n; ++u)
      compl_ok = compl_ok && (uintlen_t(~uintlen_t(map_compl[u])) == scc_of[u]);
    compl_ok = compl_ok && (sccs.edge_count() == n);
    ++checks;
    fails += !compl_ok;
  }
  std::cout << "rumormill: self-fuzz: " << checks << " checks, " << fails
            << " fails\n";
  return int(fails);
}

inline int run_rumormill() noexcept {
  fact_log_t log{"rumormill"};
  traversal_result_t<> g = make_basic_forest(rumormill_rows());
  auto an = calculate_strongly_connected_components_canon_analysis(g);
  const auto &names = rumormill_names();
  log.eq("the campus has 12 kids and 15 one-way chat links",
         uintlen_t(g.node_count() * 100 + g.edge_count()), uintlen_t(1215));
  log.eq("the scc family finds 8 cliques", an.sccs.node_count(), uintlen_t(8));
  uintlen_t echo{};
  uintlen_t members_total{};
  uintlen_t biggest{};
  uintlen_t singleton_rows{};
  for (uintlen_t c{}; c < an.sccs.node_count(); ++c) {
    echo += an.scc_has_cycle[c];
    uintlen_t sz = uintlen_t(an.sccs.get_row_of(c).size());
    members_total += sz;
    biggest = std::max(biggest, sz);
    singleton_rows += (sz == 1);
  }
  log.eq("exactly 3 cliques are echo chambers (cycles)", echo, uintlen_t(3));
  log.eq("the biggest echo chamber holds 3 kids", biggest, uintlen_t(3));
  log.eq("the 8 cliques partition all 12 kids", members_total, uintlen_t(12));
  log.eq("5 kids gossip alone (singleton cliques)", singleton_rows,
         uintlen_t(5));
  log.eq("A, B and C share one clique",
         uintlen_t((an.scc_indices_of_node[0] == an.scc_indices_of_node[1]) +
                   (an.scc_indices_of_node[1] == an.scc_indices_of_node[2]) +
                   (an.scc_indices_of_node[0] != an.scc_indices_of_node[11])),
         uintlen_t(3));
  log.eq("the condensation carries 8 crossing links",
         an.dag_of_sccs.edge_count(), uintlen_t(8));
  auto dag_waves =
      calculate_acyclic_graph_topological_sort_waves(an.dag_of_sccs);
  auto [dag_order, dag_wave_count] =
      calculate_acyclic_graph_topological_sort_components(an.dag_of_sccs);
  uintlen_t dag_blocked{};
  for (uintlen_t i{}; i < dag_order.size(); ++i)
    dag_blocked += (dag_order[i] == uintlen_t(-1));
  log.eq("the condensation is a DAG: 8 waves, 0 blocked",
         uintlen_t(dag_waves.node_count() * 10 + dag_blocked), uintlen_t(80));
  log.eq("the toposort wave family also counts 8 waves on the condensation",
         dag_wave_count, uintlen_t(8));
  uintlen_t wave_sizes_all_one{};
  for (uintlen_t w{}; w < dag_waves.node_count(); ++w)
    wave_sizes_all_one += (dag_waves.get_row_of(w).size() == 1);
  log.eq("every condensation wave is a lone clique (the E->F bottleneck)",
         wave_sizes_all_one, uintlen_t(8));
  auto [waves_per_node, map_compl, scc_order, seq_waves] =
      calculate_graph_sequenced_components_tuple(an.sccs, g);
  log.eq("the scc-wave family orders the cliques in 8 waves",
         uintlen_t(seq_waves), uintlen_t(8));
  log.eq("L rides wave 1 alone (the rumor starts with L)", waves_per_node[11],
         intlen_t(1));
  log.eq("A, B, C ride wave 2 negated (echo chamber members go negative)",
         uintlen_t(waves_per_node[0] == -2) +
             uintlen_t(waves_per_node[1] == -2) +
             uintlen_t(waves_per_node[2] == -2),
         uintlen_t(3));
  log.eq("D hears it in wave 3", waves_per_node[3], intlen_t(3));
  log.eq("E hears it in wave 4 (after D)", waves_per_node[4], intlen_t(4));
  log.eq("F and G ride wave 5 negated",
         uintlen_t(waves_per_node[5] == -5) +
             uintlen_t(waves_per_node[6] == -5),
         uintlen_t(2));
  log.eq("H rides wave 6 and I wave 7",
         uintlen_t(waves_per_node[7] == 6) + uintlen_t(waves_per_node[8] == 7),
         uintlen_t(2));
  log.eq("J and K ride wave 8 negated",
         uintlen_t(waves_per_node[9] == -8) +
             uintlen_t(waves_per_node[10] == -8),
         uintlen_t(2));
  bool compl_ok = true;
  for (uintlen_t u{}; u < 12; ++u)
    compl_ok = compl_ok && (uintlen_t(~uintlen_t(map_compl[u])) ==
                            an.scc_indices_of_node[u]);
  log.note(compl_ok,
           "the complemented node->clique map decodes to the analysis map");
  auto cmp = an.compare_fn();
  log.note(cmp(11, 3), "the tier order puts L strictly before D");
  log.note(!cmp(3, 11), "the tier order never puts D before L");
  bool downhill = true;
  for (auto &&edge : g.joined_edge_range())
    if (an.scc_indices_of_node[edge.from] != an.scc_indices_of_node[edge.to])
      downhill = downhill && (an.partial_node_order(edge.from) <
                              an.partial_node_order(edge.to));
  log.note(
      downhill,
      "the rumor sweeps downhill: every crossing link drops the tier rank");
  auto [order, wave_count] =
      calculate_acyclic_graph_topological_sort_components(g);
  uintlen_t survivors{};
  uintlen_t blocked{};
  for (uintlen_t i{}; i < order.size(); ++i)
    if (order[i] == uintlen_t(-1))
      ++blocked;
    else
      ++survivors;
  log.eq("on the raw campus only 1 kid escapes the cycle block", survivors,
         uintlen_t(1));
  log.eq("11 kids are blocked by echo chambers downstream", blocked,
         uintlen_t(11));
  log.eq("the cycle-block survivor is L (node 11)",
         uintlen_t(order.empty() ? uintlen_t(-1) : order[0]), uintlen_t(11));
  std::vector<mjz::tuple_t<int, std::string>> ledger{};
  const uintlen_t seq_wave_count = uintlen_t(seq_waves);
  std::vector<std::vector<uintlen_t>> wave_kids(seq_wave_count);
  for (uintlen_t u{}; u < 12; ++u)
    if (waves_per_node[u] < 0)
      wave_kids[uintlen_t(-waves_per_node[u]) - 1].push_back(u);
    else
      wave_kids[uintlen_t(waves_per_node[u]) - 1].push_back(u);
  for (uintlen_t w{}; w < wave_kids.size(); ++w) {
    std::string who{};
    for (uintlen_t u : wave_kids[w])
      who.push_back(names[u]);
    ledger.push_back(mjz::tuple_t<int, std::string>{int(w + 1), who});
  }
  log.eq("the wave ledger has 8 rows", ledger.size(), uintlen_t(8));
  log.eq(
      (std::string("ledger wave 2 is exactly ") + ledger[1].get<1>()).c_str(),
      ledger[1].get<1>(), std::string("ABC"));
  log.eq(
      (std::string("ledger wave 5 is exactly ") + ledger[4].get<1>()).c_str(),
      ledger[4].get<1>(), std::string("FG"));
  log.eq(
      (std::string("ledger wave 8 is exactly ") + ledger[7].get<1>()).c_str(),
      ledger[7].get<1>(), std::string("JK"));
  int fuzz_fails = run_rumormill_fuzz();
  std::cout << "rumormill: " << log.total << " facts, " << log.failed
            << " failed\n";
  return log.failed + fuzz_fails;
}

inline void rumormill_draw_campus(screen_t &scr,
                                  const std::vector<uintlen_t> &wave_stamp,
                                  const std::vector<uintlen_t> &ring) noexcept {
  const std::array<cell_t, 12> pos{
      cell_t{6, 16},  cell_t{16, 10}, cell_t{6, 32}, cell_t{16, 26},
      cell_t{16, 56}, cell_t{16, 42}, cell_t{6, 48}, cell_t{6, 64},
      cell_t{16, 66}, cell_t{16, 74}, cell_t{6, 74}, cell_t{6, 4}};
  const auto &names = rumormill_names();
  scr.draw_route({{6, 5}, {6, 15}}, '>');
  scr.draw_route({{7, 16}, {15, 16}, {15, 11}, {16, 11}}, '<');
  scr.draw_route({{15, 10}, {8, 10}, {8, 32}, {7, 32}}, '^');
  scr.draw_route({{6, 33}, {6, 17}}, '<');
  scr.draw_route({{7, 33}, {15, 33}, {15, 27}, {16, 27}}, '<');
  scr.draw_route({{17, 26}, {18, 26}, {18, 56}, {17, 56}}, '^');
  scr.draw_route({{17, 25}, {17, 41}, {16, 41}}, '>');
  scr.draw_route({{16, 55}, {16, 43}}, '<');
  scr.draw_route({{15, 42}, {8, 42}, {8, 48}, {7, 48}}, '^');
  scr.draw_route({{7, 50}, {17, 50}, {17, 42}}, '^');
  scr.draw_route({{6, 49}, {6, 63}}, '>');
  scr.draw_route({{7, 64}, {16, 64}, {16, 65}}, '>');
  scr.draw_route({{16, 67}, {16, 73}}, '>');
  scr.draw_route({{15, 74}, {7, 74}}, '^');
  scr.draw_route({{7, 75}, {15, 75}, {16, 75}}, '<');
  for (uintlen_t i{}; i < 12; ++i) {
    std::string label{ring[i] ? '(' + std::string(1, names[i]) + ')'
                              : std::string(1, names[i])};
    uintlen_t col = pos[i].c;
    if (ring[i])
      col = pos[i].c ? pos[i].c - 1 : pos[i].c;
    scr.node_label(pos[i].r, col, label);
    if (wave_stamp[i] != uintlen_t(-1)) {
      uintlen_t digit_row = (pos[i].r == 6) ? 5 : 15;
      scr.stamp(digit_row, pos[i].c + 1, char('0' + wave_stamp[i] % 10));
    }
  }
}

inline void tui_rumormill_frame(uintlen_t frame, std::string &out) noexcept {
  frame %= 13;
  screen_t scr{};
  static const std::array<std::string, 13> story{
      "the Millbrook playground: 12 kids, 15 one-way chat links",
      "a rumor is planted at L (the new kid) - hall monitor, trace it!",
      "sweep 1 (Tarjan): A, B, C pass it in a circle - it never dies there",
      "sweep 2: F<->G and J<->K echo it too - 3 echo chambers found",
      "the condensation: 8 cliques, 8 crossing links, a pure DAG",
      "WAVE 1: L is the only kid nobody listens to - the source",
      "WAVE 2: the ABC chamber ignites (members count negative)",
      "WAVE 3: D hears it straight from the chamber",
      "WAVE 4: E gets it next - the E->F bottleneck delays F",
      "WAVE 5: the FG chamber echoes (D and E both fed it)",
      "WAVE 6: H carries it out of the chamber",
      "WAVE 7: I passes it down the last corridor",
      "WAVE 8: the JK chamber closes the cascade - 8 waves, 3 chambers"};
  frame_border(scr, "R U M O R   M I L L -- the playground echo-hunt",
               story[frame]);
  std::vector<uintlen_t> wave_stamp(12, uintlen_t(-1));
  std::vector<uintlen_t> ring(12, 0);
  if (frame == 1)
    ring[11] = 1;
  if (frame == 2)
    ring[0] = ring[1] = ring[2] = 1;
  if (frame == 3)
    ring[5] = ring[6] = ring[9] = ring[10] = 1;
  if (frame >= 5) {
    const uintlen_t shown = frame - 4;
    const std::array<uintlen_t, 12> kid_wave{2, 2, 2, 3, 4, 5,
                                             5, 6, 7, 8, 8, 1};
    for (uintlen_t u{}; u < 12; ++u) {
      if (kid_wave[u] <= shown) {
        wave_stamp[u] = kid_wave[u];
        if (kid_wave[u] == shown)
          ring[u] = 1;
      }
    }
  }
  rumormill_draw_campus(scr, wave_stamp, ring);
  if (frame == 0) {
    frame_status(scr, 20, "A->B->C->A, F<->G, J<->K: the loops keep it alive");
    frame_status(scr, 21,
                 "links: L->A  A->B  B->C  C->A  C->D  D->E  D->F  "
                 "E->F  F->G  G->F  G->H  H->I  I->J  J->K  K->J");
    frame_status(scr, 22,
                 "keys: (x) = kid flagged this frame, digits above/"
                 "below a kid = its wave number");
  } else if (frame <= 4) {
    frame_status(scr, 20,
                 "algorithm: scc_components.hpp + scc_analysis.hpp + "
                 "toposort_acyclic.hpp + toposort_scc.hpp");
    frame_status(scr, 21, "the cliques: {ABC} {D} {E} {FG} {H} {I} {JK} {L}");
    frame_status(scr, 22, "chambers hold 3+2+2 members; 5 kids gossip alone");
  } else {
    frame_status(scr, 20,
                 "wave " + dec_of(frame - 4) +
                     " of 8 lights up "
                     "- the rumor rides the condensation DAG");
    frame_status(scr, 21,
                 "echo members print negative waves: ABC=-2 FG=-5 "
                 "JK=-8 (the sign marks the loop)");
    frame_status(scr, 22,
                 "waves via calculate_graph_sequenced_components_"
                 "tuple(an.sccs, campus)");
  }
  scr.render(out);
}

} // namespace mjz::graph_ns::test_ns

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : int
// run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) with _ being / -- the
// cmake wrapper ( the generated tus/<slug>.cpp ) calls this face over
// this program 's own run entry ( the historical spelling stays ) .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int run_test_graph_users_tui_comp_agent_a_usage_rumormill(int argc,
                                                                 char **argv) {
  (void)argc;
  (void)argv;
  return run_rumormill();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_TUICOMP_usage_rumormill_FILE_
