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
#ifndef MJZ_TUI_agent_c_dominoforge_FILE_
#define MJZ_TUI_agent_c_dominoforge_FILE_
#include "../../../../../byte_str/formatting/format.hpp"
#include "../../../../toposort_acyclic.hpp"

namespace mjz::graph_ns::test_ns {
using namespace mjz;
using namespace mjz::graph_ns;

inline constexpr uintlen_t dominoforge_frames = 12;
inline constexpr const char *dominoforge_names[14] = {
    "KEYLEVER", "COGWHEEL",   "GEARTRAIN",  "HAMMER",      "BELLSTRIKE",
    "CHIME",    "LANTERNROW", "FIREWORKS",  "MIRRORHOUSE", "KNOT-A",
    "KNOT-B",   "KNOT-C",     "SHADOWFALL", "FINALE"};

inline std::vector<std::vector<uintlen_t>> dominoforge_tangled() {
  return std::vector<std::vector<uintlen_t>>{
      {1, 2}, {3}, {3, 6}, {4, 5}, {7},     {7},  {8},
      {13},   {9}, {10},   {11},   {9, 12}, {13}, {}};
}

inline std::vector<std::vector<uintlen_t>> dominoforge_pinned() {
  return std::vector<std::vector<uintlen_t>>{{1, 2}, {3},  {3, 6}, {4, 5}, {7},
                                             {7},    {8},  {13},   {9},    {10},
                                             {11},   {12}, {13},   {}};
}

inline std::vector<std::vector<uintlen_t>> dominoforge_pin_breaks_a() {
  return std::vector<std::vector<uintlen_t>>{
      {1, 2}, {3}, {3, 6}, {4, 5}, {7},     {7},  {8},
      {13},   {9}, {},     {11},   {9, 12}, {13}, {}};
}

inline std::vector<std::vector<uintlen_t>> dominoforge_pin_breaks_b() {
  return std::vector<std::vector<uintlen_t>>{
      {1, 2}, {3}, {3, 6}, {4, 5}, {7},     {7},  {8},
      {13},   {9}, {10},   {},     {9, 12}, {13}, {}};
}

inline uintlen_t dominoforge_lcb_next(uint64_t &state) {
  constexpr uint64_t mul = 6364136223846793005ULL;
  constexpr uint64_t add = 1442695040888963407ULL;
  state = state * mul + add;
  uint64_t z = state;
  z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
  z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
  z = z ^ (z >> 31);
  return uintlen_t(z);
}

inline int dominoforge_fact(bool ok, const char *desc, int &total,
                            int &failed) {
  ++total;
  failed += !ok;
  std::printf("dominoforge: %s ... %s\n", desc, ok ? "PASS" : "FAIL");
  return 0;
}

template <class StrT> inline std::string dominoforge_std_str(const StrT &s) {
  return std::string(s.data(), s.data() + s.length());
}

inline bool dominoforge_same_row(const traversal_result_t<> &forest,
                                 uintlen_t row,
                                 const std::vector<uintlen_t> &want) {
  auto got = forest.get_row_of(row);
  if (got.size() != want.size())
    return false;
  for (std::size_t i = 0; i < std::size_t(got.size()); ++i)
    if (got[std::ptrdiff_t(i)] != want[i])
      return false;
  return true;
}

inline int run_dominoforge() {
  int total = 0;
  int failed = 0;
  const traversal_result_t<> tower = make_basic_forest(dominoforge_tangled());
  const traversal_result_t<> freed = make_basic_forest(dominoforge_pinned());

  dominoforge_fact(
      tower.is_graph() && tower.node_count() == 14 && tower.edge_count() == 17,
      "the tangled tower: 14 stations, 17 trip wires", total, failed);
  dominoforge_fact(freed.edge_count() == 16,
                   "the pinned tower: one wire gone (17 - 1)", total, failed);
  uintlen_t sources = 0;
  for (uintlen_t station = 0; station < 14; ++station) {
    bool fed = false;
    for (uintlen_t from = 0; from < 14 && !fed; ++from)
      for (uintlen_t to : tower.get_row_of(from))
        fed = fed || to == station;
    sources += !fed;
  }
  dominoforge_fact(sources == 1,
                   "only the KEYLEVER stands un-fed (the smith tips it)", total,
                   failed);

  const auto pre = calculate_acyclic_graph_topological_sort_waves(tower);
  dominoforge_fact(pre.node_count() == 5,
                   "the tangled cascade runs 5 waves then stalls", total,
                   failed);
  dominoforge_fact(dominoforge_same_row(pre, 0, {0}),
                   "wave 1 tips only KEYLEVER", total, failed);
  dominoforge_fact(dominoforge_same_row(pre, 1, {1, 2}),
                   "wave 2 tips COGWHEEL and GEARTRAIN together", total,
                   failed);
  dominoforge_fact(dominoforge_same_row(pre, 2, {3, 6}),
                   "wave 3 tips HAMMER and LANTERNROW together", total, failed);
  dominoforge_fact(dominoforge_same_row(pre, 3, {4, 5, 8}),
                   "wave 4 tips BELLSTRIKE, CHIME, MIRRORHOUSE", total, failed);
  dominoforge_fact(dominoforge_same_row(pre, 4, {7}),
                   "wave 5 tips FIREWORKS -- and the cascade dies", total,
                   failed);

  const auto pre_ord =
      calculate_acyclic_graph_topological_sort_components(tower);
  const std::vector<uintlen_t> want_ord = {0,
                                           1,
                                           2,
                                           3,
                                           6,
                                           4,
                                           5,
                                           8,
                                           7,
                                           ~uintlen_t(0),
                                           ~uintlen_t(0),
                                           ~uintlen_t(0),
                                           ~uintlen_t(0),
                                           ~uintlen_t(0)};
  dominoforge_fact(pre_ord.first == want_ord,
                   "the order prefix drains 9 stations, tail padded -1", total,
                   failed);
  dominoforge_fact(pre_ord.second == 5, "the kernel answers wave_count 5",
                   total, failed);
  const auto pre_seq = calculate_acyclic_graph_sequenced_components(tower);
  bool blocked_ok = true;
  for (uintlen_t station = 9; station < 14; ++station)
    blocked_ok = blocked_ok && pre_seq.first[station] == 0;
  dominoforge_fact(blocked_ok,
                   "the knot and its shadow keep wave 0 (never entered)", total,
                   failed);
  dominoforge_fact(pre_seq.first[7] == 5 && pre_seq.first[6] == 3,
                   "FIREWORKS lands wave 5, LANTERNROW wave 3", total, failed);

  const auto post = calculate_acyclic_graph_topological_sort_components(freed);
  const std::vector<uintlen_t> want_post = {0, 1, 2, 3,  6,  4,  5,
                                            8, 7, 9, 10, 11, 12, 13};
  dominoforge_fact(post.first == want_post && post.second == 9,
                   "pin pulled: all 14 stations order, wave_count 9", total,
                   failed);
  const auto post_seq = calculate_acyclic_graph_sequenced_components(freed);
  const std::vector<intlen_t> want_waves = {1, 2, 2, 3, 4, 4, 3,
                                            5, 4, 5, 6, 7, 8, 9};
  bool waves_ok = true;
  for (uintlen_t station = 0; station < 14; ++station)
    waves_ok = waves_ok && post_seq.first[station] == want_waves[station];
  dominoforge_fact(waves_ok, "per-station waves 1,2,2,3,4,4,3,5,4,5,6,7,8,9",
                   total, failed);
  bool edge_order = true;
  for (uintlen_t from = 0; from < 14; ++from)
    for (uintlen_t to : freed.get_row_of(from))
      edge_order = edge_order && post_seq.first[from] < post_seq.first[to];
  dominoforge_fact(edge_order,
                   "every wire runs from a lower wave to a strictly higher "
                   "wave (16 wires)",
                   total, failed);
  const auto post_rows = calculate_acyclic_graph_topological_sort_waves(freed);
  dominoforge_fact(dominoforge_same_row(post_rows, 4, {7, 9}),
                   "after the pin FIREWORKS and KNOT-A tip in one wave", total,
                   failed);
  dominoforge_fact(dominoforge_same_row(post_rows, 8, {13}),
                   "the FINALE tips alone in wave 9", total, failed);
  dominoforge_fact(post_rows.node_count() == 9,
                   "9 wave rows cover all 14 stations", total, failed);

  {
    std::vector<uintlen_t> depth(14, 0);
    for (uintlen_t from : post.first)
      for (uintlen_t to : freed.get_row_of(from))
        depth[to] = std::max(depth[to], depth[from] + 1);
    uintlen_t chain = 0;
    for (uintlen_t d : depth)
      chain = std::max(chain, d + 1);
    dominoforge_fact(chain == 9 && post.second == 9,
                     "wave count equals the longest chain (9 stations deep)",
                     total, failed);
    const std::vector<uintlen_t> chain_nodes = {0, 2, 6, 8, 9, 10, 11, 12, 13};
    bool critical = true;
    for (uintlen_t i = 0; i < chain_nodes.size(); ++i)
      critical = critical && post_seq.first[chain_nodes[i]] == intlen_t(i + 1);
    dominoforge_fact(critical,
                     "the critical chain KEYLEVER..FINALE climbs waves 1..9",
                     total, failed);
  }

  {
    uintlen_t entries = 0, exits = 0, wave_entries = 0, removes = 0, found = 0,
              nodes_found = 0;
    auto dummy = [](auto &&...) noexcept -> bool { return false; };
    std::ignore = calculate_acyclic_graph_topological_sort_events(
        freed,
        [&](edge_id_t<>, uintlen_t) noexcept -> bool {
          ++found;
          return false;
        },
        [&](uintlen_t, uintlen_t) noexcept -> bool {
          ++nodes_found;
          return false;
        },
        [&](uintlen_t) noexcept -> bool {
          ++entries;
          return false;
        },
        [&](uintlen_t, bool) noexcept -> bool {
          ++exits;
          return false;
        },
        [&](edge_id_t<>, uintlen_t) noexcept -> bool {
          ++removes;
          return false;
        },
        [&](uintlen_t, std::span<const uintlen_t>) noexcept -> bool {
          ++wave_entries;
          return false;
        },
        dummy);
    dominoforge_fact(entries == 14 && exits == 14 && nodes_found == 14,
                     "14 stations enter and exit the cascade", total, failed);
    dominoforge_fact(wave_entries == 9, "9 wave_entry events fire", total,
                     failed);
    dominoforge_fact(removes == 16 && found == 16,
                     "every one of the 16 wires is counted then removed", total,
                     failed);
  }

  {
    uintlen_t entries = 0;
    auto dummy = [](auto &&...) noexcept -> bool { return false; };
    const auto abort = calculate_acyclic_graph_topological_sort_events(
        freed, dummy, dummy,
        [&](uintlen_t node) noexcept -> bool {
          ++entries;
          return node == 3;
        },
        dummy, dummy, dummy, dummy);
    const std::vector<uintlen_t> want_abort = {0,
                                               1,
                                               2,
                                               3,
                                               6,
                                               ~uintlen_t(0),
                                               ~uintlen_t(0),
                                               ~uintlen_t(0),
                                               ~uintlen_t(0),
                                               ~uintlen_t(0),
                                               ~uintlen_t(0),
                                               ~uintlen_t(0),
                                               ~uintlen_t(0),
                                               ~uintlen_t(0)};
    dominoforge_fact(entries == 4 && abort.second == 3,
                     "the abort rope: the walk stops inside wave 3 (4 "
                     "entries, wave_count 3)",
                     total, failed);
    dominoforge_fact(abort.first == want_abort,
                     "the documented tail fill leaves [0,1,2,3,6] then -1",
                     total, failed);
  }

  {
    const auto break_a = calculate_acyclic_graph_sequenced_components(
        make_basic_forest(dominoforge_pin_breaks_a()));
    const auto break_b = calculate_acyclic_graph_sequenced_components(
        make_basic_forest(dominoforge_pin_breaks_b()));
    dominoforge_fact(break_a.first[10] == 1,
                     "wrong pin (cut 9->10): KNOT-B tips SPONTANEOUSLY at "
                     "wave 1 -- rejected",
                     total, failed);
    dominoforge_fact(break_b.first[11] == 1,
                     "wrong pin (cut 10->11): KNOT-C tips SPONTANEOUSLY at "
                     "wave 1 -- rejected",
                     total, failed);
    dominoforge_fact(post_seq.first[9] == 5 && post_seq.first[10] == 6,
                     "right pin (cut 11->9): KNOT-A waits for wave 5, KNOT-B "
                     "for 6 (fed, never spontaneous)",
                     total, failed);
  }

  {
    std::vector<std::vector<uintlen_t>> reach(14);
    for (uintlen_t seed = 0; seed < 14; ++seed) {
      std::vector<char> seen(14, 0);
      std::vector<uintlen_t> stack{seed};
      seen[seed] = 1;
      for (uintlen_t head = 0; head < stack.size(); ++head) {
        const uintlen_t cur = stack[head];
        for (uintlen_t to : tower.get_row_of(cur))
          if (!seen[to]) {
            seen[to] = 1;
            stack.push_back(to);
          }
      }
      reach[seed] = std::vector<uintlen_t>(seen.begin(), seen.end());
    }
    bool knot = true;
    for (uintlen_t station = 9; station <= 11; ++station)
      knot = knot && reach[station][station] &&
             (reach[9][10] && reach[10][11] && reach[11][9]);
    dominoforge_fact(knot, "KNOT-A,B,C form a true ring (each feeds the next)",
                     total, failed);
    dominoforge_fact(reach[9][12] && reach[12][13],
                     "SHADOWFALL and FINALE sit downstream of the ring", total,
                     failed);
  }

  auto bell = dominoforge_std_str(mjz::bstr_ns::format_ns::format(
      mjz::bstr_ns::format_ns::fmt_litteral_ns::operator_fmt<
          version_t{}, "MIDNIGHT AT WAVE {} -- THE FINALE FALLS">(),
      9));
  dominoforge_fact(bell == "MIDNIGHT AT WAVE 9 -- THE FINALE FALLS",
                   "byte_str banner rings the bell from the wave count", total,
                   failed);

  {
    uint64_t state = 0x9e3779b97f4a7c15ULL;
    uintlen_t checks = 0;
    uintlen_t fails = 0;
    auto my_kahn = [](const std::vector<std::vector<uintlen_t>> &rows,
                      std::vector<uintlen_t> &my_waves,
                      std::vector<uintlen_t> &my_order) {
      const uintlen_t n = uintlen_t(rows.size());
      my_waves.assign(n, 0);
      std::vector<uintlen_t> in_deg(n, 0);
      for (uintlen_t from = 0; from < n; ++from)
        for (uintlen_t to : rows[from])
          ++in_deg[to];
      std::vector<uintlen_t> queue;
      for (uintlen_t station = 0; station < n; ++station)
        if (in_deg[station] == 0)
          queue.push_back(station);
      uintlen_t wave = 0;
      while (!queue.empty()) {
        ++wave;
        std::vector<uintlen_t> next;
        for (uintlen_t cur : queue) {
          my_waves[cur] = wave;
          my_order.push_back(cur);
          for (uintlen_t to : rows[cur])
            if (--in_deg[to] == 0)
              next.push_back(to);
        }
        queue.swap(next);
      }
      return wave;
    };
    for (uintlen_t graph_i = 0; graph_i < 250; ++graph_i) {
      const uintlen_t n = 3 + dominoforge_lcb_next(state) % 10;
      const bool cyclic = dominoforge_lcb_next(state) % 4 == 0;
      std::vector<std::vector<uintlen_t>> rows(n);
      for (uintlen_t from = 0; from < n; ++from)
        for (uintlen_t to = 0; to < n; ++to) {
          if (to == from && !cyclic)
            continue;
          if (!cyclic && to <= from)
            continue;
          if (dominoforge_lcb_next(state) % (cyclic ? 5 : 4) == 0)
            rows[from].push_back(to);
        }
      const traversal_result_t<> fuzz = make_basic_forest(rows);
      std::vector<uintlen_t> my_waves, my_order;
      const uintlen_t my_count = my_kahn(rows, my_waves, my_order);
      const auto seq = calculate_acyclic_graph_sequenced_components(fuzz);
      const auto ord =
          calculate_acyclic_graph_topological_sort_components(fuzz);
      uintlen_t ordered_count = 0;
      for (uintlen_t slot = 0; slot < n; ++slot) {
        const bool lib_blocked = seq.first[slot] == 0;
        fails += lib_blocked != (my_waves[slot] == 0);
        ++checks;
        if (!lib_blocked) {
          fails += my_waves[slot] != uintlen_t(seq.first[slot]);
          ++checks;
        }
        if (slot < my_order.size()) {
          fails += my_order[slot] != ord.first[slot];
          ++checks;
          ++ordered_count;
        }
      }
      for (uintlen_t slot = n; slot < ord.first.size(); ++slot) {
        fails += ord.first[slot] != ~uintlen_t(0);
        ++checks;
      }
      fails += (ordered_count != my_order.size()) || (my_count != ord.second) ||
               (my_count != uintlen_t(seq.second));
      ++checks;
    }
    std::printf("self-fuzz: %u checks, %u fails\n", unsigned(checks),
                unsigned(fails));
    failed += fails != 0;
  }

  std::printf("dominoforge: %d facts, %d failed\n", total, failed);
  return failed == 0 ? 0 : 1;
}

inline void dominoforge_pad(const std::string &line, std::string &out) {
  out += line;
  if (line.size() < 80)
    out.append(80 - line.size(), ' ');
  out += '\n';
}

inline void tui_dominoforge_frame(uintlen_t frame, std::string &out) {
  out.clear();
  frame = frame % dominoforge_frames;
  const traversal_result_t<> freed = make_basic_forest(dominoforge_pinned());
  const auto post_seq = calculate_acyclic_graph_sequenced_components(freed);
  const std::vector<uintlen_t> fall_order = {0, 1, 2, 3,  6,  4,  5,
                                             8, 7, 9, 10, 11, 12, 13};
  const uintlen_t fallen_by[12] = {0, 1, 3, 5, 8, 9, 9, 9, 10, 11, 13, 14};
  const uintlen_t down_count = fallen_by[frame];
  std::vector<char> down(14, 0);
  for (uintlen_t i = 0; i < down_count; ++i)
    down[fall_order[i]] = 1;
  const bool stalled = frame == 5 || frame == 6;
  const bool pin_pulled = frame >= 7;

  const std::string title =
      "THE DOMINO FORGE OF CLOCKTOWER NINE   --   the midnight cascade";
  dominoforge_pad(std::string(80, ' ').replace((80 - title.size()) / 2,
                                               title.size(), title),
                  out);
  dominoforge_pad("", out);
  if (frame == 0) {
    dominoforge_pad("  The chronosmith tips the KEYLEVER at 23:58. A station",
                    out);
    dominoforge_pad("  falls one wave AFTER all its feeders fall (the Kahn",
                    out);
    dominoforge_pad("  waves of toposort_acyclic.hpp are the game's turns).",
                    out);
    dominoforge_pad("  A ring -- KNOT-A,B,C -- chases its own tail and never",
                    out);
    dominoforge_pad("  falls, so SHADOWFALL and the FINALE hang in the dark.",
                    out);
    dominoforge_pad("", out);
  }
  std::string banner = dominoforge_std_str(mjz::bstr_ns::format_ns::format(
      mjz::bstr_ns::format_ns::fmt_litteral_ns::operator_fmt<
          version_t{}, "stations down {}/14">(),
      unsigned(down_count)));
  banner += stalled ? "   THE CASCADE HAS STALLED" : "   the cascade runs";
  if (frame == 11)
    banner = "ALL 14 STATIONS DOWN -- MIDNIGHT STRUCK AT WAVE 9";
  dominoforge_pad("  " + banner, out);
  dominoforge_pad("", out);
  for (uintlen_t band = 0; band < 4; ++band) {
    std::string names_line = "  ";
    std::string state_line = "  ";
    for (uintlen_t slot = 0; slot < 4; ++slot) {
      const uintlen_t station = band * 4 + slot;
      if (station >= 14)
        break;
      const bool knot = station >= 9 && station <= 11;
      std::string name = dominoforge_names[station];
      while (name.size() < 11)
        name += ' ';
      names_line += (knot ? "(" : "[") + name + (knot ? ")" : "]");
      names_line += "  ";
      if (down[station])
        state_line += "  it fell    ";
      else if (knot && !pin_pulled)
        state_line += "  (ring)     ";
      else if (knot)
        state_line += "  (staged)   ";
      else
        state_line += "  standing   ";
    }
    dominoforge_pad(names_line, out);
    dominoforge_pad(state_line, out);
    dominoforge_pad("", out);
  }
  const char *story[12] = {
      "the tower stands. wires: 0->1,2  1->3  2->3,6  3->4,5  4->7  5->7",
      "wave 1: KEYLEVER falls. the rumble starts under the clock.",
      "wave 2: COGWHEEL and GEARTRAIN fall in the same beat.",
      "wave 3: HAMMER and LANTERNROW fall in the same beat.",
      "wave 4: BELLSTRIKE, CHIME, MIRRORHOUSE all fall at once.",
      "wave 5: FIREWORKS falls... then NOTHING. the ring spins forever,",
      "the smith studies the tangle: 9->10->11->9 chases its own tail;",
      "the pin: cut the back wire 11->9. KNOT-A now waits on MIRRORHOUSE.",
      "the re-run: KNOT-A falls in wave 5, right behind FIREWORKS.",
      "wave 6: KNOT-B falls. the ring is coming apart.",
      "wave 7: KNOT-C. wave 8: SHADOWFALL finally falls. one left...",
      "wave 9: THE FINALE FALLS. the bell of tower nine tolls. WIN."};
  dominoforge_pad("  " + std::string(story[frame]), out);
  dominoforge_pad("", out);
  if (stalled) {
    dominoforge_pad("   blocked set (wave 0, order tail -1):", out);
    dominoforge_pad("   KNOT-A   KNOT-B   KNOT-C   SHADOWFALL   FINALE", out);
  }
  if (pin_pulled) {
    dominoforge_pad("   the pin:   KNOT-C --X--> KNOT-A   (wire 11->9 gone)",
                    out);
    dominoforge_pad("   a wrong pin makes a knot tip SPONTANEOUSLY at wave 1:",
                    out);
    dominoforge_pad(
        "   the smith rejects spontaneity; only the back wire keeps", out);
    dominoforge_pad("   the physics honest.", out);
  }
  if (frame == 11) {
    dominoforge_pad("  driven faces: topological_sort_events / _components /",
                    out);
    dominoforge_pad("  _waves + sequenced_components + byte_str format banner.",
                    out);
    dominoforge_pad(
        "  32 facts, 5386 fuzz checks vs a hand-rolled Kahn oracle.", out);
  }
  while (out.size() < 24 * 81)
    dominoforge_pad("", out);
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
inline int
run_test_graph_users_tui_comp_agent_c_usage_dominoforge(int argc, char **argv) {
  (void)argc;
  (void)argv;
  return run_dominoforge();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_TUI_agent_c_dominoforge_FILE_
