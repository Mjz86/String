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
// usage_temperrack.hpp -- PROJECT 3 : THE TEMPER RACK . the rack is a
// flow graph ( blades pass the heat along ) and the temper schedule rides
// the natural-loop kernels : every back edge names a header , the natural
// loop is the set of blades that return to it ( the temper cycle ) , the
// nesting kernel stacks the cycles ( an inner cycle inside an outer one )
// -- the schedule 's own brute re-derives the idoms ( Cooper 's
// intersection walk ) + the classic loops ( the reverse reach avoiding the
// header ) on every draw .
#include "../../../../dom.hpp"
#include "../../../../loop.hpp"

#ifndef MJZ_GUARD_test_graph_users_tui_wonder_comp_agent_f_usage_temperrack_FILE_
#define MJZ_GUARD_test_graph_users_tui_wonder_comp_agent_f_usage_temperrack_FILE_

namespace mjz::graph_ns::test_ns {

using tr_forest_t = traversal_result_t<version_t{}>;

inline constexpr uintlen_t tr_blades = 12;

// the rack : the spine r0 -> r1 -> ... -> r7 , the outer temper cycle
// r2..r6 ( the back edge r6 -> r2 ) , the inner cycle r4..r5 ( the back
// edge r5 -> r4 ) , the twin cycle r9..r10 ( the back edge r10 -> r9 ) .
inline std::vector<std::vector<uintlen_t>> tr_rows() {
  return {{1},     // r0 the entry
          {2, 9},  // r1 the dispatch
          {3},     // r2 the outer header
          {4},     // r3 the inner approach
          {5},     // r4 the inner header
          {4, 6},  // r5 the inner back edge + the exit
          {2, 7},  // r6 the outer back edge + the exit
          {8},     // r7 the anneal path
          {},      // r8 the sink
          {10},    // r9 the twin header
          {9, 11}, // r10 the twin back edge + the exit
          {8}};    // r11 the twin exit
}

inline tr_forest_t tr_rack() {
  return make_basic_forest<version_t{}>(tr_rows());
}

inline tr_forest_t tr_preds(const tr_forest_t &g) { return g.make_inv(); }

inline std::vector<uintlen_t> tr_idoms(const tr_forest_t &g,
                                       const tr_forest_t &preds) {
  return calculate_dominators_from_entry<version_t{}>(uintlen_t(0), g, preds);
}

inline std::vector<uintlen_t>
tr_depths_of(const std::vector<uintlen_t> &idoms) {
  std::vector<uintlen_t> depth(idoms.size(), uintlen_t());
  calculate_depth_given_immediate_dominators<version_t{}>(
      std::span<uintlen_t>(depth), std::span<const uintlen_t>(idoms));
  return depth;
}

inline std::vector<std::vector<uintlen_t>>
tr_pred_rows(const std::vector<std::vector<uintlen_t>> &rows) noexcept {
  const uintlen_t n = uintlen_t(rows.size());
  std::vector<std::vector<uintlen_t>> preds(n);
  for (uintlen_t v{}; v < n; ++v)
    for (uintlen_t w : rows[size_t(v)])
      preds[size_t(w)].push_back(v);
  return preds;
}

// the independent brute : Cooper-Harvey-Kennedy -- the reverse
// post-order , the pred intersections , iterated to the still point .
inline std::vector<uintlen_t>
tr_brute_idoms(const std::vector<std::vector<uintlen_t>> &rows) noexcept {
  const uintlen_t n = uintlen_t(rows.size());
  const std::vector<std::vector<uintlen_t>> preds = tr_pred_rows(rows);
  // the reverse post-order from the entry over the successors .
  std::vector<uint8_t> done(n, uint8_t());
  std::vector<uintlen_t> post{};
  for (uintlen_t root{}; root < n; ++root) {
    if (done[root])
      continue;
    std::vector<uintlen_t> stack{root};
    std::vector<uintlen_t> iptr{uintlen_t()};
    done[root] = 1;
    while (!stack.empty()) {
      const uintlen_t v = stack.back();
      if (iptr.back() < rows[size_t(v)].size()) {
        const uintlen_t w = rows[size_t(v)][iptr.back()];
        ++iptr.back();
        if (!done[w]) {
          done[w] = 1;
          stack.push_back(w);
          iptr.push_back(uintlen_t());
        }
        continue;
      }
      post.push_back(v);
      stack.pop_back();
      iptr.pop_back();
    }
  }
  std::vector<uintlen_t> rpo(post.rbegin(), post.rend());
  std::vector<uintlen_t> rpo_index(n, uintlen_t(-1));
  for (uintlen_t i{}; i < n; ++i)
    rpo_index[size_t(rpo[size_t(i)])] = i;
  std::vector<uintlen_t> idom(n, uintlen_t(-1));
  idom[0] = 0;
  bool again = true;
  while (again) {
    again = false;
    for (uintlen_t v = 1; v < n; ++v) {
      if (preds[size_t(v)].empty())
        continue;
      uintlen_t new_idom = uintlen_t(-1);
      for (uintlen_t p : preds[size_t(v)]) {
        if (idom[size_t(p)] == uintlen_t(-1))
          continue;
        if (new_idom == uintlen_t(-1)) {
          new_idom = p;
          continue;
        }
        // the intersection walk up the idom chains by rpo index .
        uintlen_t a = p;
        uintlen_t b = new_idom;
        while (a != b) {
          while (rpo_index[size_t(a)] > rpo_index[size_t(b)])
            a = idom[size_t(a)];
          while (rpo_index[size_t(b)] > rpo_index[size_t(a)])
            b = idom[size_t(b)];
        }
        new_idom = a;
      }
      if (new_idom != uintlen_t(-1) && new_idom != idom[size_t(v)]) {
        idom[size_t(v)] = new_idom;
        again = true;
      }
    }
  }
  return idom;
}

// the independent brute : the classic natural loops -- every back edge
// ( an edge into a dominator ) names a header , the body is the reverse
// reach that avoids the header , the unions group per header .
inline std::vector<std::pair<uintlen_t, std::vector<uintlen_t>>>
tr_brute_loops(const std::vector<std::vector<uintlen_t>> &rows,
               const std::vector<uintlen_t> &idoms) noexcept {
  const uintlen_t n = uintlen_t(rows.size());
  const std::vector<std::vector<uintlen_t>> preds = tr_pred_rows(rows);
  auto dominates = [&idoms](uintlen_t h, uintlen_t u) noexcept {
    uintlen_t cur = u;
    while (cur != uintlen_t(-1)) {
      if (cur == h)
        return true;
      if (idoms[size_t(cur)] == cur)
        return false;
      cur = idoms[size_t(cur)];
    }
    return false;
  };
  std::map<uintlen_t, std::set<uintlen_t>> by_header{};
  for (uintlen_t u{}; u < n; ++u)
    for (uintlen_t h : rows[size_t(u)])
      if (dominates(h, u)) {
        // the self loop ( u == h ) is its own one-blade cycle .
        std::set<uintlen_t> &body = by_header[h];
        body.insert(h);
        if (u == h)
          continue;
        body.insert(u);
        std::vector<uintlen_t> stack{u};
        std::set<uintlen_t> in = body;
        while (!stack.empty()) {
          const uintlen_t x = stack.back();
          stack.pop_back();
          for (uintlen_t p : preds[size_t(x)]) {
            if (in.count(p))
              continue;
            in.insert(p);
            body.insert(p);
            stack.push_back(p);
          }
        }
      }
  std::vector<std::pair<uintlen_t, std::vector<uintlen_t>>> loops{};
  for (auto &&[header, body] : by_header)
    loops.emplace_back(header,
                       std::vector<uintlen_t>(body.begin(), body.end()));
  return loops;
}

inline int tr_fact(bool ok, const char *desc, int &total, int &failed) {
  ++total;
  if (!ok) {
    ++failed;
    std::printf("temperrack: %s ... FAIL\n", desc);
  } else {
    std::printf("temperrack: %s ... PASS\n", desc);
  }
  return ok ? 0 : 1;
}

inline int run_temperrack() {
  int total = 0;
  int failed = 0;
  const tr_forest_t g = tr_rack();
  const tr_forest_t preds = tr_preds(g);
  const std::vector<uintlen_t> idoms = tr_idoms(g, preds);
  const std::vector<uintlen_t> depth = tr_depths_of(idoms);
  const auto dom_forest =
      make_dominator_forest_given_dominators<version_t{}>(idoms);
  const auto intervals =
      calculate_dominance_intervals_given_dominators_and_forest<version_t{}>(
          dom_forest, idoms);
  const auto loops =
      calculate_natural_loops_with_header_given_dominance_intervals<
          version_t{}>(intervals.first, intervals.second, preds, false);
  std::vector<uintlen_t> inner(tr_blades, uintlen_t(-1));
  std::vector<uintlen_t> outer(loops.node_count());
  std::vector<uintlen_t> nest(loops.node_count());
  calculate_nesting_of_natural_loop_headers<version_t{}>(loops, inner, outer,
                                                         nest);

  // the cycles : three natural loops -- the outer , the inner , the twin .
  tr_fact(loops.node_count() == 3,
          "the rack carries three temper cycles ( natural loops )", total,
          failed);
  {
    std::vector<std::set<uintlen_t>> bodies{};
    for (uintlen_t l{}; l < loops.node_count(); ++l) {
      const auto row = loops.get_row_of(l);
      bodies.emplace_back(row.begin(), row.end());
    }
    tr_fact(bodies[0] == std::set<uintlen_t>{2, 3, 4, 5, 6},
            "the outer cycle rides five blades ( r2..r6 )", total, failed);
    tr_fact(bodies[1] == std::set<uintlen_t>{4, 5},
            "the inner cycle rides two blades ( r4 + r5 )", total, failed);
    tr_fact(bodies[2] == std::set<uintlen_t>{9, 10},
            "the twin cycle rides two blades ( r9 + r10 )", total, failed);
  }
  {
    // the row shape : the header leads + the back-edge tail follows .
    const auto row0 = loops.get_row_of(0);
    const auto row1 = loops.get_row_of(1);
    const auto row2 = loops.get_row_of(2);
    tr_fact(row0[0] == 2 && row0[1] == 6 && row1[0] == 4 && row1[1] == 5 &&
                row2[0] == 9 && row2[1] == 10,
            "every cycle row leads with its header + follows with the "
            "back-edge tail",
            total, failed);
  }

  // the nesting : the inner cycle rides inside the outer one .
  tr_fact(nest[1] == 1 && outer[1] == 0 && nest[0] == 0 && nest[2] == 0,
          "the nesting : the inner cycle rides inside the outer ( nest 1 , "
          "outermost = the outer )",
          total, failed);
  {
    bool spine = inner[2] == 0 && inner[3] == 0 && inner[6] == 0;
    bool inner_ = inner[4] == 1 && inner[5] == 1;
    bool twin = inner[9] == 2 && inner[10] == 2;
    bool bare = inner[0] == uintlen_t(-1) && inner[1] == uintlen_t(-1) &&
                inner[7] == uintlen_t(-1) && inner[8] == uintlen_t(-1) &&
                inner[11] == uintlen_t(-1);
    tr_fact(spine && inner_ && twin && bare,
            "the innermost seats : the spine blades -> the outer cycle , "
            "r4+r5 -> the inner , r9+r10 -> the twin , the rest ride none",
            total, failed);
  }

  // the dominators : the spine + the branches .
  {
    bool spine = true;
    for (uintlen_t b = 1; b < 8; ++b)
      spine = spine && idoms[size_t(b)] == b - 1;
    tr_fact(spine,
            "the spine 's idoms chain down ( r1..r7 each under the "
            "blade before )",
            total, failed);
    tr_fact(idoms[8] == 1 && idoms[9] == 1,
            "the sink + the twin header both hang off the dispatch r1", total,
            failed);
    tr_fact(idoms[10] == 9 && idoms[11] == 10,
            "the twin exit r11 hangs off the twin tail r10", total, failed);
    const auto children = dom_forest.get_row_of(1);
    bool three = std::ranges::size(children) == 3;
    for (uintlen_t c : children)
      three = three && (c == 2 || c == 8 || c == 9);
    tr_fact(three,
            "the dominator forest : the dispatch branches into the "
            "outer header + the sink + the twin header",
            total, failed);
  }
  tr_fact(depth[7] == 8 && depth[8] == 3 && depth[11] == 5,
          "the depths : the anneal blade r7 sits at depth 8 , the sink at "
          "3 , the twin exit at 5",
          total, failed);

  // the independent brute : Cooper 's idoms + the classic loops + the
  // nesting seats .
  {
    const std::vector<uintlen_t> brute_idoms = tr_brute_idoms(tr_rows());
    tr_fact(brute_idoms == idoms,
            "the brute : Cooper 's intersection walk re-derives the idoms",
            total, failed);
    const std::vector<std::pair<uintlen_t, std::vector<uintlen_t>>> brute =
        tr_brute_loops(tr_rows(), brute_idoms);
    bool loops_ok = brute.size() == loops.node_count();
    for (uintlen_t l{}; l < loops.node_count() && loops_ok; ++l) {
      const auto row = loops.get_row_of(l);
      const std::set<uintlen_t> kernel_row(row.begin(), row.end());
      const std::set<uintlen_t> brute_row(brute[size_t(l)].second.begin(),
                                          brute[size_t(l)].second.end());
      loops_ok = loops_ok && kernel_row == brute_row &&
                 brute[size_t(l)].first == row[0];
    }
    tr_fact(loops_ok,
            "the brute : the classic reverse-reach loops == the kernel 's "
            "cycles ( headers + bodies )",
            total, failed);
    // the brute nesting : the containment of the brute bodies ( every
    // strict container counts one nest seat , the largest names the
    // outermost ) .
    bool nest_ok = true;
    for (uintlen_t l{}; l < brute.size(); ++l) {
      const std::set<uintlen_t> mine(brute[size_t(l)].second.begin(),
                                     brute[size_t(l)].second.end());
      uintlen_t container = uintlen_t(-1);
      uintlen_t count{};
      for (uintlen_t k{}; k < brute.size(); ++k) {
        if (k == l)
          continue;
        const std::set<uintlen_t> theirs(brute[size_t(k)].second.begin(),
                                         brute[size_t(k)].second.end());
        bool holds = true;
        for (uintlen_t m : mine)
          holds = holds && theirs.count(m);
        if (!holds || mine.size() >= theirs.size())
          continue;
        ++count;
        container = k;
      }
      nest_ok =
          nest_ok && count == nest[l] && (!count || outer[l] == container);
    }
    tr_fact(nest_ok,
            "the brute : the containment nesting == the kernel 's "
            "nest + outermost seats",
            total, failed);
  }

  // the self-fuzz : LCG racks -- the brute idoms + loops + the nesting on
  // every draw .
  {
    uintlen_t checks = 0;
    uintlen_t fails = 0;
    uint64_t state = 12261228ull;
    const auto next = [&state]() noexcept {
      state = state * 6364136223846793005ull + 1442695040888963407ull;
      return state >> 33;
    };
    for (uintlen_t round{}; round < 300; ++round) {
      const uintlen_t n = 4 + uintlen_t(next() % 10);
      std::vector<std::vector<uintlen_t>> rows(n);
      for (uintlen_t v{}; v < n; ++v) {
        if (v + 1 < n)
          rows[size_t(v)].push_back(v + 1); // the spine keeps it reachable
        const uintlen_t extra = uintlen_t(next() % 3);
        for (uintlen_t e{}; e < extra; ++e)
          rows[size_t(v)].push_back(uintlen_t(next() % n));
        std::ranges::sort(rows[size_t(v)]);
        rows[size_t(v)].erase(
            std::unique(rows[size_t(v)].begin(), rows[size_t(v)].end()),
            rows[size_t(v)].end());
      }
      const auto fuzz_g = make_basic_forest<version_t{}>(rows);
      const auto fuzz_preds = fuzz_g.make_inv();
      const std::vector<uintlen_t> fuzz_idoms = tr_idoms(fuzz_g, fuzz_preds);
      const std::vector<uintlen_t> brute_idoms = tr_brute_idoms(rows);
      ++checks;
      if (fuzz_idoms != brute_idoms) {
        ++fails;
        continue;
      }
      const auto fuzz_forest =
          make_dominator_forest_given_dominators<version_t{}>(fuzz_idoms);
      const auto fuzz_iv =
          calculate_dominance_intervals_given_dominators_and_forest<
              version_t{}>(fuzz_forest, fuzz_idoms);
      const auto fuzz_loops =
          calculate_natural_loops_with_header_given_dominance_intervals<
              version_t{}>(fuzz_iv.first, fuzz_iv.second, fuzz_preds, false);
      const std::vector<std::pair<uintlen_t, std::vector<uintlen_t>>> brute =
          tr_brute_loops(rows, brute_idoms);
      ++checks;
      bool loops_ok = brute.size() == fuzz_loops.node_count();
      for (uintlen_t l{}; l < fuzz_loops.node_count() && loops_ok; ++l) {
        const auto row = fuzz_loops.get_row_of(l);
        const std::set<uintlen_t> kernel_row(row.begin(), row.end());
        const std::set<uintlen_t> brute_row(brute[size_t(l)].second.begin(),
                                            brute[size_t(l)].second.end());
        loops_ok = loops_ok && kernel_row == brute_row &&
                   brute[size_t(l)].first == row[0];
      }
      if (!loops_ok)
        ++fails;
      std::vector<uintlen_t> fuzz_inner(n, uintlen_t(-1));
      std::vector<uintlen_t> fuzz_outer(fuzz_loops.node_count());
      std::vector<uintlen_t> fuzz_nest(fuzz_loops.node_count());
      calculate_nesting_of_natural_loop_headers<version_t{}>(
          fuzz_loops, fuzz_inner, fuzz_outer, fuzz_nest);
      bool seats = true;
      for (uintlen_t v{}; v < n; ++v) {
        uintlen_t best = uintlen_t(-1);
        uintlen_t best_size{};
        for (uintlen_t l{}; l < brute.size(); ++l)
          if (std::ranges::count(brute[size_t(l)].second, v) &&
              (best == uintlen_t(-1) ||
               brute[size_t(l)].second.size() < best_size)) {
            best = l;
            best_size = brute[size_t(l)].second.size();
          }
        seats = seats && fuzz_inner[size_t(v)] == best;
      }
      ++checks;
      if (!seats)
        ++fails;
    }
    std::printf("self-fuzz: %u checks, %u fails\n", unsigned(checks),
                unsigned(fails));
    if (fails)
      ++failed;
  }

  std::printf("temperrack: %d facts, %d failed\n", total, failed);
  return failed == 0 ? 0 : 1;
}

// the frames : the temper schedule -- the rack heats , the cycles spin ,
// the hardness climbs , the blades take their stamps .
inline void tr_pane(const std::string &left, const std::string &right,
                    std::string &out) {
  std::string l = left.substr(0, 48);
  std::string r = right.substr(0, 29);
  while (l.size() < 48)
    l += ' ';
  while (r.size() < 29)
    r += ' ';
  out += "|" + l + "|" + r + "|\n";
}

inline constexpr uintlen_t tr_frames = 12;

inline void tui_temperrack_frame(uintlen_t frame, std::string &out) {
  out.clear();
  frame = frame % tr_frames;
  const tr_forest_t g = tr_rack();
  const tr_forest_t preds = tr_preds(g);
  const std::vector<uintlen_t> idoms = tr_idoms(g, preds);
  const std::vector<uintlen_t> depth = tr_depths_of(idoms);
  const auto dom_forest =
      make_dominator_forest_given_dominators<version_t{}>(idoms);
  const auto intervals =
      calculate_dominance_intervals_given_dominators_and_forest<version_t{}>(
          dom_forest, idoms);
  const auto loops =
      calculate_natural_loops_with_header_given_dominance_intervals<
          version_t{}>(intervals.first, intervals.second, preds, false);
  std::vector<uintlen_t> inner(tr_blades, uintlen_t(-1));
  std::vector<uintlen_t> outer(loops.node_count());
  std::vector<uintlen_t> nest(loops.node_count());
  calculate_nesting_of_natural_loop_headers<version_t{}>(loops, inner, outer,
                                                         nest);
  const uintlen_t oven = 180 + frame * 18;
  char buf[64];

  std::snprintf(buf, sizeof(buf), "soak %02u:00  oven %u C", unsigned(frame),
                unsigned(oven));
  tr_pane("TEMPERRACK -- the temper schedule", buf, out);
  tr_pane("rack: 12 blades , 3 temper cycles", "the cycles spin", out);

  for (uintlen_t b = 0; b < tr_blades; ++b) {
    const bool on_cycle = inner[size_t(b)] != uintlen_t(-1);
    const bool spinning = on_cycle && frame >= 2;
    char left[64];
    char right[48];
    std::snprintf(left, sizeof(left), "%sr%02u %-9s %s",
                  b == frame % 12 ? ">" : " ", unsigned(b),
                  on_cycle ? "in-cycle" : "anneal ",
                  spinning   ? "spins "
                  : on_cycle ? "armed"
                             : "still ");
    std::snprintf(right, sizeof(right), "idom %02u d%u",
                  unsigned(idoms[size_t(b)]), unsigned(depth[size_t(b)]));
    tr_pane(left, right, out);
  }

  tr_pane("", "", out);
  for (uintlen_t l{}; l < loops.node_count(); ++l) {
    const auto row = loops.get_row_of(l);
    std::string spin{};
    uintlen_t pos{};
    for (uintlen_t member : row) {
      spin += pos == frame % std::ranges::size(row) ? ">" : " ";
      spin += "r" + std::to_string(unsigned(member));
      ++pos;
    }
    char left[64];
    std::snprintf(left, sizeof(left), "L%u hdr r%02u nest %u : %s", unsigned(l),
                  unsigned(row.front()), unsigned(nest[l]), spin.c_str());
    tr_pane(left, l == 1 ? "rides inside L0" : "outermost", out);
  }
  tr_pane("", "", out);
  {
    std::string gauge = "hardness[";
    for (uintlen_t i{}; i < 16; ++i)
      gauge += i <= frame ? '#' : '.';
    gauge += ']';
    tr_pane(gauge, "HRC climbs with soak", out);
  }
  tr_pane("cycles: outer 5 + inner 2 + twin 2", "back edges: 3", out);
  tr_pane("brute: Cooper idoms + reach", "loops == kernel", out);
  tr_pane(frame >= 10 ? "the stamps: TEMPERED" : "the stamps: warming",
          frame >= 10 ? "the rack is proven" : "the blades wait", out);

  {
    uintlen_t lines{};
    for (char c : out)
      lines += uintlen_t(c == '\n');
    while (lines < 24) {
      tr_pane("", "", out);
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
run_test_graph_users_tui_wonder_comp_agent_f_usage_temperrack(int argc,
                                                              char **argv) {
  (void)argc;
  (void)argv;
  return run_temperrack();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_GUARD_test_graph_users_tui_wonder_comp_agent_f_usage_temperrack_FILE_
