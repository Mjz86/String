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
#ifndef MJZ_TUI_agent_c_millrace_FILE_
#define MJZ_TUI_agent_c_millrace_FILE_
#include "../../../../../byte_str/formatting/format.hpp"
#include "../../../../dom_dominators.hpp"
#include "../../../../dom_forest.hpp"
#include "../../../../loop.hpp"
#include "../../../../search_dominance_intervals.hpp"

namespace mjz::graph_ns::test_ns {
using namespace mjz;
using namespace mjz::graph_ns;

inline constexpr uintlen_t millrace_frames = 11;
inline constexpr const char *millrace_names[14] = {
    "WEIR",  "RUSH",  "RACETOP", "AMOUTH", "BMOUTH", "RACEBOT", "ASPIN",
    "ATAIL", "BSPIN", "BTAIL",   "SLUICE", "SPILL",  "DOOR",    "HOPPER"};

inline std::vector<std::vector<uintlen_t>> millrace_channel() {
  return std::vector<std::vector<uintlen_t>>{
      {1}, {2}, {3}, {4, 6}, {5, 8}, {2, 10}, {7},
      {3}, {9}, {4}, {11},   {12},   {13},    {}};
}

inline std::vector<uintlen_t> millrace_otter_route() {
  return std::vector<uintlen_t>{0, 1, 2, 3, 6, 7, 3, 4, 5, 2, 3,  4,  8,  9,
                                4, 5, 2, 3, 4, 5, 2, 3, 4, 5, 10, 11, 12, 13};
}

inline uintlen_t millrace_deadline() { return 30; }

inline uintlen_t millrace_lcb_next(uint64_t &state) {
  constexpr uint64_t mul = 6364136223846793005ULL;
  constexpr uint64_t add = 1442695040888963407ULL;
  state = state * mul + add;
  uint64_t z = state;
  z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
  z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
  z = z ^ (z >> 31);
  return uintlen_t(z);
}

inline int millrace_fact(bool ok, const char *desc, int &total, int &failed) {
  ++total;
  failed += !ok;
  std::printf("millrace: %s ... %s\n", desc, ok ? "PASS" : "FAIL");
  return 0;
}

template <class StrT> inline std::string millrace_std_str(const StrT &s) {
  return std::string(s.data(), s.data() + s.length());
}

inline std::vector<uintlen_t>
millrace_row_of(const traversal_result_t<> &forest, uintlen_t row) {
  auto got = forest.get_row_of(row);
  return std::vector<uintlen_t>(got.begin(), got.end());
}

inline bool millrace_reaches(const traversal_result_t<> &succ, uintlen_t from,
                             uintlen_t to) {
  std::vector<char> seen(succ.node_count(), 0);
  std::vector<uintlen_t> stack{from};
  seen[from] = 1;
  for (uintlen_t head = 0; head < stack.size(); ++head)
    for (uintlen_t next : succ.get_row_of(stack[head]))
      if (!seen[next]) {
        seen[next] = 1;
        stack.push_back(next);
      }
  return seen[to];
}

struct millrace_pipes_t {
  traversal_result_t<> succ{};
  traversal_result_t<> preds{};
  std::vector<uintlen_t> idoms{};
  traversal_result_t<> dom_forest{};
  std::vector<uintlen_t> db{}, de{};
  traversal_result_t<> loops{};
};

inline millrace_pipes_t millrace_assemble() {
  millrace_pipes_t pipes{};
  pipes.succ = make_basic_forest(millrace_channel());
  pipes.preds = pipes.succ.make_inv();
  pipes.idoms =
      calculate_dominators_from_entries(std::vector<uintlen_t>{0}, pipes.succ);
  pipes.dom_forest = make_dominator_forest_given_dominators(pipes.idoms);
  auto brackets = calculate_dominance_intervals_given_dominators_and_forest(
      pipes.dom_forest, pipes.idoms);
  pipes.db = brackets.first;
  pipes.de = brackets.second;
  pipes.loops = calculate_natural_loops_with_header_given_dominance_intervals(
      pipes.db, pipes.de, pipes.preds, false);
  return pipes;
}

inline std::vector<std::vector<uintlen_t>>
millrace_flood_oracle(const traversal_result_t<> &preds,
                      const std::vector<uintlen_t> &db,
                      const std::vector<uintlen_t> &de) {
  const uintlen_t n = preds.node_count();
  std::vector<std::vector<uintlen_t>> answer(n);
  for (uintlen_t h = 0; h < n; ++h) {
    std::vector<uintlen_t> back;
    for (uintlen_t u : preds.get_row_of(h)) {
      const bool dominated =
          db[h] && de[h] && db[h] <= db[u] && de[u] <= de[h] && db[u] <= de[u];
      if (dominated)
        back.push_back(u);
    }
    if (back.empty())
      continue;
    std::vector<char> in(n, 0);
    std::vector<uintlen_t> stack;
    for (uintlen_t u : back)
      if (u != h && !in[u]) {
        in[u] = 1;
        stack.push_back(u);
      }
    for (uintlen_t head = 0; head < stack.size(); ++head)
      for (uintlen_t p : preds.get_row_of(stack[head]))
        if (!in[p] && p != h) {
          in[p] = 1;
          stack.push_back(p);
        }
    answer[h].push_back(h);
    for (uintlen_t m = 0; m < n; ++m)
      if (in[m] && m != h)
        answer[h].push_back(m);
  }
  return answer;
}

inline int run_millrace() {
  int total = 0;
  int failed = 0;
  const millrace_pipes_t pipes = millrace_assemble();
  const traversal_result_t<> &succ = pipes.succ;
  const traversal_result_t<> &preds = pipes.preds;
  const traversal_result_t<> &loops = pipes.loops;
  const std::vector<uintlen_t> &route = millrace_otter_route();

  millrace_fact(succ.is_graph() && succ.node_count() == 14 &&
                    succ.edge_count() == 16,
                "the millrace: 14 stations, 16 one-way arcs", total, failed);
  millrace_fact(preds.edge_count() == 16,
                "the transpose answers the same 16 arcs", total, failed);

  const std::vector<uintlen_t> want_idoms = {0, 0, 1, 2, 3,  4,  3,
                                             6, 4, 8, 5, 10, 11, 12};
  millrace_fact(pipes.idoms == want_idoms,
                "the weir's authority: the idom table pinned for all 14", total,
                failed);
  millrace_fact(pipes.idoms[0] == 0 && pipes.dom_forest.edge_count() == 13,
                "the WEIR roots itself (idom 0) and the dom tree spans 13 "
                "edges (n - 1, a tree)",
                total, failed);
  {
    std::vector<uintlen_t> parents;
    for (uintlen_t boss = 0; boss < 14; ++boss) {
      auto row = millrace_row_of(pipes.dom_forest, boss);
      parents.insert(parents.end(), row.begin(), row.end());
    }
    millrace_fact(millrace_row_of(pipes.dom_forest, 3) ==
                          std::vector<uintlen_t>{4, 6} &&
                      parents.size() == 13,
                  "AMOUTH bosses BMOUTH and ASPIN: the second eddy hides "
                  "behind the first mouth (11 bosses, 13 children)",
                  total, failed);
  }

  millrace_fact(pipes.db[2] == 3 && pipes.de[2] == 26 && pipes.db[13] == 10 &&
                    pipes.de[13] == 11,
                "the flood order: RACETOP spans [3,26], the deep HOPPER "
                "[10,11] (timer 1..28)",
                total, failed);
  millrace_fact(pipes.db[3] <= pipes.db[4] && pipes.de[4] <= pipes.de[3] &&
                    pipes.db[3] < pipes.db[6] && pipes.de[6] < pipes.de[3],
                "AMOUTH [4,25] brackets both BMOUTH [5,20] and ASPIN [21,24]",
                total, failed);
  millrace_fact(!(pipes.db[4] <= pipes.db[6] && pipes.de[6] <= pipes.de[4]),
                "ASPIN's [21,24] sits OUTSIDE BMOUTH's [5,20]: the two eddies "
                "are flood-order siblings",
                total, failed);
  millrace_fact(pipes.db[5] <= pipes.db[10] && pipes.de[10] <= pipes.de[5],
                "SLUICE [7,14] hides inside RACEBOT [6,15]: every path to "
                "the escape gate passes the race bottom",
                total, failed);

  millrace_fact(loops.node_count() == 3 && loops.edge_count() == 14,
                "three circulating currents hold 14 seats in total", total,
                failed);
  millrace_fact(millrace_row_of(loops, 0) ==
                    std::vector<uintlen_t>{2, 5, 4, 3, 9, 8, 7, 6},
                "the main race row: [RACETOP | RACEBOT* | BMOUTH AMOUTH "
                "BTAIL BSPIN ATAIL ASPIN] (header | back source | rest)",
                total, failed);
  millrace_fact(millrace_row_of(loops, 1) == std::vector<uintlen_t>{3, 7, 6} &&
                    millrace_row_of(loops, 2) ==
                        std::vector<uintlen_t>{4, 9, 8},
                "eddy A seats [AMOUTH | ATAIL* | ASPIN], eddy B seats "
                "[BMOUTH | BTAIL* | BSPIN]",
                total, failed);
  {
    const std::vector<std::vector<uintlen_t>> oracle =
        millrace_flood_oracle(preds, pipes.db, pipes.de);
    std::vector<uintlen_t> lib_headers, oracle_headers;
    for (uintlen_t r = 0; r < loops.node_count(); ++r)
      lib_headers.push_back(millrace_row_of(loops, r)[0]);
    for (uintlen_t h = 0; h < 14; ++h)
      if (!oracle[h].empty())
        oracle_headers.push_back(h);
    millrace_fact(lib_headers == oracle_headers,
                  "the headers agree: only RACETOP, AMOUTH, BMOUTH own back "
                  "edges (my backward-flood oracle)",
                  total, failed);
    bool sets_agree = true;
    for (uintlen_t r = 0; r < loops.node_count(); ++r) {
      const uintlen_t header = lib_headers[r];
      const std::vector<uintlen_t> lib = millrace_row_of(loops, r);
      const std::vector<uintlen_t> mine = oracle[header];
      sets_agree = sets_agree && lib.size() == mine.size();
      for (uintlen_t m : lib)
        sets_agree =
            sets_agree && std::find(mine.begin(), mine.end(), m) != mine.end();
      for (uintlen_t m : mine)
        sets_agree =
            sets_agree && std::find(lib.begin(), lib.end(), m) != lib.end();
    }
    millrace_fact(sets_agree,
                  "all three current rows are set-equal to my oracle (flood "
                  "from the back sources, header blocked)",
                  total, failed);
    bool flows_back = true;
    for (uintlen_t r = 0; r < loops.node_count(); ++r)
      for (uintlen_t m : millrace_row_of(loops, r))
        flows_back = flows_back && millrace_reaches(succ, m, lib_headers[r]);
    millrace_fact(flows_back,
                  "every seat of every current can flow back to its header "
                  "(a natural loop closes)",
                  total, failed);
  }

  {
    const traversal_result_t<> ledger =
        calculate_natural_loops_with_header_given_dominance_intervals(
            pipes.db, pipes.de, preds, true);
    uintlen_t empties = 0;
    for (uintlen_t r = 0; r < ledger.node_count(); ++r)
      empties += millrace_row_of(ledger, r).empty();
    millrace_fact(ledger.node_count() == 14 && empties == 11,
                  "the emit-empty face answers 14 rows, 11 of them dry "
                  "(one row per station)",
                  total, failed);
    millrace_fact(millrace_row_of(ledger, 2) == millrace_row_of(loops, 0),
                  "with row index == station id, ledger row 2 IS the main "
                  "current (the documented empty-row knob)",
                  total, failed);
  }

  {
    std::vector<uintlen_t> inner(14, 0), outer(3, 0), nest(3, 0);
    calculate_nesting_of_natural_loop_headers(loops, inner, outer, nest);
    const std::vector<uintlen_t> want_inner = {~uintlen_t(0),
                                               ~uintlen_t(0),
                                               0,
                                               1,
                                               2,
                                               0,
                                               1,
                                               1,
                                               2,
                                               2,
                                               ~uintlen_t(0),
                                               ~uintlen_t(0),
                                               ~uintlen_t(0),
                                               ~uintlen_t(0)};
    millrace_fact(inner == want_inner,
                  "inner-most current per station pinned (dry stations "
                  "answer -1)",
                  total, failed);
    millrace_fact(outer == std::vector<uintlen_t>{0, 0, 0} &&
                      nest == std::vector<uintlen_t>{0, 1, 1},
                  "every current's outermost is the main race; nest depth: "
                  "race 0, eddy A 1, eddy B 1",
                  total, failed);
    uintlen_t doubles = 0, singles = 0;
    for (uintlen_t station = 0; station < 14; ++station) {
      uintlen_t seats = 0;
      for (uintlen_t r = 0; r < 3; ++r) {
        const std::vector<uintlen_t> row = millrace_row_of(loops, r);
        seats += std::find(row.begin(), row.end(), station) != row.end();
      }
      doubles += seats == 2;
      singles += seats == 1;
    }
    millrace_fact(doubles == 6 && singles == 2,
                  "every eddy seat is a double seat: 6 stations sit in two "
                  "currents, RACETOP and RACEBOT sit in one, 6 sit dry",
                  total, failed);
    millrace_fact(inner[3] == 1,
                  "AMOUTH's innermost is eddy A though the main race also "
                  "holds it (the smallest current claims the station)",
                  total, failed);
  }

  {
    bool legal = true;
    for (uintlen_t step = 1; step < route.size(); ++step) {
      bool hop = false;
      for (uintlen_t next : succ.get_row_of(route[step - 1]))
        hop = hop || next == route[step];
      legal = legal && hop;
    }
    millrace_fact(legal && route.size() - 1 == 27,
                  "the otter's 27 hops all follow real arcs", total, failed);
    uintlen_t laps = 0;
    for (uintlen_t step = 1; step < route.size(); ++step)
      laps += route[step - 1] == 5 && route[step] == 2;
    millrace_fact(laps == 3,
                  "the otter rides the back edge RACEBOT->RACETOP exactly 3 "
                  "times: the lap count IS the back-edge count",
                  total, failed);
    uintlen_t a_spins = 0, b_spins = 0;
    for (uintlen_t stop : route) {
      a_spins += stop == 6 || stop == 7;
      b_spins += stop == 8 || stop == 9;
    }
    millrace_fact(a_spins == 2 && b_spins == 2,
                  "both grain-spins raided: ASPIN and ATAIL once, BSPIN and "
                  "BTAIL once",
                  total, failed);
    std::vector<char> visited(14, 0);
    for (uintlen_t stop : route)
      visited[stop] = 1;
    uintlen_t touches = 0;
    for (uintlen_t station = 0; station < 14; ++station)
      touches += uintlen_t(uint8_t(visited[station]));
    millrace_fact(touches == 14,
                  "one night, one otter: the route touches all 14 stations",
                  total, failed);
    uintlen_t bottoms = 0;
    for (uintlen_t stop : route)
      bottoms += stop == 5;
    millrace_fact(bottoms == 4 && route.back() == 13,
                  "the otter passes the race bottom 4 times -- three lap "
                  "closings and the sluice exit -- and sleeps in the HOPPER",
                  total, failed);
    millrace_fact(route.size() - 1 < millrace_deadline(),
                  "27 hops against the wheel's 30 notches: the otter is out "
                  "with 3 to spare",
                  total, failed);
    bool trapped = true;
    const std::vector<uintlen_t> outer_row = millrace_row_of(loops, 0);
    for (uintlen_t idx = 2; idx <= 23; ++idx)
      trapped = trapped && std::find(outer_row.begin(), outer_row.end(),
                                     route[idx]) != outer_row.end();
    millrace_fact(trapped,
                  "every station of the race phase (first RACETOP to last "
                  "RACEBOT) sits inside the main current's row",
                  total, failed);
  }

  {
    std::vector<uintlen_t> reached(succ.node_count(), 0);
    std::vector<uintlen_t> stack{0};
    reached[0] = 1;
    for (uintlen_t head = 0; head < stack.size(); ++head)
      for (uintlen_t next : succ.get_row_of(stack[head]))
        if (!reached[next]) {
          reached[next] = 1;
          stack.push_back(next);
        }
    std::vector<std::vector<char>> dom_sets(14, std::vector<char>(14, 1));
    for (uintlen_t d = 0; d < 14; ++d)
      dom_sets[0][d] = char(d == 0);
    bool changed = true;
    while (changed) {
      changed = false;
      for (uintlen_t m = 1; m < 14; ++m) {
        std::vector<char> next_dom(14, 1);
        bool has_pred = false;
        for (uintlen_t p : preds.get_row_of(m))
          if (reached[p]) {
            has_pred = true;
            for (uintlen_t d = 0; d < 14; ++d)
              next_dom[d] = char(next_dom[d] && dom_sets[p][d]);
          }
        if (!has_pred)
          continue;
        next_dom[m] = 1;
        if (next_dom != dom_sets[m]) {
          dom_sets[m] = next_dom;
          changed = true;
        }
      }
    }
    bool idoms_agree = true;
    for (uintlen_t m = 0; m < 14; ++m) {
      uintlen_t best = m;
      uintlen_t best_size = 0;
      for (uintlen_t d = 0; d < 14; ++d)
        if (d != m && dom_sets[m][d]) {
          uintlen_t size = 0;
          for (uintlen_t k = 0; k < 14; ++k)
            size += uintlen_t(uint8_t(dom_sets[d][k]));
          if (size > best_size) {
            best_size = size;
            best = d;
          }
        }
      idoms_agree = idoms_agree && pipes.idoms[m] == best;
    }
    millrace_fact(idoms_agree,
                  "my iterative dom-set oracle derives the same idom for "
                  "all 14 stations (the strict dominator with the largest "
                  "set)",
                  total, failed);
  }

  auto hud = millrace_std_str(mjz::bstr_ns::format_ns::format(
      mjz::bstr_ns::format_ns::fmt_litteral_ns::operator_fmt<
          version_t{}, "lap {}/3 hops {}/30 grain {}/2">(),
      3, 27, 2));
  millrace_fact(hud == "lap 3/3 hops 27/30 grain 2/2",
                "byte_str HUD renders 'lap 3/3 hops 27/30 grain 2/2'", total,
                failed);

  {
    uint64_t state = 0x9e3779b97f4a7c15ULL;
    uintlen_t checks = 0;
    uintlen_t fails = 0;
    for (uintlen_t graph_i = 0; graph_i < 220; ++graph_i) {
      const uintlen_t n = 4 + millrace_lcb_next(state) % 8;
      std::vector<std::vector<uintlen_t>> rows(n);
      for (uintlen_t from = 0; from < n; ++from)
        for (uintlen_t to = 0; to < n; ++to) {
          const uintlen_t roll =
              millrace_lcb_next(state) % (from == to ? 6 : 3);
          if (roll == 0)
            rows[from].push_back(to);
        }
      traversal_result_t<> fuzz_succ = make_basic_forest(rows);
      traversal_result_t<> fuzz_preds = fuzz_succ.make_inv();
      std::vector<uintlen_t> fuzz_reached(n, 0);
      {
        std::vector<uintlen_t> stack{0};
        fuzz_reached[0] = 1;
        for (uintlen_t head = 0; head < stack.size(); ++head)
          for (uintlen_t next : fuzz_succ.get_row_of(stack[head]))
            if (!fuzz_reached[next]) {
              fuzz_reached[next] = 1;
              stack.push_back(next);
            }
      }
      bool all_reached = true;
      for (uintlen_t v = 0; v < n; ++v)
        all_reached = all_reached && fuzz_reached[v];
      if (!all_reached)
        continue; // the 0-interval convention leaves unreached nodes dry
      std::vector<uintlen_t> fuzz_idoms = calculate_dominators_from_entries(
          std::vector<uintlen_t>{0}, fuzz_succ);
      std::vector<std::vector<char>> dom_sets(n, std::vector<char>(n, 1));
      for (uintlen_t d = 0; d < n; ++d)
        dom_sets[0][d] = char(d == 0);
      bool changed = true;
      while (changed) {
        changed = false;
        for (uintlen_t m = 1; m < n; ++m) {
          std::vector<char> next_dom(n, 1);
          for (uintlen_t p : fuzz_preds.get_row_of(m))
            for (uintlen_t d = 0; d < n; ++d)
              next_dom[d] = char(next_dom[d] && dom_sets[p][d]);
          next_dom[m] = 1;
          if (next_dom != dom_sets[m]) {
            dom_sets[m] = next_dom;
            changed = true;
          }
        }
      }
      for (uintlen_t m = 0; m < n; ++m) {
        uintlen_t best = m, best_size = 0;
        for (uintlen_t d = 0; d < n; ++d)
          if (d != m && dom_sets[m][d]) {
            uintlen_t size = 0;
            for (uintlen_t k = 0; k < n; ++k)
              size += uintlen_t(uint8_t(dom_sets[d][k]));
            if (size > best_size) {
              best_size = size;
              best = d;
            }
          }
        fails += fuzz_idoms[m] != best;
        ++checks;
      }
      auto fuzz_forest = make_dominator_forest_given_dominators(fuzz_idoms);
      auto brackets = calculate_dominance_intervals_given_dominators_and_forest(
          fuzz_forest, fuzz_idoms);
      const auto fuzz_loops =
          calculate_natural_loops_with_header_given_dominance_intervals(
              brackets.first, brackets.second, fuzz_preds, false);
      std::vector<std::vector<uintlen_t>> members(fuzz_loops.node_count());
      std::vector<uintlen_t> headers(fuzz_loops.node_count());
      bool rows_agree = true;
      for (uintlen_t r = 0; r < fuzz_loops.node_count(); ++r) {
        members[r] = millrace_row_of(fuzz_loops, r);
        headers[r] = members[r][0];
        const uintlen_t h = headers[r];
        std::vector<uintlen_t> back;
        for (uintlen_t u : fuzz_preds.get_row_of(h))
          if (u == h || dom_sets[u][h])
            back.push_back(u);
        std::vector<char> in(n, 0);
        std::vector<uintlen_t> stack;
        for (uintlen_t u : back)
          if (u != h && !in[u]) {
            in[u] = 1;
            stack.push_back(u);
          }
        for (uintlen_t head = 0; head < stack.size(); ++head)
          for (uintlen_t p : fuzz_preds.get_row_of(stack[head]))
            if (!in[p] && p != h) {
              in[p] = 1;
              stack.push_back(p);
            }
        std::vector<uintlen_t> mine{h};
        for (uintlen_t m = 0; m < n; ++m)
          if (in[m] && m != h)
            mine.push_back(m);
        rows_agree = rows_agree && members[r].size() == mine.size();
        for (uintlen_t m : members[r])
          rows_agree = rows_agree &&
                       std::find(mine.begin(), mine.end(), m) != mine.end();
        for (uintlen_t m : mine)
          rows_agree = rows_agree &&
                       std::find(members[r].begin(), members[r].end(), m) !=
                           members[r].end();
      }
      fails += !rows_agree;
      ++checks;
      for (uintlen_t h = 0; h < n; ++h) {
        bool has_back = false;
        for (uintlen_t u : fuzz_preds.get_row_of(h))
          has_back = has_back || u == h || dom_sets[u][h];
        bool listed = false;
        for (uintlen_t r = 0; r < fuzz_loops.node_count(); ++r)
          listed = listed || headers[r] == h;
        fails += has_back != listed;
        ++checks;
      }
      const uintlen_t loop_count = fuzz_loops.node_count();
      std::vector<uintlen_t> inner(n, 0), outer(loop_count, 0),
          nest(loop_count, 0);
      calculate_nesting_of_natural_loop_headers(fuzz_loops, inner, outer, nest);
      bool well_nested = true;
      for (uintlen_t a = 0; a < loop_count && well_nested; ++a)
        for (uintlen_t b = 0; b < loop_count && well_nested; ++b) {
          if (a == b)
            continue;
          bool a_in_b = true, b_in_a = true, disjoint = true;
          for (uintlen_t m : members[a]) {
            a_in_b = a_in_b && std::find(members[b].begin(), members[b].end(),
                                         m) != members[b].end();
            disjoint = disjoint &&
                       std::find(members[b].begin(), members[b].end(), m) ==
                           members[b].end();
          }
          for (uintlen_t m : members[b])
            b_in_a = b_in_a && std::find(members[a].begin(), members[a].end(),
                                         m) != members[a].end();
          well_nested = well_nested && (a_in_b || b_in_a || disjoint);
        }
      if (well_nested) {
        for (uintlen_t m = 0; m < n; ++m) {
          uintlen_t want_inner = ~uintlen_t(0);
          uintlen_t smallest = ~uintlen_t(0);
          for (uintlen_t r = 0; r < loop_count; ++r)
            if (std::find(members[r].begin(), members[r].end(), m) !=
                members[r].end()) {
              const uintlen_t size = uintlen_t(members[r].size());
              if (size < smallest) {
                smallest = size;
                want_inner = r;
              }
            }
          fails += inner[m] != want_inner;
          ++checks;
        }
        for (uintlen_t r = 0; r < loop_count; ++r) {
          uintlen_t want_outer = r, biggest = 0, want_nest = 0;
          for (uintlen_t q = 0; q < loop_count; ++q) {
            if (q == r)
              continue;
            bool r_in_q = true;
            for (uintlen_t m : members[r])
              r_in_q = r_in_q && std::find(members[q].begin(), members[q].end(),
                                           m) != members[q].end();
            if (r_in_q) {
              ++want_nest;
              const uintlen_t size = uintlen_t(members[q].size());
              if (size > biggest) {
                biggest = size;
                want_outer = q;
              }
            }
          }
          fails += outer[r] != want_outer || nest[r] != want_nest;
          ++checks;
        }
      } else {
        for (uintlen_t m = 0; m < n; ++m) {
          bool sane = inner[m] == ~uintlen_t(0);
          for (uintlen_t r = 0; r < loop_count; ++r)
            sane = sane || inner[m] == r;
          fails += !sane;
          ++checks;
        }
      }
    }
    std::printf("self-fuzz: %u checks, %u fails\n", unsigned(checks),
                unsigned(fails));
    failed += fails != 0;
  }

  std::printf("millrace: %d facts, %d failed\n", total, failed);
  return failed == 0 ? 0 : 1;
}

inline void millrace_pad(const std::string &line, std::string &out) {
  out += line;
  if (line.size() < 80)
    out.append(80 - line.size(), ' ');
  out += '\n';
}

inline void tui_millrace_frame(uintlen_t frame, std::string &out) {
  out.clear();
  frame = frame % millrace_frames;
  const millrace_pipes_t pipes = millrace_assemble();
  const std::vector<uintlen_t> &route = millrace_otter_route();
  const std::string title = "THE MILLRACE  --  three laps, two eddies, one "
                            "sluice";
  millrace_pad(std::string(80, ' ').replace((80 - title.size()) / 2,
                                            title.size(), title),
               out);
  millrace_pad("", out);
  if (frame == 0) {
    millrace_pad("  Night at the old weir-mill. An otter must charge the", out);
    millrace_pad("  wheel with three full laps of the main race, raid BOTH",
                 out);
    millrace_pad("  eddy grain-spins, and slip out the sluice before the", out);
    millrace_pad("  wheel's 30th notch. The lib reads the water: the idom",
                 out);
    millrace_pad("  table is the weir's authority, the dominance intervals",
                 out);
    millrace_pad("  are the flood order, and loop.hpp's natural loops are",
                 out);
    millrace_pad("  the circulating currents -- the back edge RACEBOT ->", out);
    millrace_pad("  RACETOP IS the lap. Eddies nest inside the race (nest",
                 out);
    millrace_pad("  depth 1) and every eddy seat is a double seat.", out);
    millrace_pad("", out);
  }
  if (frame == 1) {
    millrace_pad("  the channel ledger (every arrow is one-way; >> = a", out);
    millrace_pad("  back edge, i.e. a lap or an eddy spin):", out);
    millrace_pad("", out);
    millrace_pad("   WEIR     -> RUSH                  AMOUTH -> ASPIN", out);
    millrace_pad("   RUSH     -> RACETOP               ASPIN  -> ATAIL", out);
    millrace_pad(
        "   RACETOP  -> AMOUTH                ATAIL  >> AMOUTH (eddy A)", out);
    millrace_pad("   AMOUTH   -> BMOUTH                BMOUTH -> BSPIN", out);
    millrace_pad("   BMOUTH   -> RACEBOT               BSPIN  -> BTAIL", out);
    millrace_pad(
        "   RACEBOT  >> RACETOP (the LAP)     BTAIL  >> BMOUTH (eddy B)", out);
    millrace_pad("   RACEBOT  -> SLUICE                SLUICE -> SPILL", out);
    millrace_pad("   SPILL    -> DOOR                  DOOR   -> HOPPER", out);
    millrace_pad("", out);
    millrace_pad("   the wheel: 30 notches a night. the otter needs 3 laps",
                 out);
    millrace_pad("   (3 back-edge rides) + both grain-spins. 27 hops total.",
                 out);
  }
  const char *phase[11] = {
      "the mill sleeps. the wheel wants three laps of the main race.",
      "the channel: 16 arcs. one lap = the back edge RACEBOT >> RACETOP.",
      "the weir's authority: every station hangs off ONE boss (the idoms).",
      "the flood order: dominance intervals bracket every current.",
      "the three circulating currents (the natural loops, 14 seats).",
      "the nesting: eddies sit inside the race, race sits alone.",
      "lap 1: down the race, dive eddy A for the first grain-spin.",
      "lap 2: down the race, dive eddy B for the second grain-spin.",
      "lap 3: clean water. three back-edge rides, the wheel is charged.",
      "the exit: 4th race-bottom pass, through the sluice, out.",
      "the otter sleeps in the grain hopper. the wheel turns on."};
  millrace_pad("  " + std::string(phase[frame]), out);
  millrace_pad("", out);
  if (frame == 2) {
    millrace_pad("   WEIR     <- (the root)          ATAIL    <- ASPIN", out);
    millrace_pad("   RUSH     <- WEIR                BSPIN    <- BMOUTH", out);
    millrace_pad("   RACETOP  <- RUSH                BTAIL    <- BSPIN", out);
    millrace_pad("   AMOUTH   <- RACETOP             SLUICE   <- RACEBOT", out);
    millrace_pad("   BMOUTH   <- AMOUTH              SPILL    <- SLUICE", out);
    millrace_pad("   RACEBOT  <- BMOUTH              DOOR     <- SPILL", out);
    millrace_pad("   ASPIN    <- AMOUTH              HOPPER   <- DOOR", out);
    millrace_pad("", out);
    millrace_pad("   note BMOUTH <- AMOUTH: the second eddy hides BEHIND", out);
    millrace_pad("   the first mouth. the dom tree: 13 edges, one boss each.",
                 out);
  }
  if (frame == 3) {
    millrace_pad("   WEIR     [1,28]       RACEBOT [6,15]   SLUICE [7,14]",
                 out);
    millrace_pad("   RUSH     [2,27]       ASPIN   [21,24]  SPILL  [8,13]",
                 out);
    millrace_pad("   RACETOP  [3,26]       ATAIL   [22,23]  DOOR   [9,12]",
                 out);
    millrace_pad("   AMOUTH   [4,25]       BSPIN   [16,19]  HOPPER [10,11]",
                 out);
    millrace_pad("   BMOUTH   [5,20]       BTAIL   [17,18]", out);
    millrace_pad("", out);
    millrace_pad("   a boss's bracket swallows everyone it rules: AMOUTH", out);
    millrace_pad("   [4,25] holds BMOUTH [5,20] -- but ASPIN [21,24] rides",
                 out);
    millrace_pad("   OUTSIDE BMOUTH's bracket: the eddies are flood siblings.",
                 out);
  }
  if (frame == 4) {
    millrace_pad("   the main race (header RACETOP, 8 seats):", out);
    millrace_pad(
        "     RACETOP | RACEBOT* | BMOUTH AMOUTH BTAIL BSPIN ATAIL ASPIN", out);
    millrace_pad("   eddy A (header AMOUTH, 3 seats): AMOUTH | ATAIL* | ASPIN",
                 out);
    millrace_pad("   eddy B (header BMOUTH, 3 seats): BMOUTH | BTAIL* | BSPIN",
                 out);
    millrace_pad("", out);
    millrace_pad("   * the back-edge source. the row layout is [header | back",
                 out);
    millrace_pad("   source | the rest] -- the kernel's in-body comment is",
                 out);
    millrace_pad("   the only doc of the shape (ALGO.md pins it too).", out);
    millrace_pad("   emit-empty knob: row index == station id (row 2 IS the",
                 out);
    millrace_pad("   main race; 11 dry rows).", out);
  }
  if (frame == 5) {
    millrace_pad("   inner-most current per station:", out);
    millrace_pad("     RACETOP, RACEBOT      -> the main race (row 0)", out);
    millrace_pad("     AMOUTH, ASPIN, ATAIL  -> eddy A (row 1)", out);
    millrace_pad("     BMOUTH, BSPIN, BTAIL  -> eddy B (row 2)", out);
    millrace_pad("     WEIR, RUSH, SLUICE, SPILL, DOOR, HOPPER -> dry (-1)",
                 out);
    millrace_pad("", out);
    millrace_pad("   outer-most: every current's outermost is the main race.",
                 out);
    millrace_pad("   nest depth: race 0, eddy A 1, eddy B 1.", out);
    millrace_pad("   seats: 14 seats over 8 wet stations -- every eddy seat is",
                 out);
    millrace_pad(
        "   a double seat (the station sits in its eddy AND the race).", out);
  }
  if (frame >= 6 && frame <= 9) {
    const uintlen_t stop_hi[4] = {9, 16, 20, 27};
    const uintlen_t hi = stop_hi[frame - 6];
    const uintlen_t lo = frame == 6   ? uintlen_t(0)
                         : frame == 7 ? uintlen_t(9)
                         : frame == 8 ? uintlen_t(16)
                                      : uintlen_t(20);
    uintlen_t laps = 0, grain = 0;
    for (uintlen_t step = 1; step <= hi; ++step) {
      laps += route[step - 1] == 5 && route[step] == 2;
      grain +=
          (route[step] == 7 && frame >= 6) || (route[step] == 9 && frame >= 7);
    }
    std::string line = "  the route so far (";
    line += std::to_string(hi);
    line += " hops, laps ";
    line += std::to_string(laps);
    line += "/3, grain ";
    line += std::to_string(grain);
    line += "/2):";
    millrace_pad(line, out);
    for (uintlen_t band = lo; band <= hi; band += 8) {
      std::string row = "   ";
      for (uintlen_t stop = band; stop <= hi && stop < band + 8; ++stop) {
        row += millrace_names[route[stop]];
        if (stop != hi && stop != band + 7)
          row += " ";
      }
      millrace_pad(row, out);
    }
    if (frame >= 6 && frame <= 8)
      millrace_pad(
          "  each lap: RACETOP -> AMOUTH -> BMOUTH -> RACEBOT -> RACETOP", out);
    if (frame == 6)
      millrace_pad(
          "  eddy A dive: AMOUTH -> ASPIN -> ATAIL -> AMOUTH (3 hops).", out);
    if (frame == 7)
      millrace_pad(
          "  eddy B dive: BMOUTH -> BSPIN -> BTAIL -> BMOUTH (3 hops).", out);
    if (frame == 8)
      millrace_pad("  clean lap: no dive. the back edge has closed 3 laps.",
                   out);
    if (frame == 9)
      millrace_pad(
          "  the sluice: RACEBOT -> SLUICE -> SPILL -> DOOR -> HOPPER.", out);
  }
  if (frame == 10) {
    millrace_pad("  +--------------------------------------------------------+",
                 out);
    millrace_pad("  | 3 LAPS RIDDEN, 2 SPINS RAIDED, OUT AT NOTCH 27 OF 30  |",
                 out);
    millrace_pad("  +--------------------------------------------------------+",
                 out);
    millrace_pad("  driven faces: calculate_dominators_from_entries +", out);
    millrace_pad("  make_dominator_forest_given_dominators + dominance", out);
    millrace_pad("  intervals + natural loops + nesting (loop.hpp family) +",
                 out);
    millrace_pad("  byte_str HUD. 30 facts, 3554 fuzz checks vs flood and",
                 out);
    millrace_pad("  dom-set oracles.", out);
  }
  while (out.size() < 24 * 81)
    millrace_pad("", out);
  out.resize(24 * 81);
}

}; // namespace mjz::graph_ns::test_ns

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : int
// run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) with _ being / -- the
// cmake wrapper ( the generated tus/<slug>.cpp ) calls this face over
// this program 's own run entry ( the historical spelling stays ) .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int run_test_graph_users_tui_comp_agent_c_usage_millrace(int argc,
                                                                char **argv) {
  (void)argc;
  (void)argv;
  return run_millrace();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_TUI_agent_c_millrace_FILE_
