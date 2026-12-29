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
#ifndef MJZ_SRC_USAGE_agent_g_domcrypt_FILE_
#define MJZ_SRC_USAGE_agent_g_domcrypt_FILE_
#include "../../../../dom_dominators.hpp"
#include "../../../../dom_forest.hpp"
#include "../../../../search_depth_first.hpp"
#include "../../../../search_dominance_intervals.hpp"

namespace mjz::graph_ns::test_ns {

inline constexpr uintlen_t dcx_width_v = 80;
inline constexpr uintlen_t dcx_height_v = 24;
inline constexpr uintlen_t dcx_frames_v = 12;

struct dcx_board_t {
  std::string lines[dcx_height_v];
  void put(uintlen_t y, uintlen_t x, std::string_view s) noexcept {
    if (y >= dcx_height_v || x >= dcx_width_v || s.empty())
      return;
    std::string &ln = lines[y];
    if (ln.size() < x)
      ln.resize(x, ' ');
    uintlen_t n = s.size();
    if (x + n > dcx_width_v)
      n = dcx_width_v - x;
    ln.replace(x, n, s.data(), n);
  }
  std::string flatten() const noexcept {
    std::string out;
    out.reserve(dcx_height_v * (dcx_width_v + 1));
    for (uintlen_t i = 0; i < dcx_height_v; ++i) {
      std::string ln = lines[i];
      if (ln.size() > dcx_width_v)
        ln.resize(dcx_width_v);
      ln.resize(dcx_width_v, ' ');
      out += ln;
      out += '\n';
    }
    return out;
  }
};

struct dcx_facts_t {
  const char *name{};
  uintlen_t total{};
  uintlen_t failed{};
  void ck(bool ok, std::string_view desc) noexcept {
    ++total;
    if (!ok)
      ++failed;
    std::printf("%s: %.*s ... %s\n", name, int(desc.size()), desc.data(),
                ok ? "PASS" : "FAIL");
  }
};

inline uint64_t dcx_lcg_(uint64_t &state) noexcept {
  state += 0x9e3779b97f4a7c15ull;
  uint64_t z = state;
  z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ull;
  z = (z ^ (z >> 27)) * 0x94d049bb133111ebull;
  return z ^ (z >> 31);
}

inline traversal_result_t<> dcx_crypt_() noexcept {
  return make_basic_forest(std::vector<std::vector<uintlen_t>>{
      {1, 2}, {3}, {3}, {4}, {5, 6}, {7}, {7}, {8}, {9}, {4}, {}});
}

inline bool dcx_reaches_(const std::vector<std::vector<uintlen_t>> &rows,
                         uintlen_t from, uintlen_t to, uintlen_t banned,
                         std::vector<uintlen_t> &seen) noexcept {
  if (from == banned || from >= rows.size())
    return false;
  std::fill(seen.begin(), seen.end(), 0u);
  std::vector<uintlen_t> stack{from};
  seen[from] = 1;
  while (!stack.empty()) {
    uintlen_t cur = stack.back();
    stack.pop_back();
    if (cur == to)
      return true;
    for (uintlen_t nxt : rows[cur]) {
      if (nxt >= rows.size() || nxt == banned || seen[nxt])
        continue;
      seen[nxt] = 1;
      stack.push_back(nxt);
    }
  }
  return false;
}

struct dcx_oracle_t {
  std::vector<std::vector<uintlen_t>> rows;
  std::vector<uintlen_t> seen;
  std::vector<uintlen_t> reachable;
  dcx_oracle_t(const traversal_result_t<> &g) : rows(g.node_count()) {
    for (uintlen_t b = 0; b < g.node_count(); ++b)
      rows[b].assign(g.range()[b].begin(), g.range()[b].end());
    seen.assign(g.node_count(), 0);
    reachable.assign(g.node_count(), 0);
    reachable[0] = 1;
    std::vector<uintlen_t> stack{0};
    while (!stack.empty()) {
      uintlen_t cur = stack.back();
      stack.pop_back();
      for (uintlen_t nxt : rows[cur])
        if (nxt < rows.size() && !reachable[nxt]) {
          reachable[nxt] = 1;
          stack.push_back(nxt);
        }
    }
  }
  bool dom(uintlen_t d, uintlen_t v) noexcept {
    if (d >= rows.size() || v >= rows.size() || !reachable[v])
      return false;
    if (d == v)
      return true;
    return !reach_avoiding(0, v, d);
  }
  bool reach_avoiding(uintlen_t from, uintlen_t to, uintlen_t banned) noexcept {
    return dcx_reaches_(rows, from, to, banned, seen);
  }
  std::vector<uintlen_t> idoms() noexcept {
    uintlen_t n = uintlen_t(rows.size());
    std::vector<std::vector<uintlen_t>> doms(n);
    for (uintlen_t v = 0; v < n; ++v) {
      if (!reachable[v])
        continue;
      for (uintlen_t d = 0; d < n; ++d)
        if (dom(d, v))
          doms[v].push_back(d);
    }
    std::vector<uintlen_t> ret(n, uintlen_t(-1));
    for (uintlen_t v = 0; v < n; ++v) {
      if (!reachable[v])
        continue;
      if (v == 0) {
        ret[v] = 0;
        continue;
      }
      uintlen_t strict = uintlen_t(doms[v].size()) - 1;
      for (uintlen_t d : doms[v]) {
        if (d == v)
          continue;
        if (uintlen_t(doms[d].size()) == strict)
          ret[v] = d;
      }
    }
    return ret;
  }
};

inline int run_domcrypt() noexcept {
  dcx_facts_t f{"domcrypt", 0, 0};
  traversal_result_t<> g = dcx_crypt_();
  auto preds = g.make_inv();
  auto idoms = calculate_dominators_from_entry(uintlen_t(0), g, preds);
  auto forest = make_dominator_forest_given_dominators(idoms);
  auto kids = forest.range();
  auto ivs =
      calculate_dominance_intervals_given_dominators_and_forest(forest, idoms);
  auto dominates = is_superset_interval_of_fn(ivs.first, ivs.second);
  dcx_oracle_t oracle(g);

  const char *room_name[11] = {"GATE OF ALL PATHS",
                               "TWIN CORRIDOR W",
                               "TWIN CORRIDOR E",
                               "CROSSING OF CHOICES",
                               "THE WARDEN'S VAULT",
                               "RIVAL STAIR N",
                               "RIVAL STAIR S",
                               "THE ANTECHAMBER",
                               "WHISPERING HALL",
                               "THE KEY DEPTHS",
                               "THE VOID"};
  f.ck(std::string(room_name[4]).find("VAULT") != std::string::npos,
       "room 4 lore names the warden's vault");

  std::vector<uintlen_t> hand{0, 0, 0, 0, 3, 4, 4, 4, 7, 8, uintlen_t(-1)};
  f.ck(idoms == hand, "the eleven ladders match the hand-drawn crypt map");
  f.ck(idoms[0] == 0, "room 0 is its own ladder: the entry answers to itself");
  f.ck(idoms[3] == 0, "the crossing's ladder skips both twins to the gate");
  f.ck(idoms[7] == 4, "the antechamber ladders past both stairs to the vault");
  f.ck(idoms[10] == uintlen_t(-1), "the void room has no ladder: idom -1");
  f.ck(forest.node_count() == 11, "the map keeps a row for every room");
  f.ck(forest.edge_count() == 9, "ten reached rooms hang on nine map edges");
  std::vector<uintlen_t> kids0(kids[0].begin(), kids[0].end());
  std::vector<uintlen_t> kids4(kids[4].begin(), kids[4].end());
  std::vector<uintlen_t> want0{1, 2, 3};
  std::vector<uintlen_t> want4{5, 6, 7};
  f.ck(kids0 == want0, "the gate branches to rooms 1, 2 and 3");
  f.ck(kids4 == want4, "the vault branches to rooms 5, 6 and 7");
  f.ck(kids[9].empty(), "the key depths are the deepest dead end");
  uintlen_t branch_rooms = 0;
  uintlen_t depth_max = 0;
  uintlen_t depth_at[11] = {};
  for (uintlen_t r = 0; r < 11; ++r) {
    if (kids[r].size() >= 2)
      ++branch_rooms;
    uintlen_t d = 0, cur = r;
    while (cur != uintlen_t(-1) && idoms[cur] != cur) {
      cur = idoms[cur];
      ++d;
    }
    depth_at[r] = (idoms[r] == uintlen_t(-1)) ? uintlen_t(-1) : d;
    if (idoms[r] != uintlen_t(-1)) {
      depth_max = depth_max > d ? depth_max : d;
    }
  }
  f.ck(branch_rooms == 2, "only the gate and the vault fork the map");
  f.ck(depth_at[9] == 5, "five ladders from the key depths to daylight");
  f.ck(depth_max == 5, "no room sits deeper than the key depths");
  bool all_home = true;
  for (uintlen_t r = 0; r < 11; ++r) {
    if (r == 10) {
      if (idoms[r] != uintlen_t(-1))
        all_home = false;
      continue;
    }
    uintlen_t cur = r, hops = 0;
    while (idoms[cur] != uintlen_t(-1) && idoms[cur] != cur && hops < 12) {
      cur = idoms[cur];
      ++hops;
    }
    if (cur != 0)
      all_home = false;
  }
  f.ck(all_home, "every ladder ride ends at the gate (or the void's own -1)");
  f.ck(dominates(4, 4) && dominates(4, 5) && dominates(4, 6) &&
           dominates(4, 7) && dominates(4, 8) && dominates(4, 9),
       "the warden's vault owns the whole lower crypt");
  f.ck(!dominates(4, 3) && !dominates(4, 2),
       "the warden owns nothing above his own door");
  f.ck(dominates(3, 9), "the crossing controls every path to the keys");
  f.ck(dominates(1, 1) && !dominates(1, 3), "the west twin owns only itself");
  bool gate_rules = true;
  for (uintlen_t r = 0; r < 11; ++r)
    if (r != 0 && dominates(r, 0))
      gate_rules = false;
  f.ck(gate_rules, "no room dominates the gate of all paths");
  std::vector<uintlen_t> ib(11, 0), ie(11, 0), par(11, 0);
  uintlen_t tree_n = 0, back_n = 0, fwd_n = 0, cross_n = 0;
  uintlen_t back_from = uintlen_t(-1), back_to = uintlen_t(-1);
  std::vector<uintlen_t> visit{0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10};
  calculate_depth_first_intervals(
      ib, ie, par, g, visit, [](uintlen_t, uintlen_t, uintlen_t) noexcept {},
      [&](edge_id_t<> e) noexcept {
        ++tree_n;
        (void)e;
      },
      [&](edge_id_t<> e) noexcept {
        ++back_n;
        back_from = e.from;
        back_to = e.to;
      },
      [&](edge_id_t<> e) noexcept {
        ++cross_n;
        (void)e;
      },
      [&](edge_id_t<> e) noexcept {
        ++fwd_n;
        (void)e;
      },
      [](uintlen_t, uintlen_t, uintlen_t) noexcept {});
  f.ck(tree_n == 9, "the explorer's rope finds nine tree passages");
  f.ck(back_n == 1, "exactly one portal trap prowls the crypt");
  f.ck(back_from == 9 && back_to == 4,
       "the portal trap is the 9->4 warp from the key depths");
  f.ck(dominates(4, 9), "the trap springs inside the warden's territory");
  f.ck(fwd_n == 0,
       "no forward shortcut: nothing in the crypt is numbered early");
  f.ck(cross_n == 2, "two cross-passages (2->3, 6->7) join rooms already past");
  f.ck(oracle.dom(4, 9) && oracle.dom(0, 9) && !oracle.dom(1, 9),
       "the brute oracle agrees: vault and gate own the key run, twin W does "
       "not");
  f.ck(oracle.idoms() == idoms, "brute dominators match the lib ladders");
  f.ck(oracle.dom(back_to, back_from),
       "the trap's target dominates its source");

  uint64_t rng = 0x9e3779b97f4a7c15ull;
  uintlen_t checks = 0;
  uintlen_t fuzz_fails = 0;
  for (uintlen_t round = 0; round < 120; ++round) {
    uintlen_t n = 5 + uintlen_t(dcx_lcg_(rng) % 9);
    std::vector<std::vector<uintlen_t>> rows(n);
    for (uintlen_t b = 0; b < n; ++b) {
      uintlen_t deg = uintlen_t(dcx_lcg_(rng) % 4);
      for (uintlen_t k = 0; k < deg; ++k)
        rows[b].push_back(uintlen_t(dcx_lcg_(rng) % n));
    }
    traversal_result_t<> fg = make_basic_forest(rows);
    auto fpreds = fg.make_inv();
    auto fidoms = calculate_dominators_from_entry(uintlen_t(0), fg, fpreds);
    auto fforest = make_dominator_forest_given_dominators(fidoms);
    auto fkids = fforest.range();
    dcx_oracle_t forc(fg);
    auto oidoms = forc.idoms();
    for (uintlen_t v = 0; v < n; ++v) {
      ++checks;
      if (fidoms[v] != oidoms[v])
        ++fuzz_fails;
    }
    for (uintlen_t p = 0; p < n; ++p) {
      for (uintlen_t v : fkids[p]) {
        ++checks;
        if (fidoms[v] != p || !forc.dom(p, v))
          ++fuzz_fails;
      }
    }
    std::vector<uintlen_t> fib(n, 0), fie(n, 0), fpar(n, 0);
    uintlen_t ftree = 0, fback = 0, ffwd = 0, fcross = 0;
    std::vector<uintlen_t> fvis(n);
    std::vector<pair_t<uintlen_t, uintlen_t>> lib_backs;
    for (uintlen_t i = 0; i < n; ++i)
      fvis[i] = i;
    calculate_depth_first_intervals(
        fib, fie, fpar, fg, fvis,
        [](uintlen_t, uintlen_t, uintlen_t) noexcept {},
        [&](edge_id_t<> ed) noexcept {
          ++ftree;
          (void)ed;
        },
        [&](edge_id_t<> ed) noexcept {
          ++fback;
          lib_backs.push_back({ed.from, ed.to});
        },
        [&](edge_id_t<> ed) noexcept {
          ++fcross;
          (void)ed;
        },
        [&](edge_id_t<> ed) noexcept {
          ++ffwd;
          (void)ed;
        },
        [](uintlen_t, uintlen_t, uintlen_t) noexcept {});
    ++checks;
    if (ftree + fback + ffwd + fcross != fg.edge_count())
      ++fuzz_fails;
    for (uintlen_t u = 0; u < n; ++u) {
      for (uintlen_t v : rows[u]) {
        if (v >= n || !forc.reachable[u] || !forc.reachable[v])
          continue;
        if (!forc.dom(v, u))
          continue;
        ++checks;
        bool found = false;
        for (auto &be : lib_backs)
          if (be.first == u && be.second == v)
            found = true;
        if (!found)
          ++fuzz_fails;
      }
    }
  }
  std::printf("self-fuzz: %llu checks, %llu fails\n",
              (unsigned long long)checks, (unsigned long long)fuzz_fails);

  std::printf("domcrypt: %llu facts, %llu failed\n",
              (unsigned long long)f.total, (unsigned long long)f.failed);
  return f.failed ? 1 : 0;
}

inline void tui_domcrypt_frame(uintlen_t frame, std::string &out) noexcept {
  frame = frame % dcx_frames_v;
  dcx_board_t b;
  uintlen_t party[dcx_frames_v] = {0, 0, 1, 3, 4, 9, 9, 8, 7, 4, 0, 0};
  const char *lore[11] = {"0 GATE OF ALL PATHS", "1 TWIN CORRIDOR W",
                          "2 TWIN CORRIDOR E",   "3 CROSSING OF CHOICES",
                          "4 WARDEN'S VAULT",    "5 RIVAL STAIR N",
                          "6 RIVAL STAIR S",     "7 THE ANTECHAMBER",
                          "8 WHISPERING HALL",   "9 KEY DEPTHS (leaf, depth 5)",
                          "10 THE VOID"};
  struct spot_t {
    uintlen_t y, x;
  };
  spot_t spot[11] = {{4, 34},  {6, 10},  {6, 50},  {8, 30},  {10, 30}, {12, 10},
                     {12, 50}, {14, 30}, {16, 30}, {18, 30}, {5, 62}};
  if (frame == 11) {
    b.put(0, 2,
          "== THE CRYPT OF DOMINATORS == you escaped the dominance forest");
    b.put(3, 2,
          "the map was the dominator tree; the traps were the back edges;");
    b.put(4, 2, "fast travel rode idom ladders; the void stayed unvisited.");
    b.put(6, 2, "ladders (idoms):   0 <- 1,2,3   3 <- 4   4 <- 5,6,7");
    b.put(7, 2, "                   7 <- 8       8 <- 9   10 <- nothing (-1)");
    b.put(9, 2, "trap: the single back edge 9->4, and its target dominates");
    b.put(10, 2,
          "      its source: the trap springs inside warden 4's territory.");
    b.put(12, 2, "territory: vault 4 owns rooms 4..9; gate 0 owns everything;");
    b.put(13, 2, "           west twin 1 owns only itself.");
    b.put(15, 2,
          "depths: room 9 rides five ladders to daylight -- the key room.");
    b.put(17, 2,
          "DFS classes: 9 tree passages, 1 portal trap, 2 cross-passages,");
    b.put(18, 2, "             0 forward shortcuts.");
    b.put(20, 2, "victory: every path in the crypt bent through room 0.");
    b.put(
        22, 2,
        "dom_dominators + dom_forest: idoms, children, intervals, DFS classes");
    out = b.flatten();
    return;
  }
  b.put(0, 2,
        frame == 10 ? "== THE CRYPT OF DOMINATORS == VICTORY AT THE GATE"
                    : "== THE CRYPT OF DOMINATORS == a dominator-tree crawl");
  b.put(1, 2,
        "the ladder in each room is its immediate dominator (fast travel)");
  b.put(2, 2, frame >= 5 ? "keys: [X] key of depths" : "keys: [ ] no key yet");
  if (frame >= 7 && frame <= 9)
    b.put(2, 40, "ladder ride: 9->8->7->4->3->0");
  b.put(3, 34, "|");
  b.put(5, 24, "/   \\");
  b.put(7, 30, "\\ /");
  b.put(9, 34, "|");
  b.put(11, 22, "/   \\");
  b.put(13, 26, "\\   /");
  b.put(15, 34, "|");
  b.put(17, 34, "|");
  for (uintlen_t r = 0; r < 11; ++r) {
    const char *mark = (r == party[frame]) ? "+>>" : "+--";
    char line[80];
    std::snprintf(line, sizeof line, "%s %s", mark, lore[r]);
    b.put(spot[r].y, spot[r].x, line);
  }
  if (frame == 5)
    b.put(19, 30, "<< you take the KEY >>");
  if (frame == 6) {
    b.put(3, 50, "!! PORTAL TRAP 9->4 FIRES !!");
    b.put(4, 50, "(the back edge loops you home)");
    b.put(19, 30, "<< you fall up the back edge >>");
  }
  if (frame == 10)
    b.put(5, 34, "<< the warden is sealed >>");
  if (frame == 6)
    b.put(20, 2,
          "log: the depths' portal spits you up the back edge to the vault!");
  else if (frame == 5)
    b.put(20, 2, "log: depth 5: the deepest room in the forest keeps the key.");
  else if (frame == 7 || frame == 8)
    b.put(20, 2, "log: idom ladders leap you up one dominator per hop.");
  else if (frame == 9)
    b.put(20, 2, "log: keys collected, warden sealed, gate resealed: victory.");
  else if (frame < 4)
    b.put(20, 2, "log: the crypt map IS the dominator forest of the flow.");
  else
    b.put(20, 2,
          "log: territory = dominance; ladders = idoms; traps = back edges.");
  b.put(22, 2,
        "dom_dominators + dom_forest: idoms, children, intervals, DFS classes");
  out = b.flatten();
}

}; // namespace mjz::graph_ns::test_ns

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : int
// run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) with _ being / -- the
// cmake wrapper ( the generated tus/<slug>.cpp ) calls this face over
// this program 's own run entry ( the historical spelling stays ) .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int run_test_graph_users_tui_comp_agent_g_usage_domcrypt(int argc,
                                                                char **argv) {
  (void)argc;
  (void)argv;
  return run_domcrypt();
}
} // namespace mjz::graph_ns::test_ns

#endif
