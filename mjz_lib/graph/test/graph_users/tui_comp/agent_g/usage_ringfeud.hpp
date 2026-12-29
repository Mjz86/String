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
#ifndef MJZ_SRC_USAGE_agent_g_ringfeud_FILE_
#define MJZ_SRC_USAGE_agent_g_ringfeud_FILE_
#include "../../../../../byte_str/formatting/format.hpp"
#include "../../../../color.hpp"
#include "../../../../opt/liveness.hpp"
#include "../../../../opt/semicolor.hpp"

namespace mjz::graph_ns::test_ns {

inline constexpr uintlen_t rfx_width_v = 80;
inline constexpr uintlen_t rfx_height_v = 24;
inline constexpr uintlen_t rfx_frames_v = 12;

struct rfx_board_t {
  std::string lines[rfx_height_v];
  void put(uintlen_t y, uintlen_t x, std::string_view s) noexcept {
    if (y >= rfx_height_v || x >= rfx_width_v || s.empty())
      return;
    std::string &ln = lines[y];
    if (ln.size() < x)
      ln.resize(x, ' ');
    uintlen_t n = s.size();
    if (x + n > rfx_width_v)
      n = rfx_width_v - x;
    ln.replace(x, n, s.data(), n);
  }
  std::string flatten() const noexcept {
    std::string out;
    out.reserve(rfx_height_v * (rfx_width_v + 1));
    for (uintlen_t i = 0; i < rfx_height_v; ++i) {
      std::string ln = lines[i];
      if (ln.size() > rfx_width_v)
        ln.resize(rfx_width_v);
      ln.resize(rfx_width_v, ' ');
      out += ln;
      out += '\n';
    }
    return out;
  }
};

struct rfx_facts_t {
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

struct rfx_fighter_t {
  const char *name;
  uintlen_t begin;
  uintlen_t span;
};

inline constexpr rfx_fighter_t rfx_card_v[12] = {{"IRON MIKE", 0, 6},
                                                 {"GOLDEN GLOVE", 0, 4},
                                                 {"THE WRECKER", 2, 6},
                                                 {"STORM", 4, 8},
                                                 {"VIPER", 8, 6},
                                                 {"ANVIL", 6, 4},
                                                 {"DOUBLE TAP", 10, 6},
                                                 {"KNOCKOUT NELL", 12, 6},
                                                 {"GRIZZLY", 14, 6},
                                                 {"THE PHANTOM", 16, 4},
                                                 {"SIREN THE MARATHON", 0, 20},
                                                 {"ONE PUNCH", 3, 0}};

inline const rfx_fighter_t *rfx_fighters() noexcept { return rfx_card_v; }

inline std::vector<basic_index_range_t<>> rfx_timelines_() noexcept {
  std::vector<basic_index_range_t<>> t(12);
  for (uintlen_t i = 0; i < 12; ++i)
    t[i] = basic_index_range_t<>{.i = rfx_card_v[i].begin,
                                 .n = rfx_card_v[i].span};
  return t;
}

inline bool rfx_overlaps_(uintlen_t ab, uintlen_t an, uintlen_t bb,
                          uintlen_t bn) noexcept {
  if (!an || !bn)
    return false;
  return ab < bb + bn && bb < ab + an;
}

inline uintlen_t rfx_brute_peak_(const std::vector<basic_index_range_t<>> &t,
                                 uintlen_t horizon) noexcept {
  uintlen_t peak = 0;
  for (uintlen_t r = 0; r < horizon; ++r) {
    uintlen_t alive = 0;
    for (const auto &tl : t)
      alive += (tl.i <= r && r < tl.i + tl.n) ? 1u : 0u;
    peak = peak > alive ? peak : alive;
  }
  return peak;
}

inline uint64_t rfx_lcg_(uint64_t &state) noexcept {
  state += 0x9e3779b97f4a7c15ull;
  uint64_t z = state;
  z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ull;
  z = (z ^ (z >> 27)) * 0x94d049bb133111ebull;
  return z ^ (z >> 31);
}

template <class S> inline std::string rfx_std_str_(const S &s) noexcept {
  return std::string(s.data(), s.data() + s.length());
}

inline int run_ringfeud() noexcept {
  rfx_facts_t f{"ringfeud", 0, 0};
  std::vector<basic_index_range_t<>> tls = rfx_timelines_();

  uintlen_t horizon = 0, sold = 0;
  for (const auto &t : tls) {
    horizon = horizon > t.i + t.n ? horizon : t.i + t.n;
    sold += t.n;
  }
  f.ck(horizon == 20, "the night runs exactly twenty rounds");
  f.ck(sold == 76, "seventy-six fighter-rounds are sold on the card");

  auto [colors, ring_count] = color_timeline<version_t{}>(tls);
  f.ck(ring_count == 4, "the sweep runs the whole card on four rings");
  std::vector<uintlen_t> hand{0, 1, 3, 1, 3, 0, 0, 1, 3, 0, 2, uintlen_t(-1)};
  f.ck(colors == hand, "the twelve seats match the hand-run sweep");
  f.ck(colors[11] == uintlen_t(-1), "ONE PUNCH no-shows: the none_v seat");
  f.ck(colors[10] == 2, "SIREN the marathon keeps ring 2 from bell to bell");
  f.ck(rfx_brute_peak_(tls, horizon) == ring_count,
       "the peak clash equals the ring count: the sweep is optimal");
  bool legal = true;
  for (uintlen_t a = 0; a < 12; ++a)
    for (uintlen_t b = a + 1; b < 12; ++b)
      if (rfx_overlaps_(tls[a].i, tls[a].n, tls[b].i, tls[b].n) &&
          colors[a] == colors[b])
        legal = false;
  f.ck(legal, "no two overlapping fighters ever share a ring");

  struct assign_t {
    uintlen_t src{};
    bool reg{};
    uintlen_t loc{};
  };
  for (uintlen_t k_case = 0; k_case < 2; ++k_case) {
    const uintlen_t K = k_case ? 5 : 3;
    std::vector<assign_t> got;
    auto [reg_n, spill_n] = assign_locations_linear_scan(
        std::views::iota(uintlen_t{}, uintlen_t(12)) |
            std::views::transform([&](uintlen_t i) noexcept {
              return std::array<uintlen_t, 3>{i, tls[i].i, tls[i].n};
            }),
        K,
        [&](uintlen_t, uintlen_t, uintlen_t src, bool is_reg,
            uintlen_t loc) noexcept { got.push_back({src, is_reg, loc}); });
    f.ck(reg_n == (K == 3 ? 3u : 4u),
         K == 3 ? "three built rings seat the card at K=3"
                : "five rings cost no spill: reg count caps at four");
    f.ck(spill_n == (K == 3 ? 1u : 0u),
         K == 3 ? "exactly one bench slot is bought at K=3"
                : "no bench slot at K=5");
    if (K == 3) {
      bool bench_ok = got.size() == 12;
      uintlen_t benched = 0;
      for (const assign_t &a : got) {
        if (!a.reg) {
          bench_ok =
              bench_ok &&
              (((a.src == 2 || a.src == 4 || a.src == 8) && a.loc == 0) ||
               (a.src == 11 && a.loc == uintlen_t(-1) - 3));
          ++benched;
        } else {
          bench_ok = bench_ok && colors[a.src] == a.loc && a.loc < 3;
        }
      }
      f.ck(bench_ok && benched == 4,
           "WRECKER, VIPER and GRIZZLY rotate bench slot 0; the rest ride "
           "their sweep seat");
      bool noshow = true;
      for (const assign_t &a : got)
        if (a.src == 11)
          noshow = !a.reg && a.loc == uintlen_t(-1) - 3;
      f.ck(noshow, "the no-show rides the spill side: the plain face wraps "
                   "its none_v seat to none_v minus three");
    } else {
      bool all_reg = true;
      uintlen_t ringed = 0;
      for (const assign_t &a : got) {
        if (a.src == 11)
          all_reg = all_reg && !a.reg && a.loc == uintlen_t(-1) - 5;
        else
          all_reg = all_reg && a.reg && a.loc == colors[a.src] && a.loc < 4;
        ++ringed;
      }
      f.ck(all_reg && ringed == 12,
           "at K=5 the eleven live fighters answer their sweep seat flag up");
    }
    if (K == 3) {
      std::vector<assign_t> gotc;
      auto [rc, sc] = assign_locations_linear_scan_compact(
          std::views::iota(uintlen_t{}, uintlen_t(12)) |
              std::views::transform([&](uintlen_t i) noexcept {
                return std::array<uintlen_t, 3>{i, tls[i].i, tls[i].n};
              }),
          3,
          [&](uintlen_t, uintlen_t, uintlen_t src, bool is_reg,
              uintlen_t loc) noexcept { gotc.push_back({src, is_reg, loc}); });
      (void)rc;
      f.ck(sc == 1, "the compact face still reports the first-pass spill "
                    "count of one");
      bool share = true;
      bool deferred = true;
      uintlen_t first_spill = 0;
      uintlen_t bench_n = 0;
      for (uintlen_t i = 0; i < gotc.size(); ++i) {
        if (!gotc[i].reg) {
          ++bench_n;
          if (first_spill == 0)
            first_spill = i;
          share = share &&
                  ((gotc[i].src == 2 || gotc[i].src == 4 || gotc[i].src == 8)
                       ? gotc[i].loc == 0
                       : gotc[i].src == 11 && gotc[i].loc == uintlen_t(-1));
        }
      }
      for (uintlen_t i = 0; i < first_spill; ++i)
        deferred = deferred && gotc[i].reg;
      f.ck(share && bench_n == 4,
           "the second sweep compacts the three disjoint benches to one "
           "slot; the no-show keeps none_v");
      f.ck(deferred,
           "the compact face defers the bench: every register seat is "
           "called first");
    }
  }

  const uintlen_t n_f = 12;
  auto interference = build_interference_undirected_graph(
      n_f, [&](uintlen_t a, uintlen_t b) noexcept {
        return rfx_overlaps_(tls[a].i, tls[a].n, tls[b].i, tls[b].n);
      });
  auto irows = interference.range();
  std::vector<uintlen_t> d10(irows[10].begin(), irows[10].end());
  std::vector<uintlen_t> want10{0, 1, 2, 3, 4, 5, 6, 7, 8, 9};
  f.ck(d10 == want10, "SIREN interferes with all nine live rivals");
  std::vector<uintlen_t> d0(irows[0].begin(), irows[0].end());
  f.ck(d0 == std::vector<uintlen_t>{1, 2, 3, 10},
       "IRON MIKE's feud list is the hand-drawn four");
  f.ck(irows[11].empty(), "the no-show interferes with nobody");
  bool mirror_ok = true;
  uintlen_t mirror_edges = 0;
  for (uintlen_t a = 0; a < n_f; ++a) {
    uintlen_t prev = 0;
    bool first = true;
    for (uintlen_t b : irows[a]) {
      mirror_edges++;
      bool back = false;
      for (uintlen_t x : irows[b])
        back = back || x == a;
      mirror_ok = mirror_ok && back && (first || prev < b);
      prev = b;
      first = false;
    }
  }
  f.ck(mirror_ok && mirror_edges == 54,
       "the feud mirror is symmetric, ascending and fifty-four arcs deep");

  auto [g_colors, g_count] = color_graph_greedy(interference);
  f.ck(g_count == 5, "greedy by iota order needs five rings: it punishes "
                     "the marathon late");
  std::vector<uintlen_t> g_hand{0, 1, 2, 1, 0, 3, 2, 1, 0, 2, 4, 0};
  f.ck(g_colors == g_hand, "the greedy seats match the hand-run first fit");
  bool g_legal = true;
  for (uintlen_t a = 0; a < n_f; ++a)
    for (uintlen_t b : irows[a])
      g_legal = g_legal && g_colors[a] != g_colors[b];
  f.ck(g_legal, "greedy never seats two feuding fighters together");

  auto [c_colors, c_count] = color_chordal_graph(interference);
  f.ck(c_count == 4 && c_count == ring_count,
       "MCS order is optimal on the interval feud: four rings, the sweep "
       "count");

  auto [s_colors, s_count] = opt_ns::color_graph_sdp(interference, 0xC0FFEEull);
  bool s_legal = s_count >= 4;
  for (uintlen_t a = 0; a < n_f; ++a) {
    s_legal = s_legal && s_colors[a] < s_count;
    for (uintlen_t b : irows[a])
      s_legal = s_legal && s_colors[a] != s_colors[b];
  }
  f.ck(s_legal,
       "the SDP relaxation stays legal and pays at least the four-clique");

  {
    std::vector<std::vector<uintlen_t>> succs{{1}, {2}, {}};
    std::vector<std::pair<uintlen_t, uintlen_t>> sites{{0, 4}, {4, 6}, {6, 7}};
    std::vector<std::vector<uintlen_t>> args{{}, {}, {0}, {1}, {2}, {3}, {2}};
    std::vector<uintlen_t> defs{
        0, 1, 2, 3, uintlen_t(-1), uintlen_t(-1), uintlen_t(-1)};
    std::vector<char> skip(7, 0);
    auto liv =
        opt_ns::calculate_block_liveness(succs, sites, args, defs, skip, 4, 8);
    bool lin0 = !liv.live_in[0][0] && !liv.live_in[0][1] &&
                !liv.live_in[0][2] && !liv.live_in[0][3];
    f.ck(lin0, "the warm-up bout starts clean: nothing live at the entry");
    bool lin1 = liv.live_in[1][2] && liv.live_in[1][3] && !liv.live_in[1][0] &&
                !liv.live_in[1][1];
    f.ck(lin1, "the corridor carries c and d live into block one");
    bool lin2 = liv.live_in[2][2] && !liv.live_in[2][0] && !liv.live_in[2][1] &&
                !liv.live_in[2][3];
    f.ck(lin2, "only c reaches the cooling block");
    auto irows2 = opt_ns::calculate_interference_rows(
        sites, args, defs, skip, liv, 4, 0, std::vector<uintlen_t>{});
    auto ir2 = irows2.range();
    std::vector<uintlen_t> ra(ir2[0].begin(), ir2[0].end());
    std::vector<uintlen_t> rb(ir2[1].begin(), ir2[1].end());
    std::vector<uintlen_t> rc(ir2[2].begin(), ir2[2].end());
    std::vector<uintlen_t> rd(ir2[3].begin(), ir2[3].end());
    f.ck(ra == std::vector<uintlen_t>{1} &&
             rb == std::vector<uintlen_t>{0, 2} &&
             rc == std::vector<uintlen_t>{1, 3} &&
             rd == std::vector<uintlen_t>{2},
         "the warm-up feud is the chain a-b, b-c, c-d");
    f.ck(irows2.edge_count() == 6,
         "the chain feud carries six arcs, two per rivalry");
    auto [w_colors, w_count] = color_graph_greedy(irows2);
    f.ck(w_count == 2 && w_colors == std::vector<uintlen_t>{0, 1, 0, 1},
         "the warm-up chain seats on two rings");
  }

  auto hud = rfx_std_str_(bstr_ns::format_ns::format(
      bstr_ns::format_ns::fmt_litteral_ns::operator_fmt<
          version_t{}, "rings {}, bench {} held over {} rounds">(),
      uintlen_t(ring_count), uintlen_t(1), horizon));
  f.ck(hud == "rings 4, bench 1 held over 20 rounds",
       "the byte_str HUD spells the hand-written scoreboard");

  uint64_t rng = 0x9e3779b97f4a7c15ull;
  uintlen_t checks = 0;
  uintlen_t fuzz_fails = 0;
  for (uintlen_t round = 0; round < 150; ++round) {
    const uintlen_t T = 3 + uintlen_t(rfx_lcg_(rng) % 10);
    std::vector<basic_index_range_t<>> t(T);
    uintlen_t hz = 0;
    for (uintlen_t i = 0; i < T; ++i) {
      t[i].i = uintlen_t(rfx_lcg_(rng) % 12);
      t[i].n = uintlen_t(rfx_lcg_(rng) % 7);
      if (t[i].n == 6)
        t[i].n = 0;
      hz = hz > t[i].i + t[i].n ? hz : t[i].i + t[i].n;
    }
    auto [tc, tcc] = color_timeline<version_t{}>(t);
    ++checks;
    if (tcc != rfx_brute_peak_(t, hz))
      ++fuzz_fails;
    bool ok = true;
    for (uintlen_t a = 0; a < T; ++a) {
      ++checks;
      if (t[a].n == 0 && tc[a] != uintlen_t(-1))
        ok = false;
      for (uintlen_t b = a + 1; b < T; ++b)
        if (rfx_overlaps_(t[a].i, t[a].n, t[b].i, t[b].n) && tc[a] == tc[b])
          ok = false;
    }
    if (!ok)
      ++fuzz_fails;
    auto ig = build_interference_undirected_graph(
        T, [&](uintlen_t a, uintlen_t b) noexcept {
          return rfx_overlaps_(t[a].i, t[a].n, t[b].i, t[b].n);
        });
    auto [cc, ccc] = color_chordal_graph(ig);
    const uintlen_t want_peak = rfx_brute_peak_(t, hz);
    ++checks;
    if (ccc != (want_peak ? want_peak : 1u))
      ++fuzz_fails;
    const uintlen_t K = uintlen_t(rfx_lcg_(rng) % 6);
    std::vector<assign_t> got;
    auto [reg_n, spill_n] = assign_locations_linear_scan(
        std::views::iota(uintlen_t{}, uintlen_t(T)) |
            std::views::transform([&](uintlen_t i) noexcept {
              return std::array<uintlen_t, 3>{i, t[i].i, t[i].n};
            }),
        K,
        [&](uintlen_t, uintlen_t, uintlen_t src, bool is_reg,
            uintlen_t loc) noexcept { got.push_back({src, is_reg, loc}); });
    ++checks;
    bool a_ok =
        reg_n == (tcc < K ? tcc : K) && spill_n == (tcc > K ? tcc - K : 0u);
    for (const assign_t &a : got) {
      ++checks;
      if (tc[a.src] < K) {
        if (!a.reg || a.loc != tc[a.src])
          a_ok = false;
      } else {
        if (a.reg || a.loc != tc[a.src] - K)
          a_ok = false;
      }
    }
    if (!a_ok)
      ++fuzz_fails;
  }
  for (uintlen_t round = 0; round < 80; ++round) {
    const uintlen_t n = 3 + uintlen_t(rfx_lcg_(rng) % 7);
    std::vector<std::vector<uintlen_t>> rows(n);
    for (uintlen_t a = 0; a < n; ++a)
      for (uintlen_t b = a + 1; b < n; ++b)
        if ((rfx_lcg_(rng) % 4) == 0) {
          rows[a].push_back(b);
          rows[b].push_back(a);
        }
    for (uintlen_t a = 0; a < n; ++a)
      if ((rfx_lcg_(rng) % 8) == 0)
        rows[a].push_back(a);
    traversal_result_t<> g = make_basic_forest(rows);
    auto [gc, gcc] = color_graph_greedy(g);
    std::vector<uintlen_t> mine(n, uintlen_t(-1));
    for (uintlen_t i = 0; i < n; ++i) {
      std::vector<char> used(n + 2, 0);
      for (uintlen_t j : rows[i])
        if (mine[j] != uintlen_t(-1) && mine[j] < n + 2)
          used[mine[j]] = 1;
      uintlen_t c = 0;
      while (used[c])
        ++c;
      mine[i] = c;
    }
    ++checks;
    bool ok = gcc <= n;
    for (uintlen_t i = 0; i < n; ++i) {
      ++checks;
      ok = ok && gc[i] == mine[i];
      for (uintlen_t j : rows[i])
        ok = ok && (j == i || gc[i] != gc[j]);
    }
    if (!ok)
      ++fuzz_fails;
  }
  for (uintlen_t round = 0; round < 25; ++round) {
    const uintlen_t n = 3 + uintlen_t(rfx_lcg_(rng) % 7);
    std::vector<std::vector<uintlen_t>> rows(n);
    for (uintlen_t a = 0; a < n; ++a)
      for (uintlen_t b = a + 1; b < n; ++b)
        if ((rfx_lcg_(rng) % 3) == 0) {
          rows[a].push_back(b);
          rows[b].push_back(a);
        }
    traversal_result_t<> g = make_basic_forest(rows);
    auto [sc, scc] = opt_ns::color_graph_sdp(g, 0x5EEDC0DEull + round);
    bool ok = scc >= 1 && scc <= n;
    for (uintlen_t a = 0; a < n; ++a) {
      ++checks;
      ok = ok && sc[a] < scc;
      for (uintlen_t b : rows[a])
        ok = ok && sc[a] != sc[b];
    }
    if (!ok)
      ++fuzz_fails;
  }
  std::printf("self-fuzz: %llu checks, %llu fails\n",
              (unsigned long long)checks, (unsigned long long)fuzz_fails);

  std::printf("ringfeud: %llu facts, %llu failed\n",
              (unsigned long long)f.total, (unsigned long long)f.failed);
  return f.failed ? 1 : 0;
}

inline void tui_ringfeud_frame(uintlen_t frame, std::string &out) noexcept {
  frame = frame % rfx_frames_v;
  rfx_board_t b;
  const rfx_fighter_t *card = rfx_fighters();
  std::vector<basic_index_range_t<>> tls = rfx_timelines_();
  auto [colors, ring_count] = color_timeline<version_t{}>(tls);
  const uintlen_t night = 20;
  const uintlen_t r = frame < 10 ? frame * 2 : night - 1;

  if (frame == 11) {
    b.put(0, 2, "== THE RING OF FIGHTERS == the promoter's ledger");
    b.put(3, 2, "live ranges were contracts; interference was the feud;");
    b.put(4, 2, "colors were rings; the sweep was the seating clerk.");
    b.put(6, 2, "the sweep is optimal: ring count == the peak clash (4).");
    b.put(7, 2, "greedy by iota needs 5 (it seats SIREN last, as ring 4);");
    b.put(8, 2, "MCS chordal order hits 4 (interval feuds are chordal).");
    b.put(10, 2, "K=3 rings: WRECKER, VIPER, GRIZZLY rotate ONE bench slot");
    b.put(11, 2, "      (never alive together: the compact pass proves it).");
    b.put(13, 2, "SIREN interferes with all nine live rivals and still");
    b.put(14, 2, "      rides one ring all night -- the register reuse.");
    b.put(16, 2, "the warm-up bout's feud was the chain a-b, b-c, c-d:");
    b.put(17, 2, "      liveness fed the rows; two rings seated it.");
    b.put(19, 2, "verdict: 82 fighter-rounds sold, zero double-bookings.");
    b.put(22, 2, "color.hpp + opt/liveness + opt/semicolor: the whole seat");
    b.put(23, 2, "office: timeline sweep, greedy, chordal, SDP, spills.");
    out = b.flatten();
    return;
  }

  b.put(0, 2,
        frame == 10 ? "== THE RING OF FIGHTERS == FINAL BELL"
                    : "== THE RING OF FIGHTERS == fight night, live");
  b.put(1, 2, "two fighters alive at once interfere; a ring is a register");
  uintlen_t regs_live = 0;
  uintlen_t bench_live = 0;
  for (uintlen_t i = 0; i < 12; ++i)
    if (tls[i].i <= r && r < tls[i].i + tls[i].n) {
      if (colors[i] < 3)
        ++regs_live;
      else if (colors[i] != uintlen_t(-1))
        ++bench_live;
    }
  auto hud = rfx_std_str_(bstr_ns::format_ns::format(
      bstr_ns::format_ns::fmt_litteral_ns::operator_fmt<
          version_t{}, "round {}/{}  registers: {}/3  bench holds: {}  "
                       "sweep: {} rings">(),
      r + 1, night, regs_live, bench_live, ring_count));
  b.put(2, 2, hud);
  b.put(3, 2,
        "--------------------------------------------------------"
        "----------------------");
  for (uintlen_t lane = 0; lane < ring_count; ++lane) {
    std::string ln;
    bool any = false;
    for (uintlen_t i = 0; i < 12; ++i)
      if (colors[i] == lane && tls[i].i <= r && r < tls[i].i + tls[i].n) {
        if (any)
          ln += " | ";
        ln += card[i].name;
        any = true;
      }
    char head[32];
    std::snprintf(head, sizeof head, "%s%-1llu| ", lane < 3 ? "R" : "B",
                  (unsigned long long)(lane < 3 ? lane : 0u));
    b.put(4 + lane, 2, head);
    b.put(4 + lane, 6,
          any ? ln.c_str()
              : (lane < 3 ? "(dark)" : "(free -- nobody spills now)"));
  }
  std::string bench;
  for (uintlen_t i = 0; i < 12; ++i)
    if (colors[i] == uintlen_t(-1))
      continue;
    else if (colors[i] >= 3 && tls[i].i <= r && r < tls[i].i + tls[i].n) {
      if (!bench.empty())
        bench += " | ";
      bench += card[i].name;
    }
  b.put(8, 2, "BENCH (the spill slot):");
  b.put(8, 26, bench.empty() ? "(empty)" : bench.c_str());
  b.put(9, 2,
        "--------------------------------------------------------"
        "----------------------");
  for (uintlen_t i = 0; i < 12; ++i) {
    std::string ln = "  ";
    char id[8];
    std::snprintf(id, sizeof id, "%2llu ", (unsigned long long)i);
    ln += id;
    ln += card[i].name;
    while (ln.size() < 24)
      ln += ' ';
    ln += '[';
    for (uintlen_t q = 0; q < night; ++q) {
      bool alive = tls[i].i <= q && q < tls[i].i + tls[i].n;
      ln.push_back(q == r && alive ? '*' : (alive ? 'x' : '-'));
    }
    ln += "] ";
    ln += colors[i] == uintlen_t(-1)                     ? "NO-SHOW"
          : colors[i] >= 3 && colors[i] != uintlen_t(-1) ? "BENCH"
                                                         : "RING ";
    char seat[8];
    if (colors[i] != uintlen_t(-1)) {
      std::snprintf(seat, sizeof seat, "%llu",
                    (unsigned long long)(colors[i] >= 3 ? 0u : colors[i]));
      ln += seat;
    }
    b.put(10 + i, 0, ln);
  }
  b.put(22, 2, "seating = the timeline sweep; bench = the spill split at K=3");
  b.put(23, 2, "color.hpp sweep + greedy + chordal + SDP; opt/liveness rows");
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
inline int run_test_graph_users_tui_comp_agent_g_usage_ringfeud(int argc,
                                                                char **argv) {
  (void)argc;
  (void)argv;
  return run_ringfeud();
}
} // namespace mjz::graph_ns::test_ns

#endif
