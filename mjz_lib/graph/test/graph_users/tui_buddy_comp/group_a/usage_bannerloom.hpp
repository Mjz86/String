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
// usage_bannerloom.hpp -- group_a / b1 : BANNERLOOM , the herald 's visit order
// over the 12-tent field .
#ifndef MJZ_SRC_GRAPH_TEST_graph_users_tui_buddy_comp_group_a_bannerloom_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_users_tui_buddy_comp_group_a_bannerloom_FILE_
#include "../../../../color.hpp"
#include "../../../tui_host.hpp"

namespace mjz::graph_ns::test_ns {
namespace bannerloom_detail {

using namespace mjz;
using namespace mjz::graph_ns;

inline constexpr uintlen_t bl_clans = 12, bl_edges = 17,
                           bl_frame_bytes = uintlen_t(7 + 24 * 81);
inline constexpr uintlen_t bl_purse = 20, bl_guild = 15, bl_patience = 30;
// the field : a 3x4 tent grid , the 17 rival pairs ( both directions below )
inline constexpr uintlen_t bl_ea[bl_edges] = {0, 1, 2, 4, 5, 6, 8, 9, 10,
                                              0, 1, 2, 3, 4, 5, 6, 7};
inline constexpr uintlen_t bl_eb[bl_edges] = {1, 2, 3, 5, 6, 7, 9,  10, 11,
                                              4, 5, 6, 7, 8, 9, 10, 11};
// the drunk herald 's opening order ( 4 dyes burned ) + the guild 's degree
// order
inline constexpr uintlen_t bl_drunk[bl_clans] = {2, 9, 10, 11, 3, 5,
                                                 7, 6, 0,  1,  4, 8};
inline constexpr uintlen_t bl_guild_order[bl_clans] = {5, 6,  1, 2, 4, 7,
                                                       9, 10, 0, 3, 8, 11};
inline char bl_name(uintlen_t u) noexcept {
  return char(u < 10 ? '0' + u : 'a' + u - 10);
}

inline std::vector<std::vector<uintlen_t>> bl_rows() noexcept {
  std::vector<std::vector<uintlen_t>> rows(bl_clans);
  for (uintlen_t e{}; e < bl_edges; ++e) {
    rows[bl_ea[e]].push_back(bl_eb[e]); // both directions :
    rows[bl_eb[e]].push_back(bl_ea[e]); // the symmetric forest
  }
  return rows;
}

// THE LIVE KERNEL : the fresh greedy first-fit over the live order .
inline auto bl_recolor(const std::vector<uintlen_t> &order) noexcept {
  const auto forest = make_basic_forest<version_t{}>(bl_rows());
  return color_graph_greedy_by_order<version_t{}>(forest, order);
}
inline uintlen_t bl_count(const std::vector<uintlen_t> &order) noexcept {
  const auto [colors, count] = bl_recolor(order);
  (void)colors;
  return count;
}

struct bl_state_t {
  std::vector<uintlen_t> order{bl_drunk, bl_drunk + bl_clans};
  uintlen_t focus{7}, florins{bl_purse}, patience{bl_patience};
  bool quit{false};
  std::string msg{"the drunk herald burns 4 dyes -- the patron demands two"};
  char outcome() const noexcept {
    if (bl_count(order) <= 2)
      return 'W';
    return patience == 0 ? 'L' : 'p';
  }
};

inline void bl_apply_key(bl_state_t &st, char key) noexcept {
  const bool live = st.outcome() == 'p';
  switch (key) {
  case 'h':
    if (st.focus)
      --st.focus;
    st.msg = "the herald walks up the line ( free )";
    return;
  case 'l':
    if (st.focus + 1 < bl_clans)
      ++st.focus;
    st.msg = "the herald walks down the line ( free )";
    return;
  case 'j':
    if (!live || !st.focus || !st.florins)
      st.msg = !live        ? "the tourney is over -- 'r' calls the next"
               : st.florins ? "the head of the line"
                            : "the purse is empty";
    else
      std::swap(st.order[st.focus], st.order[st.focus - 1]), --st.focus,
          --st.florins, st.msg = "the tents swap places ( one florin )";
    return;
  case 'k':
    if (!live || st.focus + 1 >= bl_clans || !st.florins)
      st.msg = !live        ? "the tourney is over -- 'r' calls the next"
               : st.florins ? "the tail of the line"
                            : "the purse is empty";
    else
      std::swap(st.order[st.focus], st.order[st.focus + 1]), ++st.focus,
          --st.florins, st.msg = "the tents swap places ( one florin )";
    return;
  case 'o':
    if (!live)
      st.msg = "the tourney is over -- 'r' calls the next";
    else if (st.florins < bl_guild)
      st.msg = "the purse cannot afford the guild ( 15 florins )";
    else
      st.order.assign(bl_guild_order, bl_guild_order + bl_clans),
          st.florins -= bl_guild,
          st.msg = "the guild 's degree order -- the busiest tents first";
    return;
  case 'r':
    st = bl_state_t{};
    return;
  case 'q':
    st.quit = true;
    return;
  default:
    st.msg = "not a field key -- h l j k o r q";
    return;
  }
}

inline void bl_pad(std::string &out, std::string line) noexcept {
  for (char &c : line)
    if (c < 32 || c > 126)
      c = '.';
  line.resize(std::min<uintlen_t>(uintlen_t(line.size()), 80u));
  line.append(80 - line.size(), ' ');
  (out += line) += '\n';
}

inline void bl_render(const bl_state_t &st, std::string &out) noexcept {
  out = "\x1b[2J\x1b[H";
  const auto [colors, count] = bl_recolor(st.order); // THE FRESH KERNEL
  bl_pad(out, "BANNERLOOM -- the herald 's visit order");
  bl_pad(out, " keys: h/l=walk focus  j/k=swap ( 1 fl )  o=guild order ( 15 fl "
              ")  r=reset  q=quit");
  bl_pad(out, "");
  for (uintlen_t r{}; r < 3; ++r) { // the field : tent + its live dye
    std::string field(80, ' ');
    for (uintlen_t c{}; c < 4; ++c) {
      const uintlen_t tent = r * 4 + c;
      const uintlen_t col = 2 + c * 20;
      field[col] = bl_name(tent);
      field[col + 1] = char('0' + colors[tent]);
      if (st.order[st.focus] == tent)
        field[col + 2] = '=';
    }
    bl_pad(out, field);
  }
  bl_pad(out, " the field: <tent><dye> , = the herald 's focus -- neighbors "
              "never share");
  { // the visit order strip
    std::string strip(80, ' ');
    for (uintlen_t k{}; k < bl_clans; ++k) {
      strip[1 + k * 6] = bl_name(st.order[k]);
      strip[2 + k * 6] = k == st.focus ? '=' : '-';
    }
    bl_pad(out, strip); // the visit order : the herald walks left to right
  }
  bl_pad(out, " focus " + std::to_string(unsigned(st.focus)) + " ( tent " +
                  std::string(1, bl_name(st.order[st.focus])) + " ) | dyes " +
                  std::to_string(unsigned(count)) + " | florins " +
                  std::to_string(unsigned(st.florins)) + " | patience " +
                  std::to_string(unsigned(st.patience)));
  bl_pad(out, " the law : a tent takes the FIRST banner no neighbor holds , so "
              "the ORDER");
  bl_pad(out, " is everything . reach 2 dyes before the purse and the patience "
              "run out .");
  if (st.outcome() == 'W')
    bl_pad(out, " TWO DYES -- THE FIELD IS PERFECT , the patron is delighted");
  else if (st.outcome() == 'L')
    bl_pad(out, " THE PATRON DEPARTS -- 'r' calls the next tourney");
  else
    bl_pad(out, std::string(" note: ") + st.msg);
  std::string digest = "[D] f";
  digest += bl_name(st.focus);
  digest += " c" + std::to_string(unsigned(count)) + " n" +
            std::to_string(unsigned(st.florins)) + " p" +
            std::to_string(unsigned(st.patience)) + " x";
  for (uintlen_t k{}; k < bl_clans; ++k)
    digest += bl_name(st.order[k]);
  bl_pad(out, digest += " o" + std::string(1, st.outcome()));
  while (out.size() < bl_frame_bytes)
    bl_pad(out, "");
  out.resize(bl_frame_bytes);
}

inline bool bl_audit_frames(const std::string &fr, uintlen_t expect,
                            const char *&why) noexcept {
  why = "";
  if (fr.size() % bl_frame_bytes || fr.size() / bl_frame_bytes != expect)
    return why = "not the expected count of whole 1951-byte frames", false;
  for (uintlen_t f{}, count = fr.size() / bl_frame_bytes; f < count; ++f) {
    const std::string one = fr.substr(f * bl_frame_bytes, bl_frame_bytes);
    if (one.compare(0, 7, "\x1b[2J\x1b[H") != 0)
      return why = "a frame misses the clear-screen prefix", false;
    for (uintlen_t i = 7; i < one.size(); ++i) {
      const uintlen_t b = uintlen_t(static_cast<unsigned char>(one[i]));
      if (b == 0x1bu || (b < 0x20u && b != '\n') ||
          ((i - 7) % 81 == 80) != (b == '\n'))
        return why = "a stray escape , control byte , or ragged line", false;
    }
  }
  return true;
}

inline std::string bl_last_digest(const std::string &frames) noexcept {
  if (frames.size() < bl_frame_bytes)
    return "";
  const std::string last =
      frames.substr(frames.size() - bl_frame_bytes, bl_frame_bytes);
  const uintlen_t hit = last.find("[D] ");
  if (hit == std::string::npos)
    return "";
  std::string out = last.substr(hit, last.find('\n', hit) - hit);
  return out.erase(out.find_last_not_of(' ') + 1);
}

inline uint64_t bl_next(uint64_t &s) noexcept {
  s = s * 6364136223846793005ULL + 1442695040888963407ULL;
  uint64_t z = s;
  z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
  z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
  return z ^ (z >> 31);
}

} // namespace bannerloom_detail

inline tui_app_t make_bannerloom_app() noexcept {
  bannerloom_detail::bl_state_t st{};
  tui_app_t app{};
  app.step = [st](std::string &io) mutable {
    for (char key : io)
      bannerloom_detail::bl_apply_key(st, key);
    if (st.outcome() == 'p' && st.patience)
      --st.patience; // the patron waits
    bannerloom_detail::bl_render(st, io);
    if (st.quit) {
      const std::string bye = "BANNERLOOM closed -- the field rests";
      io.replace(
          uintlen_t(7), 80,
          std::string(80, ' ').replace((80 - bye.size()) / 2, bye.size(), bye));
      return false;
    }
    return true;
  };
  return app;
}

namespace bannerloom_detail {

inline int bl_fact(bool ok, const char *d, int &t, int &f) {
  ++t, f += !ok;
  std::printf("bannerloom: %s ... %s\n", d, ok ? "PASS" : "FAIL");
  return ok ? 0 : 1;
}

inline int run_bannerloom_facts() noexcept {
  using namespace bannerloom_detail;
  int total = 0, failed = 0; // the forest + the orders + the pins + the audit
  { // the symmetric forest + the two orders , straight over the kernel
    const auto rows = bl_rows();
    bool sym = rows.size() == bl_clans;
    uintlen_t edges{};
    for (uintlen_t u{}; u < bl_clans; ++u) {
      edges += uintlen_t(rows[u].size());
      for (uintlen_t v : rows[u]) {
        bool back = false;
        for (uintlen_t w : rows[v])
          back = back || w == u;
        sym = sym && back;
      }
    }
    bl_fact(sym && edges == 2 * bl_edges,
            "the field : 12 tents , 17 rival pairs , the forest symmetric both "
            "ways",
            total, failed);
    const auto forest = make_basic_forest<version_t{}>(rows);
    const auto [iota_colors, iota_count] =
        color_graph_greedy<version_t{}>(forest);
    const uintlen_t bipart[bl_clans] = {0, 1, 0, 1, 1, 0, 1, 0, 0, 1, 0, 1};
    bl_fact(iota_count == 2 && iota_colors == std::vector<uintlen_t>(
                                                  bipart, bipart + bl_clans),
            "the default face ( color_graph_greedy ) : the grid is bipartite , "
            "2 dyes",
            total, failed);
    const std::vector<uintlen_t> drunk(bl_drunk, bl_drunk + bl_clans);
    const auto [dcolors, dcount] = bl_recolor(drunk);
    const uintlen_t burned[bl_clans] = {0, 2, 0, 1, 2, 1, 3, 2, 1, 0, 1, 0};
    bool proper = true;
    for (uintlen_t e{}; e < bl_edges; ++e)
      proper = proper && dcolors[bl_ea[e]] != dcolors[bl_eb[e]];
    bl_fact(dcount == 4 &&
                dcolors == std::vector<uintlen_t>(burned, burned + bl_clans) &&
                proper,
            "the drunk order burns 4 dyes ( tent 6 holds dye 3 ) AND the "
            "coloring is proper",
            total, failed);
    const std::vector<uintlen_t> guild(bl_guild_order,
                                       bl_guild_order + bl_clans);
    const auto [gcolors, gcount] = bl_recolor(guild);
    bl_fact(gcount == 2 &&
                gcolors == std::vector<uintlen_t>(bipart, bipart + bl_clans),
            "the guild 's degree order ( busiest first ) needs only 2 dyes",
            total, failed);
  }
  { // the pinned scripts ( the expected digest is the fact 's own name )
    struct bl_pin_t {
      const char *s, *d;
      uintlen_t n;
    };
    const bl_pin_t pin[] = {
        {"", "[D] f7 c4 n20 p29 x29ab35760148 op", 1},
        {"o", "[D] f7 c2 n5 p30 x5612479a038b oW", 0},
        {"jjjjjjjllllllllk", "[D] f9 c2 n12 p15 x629ab3571048 oW", 0},
        {"", "[D] f7 c4 n20 p0 x29ab35760148 oL", bl_patience},
        {"jjr", "[D] f7 c4 n20 p29 x29ab35760148 op", 0}};
    for (const auto &row : pin) {
      tui_app_t app = make_bannerloom_app();
      std::string f;
      tui_host_t::run_scripted(app, row.s, row.n, f);
      bl_fact(bl_last_digest(f) == row.d, row.d, total, failed);
    }
  }
  { // determinism + THE FRAME AUDIT + the fresh-app quit
    tui_app_t a = make_bannerloom_app(), b = make_bannerloom_app();
    std::string fa, fb;
    tui_host_t::run_scripted(a, "hjlokrhl", 4, fa);
    tui_host_t::run_scripted(b, "hjlokrhl", 4, fb);
    const char *why = "";
    bl_fact(fa == fb && bl_audit_frames(fa, 12, why),
            "determinism + frame audit : twice byte-identical , 24x80 clean",
            total, failed);
    tui_app_t c = make_bannerloom_app();
    std::string fc;
    bl_fact(tui_host_t::run_scripted(c, "hq", 0, fc) == 1,
            "the fresh-app 'hq' : one counted step , the quitting step is not "
            "appended",
            total, failed);
  }
  std::printf("bannerloom facts: %d facts, %d failed\n", total, failed);
  return failed == 0 ? 0 : 1;
}

// THE INDEPENDENT MODEL : a plain first-fit over its own adjacency copy .
struct bl_model_t {
  static constexpr uint64_t mea[17] = {0, 1, 2, 4, 5, 6, 8, 9, 10,
                                       0, 1, 2, 3, 4, 5, 6, 7};
  static constexpr uint64_t meb[17] = {1, 2, 3, 5, 6, 7, 9,  10, 11,
                                       4, 5, 6, 7, 8, 9, 10, 11};
  static constexpr uint64_t mdrunk[12] = {2, 9, 10, 11, 3, 5, 7, 6, 0, 1, 4, 8};
  static constexpr uint64_t mguild[12] = {5, 6, 1, 2, 4, 7, 9, 10, 0, 3, 8, 11};
  std::vector<uint64_t> order{mdrunk, mdrunk + 12};
  uint64_t focus{7}, florins{20}, patience{30};

