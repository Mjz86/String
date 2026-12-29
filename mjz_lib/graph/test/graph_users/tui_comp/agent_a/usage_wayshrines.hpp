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
#ifndef MJZ_TUICOMP_usage_wayshrines_FILE_
#define MJZ_TUICOMP_usage_wayshrines_FILE_
#include "../../../../dom_dominators.hpp"
#include "../../../../dom_forest.hpp"
#include "agent_a_common.hpp"
namespace mjz::graph_ns::test_ns {

inline const std::vector<std::vector<uintlen_t>> &wayshrines_rows() noexcept {
  static const std::vector<std::vector<uintlen_t>> rows{
      {1}, /*G*/ {2, 3}, /*A*/ {4},    /*B*/ {4}, /*C*/
      {5}, /*K*/ {6},    /*P*/ {7, 8}, /*H*/ {8}, /*R*/
      {5}, /*S*/ {1}};                            /*Z*/
  return rows;
}

inline const std::array<char, 10> &wayshrines_names() noexcept {
  static const std::array<char, 10> names{'G', 'A', 'B', 'C', 'K',
                                          'P', 'H', 'R', 'S', 'Z'};
  return names;
}

inline std::vector<uintlen_t>
wayshrines_brute_idoms(const std::vector<std::vector<uintlen_t>> &rows,
                       uintlen_t entry) noexcept {
  const uintlen_t n = uintlen_t(rows.size());
  std::vector<uint8_t> base(n, 0);
  {
    std::vector<uintlen_t> stack{entry};
    base[entry] = 1;
    while (!stack.empty()) {
      uintlen_t u = stack.back();
      stack.pop_back();
      for (uintlen_t v : rows[u])
        if (v < n && !base[v]) {
          base[v] = 1;
          stack.push_back(v);
        }
    }
  }
  std::vector<std::vector<uint8_t>> seen(n, std::vector<uint8_t>(n, 0));
  for (uintlen_t w{}; w < n; ++w) {
    if (w == entry)
      continue;
    std::vector<uintlen_t> stack{entry};
    seen[w][entry] = 1;
    while (!stack.empty()) {
      uintlen_t u = stack.back();
      stack.pop_back();
      for (uintlen_t v : rows[u]) {
        if (v >= n || v == w || seen[w][v])
          continue;
        seen[w][v] = 1;
        stack.push_back(v);
      }
    }
  }
  std::vector<uintlen_t> dom_size(n, 0);
  std::vector<uintlen_t> ret(n, uintlen_t(-1));
  for (uintlen_t v{}; v < n; ++v) {
    if (!base[v]) {
      ret[v] = uintlen_t(-1);
      continue;
    }
    if (v == entry) {
      ret[v] = entry;
      dom_size[v] = 1;
      continue;
    }
    uintlen_t best = entry;
    uintlen_t best_size = 0;
    dom_size[v] = 1;
    for (uintlen_t w{}; w < n; ++w) {
      if (w == v || seen[w][v])
        continue;
      ++dom_size[v];
      uintlen_t sz = 1;
      for (uintlen_t x{}; x < n; ++x)
        sz += (x != w && !seen[x][w]);
      if (best_size < sz) {
        best_size = sz;
        best = w;
      }
    }
    ret[v] = best;
  }
  return ret;
}

inline std::vector<uintlen_t>
wayshrines_chain(uintlen_t start, const std::vector<uintlen_t> &par) noexcept {
  std::vector<uintlen_t> chain{start};
  uintlen_t cur = start;
  for (uintlen_t hops{}; hops < 32; ++hops) {
    if (par[cur] == cur || par[cur] == uintlen_t(-1))
      break;
    cur = par[cur];
    chain.push_back(cur);
  }
  return chain;
}

inline uintlen_t wayshrines_ncd(uintlen_t a, uintlen_t b,
                                const std::vector<uintlen_t> &par) noexcept {
  std::vector<uint8_t> on_path(par.size(), 0);
  for (uintlen_t x : wayshrines_chain(a, par))
    on_path[x] = 1;
  uintlen_t cur = b;
  for (uintlen_t hops{}; hops < 32; ++hops) {
    if (on_path[cur])
      return cur;
    if (par[cur] == uintlen_t(-1))
      break;
    cur = par[cur];
  }
  return uintlen_t(-1);
}

inline int run_wayshrines_fuzz() noexcept {
  lcg_t rng{};
  uintlen_t checks{};
  uintlen_t fails{};
  for (int iter{}; iter < 150; ++iter) {
    const uintlen_t n = uintlen_t(2 + rng.below(8));
    std::vector<std::vector<uintlen_t>> rows(n);
    for (uintlen_t u{}; u < n; ++u) {
      for (uintlen_t v{}; v < n; ++v) {
        if (u == v) {
          if (rng.below(16))
            continue;
        } else if (rng.below(4)) {
          continue;
        }
        if (std::ranges::find(rows[u], v) != rows[u].end())
          continue;
        rows[u].push_back(v);
      }
    }
    traversal_result_t<> g = make_basic_forest(rows);
    traversal_result_t<> inv = g.make_inv();
    std::vector<uintlen_t> brute = wayshrines_brute_idoms(rows, uintlen_t{0});
    std::vector<uintlen_t> lib =
        calculate_dominators_from_entry(uintlen_t{0}, g, inv);
    bool idom_ok = (lib.size() == n);
    for (uintlen_t v{}; idom_ok && v < n; ++v)
      idom_ok = (lib[v] == brute[v]);
    ++checks;
    fails += !idom_ok;
    auto forest =
        make_dominator_forest_given_dominators(std::vector<uintlen_t>(lib));
    bool forest_ok = (forest.node_count() == n);
    std::vector<uint8_t> appears(n, 0);
    std::vector<uintlen_t> parent_row(n, uintlen_t(-1));
    for (uintlen_t p{}; forest_ok && p < n; ++p)
      for (uintlen_t c : forest.get_row_of(p)) {
        if (c >= n || appears[c]) {
          forest_ok = false;
          break;
        }
        appears[c] = 1;
        parent_row[c] = p;
      }
    for (uintlen_t v{}; forest_ok && v < n; ++v) {
      const bool should = (brute[v] != uintlen_t(-1) && brute[v] != v);
      forest_ok = (appears[v] == should);
      if (should)
        forest_ok = forest_ok && (parent_row[v] == brute[v]);
    }
    ++checks;
    fails += !forest_ok;
    std::vector<uintlen_t> me =
        calculate_dominators_from_entries(std::vector<uintlen_t>{0}, g);
    bool multi_ok = (me.size() == n);
    for (uintlen_t v{}; multi_ok && v < n; ++v)
      multi_ok = (me[v] == lib[v]);
    ++checks;
    fails += !multi_ok;
    std::vector<std::vector<uintlen_t>> rev(n);
    for (uintlen_t u{}; u < n; ++u)
      for (uintlen_t v : rows[u])
        if (v < n)
          rev[v].push_back(u);
    const uintlen_t exit_node = n - 1;
    std::vector<uintlen_t> pbrute = wayshrines_brute_idoms(rev, exit_node);
    std::vector<uintlen_t> plib =
        calculate_post_dominators_from_exit(exit_node, g, inv);
    bool pdom_ok = (plib.size() == n);
    for (uintlen_t v{}; pdom_ok && v < n; ++v)
      pdom_ok = (plib[v] == pbrute[v]);
    ++checks;
    fails += !pdom_ok;
  }
  std::cout << "wayshrines: self-fuzz: " << checks << " checks, " << fails
            << " fails\n";
  return int(fails);
}

inline int run_wayshrines() noexcept {
  fact_log_t log{"wayshrines"};
  const auto &rows = wayshrines_rows();
  const auto &names = wayshrines_names();
  traversal_result_t<> g = make_basic_forest(rows);
  traversal_result_t<> inv = g.make_inv();
  log.eq("the kingdom holds ten sites and twelve one-way roads",
         uintlen_t(g.node_count() * 100 + g.edge_count()), uintlen_t(1012));
  std::vector<uintlen_t> idoms =
      calculate_dominators_from_entry(uintlen_t{0}, g, inv);
  log.eq("the dominator table has one row per site", idoms.size(),
         uintlen_t(10));
  log.eq("the Gate is its own immediate dominator", idoms[0], uintlen_t(0));
  log.eq("the Abbey stands directly under the Gate", idoms[1], uintlen_t(0));
  log.eq("both chapels sit directly under the Abbey",
         uintlen_t((idoms[2] == 1) + (idoms[3] == 1)), uintlen_t(2));
  log.eq("the Keep merges under the Abbey, not under a chapel", idoms[4],
         uintlen_t(1));
  log.note(idoms[4] != 2 && idoms[4] != 3,
           "neither chapel dominates the Keep (both roads reach it)");
  log.eq("the Pass rides under the Keep", idoms[5], uintlen_t(4));
  log.eq("the High Hold rides under the Pass", idoms[6], uintlen_t(5));
  log.eq("the Ramp and the Shrine sit directly under the High Hold",
         uintlen_t((idoms[7] == 6) + (idoms[8] == 6)), uintlen_t(2));
  log.eq("the Hermit answers the uint32(-1) unreachable sentinel", idoms[9],
         uintlen_t(-1));
  auto reach_shrine_without = [&](uintlen_t skip) noexcept {
    std::vector<uint8_t> seen(10, 0);
    if (skip == 0)
      return 0;
    std::vector<uintlen_t> stack{0};
    seen[0] = 1;
    while (!stack.empty()) {
      uintlen_t u = stack.back();
      stack.pop_back();
      for (uintlen_t v : rows[u]) {
        if (v == skip || seen[v])
          continue;
        seen[v] = 1;
        stack.push_back(v);
      }
    }
    return int(seen[8]);
  };
  uintlen_t blockers{};
  uintlen_t detours{};
  for (uintlen_t w : {1ul, 4ul, 5ul, 6ul})
    blockers += !reach_shrine_without(w);
  for (uintlen_t w : {2ul, 3ul, 7ul})
    detours += !!reach_shrine_without(w);
  log.eq("dropping the Abbey, Keep, Pass or Hold blocks every pilgrimage",
         blockers, uintlen_t(4));
  log.eq("dropping a chapel or the Ramp never blocks the Shrine road", detours,
         uintlen_t(3));
  std::vector<uintlen_t> shrine_chain = wayshrines_chain(8, idoms);
  std::vector<uintlen_t> ramp_chain = wayshrines_chain(7, idoms);
  std::string shrine_spelling{};
  for (uintlen_t u : shrine_chain)
    shrine_spelling.push_back(names[u]);
  log.eq("the Shrine's dominator chain spells six sites", shrine_chain.size(),
         uintlen_t(6));
  log.note(shrine_spelling == std::string("SHPKAG"),
           "the chain spells S,H,P,K,A,G climbing from the Shrine");
  log.eq("five strict dominators guard the Shrine road",
         uintlen_t(shrine_chain.size() - 1), uintlen_t(5));
  log.eq("the Ramp hangs from the very same chain length", ramp_chain.size(),
         uintlen_t(6));
  log.eq("nearest common dominator of Ramp and Shrine is the High Hold",
         wayshrines_ncd(7, 8, idoms), uintlen_t(6));
  log.eq("nearest common dominator of the chapels is the Abbey",
         wayshrines_ncd(2, 3, idoms), uintlen_t(1));
  log.eq("nearest common dominator of chapel B and the Keep is the Abbey",
         wayshrines_ncd(2, 4, idoms), uintlen_t(1));
  auto forest =
      make_dominator_forest_given_dominators(std::vector<uintlen_t>(idoms));
  log.eq("the dominator forest spans ten sites and eight tree edges",
         uintlen_t(forest.node_count() * 100 + forest.edge_count()),
         uintlen_t(1008));
  log.eq("the Abbey's children row is exactly B, C, K",
         uintlen_t(forest.get_row_of(1)[0] * 100 +
                   forest.get_row_of(1)[1] * 10 + forest.get_row_of(1)[2]),
         uintlen_t(234));
  log.eq("the High Hold's children row is exactly R, S",
         uintlen_t(forest.get_row_of(6)[0] * 10 + forest.get_row_of(6)[1]),
         uintlen_t(78));
  log.eq("the Gate's only child is the Abbey",
         uintlen_t(forest.get_row_of(0).size()), uintlen_t(1));
  log.eq("the Keep's only child is the Pass",
         uintlen_t(forest.get_row_of(4).size() == 1) +
             uintlen_t(forest.get_row_of(4)[0] == 5),
         uintlen_t(2));
  uintlen_t childless{};
  for (uintlen_t u{}; u < 10; ++u)
    childless += forest.get_row_of(u).empty();
  log.eq("five rows sit childless: chapels, Ramp, Shrine and Hermit", childless,
         uintlen_t(5));
  std::vector<uintlen_t> pidoms =
      calculate_post_dominators_from_exit(uintlen_t{8}, g, inv);
  log.eq("every walk out of the Gate first passes the Abbey (post-dom)",
         pidoms[0], uintlen_t(1));
  log.eq("the High Hold empties straight into the Shrine", pidoms[6],
         uintlen_t(8));
  log.eq("the Hermit's road still ends at the Shrine (post-doms walk "
         "backward)",
         pidoms[9], uintlen_t(1));
  log.eq("the Shrine is its own post-dominator (the exit)", pidoms[8],
         uintlen_t(8));
  std::vector<uintlen_t> gate_pchain = wayshrines_chain(0, pidoms);
  log.eq("the Gate's post-chain: A, K, P, H, S - five strict stations",
         uintlen_t(gate_pchain.size() - 1), uintlen_t(5));
  std::string gate_spelling{};
  for (uintlen_t u : gate_pchain)
    gate_spelling.push_back(names[u]);
  log.note(gate_spelling == std::string("GAKPHS"),
           "the homebound chain spells G,A,K,P,H,S");
  std::vector<uintlen_t> shrine_reversed = shrine_chain;
  std::ranges::reverse(shrine_reversed);
  log.note(shrine_reversed == gate_pchain,
           "the pilgrim chain and the homebound chain spell the same road");
  std::vector<uintlen_t> two_gates =
      calculate_dominators_from_entries(std::vector<uintlen_t>{1, 2}, g);
  log.eq("two gates: the Abbey and chapel B become their own roots",
         uintlen_t((two_gates[1] == 1) + (two_gates[2] == 2)), uintlen_t(2));
  log.eq("the Keep becomes its own root too (both gates reach it)",
         two_gates[4], uintlen_t(4));
  log.eq("chapel C still rides under the Abbey alone", two_gates[3],
         uintlen_t(1));
  log.eq("below the merge the old chain holds (P under K, S under H)",
         uintlen_t((two_gates[5] == 4) + (two_gates[8] == 6)), uintlen_t(2));
  log.eq("the Gate and the Hermit answer -1 under the two-gate regime",
         uintlen_t((two_gates[0] == uintlen_t(-1)) +
                   (two_gates[9] == uintlen_t(-1))),
         uintlen_t(2));
  std::vector<uintlen_t> one_gate =
      calculate_dominators_from_entries(std::vector<uintlen_t>{0}, g);
  bool same = (one_gate.size() == idoms.size());
  for (uintlen_t v{}; same && v < 10; ++v)
    same = (one_gate[v] == idoms[v]);
  log.note(same, "the single-gate multi-entry face equals the plain face");
  int fuzz_fails = run_wayshrines_fuzz();
  std::cout << "wayshrines: " << log.total << " facts, " << log.failed
            << " failed\n";
  return log.failed + fuzz_fails;
}

inline void wayshrines_draw_kingdom(screen_t &scr,
                                    const std::array<char, 10> &tag,
                                    const std::vector<uint8_t> &ring) noexcept {
  const std::array<cell_t, 10> pos{
      cell_t{4, 8},   cell_t{6, 20},  cell_t{10, 10}, cell_t{10, 28},
      cell_t{12, 40}, cell_t{15, 40}, cell_t{16, 52}, cell_t{18, 46},
      cell_t{18, 64}, cell_t{5, 68}};
  const auto &names = wayshrines_names();
  scr.draw_route({{4, 9}, {4, 20}, {5, 20}}, 'v');
  scr.draw_route({{7, 20}, {10, 20}}, '|');
  scr.draw_route({{10, 20}, {10, 11}}, '-');
  scr.stamp(10, 11, '<');
  scr.draw_route({{7, 22}, {10, 22}, {10, 27}}, '>');
  scr.draw_route({{11, 10}, {11, 40}}, 'v');
  scr.draw_route({{11, 28}, {11, 40}}, 'v');
  scr.draw_route({{13, 40}, {14, 40}}, 'v');
  scr.draw_route({{15, 41}, {15, 52}}, 'v');
  scr.draw_route({{17, 52}, {17, 46}}, '-');
  scr.stamp(17, 46, 'v');
  scr.draw_route({{17, 54}, {17, 64}}, 'v');
  scr.draw_route({{18, 47}, {18, 63}}, '>');
  scr.draw_route({{19, 63}, {19, 40}}, '-');
  scr.draw_route({{19, 40}, {16, 40}}, '|');
  scr.stamp(16, 40, '^');
  scr.draw_route({{6, 67}, {6, 21}}, '-');
  scr.stamp(6, 21, '<');
  for (uintlen_t u{}; u < 10; ++u) {
    std::string label =
        ring[u] ? std::string("[") + names[u] + "]" : std::string(1, names[u]);
    uintlen_t col = pos[u].c;
    if (ring[u] && col)
      --col;
    scr.node_label(pos[u].r, col, label);
    if (tag[u]) {
      uintlen_t tr = pos[u].r ? pos[u].r - 1 : pos[u].r;
      scr.stamp(tr, pos[u].c + 1, tag[u]);
    }
  }
}

inline void tui_wayshrines_frame(uintlen_t frame, std::string &out) noexcept {
  frame %= 12;
  screen_t scr{};
  static const std::array<std::string, 12> story{
      "the kingdom of ten sites, twelve one-way roads, one Gate, one Shrine",
      "the pilgrim asks: which waystations does EVERY Gate-to-Shrine road "
      "share?",
      "DOMINATORS: the Shrine's chain lights up - S,H,P,K,A,G",
      "the chain is a tree: every site hangs under one immediate dominator",
      "the merge: both chapels reach the Keep, but the Keep answers to A",
      "nearest common dominators: Ramp+Shrine share H, chapels share A",
      "the Hermit's road points INTO the kingdom - none points back (-1)",
      "GATE TOLL: drop the Keep and no pilgrim ever reaches the Shrine",
      "TWO GATES: open the Abbey and chapel B - each becomes its own root",
      "POST-DOMINATORS: flip the roads - where does every walk home end?",
      "the Gate's post-chain: A,K,P,H,S - every walk home ends at the Shrine",
      "the registrar closes the ledger: chains, forest, post-doms pinned"};
  frame_border(scr, "W A Y S H R I N E S -- the pilgrim ancestry scroll",
               story[frame]);
  std::array<char, 10> tag{};
  std::vector<uint8_t> ring(10, 0);
  if (frame == 2 || frame == 10) {
    tag = {'1', '2', 0, 0, '3', '4', '5', 0, '6', 0};
    if (frame == 2)
      ring[8] = ring[6] = ring[5] = ring[4] = ring[1] = ring[0] = 1;
    else
      ring[0] = ring[1] = ring[4] = ring[5] = ring[6] = ring[8] = 1;
  } else if (frame == 3) {
    tag = {'0', '1', '2', '2', '2', '3', '4', '5', '5', 0};
    ring[1] = 1;
  } else if (frame == 4) {
    ring[2] = ring[3] = ring[4] = 1;
    ring[1] = 1;
  } else if (frame == 5) {
    ring[2] = ring[3] = ring[7] = ring[8] = 1;
    tag[1] = '*';
    tag[6] = '*';
  } else if (frame == 6) {
    ring[9] = 1;
  } else if (frame == 7) {
    ring[4] = 1;
    tag[4] = 'X';
  } else if (frame == 8) {
    ring[1] = ring[2] = ring[4] = 1;
  }
  wayshrines_draw_kingdom(scr, tag, ring);
  if (frame == 0) {
    frame_status(scr, 20,
                 "roads: G-A A-B A-C B-K C-K K-P P-H H-R H-S R-S S-P Z-A "
                 "(all one-way)");
    frame_status(scr, 21,
                 "the question: which stations does EVERY "
                 "Gate-to-Shrine road share?");
    frame_status(scr, 22,
                 "keys: [x] = on the chain this frame, digits = "
                 "chain rank");
  } else if (frame <= 2) {
    frame_status(scr, 20,
                 "algorithm: dom_dominators.hpp -- "
                 "calculate_dominators_from_entry");
    frame_status(scr, 21,
                 "the idom table: G->G A->G B->A C->A K->A P->K "
                 "H->P R->H S->H");
    frame_status(scr, 22,
                 "the Hermit Z answers uint32(-1): no road reaches "
                 "it");
  } else if (frame == 3 || frame == 4) {
    frame_status(scr, 20,
                 "dom_forest.hpp: make_dominator_forest_given_"
                 "dominators builds the tree");
    frame_status(scr, 21,
                 "tree edges: 8 of them; children of A = B,C,K; "
                 "children of H = R,S");
    frame_status(scr, 22,
                 "the merge at the Keep: both chapel roads in, but "
                 "the idom is A");
  } else if (frame == 5 || frame == 7) {
    frame_status(scr, 20,
                 "nearest common dominators: NCD(R,S)=H, NCD(B,C)=A, "
                 "NCD(B,K)=A");
    frame_status(scr, 21,
                 "gate toll: removing K (or A, P, H) strands the "
                 "Shrine road");
    frame_status(scr, 22,
                 "removing a chapel or the Ramp never blocks - a "
                 "detour always exists");
  } else if (frame == 6) {
    frame_status(scr, 20,
                 "the Hermit's only road Z->A points into the "
                 "kingdom");
    frame_status(scr, 21,
                 "no road points back: the kernel answers the -1 "
                 "sentinel for Z");
    frame_status(scr, 22,
                 "post-dominators still reach Z backward: every "
                 "Z->A walk ends at S");
  } else if (frame == 8) {
    frame_status(scr, 20,
                 "calculate_dominators_from_entries({A,B}) via the "
                 "synthetic root");
    frame_status(scr, 21,
                 "new roots: A, B and K answer to themselves; Z and "
                 "G answer -1");
    frame_status(scr, 22,
                 "below the merge nothing changes: P under K, S "
                 "under H");
  } else if (frame == 9 || frame == 10) {
    frame_status(scr, 20,
                 "calculate_post_dominators_from_exit(S): run the "
                 "kernel on the flipped roads");
    frame_status(scr, 21,
                 "post-chain of G: A,K,P,H,S - five strict stations "
                 "guard the way home");
    frame_status(scr, 22,
                 "the pilgrim chain and the homebound chain spell "
                 "the same six sites");
  } else {
    frame_status(scr, 20,
                 "pinned: 10 sites, 12 roads, 8 tree edges, 5 strict "
                 "guardians");
    frame_status(scr, 21,
                 "pinned: the -1 sentinel, the two-gate regime, the "
                 "reversed post-chain");
    frame_status(scr, 22,
                 "one Lengauer-Tarjan sweep answers every ancestry "
                 "question asked here");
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
inline int run_test_graph_users_tui_comp_agent_a_usage_wayshrines(int argc,
                                                                  char **argv) {
  (void)argc;
  (void)argv;
  return run_wayshrines();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_TUICOMP_usage_wayshrines_FILE_
