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
// usage_pigment.hpp -- AGENT D / project 2 : PIGMENT , the guild palette .
// twelve provinces of the realm ; the brush walks them , the pin holds a
// second one , and 'b' draws or erases the border between brush and pin .
// EVERY step re-runs the lib greedy coloring ( color_graph_greedy ) over
// the live CSR : the painter walks 0..11 in index order and gives each
// province the smallest pigment its borders have not taken . the
// commission : the palette must sit EXACTLY at the target ( 't' turns ) .
#ifndef MJZ_SRC_GRAPH_TEST_graph_users_tui_idea_comp_agent_d_pigment_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_users_tui_idea_comp_agent_d_pigment_FILE_
#include "../../../../color.hpp"
#include "../../../tui_host.hpp"
#include <cstdio>
#include <string>
#include <vector>

namespace mjz::graph_ns::test_ns {
namespace pigment_detail {

using namespace mjz;
using namespace mjz::graph_ns;

using pig_rows_t = std::vector<std::vector<uintlen_t>>;
inline constexpr uintlen_t pig_n = 12; // 3 rows x 4 cols , k = row*4+col
inline constexpr uintlen_t pig_frame_bytes = uintlen_t(7 + 24 * 81);

// the live CSR : bit b of nb[a] = the border a-b stands ( symmetric )
inline pig_rows_t pig_rows(const uint16_t *nb) noexcept {
  pig_rows_t rows(pig_n);
  for (uintlen_t a{}; a < pig_n; ++a)
    for (uintlen_t b{}; b < pig_n; ++b)
      if (((nb[size_t(a)] >> b) & 1u) != 0u)
        rows[size_t(a)].push_back(b);
  return rows; // symmetric by construction , sorted by construction
}
// THE LIVE KERNEL : the fresh greedy coloring over the live borders .
inline auto pig_kernel(const uint16_t *nb) noexcept {
  return color_graph_greedy<version_t{}>(
      make_basic_forest<version_t{}>(pig_rows(nb)));
}
// the derived board : the kernel 's answers + the census
struct pig_view_t {
  std::vector<uintlen_t> colors{};
  uintlen_t count{}, edges{};
  char outcome{'p'};
};
inline pig_view_t pig_view(const uint16_t *nb, uintlen_t target) noexcept {
  pig_view_t v{};
  const auto [colors, count] = pig_kernel(nb);
  v.colors = colors;
  v.count = count;
  for (uintlen_t a{}; a < pig_n; ++a)
    for (uintlen_t b = a + 1; b < pig_n; ++b)
      if (((nb[size_t(a)] >> b) & 1u) != 0u)
        ++v.edges;
  v.outcome = v.count == target ? 'W' : 'p';
  return v;
}
struct pig_state_t {
  uintlen_t cur{}, anchor{}, target{4};
  uintlen_t tick{};
  bool lore{false}, quit{false};
  uint16_t nb[12]{};
  std::string msg{"paint the realm -- the palette must sit at the target"};
};
inline void pig_apply_key(pig_state_t &st, char key) noexcept {
  switch (key) {
  case 'h':
    if (st.cur % 4)
      --st.cur;
    else
      st.msg = "the brush already sits at the west edge";
    return;
  case 'l':
    if (st.cur % 4 != 3)
      ++st.cur;
    else
      st.msg = "the brush already sits at the east edge";
    return;
  case 'k':
    if (st.cur >= 4)
      st.cur -= 4;
    else
      st.msg = "the brush already sits at the north edge";
    return;
  case 'j':
    if (st.cur + 4 < pig_n)
      st.cur += 4;
    else
      st.msg = "the brush already sits at the south edge";
    return;
  case 'p':
    st.anchor = st.cur;
    st.msg = "the pin drops on province " + std::to_string(unsigned(st.cur));
    return;
  case 'b':
    if (st.cur != st.anchor) {
      st.nb[st.cur] = uint16_t(st.nb[st.cur] ^ uint16_t(1u << st.anchor));
      st.nb[st.anchor] = uint16_t(st.nb[st.anchor] ^ uint16_t(1u << st.cur));
      st.msg =
          "border " + std::to_string(unsigned(st.cur)) + "-" +
          std::to_string(unsigned(st.anchor)) +
          ((((st.nb[st.cur] >> st.anchor) & 1u) != 0u) ? " drawn" : " erased");
    } else
      st.msg = "the brush cannot border itself";
    return;
  case 't':
    st.target = st.target >= 6 ? 2 : st.target + 1;
    st.msg =
        "the target palette turns to " + std::to_string(unsigned(st.target));
    return;
  case 'g':
    st.lore = !st.lore;
    st.msg = st.lore ? "the kernel line is up" : "the commission line is up";
    return;
  case 'r':
    st = pig_state_t{};
    return;
  case 'q':
    st.quit = true;
    return;
  default:
    st.msg = std::string("the key '") + key +
             "' is not on the bench -- try hjkl pbt g r q";
    return;
  }
}
inline void pig_pad(std::string &out, const std::string &text) noexcept {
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
inline void pig_render(const pig_state_t &st, std::string &out) noexcept {
  out.clear();
  out += "\x1b[2J\x1b[H";
  const char pulse[4] = {'|', '/', '-', '\\'};
  const pig_view_t v = pig_view(st.nb, st.target);
  std::string title = "PIGMENT -- the guild palette ";
  title += pulse[st.tick % 4];
  pig_pad(out, std::string(80, ' ').replace((80 - title.size()) / 2,
                                            title.size(), title));
  pig_pad(out, "");
  pig_pad(out,
          " keys: h/j/k/l brush p pin b border t target g lore r reset q quit");
  pig_pad(out, "");
  for (uintlen_t r{}; r < 3; ++r) { // the realm , three rows of four
    std::string line(80, ' ');
    for (uintlen_t c{}; c < 4; ++c) {
      const uintlen_t k = r * 4 + c;
      const std::string core = std::string(1, char('0' + k / 10)) +
                               char('0' + k % 10) + ' ' +
                               char('A' + v.colors[size_t(k)]);
      const char x = st.cur == k ? '[' : (st.anchor == k ? '<' : ' ');
      const char y = st.cur == k ? ']' : (st.anchor == k ? '>' : ' ');
      line.replace(size_t(8 + c * 16), 6, std::string(1, x) + core + y);
      if (c + 1 < 4)
        line.replace(size_t(8 + c * 16 + 8), 2,
                     ((st.nb[size_t(k)] >> (k + 1)) & 1u) ? "--" : "..");
    }
    pig_pad(out, line);
    if (r + 1 < 3) {
      std::string gap(80, ' ');
      for (uintlen_t c{}; c < 4; ++c)
        gap[size_t(8 + c * 16 + 2)] =
            ((st.nb[size_t(r * 4 + c)] >> (r * 4 + c + 4)) & 1u) ? '|' : '.';
      pig_pad(out, gap);
    }
  }
  pig_pad(out, " brush " + std::to_string(unsigned(st.cur)) + " / pin " +
                   std::to_string(unsigned(st.anchor)) + " | palette P" +
                   std::to_string(unsigned(v.count)) + " | borders E" +
                   std::to_string(unsigned(v.edges)) + " | target T" +
                   std::to_string(unsigned(st.target)));
  pig_pad(
      out,
      st.lore
          ? std::string(" the kernel: color_graph_greedy ( color.hpp ) , the "
                        "painter walks 0..11")
          : std::string(
                " the commission: the palette must sit EXACTLY at the target"));
  pig_pad(out, "");
  if (v.outcome == 'W')
    pig_pad(out,
            " THE COMMISSION IS MET -- the palette sits exactly at the target");
  else
    pig_pad(out, std::string(" note: ") + st.msg);
  std::string cols;
  for (uintlen_t k{}; k < pig_n; ++k)
    cols += char('a' + v.colors[size_t(k)]);
  pig_pad(out, std::string("[D] c") + std::to_string(unsigned(st.cur)) + " a" +
                   std::to_string(unsigned(st.anchor)) + " t" +
                   std::to_string(unsigned(st.target)) + " P" +
                   std::to_string(unsigned(v.count)) + " E" +
                   std::to_string(unsigned(v.edges)) + " s " + cols + " o" +
                   std::string(1, v.outcome));
  while (out.size() < pig_frame_bytes)
    pig_pad(out, "");
  out.resize(pig_frame_bytes);
}
inline bool pig_audit_frames(const std::string &frames, uintlen_t expect_count,
                             const char *&why) noexcept {
  why = "";
  if (frames.size() % pig_frame_bytes != 0) {
    why = "not whole 1951-byte frames";
    return false;
  }
  if (frames.size() / pig_frame_bytes != expect_count) {
    why = "frame count mismatch";
    return false;
  }
  for (uintlen_t frame{}; frame < expect_count; ++frame) {
    const std::string one =
        frames.substr(frame * pig_frame_bytes, pig_frame_bytes);
    if (one.compare(0, 7, "\x1b[2J\x1b[H") != 0) {
      why = "a frame misses the clear-screen lead";
      return false;
    }
    for (uintlen_t pass = 7; pass < one.size(); ++pass) {
      const uintlen_t byte = uintlen_t(static_cast<unsigned char>(one[pass]));
      if (byte == 0x1bu) {
        why = "a stray escape inside a frame";
        return false;
      }
      if (byte < 0x20u && byte != uintlen_t('\n')) {
        why = "a control byte inside a frame";
        return false;
      }
    }
    for (uintlen_t row{}; row < 24; ++row)
      if (one[uintlen_t(7) + row * 81 + 80] != '\n') {
        why = "a line is not 80 columns";
        return false;
      }
  }
  return true;
}
inline std::string pig_last_digest(const std::string &frames) noexcept {
  if (frames.size() < pig_frame_bytes)
    return "";
  const std::string last =
      frames.substr(frames.size() - pig_frame_bytes, pig_frame_bytes);
  const uintlen_t hit = last.find("[D] ");
  if (hit == std::string::npos)
    return "";
  std::string out = last.substr(hit, last.find('\n', hit) - hit);
  while (!out.empty() && out.back() == ' ')
    out.pop_back();
  return out;
}
inline uint64_t pig_next(uint64_t &state) noexcept {
  constexpr uint64_t mul = 6364136223846793005ULL, add = 1442695040888963407ULL;
  state = state * mul + add;
  uint64_t z = state;
  z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
  z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
  return z ^ (z >> 31);
}
// the author 's own first-fit ( the independent oracle ) : the color per
// node ( ~0 = uncolored ) + the palette count , over plain border masks .
inline std::pair<std::vector<uint64_t>, uint64_t>
pig_own(const std::vector<uint16_t> &nb) noexcept {
  const uintlen_t n = uintlen_t(nb.size());
  std::vector<uint64_t> col(size_t(n), ~uint64_t(0));
  uint64_t count{};
  for (uintlen_t i{}; i < n; ++i) {
    bool taken[13]{};
    for (uintlen_t j{}; j < n; ++j)
      if (((nb[size_t(i)] >> j) & 1u) != 0u && col[size_t(j)] != ~uint64_t(0))
        taken[col[size_t(j)]] = true;
    uint64_t c{};
    while (c < 13 && taken[c])
      ++c;
    col[size_t(i)] = c;
    if (c + 1 > count)
      count = c + 1;
  }
  return {col, count};
}
// THE INDEPENDENT MODEL : the board re-derived with the author 's own
// first-fit ( no lib types , no lib calls ) .
struct pig_model_t {
  uintlen_t cur{}, anchor{}, target{4};
  uint16_t nb[12]{};
  void step(char key) noexcept {
    switch (key) {
    case 'h':
      if (cur % 4)
        --cur;
      return;
    case 'l':
      if (cur % 4 != 3)
        ++cur;
      return;
    case 'k':
      if (cur >= 4)
        cur -= 4;
      return;
    case 'j':
      if (cur + 4 < pig_n)
        cur += 4;
      return;
    case 'p':
      anchor = cur;
      return;
    case 'b':
      if (cur != anchor) {
        nb[cur] = uint16_t(nb[cur] ^ uint16_t(1u << anchor));
        nb[anchor] = uint16_t(nb[anchor] ^ uint16_t(1u << cur));
      }
      return;
    case 't':
      target = target >= 6 ? 2 : target + 1;
      return;
    case 'r':
      *this = pig_model_t{};
      return;
    default:
      return; // g / q carry no board state
    }
  }
  std::string digest() const noexcept {
    std::vector<uint16_t> rnb;
    for (uintlen_t k{}; k < pig_n; ++k)
      rnb.push_back(nb[k]);
    const auto [col, count] = pig_own(rnb);
    uint64_t edges{};
    for (uintlen_t a{}; a < pig_n; ++a)
      for (uintlen_t b = a + 1; b < pig_n; ++b)
        if (((nb[a] >> b) & 1u) != 0u)
          ++edges;
    std::string cols;
    for (uintlen_t k{}; k < pig_n; ++k)
      cols += char('a' + col[size_t(k)]);
    return std::string("[D] c") + std::to_string(unsigned(cur)) + " a" +
           std::to_string(unsigned(anchor)) + " t" +
           std::to_string(unsigned(target)) + " P" +
           std::to_string(unsigned(count)) + " E" +
           std::to_string(unsigned(edges)) + " s " + cols + " o" +
           std::string(1, count == target ? 'W' : 'p');
  }
};
// the kernel probe : the fresh greedy coloring over hand borders , as a
// short string ( palette count : the color of every province ) .
inline std::string pig_probe(const uint16_t *nb) noexcept {
  const auto [colors, count] = pig_kernel(nb);
  std::string out = std::to_string(unsigned(count)) + " :";
  for (uintlen_t u{}; u < pig_n; ++u)
    out += " " + std::to_string(unsigned(colors[size_t(u)]));
  return out;
}
} // namespace pigment_detail

// the app face : the closure 's captures ARE the board .
inline tui_app_t make_pigment_app() noexcept {
  pigment_detail::pig_state_t st{};
  tui_app_t app{};
  app.step = [st](std::string &io) mutable {
    for (char key : io)
      pigment_detail::pig_apply_key(st, key);
    ++st.tick;
    pigment_detail::pig_render(st, io);
    if (st.quit) {
      const std::string bye = "PIGMENT closed -- the brushes are cleaned";
      io.replace(
          uintlen_t(7), 80,
          std::string(80, ' ').replace((80 - bye.size()) / 2, bye.size(), bye));
      return false;
    }
    return true;
  };
  return app;
}
namespace pigment_detail {
inline std::string pig_play(const std::string &keys,
                            uintlen_t settle) noexcept {
  tui_app_t app = make_pigment_app();
  std::string frames;
  tui_host_t::run_scripted(app, keys, settle, frames);
  return frames;
}
inline int pig_fact(bool ok, const char *desc, int &total, int &failed) {
  ++total;
  if (!ok)
    ++failed;
  std::printf("pigment: %s ... %s\n", desc, ok ? "PASS" : "FAIL");
  return ok ? 0 : 1;
}
inline int run_pigment_facts() noexcept {
  using namespace pigment_detail;
  int total = 0, failed = 0;
  uint16_t nb[12]{};
  const auto brd = [&](uintlen_t a, uintlen_t b) noexcept {
    nb[size_t(a)] = uint16_t(nb[size_t(a)] | uint16_t(1u << b));
    nb[size_t(b)] = uint16_t(nb[size_t(b)] | uint16_t(1u << a));
  };
  pig_fact(pig_probe(nb) == "1 : 0 0 0 0 0 0 0 0 0 0 0 0",
           "the bare realm : one pigment paints all twelve provinces", total,
           failed);
  brd(0, 1);
  pig_fact(pig_probe(nb) == "2 : 0 1 0 0 0 0 0 0 0 0 0 0",
           "one border : province 1 takes the second pigment", total, failed);
  brd(1, 2);
  brd(0, 2);
  pig_fact(pig_probe(nb) == "3 : 0 1 2 0 0 0 0 0 0 0 0 0",
           "the triangle 0-1-2 : the odd cycle needs three pigments", total,
           failed);
  brd(0, 3);
  brd(1, 3);
  brd(2, 3);
  pig_fact(pig_probe(nb) == "4 : 0 1 2 3 0 0 0 0 0 0 0 0",
           "the four-clique : each province takes its own pigment", total,
           failed);
  pig_fact(pig_last_digest(pig_play("jblbjhbpklbhbplb", 0)) ==
               "[D] c5 a4 t4 P4 E6 s aaaabcaadaaa oW",
           "the clique script : the 2x2 block 0-4-5-8 takes four ( W )", total,
           failed);
  pig_fact(pig_last_digest(pig_play("tt", 0)) ==
               "[D] c0 a0 t6 P1 E0 s aaaaaaaaaaaa op",
           "two 't' : the target walks 4 -> 5 -> 6 , the realm stays bare",
           total, failed);
  pig_fact(pig_play("g", 0).find("color_graph_greedy") != std::string::npos,
           "a single 'g' lifts the kernel line", total, failed);
  {
    const std::string fa = pig_play("jblbtpgh", 4),
                      fb = pig_play("jblbtpgh", 4);
    const char *why = "";
    pig_fact(fa == fb && pig_audit_frames(fa, 12, why),
             "the same script twice is byte-identical + the 12-frame audit",
             total, failed);
    pig_fact(pig_play("h", 2) != pig_play("l", 2) &&
                 pig_play("l", 2) != pig_play("t", 2),
             "scripts h / l / t render three different frame streams", total,
             failed);
  }
  pig_fact(pig_last_digest(pig_play("jbjlpbr", 0)) ==
                   "[D] c0 a0 t4 P1 E0 s aaaaaaaaaaaa op" &&
               pig_last_digest(pig_play("jbjlpb", 0)) !=
                   "[D] c0 a0 t4 P1 E0 s aaaaaaaaaaaa op",
           "'r' restores the bare realm after six keys", total, failed);
  {
    tui_host_t host;
    tui_app_t app = make_pigment_app();
    std::string capture;
    std::string frames;
    host.run_piped(app, "lq", 30, capture);
    pig_fact(capture.size() >= pig_frame_bytes &&
                 capture.substr(capture.size() - pig_frame_bytes)
                         .compare(0, 7, "\x1b[2J\x1b[H") == 0 &&
                 capture.find("PIGMENT closed") != std::string::npos,
             "the piped capture ends in the whole PIGMENT goodbye frame", total,
             failed);
    tui_app_t app2 =
        make_pigment_app(); // a FRESH app : the piped one already quit
    pig_fact(
        tui_host_t::run_scripted(app2, "lq", 0, frames) == 1,
        "'q' quits on the second step of lq ( steps == 1 on the fresh app )",
        total, failed);
  }
  std::printf("pigment facts: %d facts, %d failed\n", total, failed);
  return failed == 0 ? 0 : 1;
}
// >= 500 deterministic seeded checks : arm A random realms -- the kernel vs
// the author 's own first-fit + the validity law ; arm B random scripts --
// the real app vs the independent model + the frame audit .
inline int run_pigment_selffuzz(uint64_t iters, uint64_t seed) noexcept {
  using namespace pigment_detail;
  uint64_t state = seed ? seed : 0x9e3779b97f4a7c15ULL;
  uintlen_t checks = 0, fails = 0;
  const uintlen_t rounds = iters ? uintlen_t(iters) : 700;
  for (uintlen_t round{}; round < rounds; ++round) {
    const uintlen_t n = 3 + uintlen_t(pig_next(state) % 8);
    std::vector<uint16_t> rnb(size_t(n), 0);
    const uintlen_t pairs = uintlen_t(pig_next(state) % (n * 2));
    for (uintlen_t e{}; e < pairs; ++e) {
      const uintlen_t a = uintlen_t(pig_next(state) % n),
                      b = uintlen_t(pig_next(state) % n);
      if (a == b)
        continue;
      rnb[size_t(a)] = uint16_t(rnb[size_t(a)] | uint16_t(1u << b));
      rnb[size_t(b)] = uint16_t(rnb[size_t(b)] | uint16_t(1u << a));
    }
    pig_rows_t rows{size_t(n)};
    for (uintlen_t a{}; a < n; ++a)
      for (uintlen_t b{}; b < n; ++b)
        if (((rnb[size_t(a)] >> b) & 1u) != 0u)
          rows[size_t(a)].push_back(b);
    const auto [colors, count] =
        color_graph_greedy<version_t{}>(make_basic_forest<version_t{}>(rows));
    const auto [ocol, ocount] = pig_own(rnb);
    ++checks;
    bool same = count == ocount;
    for (uintlen_t u{}; u < n; ++u)
      same = same && colors[size_t(u)] == ocol[size_t(u)];
    if (!same)
      ++fails;
    ++checks; // the validity law : neighbors differ and the count is tight
    bool law = count <= n;
    for (uintlen_t a{}; a < n; ++a)
      for (uintlen_t b{}; b < n; ++b)
        if (((rnb[size_t(a)] >> b) & 1u) != 0u)
          law = law && colors[size_t(a)] != colors[size_t(b)] &&
                colors[size_t(a)] < count;
    if (!law)
      ++fails;
  }
  const std::string key_bag = "hjklpbtgr";
  for (uintlen_t round{}; round < 350; ++round) {
    pig_model_t model;
    std::string script;
    const uintlen_t len = uintlen_t(6 + pig_next(state) % 25);
    for (uintlen_t idx = 0; idx < len; ++idx)
      script += key_bag[uintlen_t(pig_next(state) % key_bag.size())];
    tui_app_t app = make_pigment_app();
    std::string frames;
    tui_host_t::run_scripted(app, script, 3, frames);
    for (char k : script)
      model.step(k);
    ++checks;
    if (pig_last_digest(frames) != model.digest())
      ++fails;
    const char *why = "";
    ++checks;
    if (!pig_audit_frames(frames, uintlen_t(script.size() + 3), why))
      ++fails;
  }
  std::printf("pigment self-fuzz: %u checks, %u fails\n", unsigned(checks),
              unsigned(fails));
  return int(fails);
}
} // namespace pigment_detail
inline int run_pigment() noexcept {
  return pigment_detail::run_pigment_facts() |
         pigment_detail::run_pigment_selffuzz(700, 0x7069676d656e7431ULL);
}
} // namespace mjz::graph_ns::test_ns
// THE NORMALIZED MAIN : int run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv)
// with _ being / -- the cmake wrapper calls this face over the run entry .
namespace mjz::graph_ns::test_ns {
inline int
run_test_graph_users_tui_idea_comp_agent_d_usage_pigment(int argc,
                                                         char **argv) {
  (void)argc;
  (void)argv;
  return pigment_detail::run_pigment_facts();
}
} // namespace mjz::graph_ns::test_ns
#endif // MJZ_SRC_GRAPH_TEST_graph_users_tui_idea_comp_agent_d_pigment_FILE_
