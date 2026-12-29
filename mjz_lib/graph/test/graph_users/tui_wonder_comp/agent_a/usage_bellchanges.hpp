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
// usage_bellchanges.hpp -- PROJECT 2 of agent_a THE CLOCKWORK ORRERY : the
// bell tower 's extent . four bells ring THE CHANGES ( the 24 permutations
// of 1234 ) , the bells' adjacent swaps are the extent 's arcs , and the
// BFS kernel walks the rings : THE INVERSION LAW ( every change 's ring ==
// its inversions + 1 -- the bubble distance from rounds ) , the Gaussian
// ring curve 1 3 5 6 5 3 1 , the hunt chain down to 4321 , and the tower
// rings as ONE component ( the SCC seat ) .
#include "../../../../scc.hpp"
#include "../../../../search_breadth_first.hpp"

#ifndef MJZ_GUARD_test_graph_users_tui_wonder_comp_agent_a_usage_bellchanges_FILE_
#define MJZ_GUARD_test_graph_users_tui_wonder_comp_agent_a_usage_bellchanges_FILE_

namespace mjz::graph_ns::test_ns {

using bc_forest_t = traversal_result_t<version_t{}>;

// the changes : the permutations of 1234 in lexicographic rank order .
inline std::vector<std::array<uint8_t, 4>> bc_changes() {
  std::vector<std::array<uint8_t, 4>> p{};
  for (uint8_t a = 1; a <= 4; ++a)
    for (uint8_t b = 1; b <= 4; ++b)
      for (uint8_t c = 1; c <= 4; ++c)
        for (uint8_t d = 1; d <= 4; ++d)
          if (a != b && a != c && a != d && b != c && b != d && c != d)
            p.push_back({a, b, c, d});
  return p;
}

inline std::string bc_name(const std::array<uint8_t, 4> &c) {
  std::string s = "    ";
  for (uintlen_t i{}; i < 4; ++i)
    s[i] = char('0' + c[i]);
  return s;
}

inline uintlen_t bc_inversions(const std::array<uint8_t, 4> &c) {
  uintlen_t inv{};
  for (uintlen_t a{}; a < 4; ++a)
    for (uintlen_t b = a + 1; b < 4; ++b)
      inv += uintlen_t(c[a] > c[b]);
  return inv;
}

// the extent 's arcs : the three adjacent swaps , mirrored both ways .
inline std::vector<std::vector<uintlen_t>> bc_rows() {
  const std::vector<std::array<uint8_t, 4>> p = bc_changes();
  std::vector<std::vector<uintlen_t>> rows(p.size());
  for (uintlen_t i{}; i < p.size(); ++i)
    for (uintlen_t s{}; s < 3; ++s) {
      std::array<uint8_t, 4> q = p[size_t(i)];
      std::swap(q[s], q[s + 1]);
      for (uintlen_t j{}; j < p.size(); ++j)
        if (q == p[size_t(j)]) {
          rows[size_t(i)].push_back(j);
          break;
        }
    }
  return rows;
}

inline bc_forest_t bc_tower() {
  return make_basic_forest<version_t{}>(bc_rows());
}

// THE INDEPENDENT RING ORACLE : the author 's own BFS queue -- no kernel ,
// no CSR , the plain queue over the plain rows .
inline std::pair<std::vector<uintlen_t>, std::vector<uintlen_t>>
bc_brute_bfs(const std::vector<std::vector<uintlen_t>> &rows, uintlen_t entry) {
  const uintlen_t n = uintlen_t(rows.size());
  std::vector<uintlen_t> level(n, 0), par(n, uintlen_t(-1));
  std::vector<uintlen_t> que{};
  if (entry < n) {
    level[entry] = 1;
    que.push_back(entry);
  }
  for (uintlen_t head{}; head < que.size(); ++head) {
    const uintlen_t u = que[head];
    for (uintlen_t v : rows[size_t(u)])
      if (!level[v]) {
        level[v] = level[u] + 1;
        par[v] = u;
        que.push_back(v);
      }
  }
  return {level, par};
}

inline int bc_fact(bool ok, const char *desc, int &total, int &failed) {
  ++total;
  if (!ok) {
    ++failed;
    std::printf("bellchanges: %s ... FAIL\n", desc);
  } else {
    std::printf("bellchanges: %s ... PASS\n", desc);
  }
  return ok ? 0 : 1;
}

inline int run_bellchanges() {
  int total = 0;
  int failed = 0;

  const auto p = bc_changes();
  const auto rows = bc_rows();
  const bc_forest_t tower = bc_tower();

  // the tower 's census
  bc_fact(tower.is_graph() && tower.node_count() == 24 &&
              tower.edge_count() == 72,
          "the extent : 24 changes over 72 one-way arcs ( 3 swaps each )",
          total, failed);
  {
    bool mirror = true;
    for (uintlen_t u{}; u < 24; ++u)
      for (uintlen_t v : rows[size_t(u)]) {
        bool back{};
        for (uintlen_t w : rows[size_t(v)])
          back = back || w == u;
        mirror = mirror && back;
      }
    bc_fact(mirror,
            "the mirror law : every arc rides both ways ( the swaps "
            "are their own inverses )",
            total, failed);
  }

  // the BFS over the extent : the rings from rounds
  std::vector<uintlen_t> level(24, 0), order(24, 0), par(24, 0);
  uintlen_t entries{}, tree_edges{}, seen_edges{};
  auto e_cb = [&](uintlen_t, uintlen_t, uintlen_t) noexcept { entries++; };
  auto t_cb = [&](edge_id_t<>) noexcept { tree_edges++; };
  auto v_cb = [&](edge_id_t<>) noexcept { seen_edges++; };
  const auto got = calculate_breadth_first_levels_and_parent(
      std::span(level), std::span(order), std::span(par), tower,
      std::vector<uintlen_t>{0}, e_cb, t_cb, v_cb);
  bc_fact(got.first == 7 && got.second == 24 && entries == 24,
          "BFS from rounds rings all 24 changes in 7 rings deep", total,
          failed);
  bc_fact(tree_edges == 23 && seen_edges == 49,
          "the tree carries 23 arcs , the seen-but-trodden carry 49", total,
          failed);
  bc_fact(level[0] == 1 && order[0] == 0 && par[0] == uintlen_t(-1),
          "rounds 1234 sits on ring 1 with no parent ( the rounds root )",
          total, failed);
  {
    uintlen_t ring[16]{};
    for (uintlen_t i{}; i < 24; ++i)
      ring[level[i]]++;
    bool curve = ring[1] == 1 && ring[2] == 3 && ring[3] == 5 && ring[4] == 6 &&
                 ring[5] == 5 && ring[6] == 3 && ring[7] == 1;
    for (uintlen_t l = 8; l < 16; ++l)
      curve = curve && !ring[l];
    bc_fact(curve,
            "the Gaussian ring curve : 1 3 5 6 5 3 1 ( the inversions ' "
            "Gaussian binomial )",
            total, failed);
  }

  // THE INVERSION LAW : the library 's rings == the author 's own arithmetic
  {
    bool law = true;
    for (uintlen_t i{}; i < 24; ++i)
      law = law && level[i] == bc_inversions(p[size_t(i)]) + 1;
    bc_fact(law,
            "THE INVERSION LAW : every change 's ring == its inversions + 1 "
            "( the bubble distance from rounds )",
            total, failed);
  }
  bc_fact(level[23] == 7,
          "backrounds 4321 sits on ring 7 ( six inversions , the deepest "
          "change )",
          total, failed);
  bc_fact(level[2] == 2,
          "the Queens 1324 sits on ring 2 ( one inversion , the first odd "
          "row )",
          total, failed);
  {
    bool parent_law = true;
    for (uintlen_t i{}; i < 24; ++i)
      if (i)
        parent_law =
            parent_law && level[par[i]] + 1 == level[i] &&
            bc_inversions(p[size_t(par[i])]) + 1 == bc_inversions(p[size_t(i)]);
    bc_fact(parent_law,
            "the parent law : every change 's parent sits one ring lower and "
            "one inversion lighter",
            total, failed);
  }
  {
    // the hunt chain : 4321 's parent chain back to rounds
    std::vector<uintlen_t> chain{};
    for (uintlen_t at = 23; at != uintlen_t(-1); at = par[at])
      chain.push_back(at);
    const std::vector<uintlen_t> want{23, 17, 15, 14, 8, 6, 0};
    bc_fact(chain == want,
            "the hunt chain : 4321<-3421<-3241<-3214<-2314<-2134<-1234 ( six "
            "swaps , one per ring )",
            total, failed);
  }

  // the unreachable seat + the SCC seat
  {
    uintlen_t unreachable{};
    const uintlen_t found =
        for_each_unreachable_block(tower, std::vector<uintlen_t>{0},
                                   [&](uintlen_t) noexcept { unreachable++; });
    bc_fact(found == 0 && unreachable == 0,
            "for_each_unreachable_block finds none : the rounds reach every "
            "change",
            total, failed);
  }
  {
    const auto [sccs, scc_indices] =
        calculate_strongly_connected_components_with_index(tower);
    uintlen_t ncomp{};
    std::vector<uintlen_t> members(24, 0);
    for (uintlen_t i{}; i < 24; ++i) {
      if (scc_indices[i] + 1 > ncomp)
        ncomp = scc_indices[i] + 1;
      members[size_t(scc_indices[i])]++;
    }
    bool one = ncomp == 1 && members[0] == 24;
    for (uintlen_t c{}; c < ncomp; ++c)
      one = one && members[size_t(c)] == 24;
    bc_fact(one,
            "the SCC seat : the whole extent is ONE component ( any change "
            "rings from any change )",
            total, failed);
  }

  // THE INDEPENDENT BRUTE : the author 's own BFS answers the same rings +
  // parents
  {
    const auto [blevel, bpar] = bc_brute_bfs(rows, 0);
    bool same = true;
    for (uintlen_t i{}; i < 24; ++i)
      same = same && blevel[i] == level[i] && bpar[i] == par[i];
    bc_fact(same,
            "the brute BFS queue rings the same levels + the same "
            "parents for all 24",
            total, failed);
  }

  // the self-fuzz : the LCG rounds -- the full permutohedra of 3,4,5 bells
  // ( the inversion law + the one-component law ) and the random arc-cut
  // towers ( the kernel BFS vs the brute queue )
  {
    uintlen_t checks = 0;
    uintlen_t fails = 0;
    uint64_t state = 20270213ull;
    const auto next = [&state]() noexcept {
      state = state * 6364136223846793005ull + 1442695040888963407ull;
      return state >> 33;
    };
    const auto perms_of = [](uintlen_t bells) {
      std::vector<std::array<uint8_t, 8>> out{};
      std::array<uint8_t, 8> cur{};
      for (uintlen_t i{}; i < bells; ++i)
        cur[i] = uint8_t(i + 1);
      const auto rec = [&](auto &&self, uintlen_t k) -> void {
        if (k == bells) {
          out.push_back(cur);
          return;
        }
        for (uintlen_t i = k; i < bells; ++i) {
          std::swap(cur[k], cur[i]);
          self(self, k + 1);
          std::swap(cur[k], cur[i]);
        }
      };
      rec(rec, 0);
      return out;
    };
    const auto inversions_of = [](const std::array<uint8_t, 8> &c,
                                  uintlen_t bells) {
      uintlen_t inv{};
      for (uintlen_t a{}; a < bells; ++a)
        for (uintlen_t b = a + 1; b < bells; ++b)
          inv += uintlen_t(c[a] > c[b]);
      return inv;
    };
    for (uintlen_t round{}; round < 400; ++round) {
      const uintlen_t bells = 3 + uintlen_t(next() % 3);
      const auto perms = perms_of(bells);
      const uintlen_t n = uintlen_t(perms.size());
      std::vector<std::vector<uintlen_t>> frows(n);
      for (uintlen_t i{}; i < n; ++i)
        for (uintlen_t s{}; s + 1 < bells; ++s) {
          std::array<uint8_t, 8> q = perms[size_t(i)];
          std::swap(q[s], q[s + 1]);
          for (uintlen_t j{}; j < n; ++j)
            if (q == perms[size_t(j)]) {
              frows[size_t(i)].push_back(j);
              break;
            }
        }
      const bool full = (next() % 2) != 0;
      if (full) {
        // the full extent : the inversion law + the one-component law
        const auto f = make_basic_forest<version_t{}>(frows);
        std::vector<uintlen_t> lv(n, 0), od(n, 0), pa(n, 0);
        const auto g = calculate_breadth_first_levels_and_parent(
            std::span(lv), std::span(od), std::span(pa), f,
            std::vector<uintlen_t>{0}, dummy_lambda_t{}, dummy_lambda_t{},
            dummy_lambda_t{});
        ++checks;
        bool law = g.second == n;
        for (uintlen_t i{}; i < n; ++i)
          law = law && lv[i] == inversions_of(perms[size_t(i)], bells) + 1;
        if (!law)
          ++fails;
        const auto [sccs_, idx] =
            calculate_strongly_connected_components_with_index(f);
        uintlen_t ncomp{};
        for (uintlen_t i{}; i < n; ++i)
          if (idx[i] + 1 > ncomp)
            ncomp = idx[i] + 1;
        ++checks;
        if (ncomp != 1)
          ++fails;
      } else {
        // the cut tower : keep each arc with probability 5/8 , then the
        // kernel BFS vs the brute queue
        std::vector<std::vector<uintlen_t>> crows(n);
        for (uintlen_t u{}; u < n; ++u)
          for (uintlen_t v : frows[size_t(u)])
            if ((next() % 8) < 5)
              crows[size_t(u)].push_back(v);
        const auto f = make_basic_forest<version_t{}>(crows);
        const uintlen_t entry = uintlen_t(next() % n);
        std::vector<uintlen_t> lv(n, 0), od(n, 0), pa(n, 0);
        const auto g = calculate_breadth_first_levels_and_parent(
            std::span(lv), std::span(od), std::span(pa), f,
            std::vector<uintlen_t>{entry}, dummy_lambda_t{}, dummy_lambda_t{},
            dummy_lambda_t{});
        const auto [blevel, bpar] = bc_brute_bfs(crows, entry);
        ++checks;
        uintlen_t brute_reached{};
        for (uintlen_t i{}; i < n; ++i)
          brute_reached += uintlen_t(blevel[i] != 0);
        bool same = g.second == brute_reached;
        for (uintlen_t i{}; i < n; ++i)
          same = same && blevel[i] == lv[i];
        for (uintlen_t i{}; i < n; ++i)
          if (blevel[i] && i != entry)
            same =
                same && (bpar[i] == pa[i] || blevel[bpar[i]] + 1 == blevel[i]);
        if (!same)
          ++fails;
        ++checks;
        bool parlaw = true;
        for (uintlen_t i{}; i < n; ++i)
          if (lv[i] && i != entry) {
            bool adj{};
            for (uintlen_t v : crows[size_t(pa[i])])
              adj = adj || v == i;
            parlaw = parlaw && adj && lv[pa[i]] + 1 == lv[i];
          }
        if (!parlaw)
          ++fails;
      }
    }
    std::printf("bellchanges self-fuzz: %u checks, %u fails\n",
                unsigned(checks), unsigned(fails));
    if (fails)
      ++failed;
  }

  std::printf("bellchanges: %d facts, %d failed\n", total, failed);
  return failed == 0 ? 0 : 1;
}

// the frames : the tower rings the changes ( 24 lines x 80 cols ) .
inline void bc_line(std::string &out, const std::string &text) {
  std::string line = text;
  for (char &c : line)
    if (c < 32 || c > 126)
      c = '.';
  if (line.size() > 80)
    line.resize(80);
  line.append(80 - line.size(), ' ');
  out += line;
  out += '\n';
}

inline constexpr uintlen_t bc_frames = 12;

inline void tui_bellchanges_frame(uintlen_t frame, std::string &out) {
  out.clear();
  frame = frame % bc_frames;
  const auto p = bc_changes();
  const auto rows = bc_rows();
  const bc_forest_t tower = bc_tower();
  std::vector<uintlen_t> level(24, 0), order(24, 0), par(24, 0);
  auto e_cb = [](uintlen_t, uintlen_t, uintlen_t) noexcept {};
  auto t_cb = [](edge_id_t<>) noexcept {};
  auto v_cb = [](edge_id_t<>) noexcept {};
  std::ignore = calculate_breadth_first_levels_and_parent(
      std::span(level), std::span(order), std::span(par), tower,
      std::vector<uintlen_t>{0}, e_cb, t_cb, v_cb);

  bc_line(out,
          "+----------------------------------------------------------------"
          "----------+");
  bc_line(out, "THE BELL TOWER -- four bells ring the changes of the extent");
  const char *story[12] = {
      "the tower: treble 1, second 2, third 3, tenor 4 ring rounds 1234",
      "ring 1: rounds alone -- every bell in its home place",
      "ring 2: the three first swaps -- one inversion each",
      "ring 3: five changes -- two inversions",
      "ring 4: six changes -- the widest ring, three inversions",
      "ring 5: five changes -- four inversions",
      "ring 6: three changes -- five inversions",
      "ring 7: backrounds 4321 alone -- six inversions, the deepest",
      "the hunt: the treble's parent chain walks 4321 back to 1234",
      "the ring curve: 1 3 5 6 5 3 1 -- the inversions' Gaussian",
      "the SCC: the whole extent is one component",
      "the peal: 24 changes, 72 arcs, one law -- ring = inversions + 1"};
  bc_line(out, story[frame]);
  bc_line(out, "");

  const auto emit_changes = [&](uintlen_t ring) {
    bc_line(out, " ring " + std::to_string(ring) + " (inversions " +
                     std::to_string(ring - 1) + "):");
    std::string row = "   ";
    uintlen_t count{};
    for (uintlen_t i{}; i < 24; ++i)
      if (level[i] == ring) {
        row += bc_name(p[size_t(i)]);
        row += "  ";
        ++count;
        if (count % 8 == 0) {
          bc_line(out, row);
          row = "   ";
        }
      }
    if (row != "   ")
      bc_line(out, row);
    bc_line(out, "   (" + std::to_string(count) + " changes on this ring)");
  };
  const auto emit_bells = [&](const std::string &a, const std::string &b) {
    bc_line(out, "      |" + a + "|   ...   |" + b + "|");
  };

  if (frame == 0) {
    bc_line(out, "        the tower:");
    bc_line(out, "        ,---------.");
    bc_line(out, "        |  # # #  |   the bells hang mouth-up:");
    bc_line(out, "        |  1 2 3 4|   treble 1 ... tenor 4");
    bc_line(out, "        |  `-----'|");
    bc_line(out, "        |   `-.   |   one row rings per pull:");
    bc_line(out, "        |    _|_  |   1234 = rounds (the home row)");
    bc_line(out, "        |   |___| |");
    bc_line(out, "        |_________|");
    bc_line(out, "");
    bc_line(out, " the ringers swap ADJACENT bells only -- the three swaps");
    bc_line(out, " (12) (23) (34) -- one pull at a time, no bell moves more");
    bc_line(out, " than one place per row: the extent's 72 arcs.");
    emit_bells("1234", "2134");
    bc_line(out, "");
    bc_line(out, " the kernel: calculate_breadth_first_levels_and_parent");
    bc_line(out, " walks the rings from rounds (ring 1).");
  } else if (frame <= 7) {
    emit_changes(frame);
    if (frame == 1) {
      bc_line(out, " every change sits on the ring = its inversions + 1:");
      bc_line(out, "  1234 has 0 inversions, 4321 has 6 -- rings 1 and 7.");
      bc_line(out, " the swaps (12)(23)(34) each move one inversion up/down.");
      bc_line(out, "");
      bc_line(out, " BFS from rounds settles ring 2 first: 2134, 1324, 1243.");
    } else if (frame == 7) {
      bc_line(out, " the deepest change: tenor first, treble last.");
      bc_line(out, " the bubble distance 1234 -> 4321 is exactly 6 swaps:");
      bc_line(out, " no path shorter (each swap moves one inversion),");
      bc_line(out, " and the parent chain realizes it -- see frame 9.");
    }
  } else if (frame == 8) {
    bc_line(out, " the hunt chain (the BFS parent array of 4321):");
    std::vector<uintlen_t> chain{};
    for (uintlen_t at = 23; at != uintlen_t(-1); at = par[at])
      chain.push_back(at);
    for (uintlen_t i = chain.size(); i-- > 0;) {
      const uintlen_t c = chain[i];
      std::string line =
          "   " + bc_name(p[size_t(c)]) + "  ring " + std::to_string(level[c]);
      if (i)
        line += "   swap -> " + bc_name(p[size_t(chain[i - 1])]);
      bc_line(out, line);
    }
    bc_line(out, " six swaps, one per ring, every parent one inversion");
    bc_line(out, " lighter -- the parent law holds for all 24 changes.");
  } else if (frame == 9) {
    bc_line(out, " the ring curve (changes per ring):");
    uintlen_t ring[16]{};
    for (uintlen_t i{}; i < 24; ++i)
      ring[level[i]]++;
    for (uintlen_t l = 1; l <= 7; ++l) {
      std::string bar;
      bar.append(ring[l], '#');
      bc_line(out, "  ring " + std::to_string(l) + " : " + bar + " (" +
                       std::to_string(ring[l]) + ")");
    }
    bc_line(out, "");
    bc_line(out, " the Gaussian binomial [4 choose k]_q at q=1: 1 3 5 6 5 3 1");
    bc_line(out, " -- the inversions' histogram over the symmetric group.");
  } else if (frame == 10) {
    bc_line(out, " calculate_strongly_connected_components_with_index:");
    bc_line(out, "   the extent's 24 changes collapse into ONE component.");
    bc_line(out, "");
    bc_line(out, "   any change rings from any change -- the ringers can");
    bc_line(out, "   call any touch from rounds and ring their way back.");
    bc_line(out, "");
    bc_line(out, " for_each_unreachable_block from rounds: 0 (none lost).");
    bc_line(out, " the mirror law: all 72 arcs ride both ways.");
    bc_line(out, "");
    bc_line(out, " the brute BFS queue (no kernel) answers the same rings,");
    bc_line(out, " the same parents -- all 24, both faces agree.");
  } else {
    bc_line(out, " the peal's ledger:");
    bc_line(out, "   changes        : 24");
    bc_line(out, "   arcs           : 72 (mirrored)");
    bc_line(out, "   tree arcs      : 23");
    bc_line(out, "   seen arcs      : 49");
    bc_line(out, "   rings          : 7 deep (1..7)");
    bc_line(out, "   components     : 1 SCC");
    bc_line(out, "   unreachable    : 0");
    bc_line(out, "");
    bc_line(out, " THE INVERSION LAW: ring(change) = inversions + 1, all 24.");
    bc_line(out, " the ring curve 1 3 5 6 5 3 1 -- the bells keep time.");
  }
  // pad to 23 rows then the footer
  {
    std::size_t lines{};
    for (char c : out)
      lines += std::size_t(c == '\n');
    while (lines < 23) {
      bc_line(out, "");
      ++lines;
    }
  }
  bc_line(out, " [the bell tower] frame " + std::to_string(frame + 1) +
                   "/12 | agent_a | THE CLOCKWORK ORRERY | project 2/4");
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
run_test_graph_users_tui_wonder_comp_agent_a_usage_bellchanges(int argc,
                                                               char **argv) {
  (void)argc;
  (void)argv;
  return run_bellchanges();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_GUARD_test_graph_users_tui_wonder_comp_agent_a_usage_bellchanges_FILE_
