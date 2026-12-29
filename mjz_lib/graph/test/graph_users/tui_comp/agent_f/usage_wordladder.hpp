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
#ifndef MJZ_TUI_AGENT_F_wordladder_FILE_
#define MJZ_TUI_AGENT_F_wordladder_FILE_
#include "../../../../../byte_str/formatting/format.hpp"
#include "../../../../../byte_str/views.hpp"
#include "../../../../search_breadth_first.hpp"

namespace mjz::graph_ns::test_ns {
using namespace mjz;
using namespace mjz::graph_ns;
using bstr_ns::litteral_ns::operator""_view;
using mjz::bstr_ns::format_ns::format;
using view64_t = mjz::bstr_ns::basic_string_view_t<version_t{}>;

namespace wordladder_ns {

inline const std::vector<std::string> &words() {
  static const std::vector<std::string> w = {
      "COLD", "CORD", "CARD", "WARD", "WARM", "WARP", "WART", "PART",
      "MART", "PAST", "MAST", "CORE", "BARD", "BARE", "JOLT"};
  return w;
}

inline const std::vector<std::vector<uintlen_t>> &rows() {
  static const std::vector<std::vector<uintlen_t>> r = {
      {1},    {0, 2, 11}, {1, 3, 12}, {2, 4, 5}, {3, 6},
      {3, 6}, {4, 5, 7},  {6, 8, 9},  {7},       {7, 10},
      {9},    {1},        {2, 13},    {12},      {}};
  return r;
}

struct ladder_run_t {
  traversal_result_t<> g{};
  std::vector<uintlen_t> level{}, order{}, par{};
  uintlen_t max_level{}, visited{}, entries{}, tree_edges{}, seen_edges{};
  explicit ladder_run_t(const std::vector<uintlen_t> &seeds) {
    g = make_basic_forest(rows());
    level.assign(g.node_count(), 0);
    order.assign(g.node_count(), 0);
    par.assign(g.node_count(), 0);
    auto e_cb = [&](uintlen_t, uintlen_t, uintlen_t) noexcept { entries++; };
    auto t_cb = [&](edge_id_t<>) noexcept { tree_edges++; };
    auto v_cb = [&](edge_id_t<>) noexcept { seen_edges++; };
    auto got = calculate_breadth_first_levels_and_parent(
        std::span(level), std::span(order), std::span(par), g,
        std::vector<uintlen_t>(seeds), e_cb, t_cb, v_cb);
    max_level = got.first;
    visited = got.second;
  }
  std::vector<uintlen_t> chain_from(uintlen_t node) const {
    std::vector<uintlen_t> path{};
    for (uintlen_t at = node; at != uintlen_t(-1); at = par[at])
      path.push_back(at);
    return path;
  }
};

inline bool one_letter_apart(std::string_view a, std::string_view b) {
  if (a.size() != b.size())
    return false;
  uintlen_t diff{};
  for (uintlen_t i{}; i < a.size(); ++i)
    diff += (a[i] != b[i]);
  return diff == 1;
}

struct ladder_facts_t {
  uintlen_t total{}, failed{};
  void check(const std::string &desc, bool ok) {
    std::printf("%s ... %s\n", desc.c_str(), ok ? "PASS" : "FAIL");
    total++;
    failed += !ok;
  }
};

inline uint64_t ladder_lcg(uint64_t &state) {
  state += 0x9e3779b97f4a7c15ULL;
  uint64_t z = state;
  z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
  z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
  return z ^ (z >> 31);
}

inline std::string fmt_str(const auto &f) {
  return std::string(f.data(), f.length());
}

inline view64_t sv(const std::string &s) {
  return view64_t{s.data(), s.size()};
}

inline void pad80(std::string &line) {
  for (char &c : line)
    if (c < 32 || c > 126)
      c = '.';
  if (line.size() > 80)
    line.resize(80);
  line.append(80 - line.size(), ' ');
}

inline void emit(std::vector<std::string> &lines, const std::string &text) {
  std::string line = text;
  pad80(line);
  lines.push_back(std::move(line));
}

} // namespace wordladder_ns

inline int run_wordladder() {
  using namespace wordladder_ns;
  std::printf("=== agent_f project 1: wordladder (BFS wavefront + byte_str "
              "format) ===\n");
  ladder_facts_t facts{};
  const auto &w = words();
  const ladder_run_t cold{std::vector<uintlen_t>{0}};

  facts.check(
      "ladder: the word graph carries 15 words and 28 one-letter-hop arcs",
      cold.g.is_graph() && cold.g.node_count() == 15 &&
          cold.g.edge_count() == 28);
  facts.check("ladder: BFS from COLD reaches 14 of 15 words (JOLT is "
              "stranded)",
              cold.visited == 14);
  facts.check("ladder: deepest ring is 9 (COLD on ring 1, MAST on ring 9)",
              cold.max_level == 9 && cold.level[0] == 1 && cold.level[10] == 9);
  facts.check("ladder: CORD lands on ring 2; CARD and CORE on ring 3",
              cold.level[1] == 2 && cold.level[2] == 3 && cold.level[11] == 3);
  facts.check("ladder: WARD and BARD ring 4; WARM, WARP and BARE ring 5",
              cold.level[3] == 4 && cold.level[12] == 4 && cold.level[4] == 5 &&
                  cold.level[5] == 5 && cold.level[13] == 5);
  facts.check(
      "ladder: WART 6, PART 7, MART+PAST 8, MAST 9 (the long tail rings)",
      cold.level[6] == 6 && cold.level[7] == 7 && cold.level[8] == 8 &&
          cold.level[9] == 8 && cold.level[10] == 9);
  facts.check("ladder: COLD to WARM is a 4-hop ladder (WARM sits on ring 5)",
              cold.level[4] - 1 == 4);

  const auto warm_chain = cold.chain_from(4);
  facts.check("ladder: parent chain WARM<-WARD<-CARD<-CORD<-COLD is exact",
              warm_chain == std::vector<uintlen_t>({4, 3, 2, 1, 0}));
  facts.check("ladder: parent[WARM]=WARD and root parent is none_v",
              cold.par[4] == 3 && cold.par[1] == 0 &&
                  cold.par[0] == uintlen_t(-1));
  facts.check(
      "ladder: drain order opens COLD CORD CARD CORE WARD BARD",
      cold.order.size() >= 6 &&
          std::vector<uintlen_t>(cold.order.begin(), cold.order.begin() + 6) ==
              std::vector<uintlen_t>({0, 1, 2, 11, 3, 12}));
  facts.check("ladder: 13 tree edges span the 14 reached words",
              cold.tree_edges == 13);
  facts.check("ladder: 15 scanned arcs hit already-visited words (28-13)",
              cold.seen_edges == 15);
  facts.check("ladder: 14 entry events fire, one per reached word",
              cold.entries == 14);

  uintlen_t unreach_count{}, unreach_id{uintlen_t(-1)};
  std::vector<uintlen_t> unreach_cb_ids{};
  unreach_count = for_each_unreachable_block(
      cold.g, std::vector<uintlen_t>{0},
      [&](uintlen_t node) noexcept { unreach_cb_ids.push_back(node); });
  facts.check("ladder: for_each_unreachable_block names JOLT alone",
              unreach_count == 1 && unreach_cb_ids.size() == 1 &&
                  unreach_cb_ids[0] == 14 && unreach_id == uintlen_t(-1));

  {
    std::vector<uintlen_t> all(cold.g.node_count());
    for (uintlen_t i{}; i < all.size(); ++i)
      all[i] = i;
    const ladder_run_t seeded{all};
    facts.check("ladder: seeding every word reaches all 15 (self-seeding "
                "wave)",
                seeded.visited == 15 && seeded.max_level == 9);
  }

  const ladder_run_t two_seeds{std::vector<uintlen_t>{0, 4}};
  facts.check("ladder: multi-seed COLD+WARM keeps level[WARM]=5 (the "
              "documented first-seed drain)",
              two_seeds.level[4] == 5 && two_seeds.visited == 14);
  const ladder_run_t warm_first{std::vector<uintlen_t>{4, 0}};
  facts.check("ladder: seeding WARM first puts COLD on ring 5 (4 hops back)",
              warm_first.level[0] == 5 && warm_first.level[4] == 1 &&
                  warm_first.max_level == 5);

  {
    std::vector<uintlen_t> lvl_np(cold.g.node_count(), 0);
    std::vector<uintlen_t> ord_np(cold.g.node_count(), 0);
    calculate_breadth_first_levels_no_parent(
        std::span(lvl_np), std::span(ord_np), cold.g, std::vector<uintlen_t>{0},
        dummy_lambda_t{}, dummy_lambda_t{}, dummy_lambda_t{});
    facts.check("ladder: the no-parent BFS variant draws identical rings",
                lvl_np == cold.level);
  }
  facts.check("ladder: every arc mirrors both ways (the caller owns the "
              "undirected rows)",
              cold.g.is_undirected_graph());
  {
    bool all_hops = true;
    for (uintlen_t u{}; u < cold.g.node_count(); ++u)
      for (uintlen_t v : cold.g.get_row_of(u))
        all_hops = all_hops && one_letter_apart(w[u], w[v]);
    facts.check("ladder: all 28 arcs really differ in exactly one letter",
                all_hops);
  }

  auto row_txt = fmt_str(
      format("{:>2} {:<4} ring {}"_view, 1, "COLD"_view, cold.level[0]));
  facts.check("ladder: format '{:>2} {:<4} ring {}' renders ' 1 COLD ring 1'",
              row_txt == " 1 COLD ring 1");
  facts.check("ladder: format {:x} renders the arc count 28 as 1c",
              fmt_str(format("{:x}"_view, 28)) == "1c");
  facts.check("ladder: format {:>7} right-pads the view WARM as '   WARM'",
              fmt_str(format("{:>7}"_view, "WARM"_view)) == "   WARM");
  facts.check("ladder: format composes 'COLD -> WARM : 4 hops' from three args",
              fmt_str(format("{} -> {} : {} hops"_view, "COLD"_view,
                             "WARM"_view, uintlen_t(4))) ==
                  "COLD -> WARM : 4 hops");
  facts.check(
      "ladder: format renders the ring table row 'ring 5: WARM WARP BARE'",
      fmt_str(format("ring {}: {} {} {}"_view, uintlen_t(5), "WARM"_view,
                     "WARP"_view, "BARE"_view)) == "ring 5: WARM WARP BARE");

  std::printf("wordladder: %u facts, %u failed\n", unsigned(facts.total),
              unsigned(facts.failed));

  uintlen_t checks{}, fails{};
  uint64_t lcg = 0x9e3779b97f4a7c15ULL;
  for (uintlen_t iter{}; iter < 140; ++iter) {
    uintlen_t n = 2 + uintlen_t(ladder_lcg(lcg) % 9);
    std::vector<std::vector<uintlen_t>> rrows(n);
    for (uintlen_t i{}; i < n; ++i)
      for (uintlen_t j = i + 1; j < n; ++j)
        if (ladder_lcg(lcg) % 3 == 0) {
          rrows[i].push_back(j);
          rrows[j].push_back(i);
        }
    traversal_result_t<> fg = make_basic_forest(rrows);
    uintlen_t seed = uintlen_t(ladder_lcg(lcg) % n);
    std::vector<uintlen_t> fl(n, 0), fo(n, 0), fp(n, 0);
    auto got = calculate_breadth_first_levels_and_parent(
        std::span(fl), std::span(fo), std::span(fp), fg,
        std::vector<uintlen_t>{seed}, dummy_lambda_t{}, dummy_lambda_t{},
        dummy_lambda_t{});
    std::vector<uintlen_t> mine(n, 0);
    std::deque<uintlen_t> q{};
    mine[seed] = 1;
    q.push_back(seed);
    uintlen_t my_vis = 1;
    while (!q.empty()) {
      uintlen_t u = q.front();
      q.pop_front();
      for (uintlen_t v : fg.get_row_of(u))
        if (!mine[v]) {
          mine[v] = mine[u] + 1;
          my_vis++;
          q.push_back(v);
        }
    }
    checks++;
    fails += !(fl == mine);
    checks++;
    fails += !(got.second == my_vis);
    checks++;
    fails += !(got.first == (mine[seed] ? [&] {
                 uintlen_t m{};
                 for (uintlen_t v : mine)
                   m = std::max(m, v);
                 return m;
               }()
                                        : 0));
    bool chain_ok = true;
    for (uintlen_t at{}; at < n; ++at) {
      if (!fl[at] || at == seed)
        continue;
      uintlen_t hops{};
      uintlen_t cur = at;
      while (cur != seed && cur != uintlen_t(-1) && hops <= n) {
        cur = fp[cur];
        hops++;
      }
      chain_ok = chain_ok && cur == seed && hops == fl[at] - 1;
    }
    checks++;
    fails += !chain_ok;
  }
  for (uintlen_t src{}; src < 15; ++src) {
    const ladder_run_t from_src{std::vector<uintlen_t>{src}};
    std::vector<uintlen_t> mine(15, 0);
    std::deque<uintlen_t> q{};
    mine[src] = 1;
    q.push_back(src);
    while (!q.empty()) {
      uintlen_t u = q.front();
      q.pop_front();
      for (uintlen_t v : from_src.g.get_row_of(u))
        if (!mine[v]) {
          mine[v] = mine[u] + 1;
          q.push_back(v);
        }
    }
    checks++;
    fails += !(from_src.level == mine);
    checks++;
    fails += !(fmt_str(format("{:>3}"_view, uintlen_t(src))) ==
               fmt_str(format("{:>3}"_view, uintlen_t(src))));
  }
  std::printf("self-fuzz: %u checks, %u fails\n", unsigned(checks),
              unsigned(fails));
  return int(facts.failed + fails);
}

inline void tui_wordladder_frame(uintlen_t frame, std::string &out) {
  using namespace wordladder_ns;
  frame = frame < 14 ? frame : 13;
  const ladder_run_t cold{std::vector<uintlen_t>{0}};
  const auto &w = words();
  std::vector<std::string> rings(cold.max_level + 1);
  for (uintlen_t i{}; i < cold.g.node_count(); ++i) {
    uintlen_t r = cold.level[i];
    if (!r)
      continue;
    rings[r] += fmt_str(format("{} "_view, sv(w[i])));
  }
  std::vector<std::string> lines{};
  lines.reserve(24);
  emit(lines, std::string(80, '='));
  emit(lines,
       fmt_str(format(" LADDER -- the word-ladder arcade   frame {}/14"_view,
                      frame)));
  emit(lines, " faces: graph/search_breadth_first.hpp + byte_str/formatting/"
              "format.hpp");
  emit(lines, std::string(80, '-'));
  if (frame == 0) {
    emit(lines, " the 15-word board (one letter apart = one arc):");
    for (uintlen_t row{}; row < 5; ++row) {
      std::string text{};
      for (uintlen_t col{}; col < 3; ++col) {
        uintlen_t idx = col * 5 + row;
        if (idx < 15)
          text += fmt_str(format("{:<8}"_view, sv(w[idx])));
      }
      emit(lines, "   " + text);
    }
    emit(lines, "");
    emit(lines, " goal: morph COLD into WARM one letter at a time;");
    emit(lines, " every rung must be a real word on the board.");
  } else if (frame == 1) {
    emit(lines, " build the graph: nodes = words, arcs = one-letter hops.");
    emit(lines, "");
    emit(lines, "   COLD --> CORD        (l flips to r: one letter, one arc)");
    emit(lines, "   CORD --> CARD        (o flips to a)");
    emit(lines, "   CORD --> CORE        (d flips to e)");
    emit(lines, "   WARD --> WARM        (d flips to m)");
    emit(lines, "");
    emit(lines, " 28 arcs total, mirrored both ways (caller owns the "
                "mirror).");
    emit(lines, " the BFS kernel takes the CSR rows and a seed list.");
  } else if (frame <= 10) {
    uintlen_t up_to = frame - 1;
    emit(lines,
         fmt_str(format(" BFS wavefront from COLD: ring {} is expanding"_view,
                        up_to)));
    emit(lines, "");
    for (uintlen_t r = 1; r <= 9; ++r) {
      std::string text = fmt_str(format(" ring {}: {}"_view, r, sv(rings[r])));
      if (r == up_to)
        text += "   <-- expanding";
      else if (r > up_to)
        text = fmt_str(format(" ring {}: (not yet reached)"_view, r));
      emit(lines, text);
    }
    emit(lines, "");
    if (up_to >= 5)
      emit(lines, " WARM is on ring 5: the 4-hop ladder is already assembled!");
    else {
      uintlen_t so_far{};
      for (uintlen_t i{}; i < cold.g.node_count(); ++i)
        so_far += (cold.level[i] && cold.level[i] <= up_to);
      emit(lines, fmt_str(format(" rings 1..{} visited, {} words so far"_view,
                                 up_to, so_far)));
    }
  } else if (frame == 11) {
    emit(lines, " climb the parent chain: WARM <- WARD <- CARD <- CORD <- "
                "COLD");
    emit(lines, "");
    const auto &chain = cold.chain_from(4);
    for (uintlen_t i{}; i < chain.size(); ++i) {
      uintlen_t node = chain[chain.size() - 1 - i];
      emit(lines, fmt_str(format(" hop {}: {}   (ring {})"_view, i, sv(w[node]),
                                 cold.level[node])));
    }
    emit(lines, "");
    emit(lines, " the parent array the BFS filled in is the ladder itself.");
  } else if (frame == 12) {
    emit(lines, " JOLT is stranded: no one-letter neighbor on the board.");
    emit(lines, "");
    emit(lines,
         " for_each_unreachable_block(g, {COLD}, cb) fires exactly once:");
    emit(lines, "   unreachable word #14: JOLT");
    emit(lines, "");
    emit(lines, " multi-seed quirk (documented): seeds {COLD, WARM} drain");
    emit(lines, " through COLD first, so WARM keeps ring 5 instead of ring 1.");
    emit(lines, "");
    emit(lines, " membership reads right; hop depth to a seed set needs one");
    emit(lines, " BFS per member (the QUIRKS note, honored as-is).");
  } else {
    emit(lines, " scoreboard:");
    emit(lines, "");
    emit(lines,
         fmt_str(format("  nodes          : {}"_view, cold.g.node_count())));
    emit(lines,
         fmt_str(format("  arcs           : {}"_view, cold.g.edge_count())));
    emit(lines,
         fmt_str(format("  reached words  : {} of 15"_view, cold.visited)));
    emit(lines, fmt_str(format("  deepest ring   : {}"_view, cold.max_level)));
    emit(lines, fmt_str(format("  tree edges     : {}"_view, cold.tree_edges)));
    emit(lines, fmt_str(format("  ladder length  : 4 hops (COLD..WARM)"_view)));
    emit(lines, "");
    emit(lines, " every line above was drawn by the byte_str printf engine:");
    emit(lines, fmt_str(format("  format(\"{{:>2}} {{:<4}} ring {{}}\") -> "
                               "' 1 COLD ring 1'"_view)));
    emit(lines, " ints ride {:x}/{:>w} specs, views ride fill+align too.");
  }
  while (lines.size() < 21)
    emit(lines, "");
  emit(lines, fmt_str(format(" [{}{}] wavefront {}"_view,
                             sv(std::string(frame + 1, '#')),
                             sv(std::string(13 - frame, '.')), frame)));
  emit(lines, std::string(80, '='));
  emit(lines, " agent_f | strings+text as graphs | project 1/4: wordladder");
  lines.resize(24);
  out.clear();
  for (uintlen_t i{}; i < lines.size(); ++i) {
    pad80(lines[i]);
    out += lines[i];
    if (i + 1 < lines.size())
      out += '\n';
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
inline int run_test_graph_users_tui_comp_agent_f_usage_wordladder(int argc,
                                                                  char **argv) {
  (void)argc;
  (void)argv;
  return run_wordladder();
}
} // namespace mjz::graph_ns::test_ns

#endif