  std::pair<std::vector<uint64_t>, uint64_t>
  first_fit(const std::vector<uint64_t> &seq) const noexcept {
    std::vector<uint64_t> colors(12, uint64_t(-1)), nbrs(12, 0);
    uint64_t count{};
    for (uint64_t u : seq) {
      for (uint64_t e{}; e < 17; ++e) { // the placed rivals ' dye mask
        if (mea[e] == u && colors[meb[e]] != uint64_t(-1))
          nbrs[colors[meb[e]]] = 1;
        if (meb[e] == u && colors[mea[e]] != uint64_t(-1))
          nbrs[colors[mea[e]]] = 1;
      }
      uint64_t c{};
      while (c < 12 && nbrs[c])
        ++c;
      for (uint64_t &n : nbrs)
        n = 0;
      colors[u] = c, count = std::max(count, c + 1);
    }
    return {colors, count};
  }
  char outcome() const noexcept {
    return first_fit(order).second <= 2 ? 'W' : patience == 0 ? 'L' : 'p';
  }
  static char name(uint64_t u) noexcept {
    return char(u < 10 ? '0' + u : 'a' + u - 10);
  }
  void step(char k) noexcept {
    const bool live = outcome() == 'p';
    if (k == 'h') {
      if (focus)
        --focus;
    } else if (k == 'l') {
      if (focus + 1 < 12)
        ++focus;
    } else if (k == 'j') {
      if (live && focus && florins)
        std::swap(order[focus], order[focus - 1]), --focus, --florins;
    } else if (k == 'k') {
      if (live && focus + 1 < 12 && florins)
        std::swap(order[focus], order[focus + 1]), ++focus, --florins;
    } else if (k == 'o') {
      if (live && florins >= 15)
        order.assign(mguild, mguild + 12), florins -= 15;
    } else if (k == 'r')
      order.assign(mdrunk, mdrunk + 12), focus = 7, florins = 20, patience = 30;
    if (outcome() == 'p' && patience)
      --patience;
  }
  std::string digest() const noexcept {
    const uint64_t count = first_fit(order).second;
    std::string out = "[D] f";
    out += name(focus);
    out += " c" + std::to_string(unsigned(count)) + " n" +
           std::to_string(unsigned(florins)) + " p" +
           std::to_string(unsigned(patience)) + " x";
    for (uint64_t u : order)
      out += name(u);
    return out += " o", out += outcome(), out;
  }
};

// arm A : random orders ( with and without repeats ) -- the kernel 's
// greedy vs the model 's first-fit ( colors + the running-max count ) +
// the proper law ; arm B : random key scripts , app vs model .
inline int run_bannerloom_selffuzz(uint64_t iters, uint64_t seed) noexcept {
  using namespace bannerloom_detail;
  uint64_t state = seed ? seed : 0x9e3779b97f4a7c15ULL;
  uintlen_t checks = 0, fails = 0;
  const uintlen_t rounds = iters ? uintlen_t(iters) : 1000;
  const bl_model_t model{};
  for (uintlen_t round{}; round < rounds; ++round) {
    const bool perm = (bl_next(state) & 1u) != 0;
    std::vector<uintlen_t> seq(perm ? 12 : 12 + uintlen_t(bl_next(state) % 9));
    for (uintlen_t u{}; u < seq.size(); ++u)
      seq[u] = perm ? u : uintlen_t(bl_next(state) % 12);
    if (perm) // a fisher-yates shuffle of the iota order
      for (uintlen_t u = uintlen_t(seq.size()); u-- > 1;)
        std::swap(seq[u], seq[uintlen_t(bl_next(state) % (u + 1))]);
    const auto [kcolors, kcount] = bl_recolor(seq);
    std::vector<uint64_t> mseq(seq.begin(), seq.end());
    const auto [mcolors, mcount] = model.first_fit(mseq);
    ++checks;
    bool same = kcount == mcount;
    for (uintlen_t u{}; u < bl_clans; ++u)
      same = same && uint64_t(kcolors[u]) == mcolors[u];
    if (!same)
      ++fails;
    ++checks; // the proper law : no rival pair shares a dye . the kernel
    // leaves order-missing clans at uintlen_t(-1) = UNDYED ( color.hpp
    // seeds graph_color with -1 and only walks the order ) , and undyed
    // is not a dye -- so only dyed pairs can clash . among the dyed
    // clans the greedy stays proper even over repeat orders ( a clan 's
    // last visit avoids every neighbor dyed before it ) .
    const uintlen_t bl_undyed = uintlen_t(-1);
    bool proper = true;
    for (uintlen_t e{}; e < bl_edges; ++e)
      proper = proper && (kcolors[bl_ea[e]] == bl_undyed ||
                          kcolors[bl_eb[e]] == bl_undyed ||
                          kcolors[bl_ea[e]] != kcolors[bl_eb[e]]);
    if (!proper)
      ++fails;
  }
  const std::string key_bag = "hljkor.";
  for (uintlen_t round{}; round < 400; ++round) {
    bl_model_t model;
    std::string script;
    const uintlen_t len = uintlen_t(6 + bl_next(state) % 25);
    for (uintlen_t i{}; i < len; ++i)
      script += key_bag[uintlen_t(bl_next(state) % key_bag.size())];
    tui_app_t app = make_bannerloom_app();
    std::string frames;
    tui_host_t::run_scripted(app, script, 3, frames);
    for (char k : script)
      model.step(k);
    for (uintlen_t i{}; i < 3; ++i)
      model.step(0); // the settle steps
    ++checks;
    if (bl_last_digest(frames) != model.digest())
      ++fails;
    const char *why = "";
    ++checks;
    if (!bl_audit_frames(frames, uintlen_t(script.size() + 3), why))
      ++fails;
  }
  std::printf("bannerloom self-fuzz: %u checks, %u fails\n", unsigned(checks),
              unsigned(fails));
  return int(fails);
}

} // namespace bannerloom_detail

inline int run_bannerloom() noexcept {
  return bannerloom_detail::run_bannerloom_facts() |
         bannerloom_detail::run_bannerloom_selffuzz(1200, 0x62616e6e31721ULL);
}

} // namespace mjz::graph_ns::test_ns

// THE NORMALIZED MAIN : run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) .
namespace mjz::graph_ns::test_ns {
inline int
run_test_graph_users_tui_buddy_comp_group_a_usage_bannerloom(int argc,
                                                             char **argv) {
  (void)argc, (void)argv;
  return bannerloom_detail::run_bannerloom_facts();
}
} // namespace mjz::graph_ns::test_ns
#endif // MJZ_SRC_GRAPH_TEST_graph_users_tui_buddy_comp_group_a_bannerloom_FILE_
