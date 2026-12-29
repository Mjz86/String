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
#ifndef MJZ_SRC_TUI_AGENT_D_panicfall_FILE_
#define MJZ_SRC_TUI_AGENT_D_panicfall_FILE_
#include "../../../../../byte_str/formatting/format.hpp"
#include "../../../../scc_analysis.hpp"
#include "../../../../scc_components.hpp"
#include "../../../../toposort_scc.hpp"
#include "agent_d_common.hpp"

//
namespace mjz::graph_ns::test_ns {

/* PANICFALL -- the overnight interbank panic . VULCAN ( a hedge fund )
   defaults at 23:00 and burns MERID for 80 ; the burn rule : a bank falls
   the wave after the exposure burned into it tops its capital ( strict >
   ) . the SCC condensation finds the mutual knots ( the MERID+CALDERA+
   DUNMORE clearing ring , the ASPEN+BRIGHT insurers ) that fall together
   , calculate_graph_sequenced_components lays the condensation tiers the
   panic rolls down ( Kahn waves , knots negated ) , and the cascade sim
   walks the waves against the capital ledger . the byte_str formatter
   prints the live HUD lines . */

inline constexpr uintlen_t panic_bank_count_v = 12;
inline constexpr uintlen_t panic_arc_count_v = 14;
inline const char *const panic_bank_names_v[panic_bank_count_v] = {
    "VULCAN", "MERID", "CALDERA", "DUNMORE", "ASPEN",  "BRIGHT",
    "HARBOR", "LUMEN", "ORCHARD", "TITAN",   "WEAVER", "QUILL"};
inline const uint32_t panic_capital_v[panic_bank_count_v] = {
    10, 30, 20, 20, 35, 35, 20, 25, 100, 40, 20, 15};
inline const char *const panic_bank_roles_v[panic_bank_count_v] = {
    "the defaulting fund", "the clearing ring",  "the clearing ring",
    "the clearing ring",   "the mutual insurer", "the mutual insurer",
    "the merchant bank",   "the pension",        "the deposit firewall",
    "the pension",         "the broker",         "the broker"};
inline const uintlen_t panic_arc_from_v[panic_arc_count_v] = {
    0, 1, 1, 1, 2, 2, 3, 3, 4, 5, 5, 6, 7, 10};
inline const uintlen_t panic_arc_to_v[panic_arc_count_v] = {
    1, 2, 4, 8, 3, 6, 1, 7, 5, 4, 9, 9, 10, 11};
inline const uint32_t panic_arc_x_v[panic_arc_count_v] = {
    80, 50, 40, 45, 50, 35, 50, 30, 30, 30, 20, 25, 30, 25};
inline const char *const panic_arc_kind_v[panic_arc_count_v] = {
    "the repo call",     "the clearing ring", "to the insurers",
    "to the firewall",   "the clearing ring", "to the merchant",
    "the clearing ring", "to the pension",    "the mutual hold",
    "the mutual hold",   "to the pension",    "to the pension",
    "to the broker",     "to the broker"};

inline traversal_result_t<> panic_make_net() {
  std::vector<std::vector<uintlen_t>> rows(panic_bank_count_v);
  for (uintlen_t e = 0; e < panic_arc_count_v; e++)
    rows[panic_arc_from_v[e]].push_back(panic_arc_to_v[e]);
  return make_basic_forest(rows);
}

struct panic_run_t {
  std::vector<uint32_t> comp_cap{};
  std::vector<uint32_t> burn{};
  std::vector<uint8_t> down{};
  std::vector<uintlen_t> wave{};
  uintlen_t waves{};
  uintlen_t down_banks{};
};

inline panic_run_t panic_run_cascade(const scc_analysis_t<> &an,
                                     const traversal_result_t<> &g,
                                     const std::vector<uint32_t> &x,
                                     const std::vector<uint32_t> &bank_cap,
                                     const std::vector<uint32_t> &bonus,
                                     uintlen_t seed_node) {
  const uintlen_t n = g.node_count();
  const uintlen_t comp_count = an.sccs.node_count();
  panic_run_t r{};
  r.comp_cap.assign(comp_count, 0);
  r.burn.assign(comp_count, 0);
  r.down.assign(comp_count, 0);
  r.wave.assign(comp_count, 0);
  for (uintlen_t v = 0; v < n; v++)
    r.comp_cap[an.scc_indices_of_node[v]] += bank_cap[v];
  for (uintlen_t c = 0; c < comp_count; c++)
    r.comp_cap[c] += bonus[c];
  std::vector<std::vector<uint32_t>> burn_matrix(
      comp_count, std::vector<uint32_t>(comp_count, 0));
  for (uintlen_t e = 0; e < g.edge_count(); e++) {
    const uintlen_t cu = an.scc_indices_of_node[g.get_edge_from(e)];
    const uintlen_t cv = an.scc_indices_of_node[g.get_edge_to(e)];
    if (cu != cv)
      burn_matrix[cu][cv] += x[e];
  }
  const uintlen_t seed_comp = an.scc_indices_of_node[seed_node];
  r.down[seed_comp] = 1;
  r.wave[seed_comp] = 1;
  r.waves = 1;
  for (bool rolling = true; rolling;) {
    rolling = false;
    std::vector<uintlen_t> hits{};
    for (uintlen_t c = 0; c < comp_count; c++) {
      if (r.down[c])
        continue;
      uint32_t burned = 0;
      for (uintlen_t d = 0; d < comp_count; d++)
        if (r.down[d])
          burned += burn_matrix[d][c];
      if (burned > r.comp_cap[c])
        hits.push_back(c);
    }
    if (!hits.empty()) {
      r.waves++;
      for (uintlen_t c : hits) {
        r.down[c] = 1;
        r.wave[c] = r.waves;
      }
      rolling = true;
    }
  }
  for (uintlen_t v = 0; v < n; v++)
    if (r.down[an.scc_indices_of_node[v]])
      r.down_banks++;
  for (uintlen_t c = 0; c < comp_count; c++)
    for (uintlen_t d = 0; d < comp_count; d++)
      if (r.down[d])
        r.burn[c] += burn_matrix[d][c];
  return r;
}

inline std::string panic_bstr(const auto &s) {
  auto v = s.make_subview(mjz::unsafe_ns::unsafe_v, 0);
  return std::string(v.data(), v.size());
}

inline void panic_add_num(std::string &line, uintlen_t n) {
  char buf[24];
  std::snprintf(buf, sizeof buf, "%llu", (unsigned long long)n);
  line += buf;
}

inline void panic_bank_line(std::string &out, uintlen_t v,
                            const scc_analysis_t<> &an, const panic_run_t &run,
                            uintlen_t now) {
  const uintlen_t c = an.scc_indices_of_node[v];
  std::string line = "  [";
  panic_add_num(line, v);
  line += "] ";
  line += panic_bank_names_v[v];
  while (line.size() < 15)
    line += ' ';
  line += "cap ";
  panic_add_num(line, panic_capital_v[v]);
  while (line.size() < 26)
    line += ' ';
  if (run.down[c] && run.wave[c] <= now) {
    line += "DOWN  wave ";
    panic_add_num(line, run.wave[c]);
  } else {
    line += "HOLDS";
  }
  ad_row(out, line);
}

inline int run_panicfall() {
  ad_facts_t facts{"panicfall"};
  const traversal_result_t<> g = panic_make_net();
  const std::vector<uint32_t> x(panic_arc_x_v,
                                panic_arc_x_v + panic_arc_count_v);
  const std::vector<uint32_t> cap(panic_capital_v,
                                  panic_capital_v + panic_bank_count_v);
  const std::vector<uint32_t> no_bonus(panic_bank_count_v, 0);

  facts.check_val("the exposure web owns 12 banks", g.node_count(), 12);
  facts.check_val("wired by 14 exposure arcs", g.edge_count(), 14);
  facts.check("the exposure table is a clean graph (is_graph)", g.is_graph());
  facts.check_val("VULCAN's default points at exactly one bank",
                  uintlen_t(g.get_row_of(0).size()), 1);
  facts.check_val("ORCHARD's book holds no outgoing exposure",
                  uintlen_t(g.get_row_of(8).size()), 0);

  const scc_analysis_t<> an =
      calculate_strongly_connected_components_canon_analysis(g);
  const uintlen_t c_ring = an.scc_indices_of_node[1];
  const uintlen_t c_ins = an.scc_indices_of_node[4];
  const uintlen_t c_orch = an.scc_indices_of_node[8];
  const uintlen_t c_titan = an.scc_indices_of_node[9];
  facts.check_val("the condensation owns 9 components", an.sccs.node_count(),
                  9);
  facts.check_val("the condensation keeps all 9 crossing arcs",
                  an.dag_of_sccs.edge_count(), 9);
  {
    std::vector<uintlen_t> members(an.sccs.get_row_of(c_ring).begin(),
                                   an.sccs.get_row_of(c_ring).end());
    std::sort(members.begin(), members.end());
    bool ring_ok = members.size() == 3 && members[0] == 1 && members[1] == 2 &&
                   members[2] == 3;
    facts.check("the clearing ring MERID+CALDERA+DUNMORE is ONE knot", ring_ok);
    std::vector<uintlen_t> ins(an.sccs.get_row_of(c_ins).begin(),
                               an.sccs.get_row_of(c_ins).end());
    std::sort(ins.begin(), ins.end());
    facts.check("the insurers ASPEN+BRIGHT share one knot",
                ins.size() == 2 && ins[0] == 4 && ins[1] == 5);
  }
  {
    uintlen_t flagged = 0;
    for (uintlen_t c = 0; c < an.sccs.node_count(); c++)
      flagged += an.scc_has_cycle[c] ? 1u : 0u;
    facts.check_val("exactly two components carry the cycle bit", flagged, 2);
    facts.check("the ring's bit and the insurers' bit are the two",
                an.scc_has_cycle[c_ring] && an.scc_has_cycle[c_ins] &&
                    !an.scc_has_cycle[c_orch]);
  }
  {
    const auto row = an.dag_of_sccs.get_row_of(c_ring);
    std::vector<uintlen_t> succ(row.begin(), row.end());
    bool canon_ok = succ.size() == 4;
    for (uintlen_t i = 0; canon_ok && i < succ.size(); i++) {
      canon_ok = succ[i] != c_ring;
      if (i)
        canon_ok = canon_ok && succ[i - 1] < succ[i];
    }
    facts.check(
        "the ring's condensation row lists 4 sorted distinct successors",
        canon_ok);
    facts.check_val(
        "the insurers' condensation row lists exactly one successor",
        uintlen_t(an.dag_of_sccs.get_row_of(c_ins).size()), 1);
  }

  auto [seq, tiers] = calculate_graph_sequenced_components(
      calculate_strongly_connected_components(g), g);
  facts.check_val("the wave arena owns 2n+s = 33 words", uintlen_t(seq.size()),
                  33);
  facts.check_val("the condensation lays 5 tiers", uintlen_t(tiers), 5);
  facts.check_val("VULCAN rides tier 1 alone", uintlen_t(seq[0]), 1);
  facts.check_val("the ring rides tier 2 together (the negated knot mark)",
                  uintlen_t(seq[1] == -2 && seq[2] == -2 && seq[3] == -2), 1);
  facts.check_val("the insurers ride tier 3 (the second negated knot)",
                  uintlen_t(seq[4] == -3 && seq[5] == -3), 1);
  facts.check_val("HARBOR, LUMEN and ORCHARD share positive tier 3",
                  uintlen_t(seq[6] == 3 && seq[7] == 3 && seq[8] == 3), 1);
  facts.check_val("TITAN and WEAVER share tier 4",
                  uintlen_t(seq[9] == 4 && seq[10] == 4), 1);
  facts.check_val("QUILL alone rides tier 5", uintlen_t(seq[11]), 5);
  {
    bool climb = true;
    bool knots_tie = true;
    for (uintlen_t e = 0; e < g.edge_count(); e++) {
      const uintlen_t cu = an.scc_indices_of_node[g.get_edge_from(e)];
      const uintlen_t cv = an.scc_indices_of_node[g.get_edge_to(e)];
      const int64_t fu = seq[g.get_edge_from(e)];
      const int64_t fv = seq[g.get_edge_to(e)];
      const uintlen_t au = uintlen_t(fu < 0 ? -fu : fu);
      const uintlen_t av = uintlen_t(fv < 0 ? -fv : fv);
      if (cu == cv)
        climb = climb && au == av;
      else
        climb = climb && av > au;
    }
    for (uintlen_t v = 0; v < 12; v++)
      knots_tie = knots_tie &&
                  (an.sccs.get_row_of(an.scc_indices_of_node[v]).size() < 2 ||
                   seq[v] < 0);
    facts.check("crossing arcs climb a tier, knot-internal arcs tie", climb);
    facts.check("only multi-member knots ride the negated mark", knots_tie);
    std::vector<uint8_t> used(size_t(tiers) + 1, 0);
    for (uintlen_t v = 0; v < 12; v++) {
      const int64_t w = seq[v];
      used[w < 0 ? uintlen_t(-w) : uintlen_t(w)] = 1;
    }
    bool all_used = true;
    for (uintlen_t t = 1; t <= uintlen_t(tiers); t++)
      all_used = all_used && used[t];
    facts.check("every tier 1..5 is populated", all_used);
  }
  facts.check("the tier comparator puts VULCAN before MERID",
              an.compare_fn()(0, 1) && !an.compare_fn()(1, 0));
  facts.check("and MERID before TITAN (the panic runs downhill)",
              an.compare_fn()(1, 9) && !an.compare_fn()(9, 1));
  facts.check("the knot members tie under the comparator",
              an.three_way_compare_order(1, 2) ==
                  std::partial_ordering::equivalent);
  facts.check_val("VULCAN's flipped rank is 0 (the head of the partial order)",
                  an.partial_node_order(0), 0);
  {
    bool unique_head = true;
    for (uintlen_t v = 1; v < 12; v++)
      unique_head = unique_head && an.partial_node_order(v) != 0;
    facts.check("and no other bank shares the head rank", unique_head);
  }

  const panic_run_t run = panic_run_cascade(an, g, x, cap, no_bonus, 0);
  facts.check_val("8 banks fall in the night", run.down_banks, 8);
  facts.check_val("VULCAN's comp falls at wave 1",
                  run.wave[an.scc_indices_of_node[0]], 1);
  facts.check_val("the whole ring falls together at wave 2",
                  run.wave[c_ring] * (run.down[c_ring] ? 1u : 0u), 2);
  facts.check_val("HARBOR and LUMEN fall at wave 3",
                  uintlen_t(run.wave[an.scc_indices_of_node[6]] == 3 &&
                            run.wave[an.scc_indices_of_node[7]] == 3),
                  1);
  facts.check_val("WEAVER at wave 4, QUILL at wave 5",
                  uintlen_t(run.wave[an.scc_indices_of_node[10]] == 4 &&
                            run.wave[an.scc_indices_of_node[11]] == 5),
                  1);
  facts.check_val("the panic runs 5 waves (as many as the tiers)", run.waves,
                  5);
  {
    bool tier_track = true;
    uint32_t burned = 0;
    for (uintlen_t v = 0; v < 12; v++) {
      const uintlen_t c = an.scc_indices_of_node[v];
      const int64_t w = seq[v];
      const uintlen_t tier = uintlen_t(w < 0 ? -w : w);
      if (run.down[c])
        tier_track = tier_track && run.wave[c] == tier;
    }
    for (uintlen_t e = 0; e < g.edge_count(); e++) {
      const uintlen_t cu = an.scc_indices_of_node[g.get_edge_from(e)];
      const uintlen_t cv = an.scc_indices_of_node[g.get_edge_to(e)];
      if (run.down[cu] && run.down[cv] && cu != cv)
        burned += x[e];
    }
    facts.check("every fallen bank's panic wave equals its condensation tier",
                tier_track);
    facts.check_val("the night burns 200 exposure among the fallen", burned,
                    200);
  }
  facts.check_val("the insurers hold: the 40 burn never tops the 70 capital",
                  uintlen_t(!run.down[c_ins] && run.burn[c_ins] == 40 &&
                            run.comp_cap[c_ins] == 70),
                  1);
  facts.check_val("ORCHARD's firewall absorbs the 45 burn",
                  uintlen_t(!run.down[c_orch] && run.burn[c_orch] == 45), 1);
  facts.check_val("TITAN holds the 25 burn (45 would fell it)",
                  uintlen_t(!run.down[c_titan] && run.burn[c_titan] == 25), 1);

  {
    std::vector<uint32_t> bonus(panic_bank_count_v, 0);
    bonus[c_ring] = 25;
    const panic_run_t facility = panic_run_cascade(an, g, x, cap, bonus, 0);
    facts.check_val("the 02:00 facility (+25 ring capital) caps the night at 1",
                    facility.down_banks, 1);
    facts.check("the ring holds at 80 <= 95 and the panic never starts",
                !facility.down[c_ring] && facility.waves == 1);
  }
  {
    std::vector<uint32_t> thin = cap;
    thin[4] = 15;
    thin[5] = 15;
    const panic_run_t autumn = panic_run_cascade(an, g, x, thin, no_bonus, 0);
    facts.check_val("the thin-insurer autumn fells 11 of 12", autumn.down_banks,
                    11);
    facts.check_val("TITAN falls at wave 4 ( 25+20 = 45 > 40 )",
                    autumn.wave[c_titan], 4);
    facts.check("ORCHARD stands alone ( the 45 burn vs capital 100 )",
                !autumn.down[c_orch]);
    uint32_t burned = 0;
    for (uintlen_t e = 0; e < g.edge_count(); e++) {
      const uintlen_t cu = an.scc_indices_of_node[g.get_edge_from(e)];
      const uintlen_t cv = an.scc_indices_of_node[g.get_edge_to(e)];
      if (autumn.down[cu] && autumn.down[cv] && cu != cv)
        burned += x[e];
    }
    facts.check_val("the autumn burns 285 exposure of the 455 on the books",
                    burned, 285);
  }

  ad_fuzz_t fuzz;
  ad_rng_t rng;
  for (uintlen_t trial = 0; trial < 130; trial++) {
    const uintlen_t n = 3 + rng.pick(7);
    const bool cyclic_on = trial % 3 == 0;
    std::vector<std::vector<uintlen_t>> rows(n);
    std::vector<uint32_t> x2{};
    for (uintlen_t v = 0; v < n; v++) {
      for (uintlen_t w = 0; w < n; w++) {
        if (v == w) {
          if (cyclic_on && rng.pick(9) == 0) {
            rows[v].push_back(v);
            // the self-loop arc carries its own exposure -- the x table
            // must cover EVERY edge ( the cascade walks edge_count )
            x2.push_back(uint32_t(1 + rng.pick(9)));
          }
          continue;
        }
        if (v < w ? rng.pick(3) == 0 : cyclic_on && rng.pick(5) == 0) {
          rows[v].push_back(w);
          x2.push_back(uint32_t(1 + rng.pick(9)));
        }
      }
    }
    std::vector<uint32_t> caps(n, 0);
    for (auto &c : caps)
      c = uint32_t(1 + rng.pick(60));
    const traversal_result_t<> fg = make_basic_forest(rows);
    const scc_analysis_t<> fa =
        calculate_strongly_connected_components_canon_analysis(fg);
    const auto fseq_pair = calculate_graph_sequenced_components(
        calculate_strongly_connected_components(fg), fg);
    const std::vector<intlen_t> &fseq = fseq_pair.first;
    const intlen_t fwaves = fseq_pair.second;
    std::vector<std::vector<uint8_t>> reach(n, std::vector<uint8_t>(n, 0));
    for (uintlen_t s = 0; s < n; s++) {
      std::vector<uintlen_t> queue{s};
      reach[s][s] = 1;
      for (uintlen_t head = 0; head < queue.size(); head++) {
        const uintlen_t v = queue[head];
        for (uintlen_t to : fg.get_row_of(v))
          if (!reach[s][to]) {
            reach[s][to] = 1;
            queue.push_back(to);
          }
      }
    }
    bool same_comp_ok = true;
    for (uintlen_t u = 0; u < n; u++)
      for (uintlen_t v = 0; v < n; v++)
        same_comp_ok =
            same_comp_ok &&
            ((reach[u][v] && reach[v][u]) ==
             (fa.scc_indices_of_node[u] == fa.scc_indices_of_node[v]));
    fuzz.note(same_comp_ok);
    std::vector<uintlen_t> comp_size(fa.sccs.node_count(), 0);
    for (uintlen_t v = 0; v < n; v++)
      comp_size[fa.scc_indices_of_node[v]]++;
    bool neg_ok = true, tie_ok = true, climb_ok = true;
    uintlen_t max_tier = 0;
    std::vector<uint8_t> used(uintlen_t(fwaves) + 1, 0);
    for (uintlen_t v = 0; v < n; v++) {
      const int64_t w = fseq[v];
      const uintlen_t tier = uintlen_t(w < 0 ? -w : w);
      max_tier = max_tier > tier ? max_tier : tier;
      used[tier] = 1;
      const bool self_loop =
          reach[v][v] &&
          std::find(rows[v].begin(), rows[v].end(), v) != rows[v].end();
      neg_ok =
          neg_ok &&
          ((w < 0) == (comp_size[fa.scc_indices_of_node[v]] > 1 || self_loop));
      tie_ok = tie_ok &&
               fseq[v] ==
                   fseq[*fa.sccs.get_row_of(fa.scc_indices_of_node[v]).begin()];
    }
    for (uintlen_t v = 0; v < n; v++)
      for (uintlen_t to : fg.get_row_of(v))
        climb_ok = climb_ok && (fseq[v] == fseq[to] ||
                                (fseq[v] < 0 ? -fseq[v] : fseq[v]) <
                                    (fseq[to] < 0 ? -fseq[to] : fseq[to]));
    bool all_used = fwaves > 0;
    for (uintlen_t t = 1; t <= uintlen_t(fwaves); t++)
      all_used = all_used && used[t];
    fuzz.note(neg_ok);
    fuzz.note(tie_ok);
    fuzz.note(climb_ok);
    fuzz.note(max_tier == uintlen_t(fwaves));
    fuzz.note(all_used);
    const uintlen_t seed = rng.pick(n);
    const panic_run_t base = panic_run_cascade(
        fa, fg, x2, caps, std::vector<uint32_t>(fa.sccs.node_count(), 0), seed);
    bool seed_ok = base.down[fa.scc_indices_of_node[seed]] == 1;
    bool root_ok = true;
    bool quiet_ok = true;
    bool wave_ok = true;
    for (uintlen_t c = 0; c < fa.sccs.node_count(); c++) {
      if (base.down[c] && c != fa.scc_indices_of_node[seed])
        root_ok = root_ok && base.burn[c] > 0;
      if (!base.down[c])
        quiet_ok = quiet_ok && base.burn[c] <= base.comp_cap[c];
      if (base.down[c]) {
        const uintlen_t member = *fa.sccs.get_row_of(c).begin();
        const int64_t w = fseq[member];
        wave_ok = wave_ok && base.wave[c] <= uintlen_t(w < 0 ? -w : w);
      }
    }
    fuzz.note(seed_ok && root_ok && quiet_ok);
    fuzz.note(wave_ok);
    std::vector<uint32_t> bonus(fa.sccs.node_count(), 0);
    bonus[rng.pick(bonus.size())] = uint32_t(1 + rng.pick(40));
    const panic_run_t padded = panic_run_cascade(fa, fg, x2, caps, bonus, seed);
    fuzz.note(padded.down_banks <= base.down_banks);
  }
  fuzz.finish("panicfall:");

  const uintlen_t failed = facts.finish();
  return int(failed + fuzz.fails);
}

inline void tui_panicfall_frame(uintlen_t frame, std::string &out) {
  out.clear();
  const traversal_result_t<> g = panic_make_net();
  const std::vector<uint32_t> x(panic_arc_x_v,
                                panic_arc_x_v + panic_arc_count_v);
  const std::vector<uint32_t> cap(panic_capital_v,
                                  panic_capital_v + panic_bank_count_v);
  const scc_analysis_t<> an =
      calculate_strongly_connected_components_canon_analysis(g);
  auto [seq, tiers] = calculate_graph_sequenced_components(
      calculate_strongly_connected_components(g), g);
  const panic_run_t run = panic_run_cascade(
      an, g, x, cap, std::vector<uint32_t>(an.sccs.node_count(), 0), 0);
  const uintlen_t c_ring = an.scc_indices_of_node[1];
  const uintlen_t c_ins = an.scc_indices_of_node[4];
  const uintlen_t c_orch = an.scc_indices_of_node[8];
  const uintlen_t c_titan = an.scc_indices_of_node[9];

  if (frame == 0) {
    ad_row(out,
           "=== PANICFALL "
           "=============================================================");
    ad_row(out, " the overnight interbank panic : 12 banks, 14 exposure arcs");
    for (uintlen_t v = 0; v < panic_bank_count_v; v++) {
      std::string line = "  [";
      panic_add_num(line, v);
      line += "] ";
      line += panic_bank_names_v[v];
      while (line.size() < 16)
        line += ' ';
      line += "cap ";
      panic_add_num(line, panic_capital_v[v]);
      while (line.size() < 26)
        line += ' ';
      line += panic_bank_roles_v[v];
      ad_row(out, line);
    }
    ad_row(out, "");
    ad_row(out, " the burn rule : a bank falls the wave after the exposure");
    ad_row(out, " burned into it tops its capital ( strict > ) .");
    ad_row(out, "");
    ad_row(out, "");
    ad_row(out, "");
    ad_row(out, "");
    ad_row(out, "");
    ad_row(out, "");
    ad_row(out, "");
  } else if (frame == 1) {
    ad_row(out,
           "=== PANICFALL "
           "=============================================================");
    ad_row(out, " 23:00 -- who burns whom ( the exposure web )");
    ad_row(out, "  arc   from       to         exposure");
    for (uintlen_t e = 0; e < panic_arc_count_v; e++) {
      std::string line = "  e";
      panic_add_num(line, e);
      while (line.size() < 7)
        line += ' ';
      line += panic_bank_names_v[panic_arc_from_v[e]];
      while (line.size() < 17)
        line += ' ';
      line += panic_bank_names_v[panic_arc_to_v[e]];
      while (line.size() < 29)
        line += ' ';
      panic_add_num(line, panic_arc_x_v[e]);
      while (line.size() < 37)
        line += ' ';
      line += panic_arc_kind_v[e];
      ad_row(out, line);
    }
    ad_row(out, "");
    ad_row(out, " the ring arcs ( e1 e4 e6 ) each burn 50 : one member's fall");
    ad_row(out, " is the next member's knock . nothing points at VULCAN .");
    ad_row(out, "");
    ad_row(out, "");
    ad_row(out, "");
    ad_row(out, "");
  } else if (frame == 2) {
    ad_row(out,
           "=== PANICFALL "
           "=============================================================");
    ad_row(out, " 23:05 -- the mutual-exposure scan ( the condensation )");
    ad_row(out, " the SCC kernels fold the web into 9 components :");
    ad_row(out, "");
    ad_row(out, "  the clearing ring   MERID + CALDERA + DUNMORE   ONE knot");
    ad_row(out, "  the insurers        ASPEN + BRIGHT             ONE knot");
    ad_row(out, "  seven singletons    VULCAN HARBOR LUMEN ORCHARD");
    ad_row(out, "                      TITAN WEAVER QUILL");
    ad_row(out, "");
    ad_row(out,
           " a knot falls together : every member's burn lands inside the");
    ad_row(out, " knot , so the knot shares one capital pool and one fate .");
    ad_row(out, "");
    ad_row(out, " the condensation keeps all 9 crossing arcs ( 14 on the");
    ad_row(out, " books minus the 5 inside the two knots ) .");
    ad_row(out, "");
    ad_row(out, "");
    ad_row(out, "");
    ad_row(out, "");
    ad_row(out, "");
    ad_row(out, "");
    ad_row(out, "");
    ad_row(out, "");
    ad_row(out, "");
    ad_row(out, "");
  } else if (frame == 3) {
    ad_row(out,
           "=== PANICFALL "
           "=============================================================");
    ad_row(out, " 23:10 -- the tiers ( Kahn waves over the condensation )");
    ad_row(out, "");
    ad_row(out, "  tier 1 : VULCAN                    ( positive mark )");
    ad_row(out, "  tier 2 : the ring                  ( negated : a knot )");
    ad_row(out, "  tier 3 : the insurers ( knot )  HARBOR  LUMEN  ORCHARD");
    ad_row(out, "  tier 4 : TITAN  WEAVER");
    ad_row(out, "  tier 5 : QUILL");
    ad_row(out, "");
    ad_row(out, " every crossing arc climbs a tier -- the panic can only run");
    ad_row(out, " downhill . the negated marks are the lib's own knot flags");
    ad_row(out, " ( a multi-member component rides -tier ) .");
    ad_row(out, "");
    ad_row(out, "");
    ad_row(out, "");
    ad_row(out, "");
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
           "=== PANICFALL "
           "=============================================================");
    ad_row(out, " 23:00 -- wave 1 : VULCAN defaults ( the external shock )");
    auto hud = mjz::bstr_ns::format_ns::format(
        mjz::bstr_ns::format_ns::fmt_litteral_ns::operator_fmt<
            version_t{},
            "  HUD : wave {} of {} : {} of {} banks down, {} exposure lit">(),
        uintlen_t(1), uintlen_t(tiers), uintlen_t(1), uintlen_t(12),
        uint32_t(80));
    ad_row(out, panic_bstr(hud));
    ad_row(out, "");
    ad_row(out, " the 80 repo call lands on MERID -- inside the ring knot ,");
    ad_row(out, " so the whole knot's 70 capital pool faces it :");
    ad_bar(out, "ring burn", 80, 100, '>');
    ad_bar(out, "ring capital", 70, 100, '=');
    ad_row(out, "");
    ad_row(out, " 80 > 70 : the rule fires the moment the wave clock ticks .");
    ad_row(out, "");
    for (uintlen_t v = 0; v < 6; v++)
      panic_bank_line(out, v, an, run, 1);
    ad_row(out, "");
    ad_row(out, "");
    ad_row(out, "");
    ad_row(out, "");
    ad_row(out, "");
    ad_row(out, "");
    ad_row(out, "");
  } else if (frame == 5) {
    ad_row(out,
           "=== PANICFALL "
           "=============================================================");
    ad_row(out, " 23:40 -- wave 2 : the clearing ring falls together");
    auto hud = mjz::bstr_ns::format_ns::format(
        mjz::bstr_ns::format_ns::fmt_litteral_ns::operator_fmt<
            version_t{},
            "  HUD : wave {} of {} : {} of {} banks down, {} exposure lit">(),
        uintlen_t(2), uintlen_t(tiers), uintlen_t(4), uintlen_t(12),
        uint32_t(80));
    ad_row(out, panic_bstr(hud));
    ad_row(out, "");
    ad_row(out, "        +---------------------------------------------+");
    ad_row(out, "        |  MERID  --50-->  CALDERA  --50-->  DUNMORE  |");
    ad_row(out, "        |     '^                                      |");
    ad_row(out, "        |     '-------------50----------------------' |");
    ad_row(out, "        +---------------------------------------------+");
    ad_row(out, "");
    ad_row(out, " three banks , one knot , one wave ( wave 2 ) -- the knot");
    ad_row(out, " mechanic the SCC kernel pins . the insurers and the");
    ad_row(out, " firewall all watch the ring burn from tier 3 .");
    ad_row(out, "");
    for (uintlen_t v = 0; v < 6; v++)
      panic_bank_line(out, v, an, run, 2);
    ad_row(out, "");
    ad_row(out, "");
    ad_row(out, "");
    ad_row(out, "");
  } else if (frame == 6) {
    ad_row(out,
           "=== PANICFALL "
           "=============================================================");
    ad_row(out, " 00:30 -- wave 3 : the merchant and the pension fall");
    auto hud = mjz::bstr_ns::format_ns::format(
        mjz::bstr_ns::format_ns::fmt_litteral_ns::operator_fmt<
            version_t{},
            "  HUD : wave {} of {} : {} of {} banks down, {} exposure lit">(),
        uintlen_t(3), uintlen_t(tiers), uintlen_t(6), uintlen_t(12),
        uint32_t(145));
    ad_row(out, panic_bstr(hud));
    ad_row(out, "");
    ad_row(out,
           " HARBOR : 35 burn > 20 capital   LUMEN : 30 > 25   ( both fall )");
    ad_bar(out, "insurers burn", run.burn[c_ins], 100, '>');
    ad_bar(out, "insurers capital", run.comp_cap[c_ins], 100, '=');
    ad_bar(out, "ORCHARD burn", run.burn[c_orch], 100, '>');
    ad_bar(out, "ORCHARD capital", run.comp_cap[c_orch], 100, '=');
    ad_row(out, "");
    ad_row(out, " the insurers hold 40 <= 70 . ORCHARD's 100 capital absorbs");
    ad_row(out, " its 45 burn -- the deposit firewall is doing its job .");
    for (uintlen_t v = 6; v < 12; v++)
      panic_bank_line(out, v, an, run, 3);
    ad_row(out, "");
    ad_row(out, "");
    ad_row(out, "");
    ad_row(out, "");
    ad_row(out, "");
    ad_row(out, "");
  } else if (frame == 7) {
    ad_row(out,
           "=== PANICFALL "
           "=============================================================");
    ad_row(out, " 01:10 -- waves 4 and 5 : the brokers fall, TITAN holds");
    auto hud = mjz::bstr_ns::format_ns::format(
        mjz::bstr_ns::format_ns::fmt_litteral_ns::operator_fmt<
            version_t{},
            "  HUD : wave {} of {} : {} of {} banks down, {} exposure lit">(),
        uintlen_t(5), uintlen_t(tiers), uintlen_t(8), uintlen_t(12),
        uint32_t(200));
    ad_row(out, panic_bstr(hud));
    ad_row(out, "");
    ad_row(out,
           " WEAVER : 30 burn > 20 capital   QUILL : 25 > 15   ( both fall )");
    ad_bar(out, "TITAN burn", run.burn[c_titan], 100, '>');
    ad_bar(out, "TITAN capital", run.comp_cap[c_titan], 100, '=');
    ad_row(out, "");
    ad_row(out, " TITAN holds 25 <= 40 -- the insurers' survival ( 40 <= 70 )");
    ad_row(out, " kept the second 20 burn off it . the panic runs out of");
    ad_row(out, " kindling at wave 5 : nothing standing is over-burned .");
    for (uintlen_t v = 6; v < 12; v++)
      panic_bank_line(out, v, an, run, 5);
    ad_row(out, "");
    ad_row(out, "");
    ad_row(out, "");
    ad_row(out, "");
    ad_row(out, "");
    ad_row(out, "");
    ad_row(out, "");
  } else if (frame == 8) {
    ad_row(out,
           "=== PANICFALL "
           "=============================================================");
    ad_row(out, " 03:00 -- the survivors' ledger");
    ad_row(out, "");
    ad_row(out, "  ASPEN+BRIGHT   insurers   burn  40 of capital  70   HELD");
    ad_row(out, "  ORCHARD        deposits   burn  45 of capital 100   HELD");
    ad_row(out, "  TITAN          pension     burn  25 of capital  40   HELD");
    ad_row(out, "");
    ad_row(out,
           "  fallen : VULCAN, the ring ( 3 ), HARBOR, LUMEN, WEAVER, QUILL");
    ad_row(out, "  8 down , 4 standing , 200 of 455 exposure burned .");
    ad_row(out, "");
    ad_row(out, " every fallen bank's panic wave equaled its condensation");
    ad_row(out, " tier -- the knot pins the wave clock the burn rule rides .");
    ad_row(out, "");
    ad_bar(out, "banks fallen", 8, 12);
    ad_bar(out, "banks standing", 4, 12);
    ad_row(out, "");
    ad_row(out, "");
    ad_row(out, "");
    ad_row(out, "");
    ad_row(out, "");
    ad_row(out, "");
    ad_row(out, "");
    ad_row(out, "");
    ad_row(out, "");
  } else if (frame == 9) {
    ad_row(out,
           "=== PANICFALL "
           "=============================================================");
    ad_row(out, " what-if -- the 02:00 facility : +25 to the ring's pool");
    ad_row(out, "");
    std::vector<uint32_t> bonus(an.sccs.node_count(), 0);
    bonus[c_ring] = 25;
    const panic_run_t facility = panic_run_cascade(an, g, x, cap, bonus, 0);
    ad_row(out, " the ring pool : 70 + 25 = 95 against the same 80 burn :");
    ad_bar(out, "ring burn", 80, 100, '>');
    ad_bar(out, "ring capital + facility", facility.comp_cap[c_ring], 100, '=');
    ad_row(out, "");
    auto hud = mjz::bstr_ns::format_ns::format(
        mjz::bstr_ns::format_ns::fmt_litteral_ns::operator_fmt<
            version_t{},
            "  HUD : the facility night : {} of {} banks down, {} waves">(),
        facility.down_banks, uintlen_t(12), facility.waves);
    ad_row(out, panic_bstr(hud));
    ad_row(out, "");
    ad_row(out, " 80 <= 95 : the ring holds , the panic never starts , and");
    ad_row(out, " every downstream bank wakes up never having burned .");
    ad_row(out, " one intervention , eleven banks , 375 exposure unlit .");
    ad_row(out, "");
    ad_row(out, "");
    ad_row(out, "");
    ad_row(out, "");
    ad_row(out, "");
    ad_row(out, "");
    ad_row(out, "");
    ad_row(out, "");
    ad_row(out, "");
    ad_row(out, "");
    ad_row(out, "");
    ad_row(out, "");
  } else if (frame == 10) {
    ad_row(out,
           "=== PANICFALL "
           "=============================================================");
    ad_row(out, " the autumn variant -- the insurers run thin ( 15 + 15 )");
    ad_row(out, "");
    std::vector<uint32_t> thin = cap;
    thin[4] = 15;
    thin[5] = 15;
    const panic_run_t autumn = panic_run_cascade(
        an, g, x, thin, std::vector<uint32_t>(an.sccs.node_count(), 0), 0);
    ad_bar(out, "insurers burn", autumn.burn[c_ins], 100, '>');
    ad_bar(out, "insurers capital", autumn.comp_cap[c_ins], 100, '=');
    ad_row(out, "");
    ad_row(out,
           " 40 > 30 : the knot falls at wave 3 -- and TITAN's 40 capital");
    ad_row(out, " now faces 45 ( 25 from HARBOR + 20 from BRIGHT ) : wave 4 .");
    ad_row(out, "");
    ad_row(out, " eleven of twelve fall . only ORCHARD stands -- the deposit");
    ad_row(out, " firewall was the system's last wall all along .");
    ad_row(out, "");
    ad_row(out, " 285 of 455 exposure burns ; the base night burned 200 .");
    ad_row(out, "");
    ad_row(out, "");
    ad_row(out, "");
    ad_row(out, "");
    ad_row(out, "");
    ad_row(out, "");
    ad_row(out, "");
    ad_row(out, "");
    ad_row(out, "");
    ad_row(out, "");
    ad_row(out, "");
  } else {
    ad_row(out,
           "=== PANICFALL "
           "=============================================================");
    ad_row(out, " 07:00 -- dawn ledger");
    ad_row(out, "");
    ad_row(out, " banks fallen            8   ( waves 1,2,2,2,3,3,4,5 )");
    ad_row(out,
           " banks standing          4   ( the insurers, ORCHARD, TITAN )");
    ad_row(out, " exposure burned       200   of 455 on the books");
    ad_row(out, " condensation tiers      5   ( the panic ran every one )");
    ad_row(
        out,
        " knots                   2   ( the ring fell , the insurers held )");
    ad_row(out, " the 02:00 facility      1 bank down instead of 8");
    ad_row(out, "");
    ad_row(out, " families driven :");
    ad_row(out, " scc_analysis   canon condensation -- the 9 components , the");
    ad_row(out, "                two knots , the tier comparator");
    ad_row(out, " scc_components the member forest the wave kernel reads");
    ad_row(out, " toposort_scc   calculate_graph_sequenced_components -- the");
    ad_row(out, "                5 tiers , the negated knot marks");
    ad_row(out, "");
    ad_bar(out, "fallen", 8, 12);
    ad_bar(out, "held", 4, 12);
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
inline int run_test_graph_users_tui_comp_agent_d_usage_panicfall(int argc,
                                                                 char **argv) {
  (void)argc;
  (void)argv;
  return run_panicfall();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_TUI_AGENT_D_panicfall_FILE_
