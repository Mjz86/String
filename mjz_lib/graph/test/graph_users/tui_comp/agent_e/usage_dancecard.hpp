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
#ifndef MJZ_SRC_AGENT_E_dancecard_FILE_
#define MJZ_SRC_AGENT_E_dancecard_FILE_
#include "../../../../fold.hpp"
#include "../../../../opt/matching.hpp"

namespace mjz::graph_ns::test_ns {
namespace dancecard_ns {
using namespace mjz;
using namespace mjz::graph_ns;
using namespace mjz::graph_ns::opt_ns;

inline constexpr uintlen_t cols_v = 80;
inline constexpr uintlen_t lines_v = 24;

struct canvas_t {
  std::string lines[lines_v]{};
  uintlen_t used{};
  void row(std::string_view s) {
    if (used < lines_v)
      lines[used].assign(s.substr(
          0, size_t(s.size() < size_t(cols_v) ? s.size() : size_t(cols_v))));
    ++used;
  }
  std::string render() const {
    std::string out;
    out.reserve(size_t(lines_v * (cols_v + 1)));
    for (uintlen_t i = 0; i < lines_v; ++i) {
      const std::string &s = lines[i];
      out.append(s);
      out.append(size_t(cols_v) -
                     (s.size() < size_t(cols_v) ? s.size() : size_t(cols_v)),
                 ' ');
      out.push_back('\n');
    }
    return out;
  }
};

inline std::string rule(char ch) { return std::string(size_t(cols_v), ch); }

inline std::vector<std::vector<uintlen_t>> card_rows() {
  return {{0, 1}, {0}, {1, 2}, {2, 3}};
}
inline std::vector<std::vector<uintlen_t>> understudy_rows() {
  return {{0}, {0}, {1, 2}};
}

inline const char *lead_name(uintlen_t l) {
  static const char *const names[] = {"Ade", "Basil", "Cy", "Dev"};
  return l < 4 ? names[l] : "?";
}
inline const char *follow_name(uintlen_t r) {
  static const char *const names[] = {"Fay", "Gwen", "Iris", "June"};
  return r < 4 ? names[r] : "?";
}
inline const char *act2_follow_name(uintlen_t r) {
  static const char *const names[] = {"Fay", "Gwen", "Halo"};
  return r < 3 ? names[r] : "?";
}

inline uintlen_t
brute_match_rec(const std::vector<std::vector<uintlen_t>> &rows,
                uintlen_t right_count, uintlen_t l,
                std::vector<uintlen_t> &taken) {
  if (l == rows.size())
    return 0;
  uintlen_t best = brute_match_rec(rows, right_count, l + 1, taken);
  for (uintlen_t r : rows[l]) {
    if (r >= right_count || taken[r])
      continue;
    taken[r] = 1;
    best = std::max(best, 1 + brute_match_rec(rows, right_count, l + 1, taken));
    taken[r] = 0;
  }
  return best;
}

inline uintlen_t brute_matching(const std::vector<std::vector<uintlen_t>> &rows,
                                uintlen_t right_count) {
  std::vector<uintlen_t> taken(right_count, 0);
  return brute_match_rec(rows, right_count, 0, taken);
}

inline uintlen_t
greedy_matching(const std::vector<std::vector<uintlen_t>> &rows,
                uintlen_t right_count) {
  std::vector<char> taken(right_count, 0);
  uintlen_t n = 0;
  for (const auto &row : rows)
    for (uintlen_t r : row)
      if (r < right_count && !taken[r]) {
        taken[r] = 1;
        ++n;
        break;
      }
  return n;
}

inline uintlen_t neighbors_size(const std::vector<std::vector<uintlen_t>> &rows,
                                uintlen_t right_count, uintlen_t mask) {
  std::vector<char> seen(right_count, 0);
  uintlen_t n = 0;
  for (uintlen_t l = 0; l < rows.size(); ++l)
    if ((mask >> l) & 1u)
      for (uintlen_t r : rows[l])
        if (r < right_count && !seen[r]) {
          seen[r] = 1;
          ++n;
        }
  return n;
}

inline bool hall_holds(const std::vector<std::vector<uintlen_t>> &rows,
                       uintlen_t right_count) {
  const uintlen_t masks = 1u << rows.size();
  for (uintlen_t mask = 1; mask < masks; ++mask) {
    const uintlen_t need = uintlen_t(__builtin_popcount(unsigned(mask)));
    if (neighbors_size(rows, right_count, mask) < need)
      return false;
  }
  return true;
}

inline bool cover_valid(const std::vector<std::vector<uintlen_t>> &rows,
                        uintlen_t right_count, const std::vector<char> &cover) {
  const uintlen_t nl = uintlen_t(rows.size());
  for (uintlen_t l = 0; l < nl; ++l)
    for (uintlen_t r : rows[l]) {
      if (r >= right_count)
        continue;
      if (!cover[l] && !cover[nl + r])
        return false;
    }
  return true;
}

inline void tui_dancecard_frame(uintlen_t frame, std::string &out) {
  canvas_t c{};
  const auto rows = card_rows();
  switch (frame) {
  default:
  case 0: {
    c.row(rule('='));
    c.row("      THE DANCECARD -- pair off every dancer  (a matching puzzle)");
    c.row(rule('='));
    c.row("");
    c.row("      wish grid: * = willing. each lead dances with one follow.");
    c.row("");
    c.row("             Fay    Gwen   Iris   June");
    c.row("        Ade   *      *      .      .   ");
    c.row("      Basil   *      .      .      .   ");
    c.row("         Cy   .      *      *      .   ");
    c.row("        Dev   .      .      *      *   ");
    c.row("");
    c.row("      The question: can all eight dance at once? That is a");
    c.row("      PERFECT MATCHING, and opt/matching.hpp answers live:");
    {
      const auto m = calculate_maximum_bipartite_matching(rows, 4);
      c.row(std::string("      maximum matching size: ") +
            std::to_string(m.size) + " of 4  (perfect)");
    }
    c.row("      The naive card below misses it -- the lib does not.");
    break;
  }
  case 1: {
    c.row("      THE NAIVE CARD -- take first wishes, never look back:");
    c.row("");
    c.row("        Ade--Fay     Cy--Gwen    Dev--Iris      3 pairs");
    c.row("        Basil is left standing: his only wish is taken.");
    c.row("");
    c.row("      A perfect pairing EXISTS, but greed cannot find it --");
    c.row("      Ade must give Fay up so Basil can dance. The machine");
    c.row("      that finds such trades is the AUGMENTING PATH, and");
    c.row("      the lib walks one per unmatched lead (Kuhn's engine).");
    c.row("");
    c.row("      Watch the events: on_augment fires per re-pairing as");
    c.row("      each trail lands. The bump is the fun part. Next:");
    break;
  }
  case 2:
  case 3:
  case 4:
  case 5: {
    std::vector<std::pair<uintlen_t, uintlen_t>> events{};
    const auto m = calculate_maximum_bipartite_matching_kuhn_events(
        4, 4,
        [&](uintlen_t l, uintlen_t k) noexcept -> uintlen_t {
          return rows[l][k];
        },
        [&](uintlen_t l) noexcept -> uintlen_t { return rows[l].size(); },
        [&](uintlen_t l, uintlen_t r) noexcept { events.emplace_back(l, r); });
    c.row("      KUHN'S ENGINE -- one root per lead, trails replayed live:");
    c.row("");
    static const char *const story[] = {
        "      root Ade   : Fay is free -- the trail is a single step.",
        "      root Basil : Fay is TAKEN. the trail hops to her partner",
        "                    Ade, whose second wish Gwen is free -- the",
        "                    BUMP: everyone on the trail re-pairs at once.",
        "      root Cy    : Gwen is Ade's now. the detour dead-ends at",
        "                    visited rights; Iris is free -- no bump needed.",
        "      root Dev   : Iris is Cy's; the detour dies; June is free.",
        "                    The card is full: a perfect matching.",
    };
    const uintlen_t upto = (frame - 2) * 2;
    uintlen_t shown = 0;
    for (uintlen_t k = 0; k < events.size(); ++k)
      if (k < upto) {
        c.row(std::string("        augment: ") + lead_name(events[k].first) +
              " -- " + follow_name(events[k].second));
        ++shown;
      }
    c.row("");
    for (uintlen_t k = 0; k < 8; ++k)
      if (k / 2 <= frame - 2)
        c.row(story[k]);
    c.row("");
    c.row(std::string("      card so far: ") + std::to_string(shown) +
          " re-pair event(s) shown; lib size now " + std::to_string(m.size));
    break;
  }
  case 6: {
    c.row("      THE FULL CARD -- both engines agree, the lib certifies:");
    c.row("");
    const auto mk = calculate_maximum_bipartite_matching_kuhn(rows, 4);
    const auto mh = calculate_maximum_bipartite_matching(rows, 4);
    for (uintlen_t l = 0; l < 4; ++l)
      c.row(std::string("        ") + lead_name(l) + " -- " +
            follow_name(mk.right_of_left[l]));
    c.row("");
    c.row("      Kuhn size " + std::to_string(mk.size) +
          " == Hopcroft-Karp size " + std::to_string(mh.size) +
          " == perfect 4");
    c.row("      5 re-pair events made 4 pairs -- one bump, no waste:");
    c.row("        Ade-Gwen came FROM Basil's augment (the two-event trail).");
    c.row("      Both engines share ONE walk (the header's own factoring):");
    c.row("        the policy predicate is the only difference between them.");
    break;
  }
  case 7: {
    const auto rows2 = understudy_rows();
    c.row("      THE TWIN-CARD FOLD -- understudy night (act 2).");
    c.row("");
    c.row("             Fay    Gwen   Halo");
    c.row("        Ade   *      .      .  ");
    c.row("      Basil   *      .      .  ");
    c.row("         Cy   .      *      *  ");
    c.row("");
    c.row("      Ade and Basil hold IDENTICAL wish cards. fold.hpp groups");
    c.row("      equal expressions in one call -- the choreographer books");
    c.row("      them as one pool (copy the group, not the dancer):");
    {
      auto cmp = [&](uintlen_t a,
                     uintlen_t b) noexcept -> std::strong_ordering {
        const auto &ra = rows2[a];
        const auto &rb = rows2[b];
        uintlen_t k = 0;
        while (k < ra.size() && k < rb.size()) {
          if (ra[k] != rb[k])
            return ra[k] <=> rb[k];
          ++k;
        }
        return ra.size() <=> rb.size();
      };
      const auto grouped = calculate_equal_expression_gropus(3, cmp);
      const uintlen_t groups = grouped.nodes_index.size();
      c.row("");
      c.row("      fold groups: " + std::to_string(groups) +
            "   members: {Ade, Basil} and {Cy}   (live)");
    }
    break;
  }
  case 8: {
    const auto rows2 = understudy_rows();
    const auto m2 = calculate_maximum_bipartite_matching_kuhn(rows2, 3);
    const auto cover = calculate_bipartite_minimum_vertex_cover(rows2, 3, m2);
    c.row("      UNDERSTUDY MATH -- max 2 pairs, and Konig's cover names");
    c.row("      who must sit out and chaperone (a cover touches every wish):");
    c.row("");
    c.row("      max matching: " + std::to_string(m2.size) +
          "   (Ade and Basil cannot both dance)");
    std::string names{};
    if (cover[2])
      names += std::string("Cy(lead) ");
    for (uintlen_t r = 0; r < 3; ++r)
      if (cover[3 + r])
        names += std::string(act2_follow_name(r)) + "(follow) ";
    c.row("      min vertex cover: " +
          std::to_string(std::ranges::count(cover, 1)) + "   " + names);
    c.row("");
    c.row("      |cover| == |matching| -- the Konig duality, read straight");
    c.row("      off the matching by the lib's alternating sweep.");
    break;
  }
  case 9: {
    c.row("      TEACH -- the bump is Hall's theorem in motion.");
    c.row("");
    c.row("      A perfect matching exists iff every set of leads has at");
    c.row("      least as many willing follows: Hall's condition. Act 1");
    c.row("      holds it everywhere (the lib's 4 pairs prove it); act 2");
    c.row("      fails it at {Ade, Basil} -- two leads, one willing follow.");
    c.row("");
    c.row("      Kuhn fixes a greedy mistake by walking the trail BACKWARD:");
    c.row("      the unmatched lead -> his taken wish -> her partner -> the");
    c.row("      partner's other wish ... until a free follow ends the walk.");
    c.row("      Every other engine would need luck; the augmenting path");
    c.row("      makes the luck a theorem.");
    break;
  }
  case 10: {
    c.row("      THE CARD, CLOSED.");
    c.row("");
    c.row("        act 1 : 4/4 perfect, 5 events, one bump -- the greedy");
    c.row("                card missed it, the trails did not.");
    c.row("        act 2 : 2/3 max, twin cards folded, mixed Konig cover.");
    c.row("        blossoms: odd cycles in general graphs (triangle 1,");
    c.row("                pentagon 2, Petersen 5 -- perfect on 10 nodes).");
    c.row("");
    c.row("      One relation, three faces: rows in, events out, size up.");
    c.row("      The judge never argues with a duality.");
    break;
  }
  }
  out = c.render();
}

inline int run_dancecard() {
  int facts = 0, fails = 0;
  auto check = [&](const std::string &desc, bool ok) {
    ++facts;
    if (!ok)
      ++fails;
    std::printf("dancecard: %-64s %s\n", desc.c_str(), ok ? "PASS" : "FAIL");
  };

  const auto rows = card_rows();
  const uintlen_t slots = uintlen_t(rows[0].size() + rows[1].size() +
                                    rows[2].size() + rows[3].size());
  check("act 1 carries 7 wish slots over 4 leads x 4 follows",
        slots == 7 && rows.size() == 4);

  const uintlen_t greedy = greedy_matching(rows, 4);
  check("greedy-first-come achieves only 3 pairs (Basil stranded)",
        greedy == 3);

  const auto mk = calculate_maximum_bipartite_matching_kuhn(rows, 4);
  const auto mh = calculate_maximum_bipartite_matching(rows, 4);
  check("lib max matching is 4 -- a perfect pairing exists",
        mk.size == 4 && mh.size == 4);
  check("Kuhn and Hopcroft-Karp agree on the full card",
        mk.size == mh.size && mk.right_of_left == mh.right_of_left);
  check("act 1 pairs: Ade-Gwen, Basil-Fay, Cy-Iris, Dev-June",
        mk.right_of_left == std::vector<uintlen_t>({1, 0, 2, 3}));
  {
    bool inv = true;
    for (uintlen_t l = 0; l < 4; ++l)
      inv &= (mk.left_of_right[mk.right_of_left[l]] == l);
    check("the pairing table is its own inverse (no lead or follow reused)",
          inv);
  }
  {
    std::vector<std::pair<uintlen_t, uintlen_t>> events{};
    auto slot_of = [&](uintlen_t l, uintlen_t k) noexcept -> uintlen_t {
      return rows[l][k];
    };
    auto count_of = [&](uintlen_t l) noexcept -> uintlen_t {
      return rows[l].size();
    };
    const auto me = calculate_maximum_bipartite_matching_kuhn_events(
        4, 4, slot_of, count_of,
        [&](uintlen_t l, uintlen_t r) noexcept { events.emplace_back(l, r); });
    check("pinned augment order: Ade-Fay, Basil-Fay, Ade-Gwen, Cy-Iris, Dev-J",
          events == std::vector<std::pair<uintlen_t, uintlen_t>>(
                        {{0, 0}, {1, 0}, {0, 1}, {2, 2}, {3, 3}}));
    check("the bump is one trail: Basil's augment re-pairs two at once",
          events.size() == 5 && me.size == 4);
    check("events face answers the same table as the plain face",
          me.right_of_left == mk.right_of_left && me.size == mk.size);
  }
  check("Hall's condition holds on every lead subset of act 1",
        hall_holds(rows, 4));

  const auto rows2 = understudy_rows();
  const auto m2 = calculate_maximum_bipartite_matching_kuhn(rows2, 3);
  const auto m2h = calculate_maximum_bipartite_matching(rows2, 3);
  check("act 2 max matching is 2 (both engines)",
        m2.size == 2 && m2h.size == 2);
  check("Hall fails at {Ade, Basil}: two leads, one willing follow",
        neighbors_size(rows2, 3, 3u) < 2 && !hall_holds(rows2, 3));

  const auto cover1 = calculate_bipartite_minimum_vertex_cover(rows, 4, mk);
  check("act 1 Konig cover: all 4 leads (perfect card => one whole side)",
        uintlen_t(std::ranges::count(cover1, 1)) == 4 && cover1[0] &&
            cover1[1] && cover1[2] && cover1[3] && !cover1[4] && !cover1[5] &&
            !cover1[6] && !cover1[7]);
  const auto cover2 = calculate_bipartite_minimum_vertex_cover(rows2, 3, m2);
  check("act 2 Konig cover: Cy plus Fay -- a MIXED cover, size 2",
        uintlen_t(std::ranges::count(cover2, 1)) == 2 && cover2[2] &&
            cover2[3] && !cover2[0] && !cover2[1] && !cover2[4] && !cover2[5]);
  check("|cover| == |matching| duality, both acts",
        std::ranges::count(cover1, 1) == int(mk.size) &&
            std::ranges::count(cover2, 1) == int(m2.size));
  check("both covers touch every wish (validity)",
        cover_valid(rows, 4, cover1) && cover_valid(rows2, 3, cover2));

  {
    auto cmp = [&](uintlen_t a, uintlen_t b) noexcept -> std::strong_ordering {
      const auto &ra = rows2[a];
      const auto &rb = rows2[b];
      uintlen_t k = 0;
      while (k < ra.size() && k < rb.size()) {
        if (ra[k] != rb[k])
          return ra[k] <=> rb[k];
        ++k;
      }
      return ra.size() <=> rb.size();
    };
    const auto grouped = calculate_equal_expression_gropus(3, cmp);
    check("fold: the twin cards group Ade+Basil apart from Cy (2 groups)",
          grouped.nodes_index.size() == 2 &&
              grouped.nodes_index == std::vector<uintlen_t>({0, 2}));
    check("fold members ascend inside rows and fill the domain exactly",
          grouped.edges == std::vector<uintlen_t>({0, 1, 2}));
    check("fold rows in comparator order: card {Fay} before {Gwen, Halo}",
          grouped.edges[0] == 0 && grouped.edges[2] == 2);
    const auto lone = calculate_equal_expression_gropus(
        1, [](uintlen_t, uintlen_t) noexcept -> std::strong_ordering {
          return std::strong_ordering::equivalent;
        });
    check("fold of one expression answers a single memberless group",
          lone.nodes_index.size() == 1 && lone.edges.size() == 1);
    const auto equal4 = calculate_equal_expression_gropus(
        4, [](uintlen_t, uintlen_t) noexcept -> std::strong_ordering {
          return std::strong_ordering::equivalent;
        });
    check("fold of all-equal cards is one group of four",
          equal4.nodes_index.size() == 1 && equal4.edges.size() == 4);
    const auto distinct4 = calculate_equal_expression_gropus(
        4, [](uintlen_t a, uintlen_t b) noexcept -> std::strong_ordering {
          return a <=> b;
        });
    check("fold of all-distinct cards is four singleton groups",
          distinct4.nodes_index.size() == 4 &&
              distinct4.edges == std::vector<uintlen_t>({0, 1, 2, 3}));
  }

  {
    const auto tri = make_basic_forest(
        std::vector<std::vector<uintlen_t>>{{1, 2}, {0, 2}, {0, 1}});
    const auto r = calculate_maximum_matching(tri);
    check("blossoms on the triangle: max matching 1 (odd cycle eats one)",
          r.size == 1);
  }
  {
    const auto pent = make_basic_forest(std::vector<std::vector<uintlen_t>>{
        {1, 4}, {0, 2}, {1, 3}, {2, 4}, {3, 0}});
    const auto r = calculate_maximum_matching(pent);
    check("blossoms on the pentagon: max matching 2 of 5", r.size == 2);
  }
  {
    const auto pet =
        make_basic_forest(std::vector<std::vector<uintlen_t>>{{1, 4, 5},
                                                              {0, 2, 6},
                                                              {1, 3, 7},
                                                              {2, 4, 8},
                                                              {3, 0, 9},
                                                              {0, 7, 8},
                                                              {1, 8, 9},
                                                              {2, 5, 9},
                                                              {3, 6, 5},
                                                              {4, 7, 6}});
    const auto r = calculate_maximum_matching(pet);
    bool sym = true;
    for (uintlen_t v = 0; v < 10; ++v)
      sym &= (r.mate[v] == none_v) || (r.mate[r.mate[v]] == v);
    check("blossoms on the Petersen graph: perfect matching 5, symmetric",
          r.size == 5 && sym &&
              uintlen_t(std::ranges::count(r.mate, none_v)) == 0);
  }
  {
    std::vector<std::vector<uintlen_t>> junk{{0, none_v, 1}, {0}};
    const auto mj = calculate_maximum_bipartite_matching_kuhn(junk, 2);
    check("a none_v junk slot is skipped, not fatal (size 2 stands)",
          mj.size == 2);
    std::vector<std::vector<uintlen_t>> dup{{0, 0, 1}, {0}};
    const auto md = calculate_maximum_bipartite_matching_kuhn(dup, 2);
    check("duplicate slots are separate wishes but cannot double-book",
          md.size == 2 && md.left_of_right[0] < 2);
  }

  uint64_t st64 = 0x9e3779b97f4a7c15ull;
  auto next64 = [&]() noexcept {
    st64 = st64 * 6364136223846793005ull + 1442695040888963407ull;
    return st64;
  };
  uintlen_t checks = 0, fuzz_fails = 0;
  for (uintlen_t iter = 0; iter < 120; ++iter) {
    const uintlen_t nl = uintlen_t(1 + next64() % 6);
    const uintlen_t nr = uintlen_t(1 + next64() % 6);
    std::vector<std::vector<uintlen_t>> frows(nl);
    for (uintlen_t l = 0; l < nl; ++l) {
      const uintlen_t k = uintlen_t(next64() % 6);
      for (uintlen_t i = 0; i < k; ++i)
        frows[l].push_back(uintlen_t(next64() % (nr + 2)));
    }
    const uintlen_t brute = brute_matching(frows, nr);
    const auto hk = calculate_maximum_bipartite_matching(frows, nr);
    const auto ku = calculate_maximum_bipartite_matching_kuhn(frows, nr);
    ++checks;
    fuzz_fails += (hk.size != brute);
    ++checks;
    fuzz_fails += (ku.size != brute);
    ++checks;
    fuzz_fails += (hk.size != ku.size);
    const auto cov = calculate_bipartite_minimum_vertex_cover(frows, nr, ku);
    ++checks;
    fuzz_fails += (uintlen_t(std::ranges::count(cov, 1)) != ku.size);
    ++checks;
    fuzz_fails += !cover_valid(frows, nr, cov);
    bool inv = true;
    for (uintlen_t l = 0; l < nl; ++l)
      if (ku.right_of_left[l] != none_v)
        inv &= (ku.left_of_right[ku.right_of_left[l]] == l);
    ++checks;
    fuzz_fails += !inv;
  }
  std::printf("self-fuzz: %d checks, %d fails\n", int(checks), int(fuzz_fails));
  if (fuzz_fails)
    ++fails;

  {
    bool shape_ok = true, pure_ok = true, csi_ok = true;
    for (uintlen_t f = 0; f < 11; ++f) {
      std::string s;
      tui_dancecard_frame(f, s);
      shape_ok &= (s.size() == size_t(lines_v * (cols_v + 1)));
      for (uintlen_t i = 0; i < s.size(); ++i) {
        const char ch = s[i];
        const bool nl = (i % 81 == 80);
        csi_ok &= nl ? (ch == '\n') : (ch >= 0x20 && ch <= 0x7e);
      }
      std::string again;
      tui_dancecard_frame(f, again);
      pure_ok &= (again == s);
    }
    std::string scramble;
    tui_dancecard_frame(4, scramble);
    tui_dancecard_frame(0, scramble);
    tui_dancecard_frame(4, scramble);
    std::string direct;
    tui_dancecard_frame(4, direct);
    pure_ok &= (scramble == direct);
    check("11 frames render 24 lines x 80 cols, padded, clip-clean", shape_ok);
    check("frames are CSI-clean ASCII (printable + newline only)", csi_ok);
    check("renderer is pure: repeat and interleaved renders identical",
          pure_ok);
  }

  std::printf("dancecard: %d facts, %d failed\n", facts, fails);
  return fails ? 1 : 0;
}

} // namespace dancecard_ns
using dancecard_ns::run_dancecard;
using dancecard_ns::tui_dancecard_frame;
} // namespace mjz::graph_ns::test_ns

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : int
// run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) with _ being / -- the
// cmake wrapper ( the generated tus/<slug>.cpp ) calls this face over
// this program 's own run entry ( the historical spelling stays ) .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int run_test_graph_users_tui_comp_agent_e_usage_dancecard(int argc,
                                                                 char **argv) {
  (void)argc;
  (void)argv;
  return run_dancecard();
}
} // namespace mjz::graph_ns::test_ns

#endif
