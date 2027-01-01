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
SOFTWARE.*/
// usage_wardkeep.hpp -- TUI IDEA COMP / project 3 of agent_a : WARDKEEP ,
// the ward of the middle baily . ten halls ( the barbican 0 , the treasury
// 9 , the ward 5 , the beacon 8 ) ; the stone stands fixed and six gates
// are the player 's to drop . EVERY step re-runs the lib dominators over
// the live keep .
#ifndef MJZ_SRC_GRAPH_TEST_graph_users_tui_idea_comp_agent_a_wardkeep_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_users_tui_idea_comp_agent_a_wardkeep_FILE_
#include "../../../../dom_dominators.hpp"
#include "../../../tui_host.hpp"

namespace mjz::graph_ns::test_ns {
namespace wardkeep_detail {

using namespace mjz;
using namespace mjz::graph_ns;

inline constexpr uintlen_t wk_n = 10;
inline constexpr uintlen_t wk_frame_bytes = uintlen_t(7 + 24 * 81);
inline constexpr uintlen_t wk_stone[8][2] = {{0, 1}, {1, 2}, {2, 3}, {3, 4},
                                             {1, 5}, {5, 9}, {0, 6}, {6, 7}};
inline constexpr uintlen_t wk_gate[6][2] = {{4, 9}, {8, 9}, {2, 5},
                                            {7, 5}, {7, 8}, {3, 7}};

inline std::vector<std::vector<uintlen_t>> wk_rows(uintlen_t mask) noexcept {
  std::vector<std::vector<uintlen_t>> rows(wk_n);
  for (uintlen_t e{}; e < 8; ++e)
    rows[size_t(wk_stone[e][0])].push_back(wk_stone[e][1]);
  for (uintlen_t g{}; g < 6; ++g)
    if (mask >> g & 1)
      rows[size_t(wk_gate[g][0])].push_back(wk_gate[g][1]);
  return rows;
}

// THE LIVE KERNEL : the fresh dominators ( the lib ) from the barbican ;
// idom [ n ] == -1 reads " a dark hall " .
inline std::vector<uintlen_t> wk_price(uintlen_t mask) noexcept {
  const auto forest = make_basic_forest<version_t{}>(wk_rows(mask));
  return calculate_dominators_from_entry<version_t{}>(uintlen_t(0), forest,
                                                      forest.make_inv());
}

// the vault 's dominator chain , walked from the treasury to the barbican .
inline std::string wk_chain(const std::vector<uintlen_t> &idom) noexcept {
  if (idom[9] == uintlen_t(-1))
    return "dark";
  std::string out;
  uintlen_t v = 9;
  for (uintlen_t hop{}; hop < wk_n; ++hop) {
    out += char('0' + v);
    if (v == 0)
      break;
    v = idom[size_t(v)];
  }
  return out;
} // "950" reads 9<-5<-0 : the ward dominates the vault

struct wk_state_t {
  uintlen_t mask{0x3Fu};
  uintlen_t sel{};
  uintlen_t watch{};
  uintlen_t tick{};
  bool quit{false};
  std::string msg{"the vault has three doors -- the ward must hold them"};
  std::vector<uintlen_t> idoms() const noexcept { return wk_price(mask); }
  bool safe() const noexcept {
    return wk_chain(idoms()).find('5') != std::string::npos;
  }
  bool beacon() const noexcept { return idoms()[8] != uintlen_t(-1); }
  char outcome() const noexcept { return safe() && beacon() ? 'W' : 'p'; }
};

inline void wk_load(wk_state_t &st) noexcept { st = wk_state_t{}; }
inline void wk_apply_key(wk_state_t &st, char key) noexcept {
  if (st.quit)
    return;
  if (st.outcome() == 'W' && key != 'r' && key != 'q') {
    st.msg = "the vault is warded -- 'r' reopens the keep";
    return;
  }
  switch (key) {
  case 'h':
  case 'l':
    st.sel = (st.sel + (key == 'h' ? 5 : 1)) % 6;
    st.msg = "the hand walks the gate row";
    return;
  case 'x':
    st.mask ^= uintlen_t(1) << st.sel;
    st.msg =
        st.mask >> st.sel & 1 ? "the portcullis stands open" : "drops shut";
    return;
  case 'r':
    wk_load(st);
    return;
  case 'q':
    st.quit = true;
    return;
  default:
    st.msg = key == '.' || key == ' ' ? "the watch turns" : "try hl x r q";
    return;
  }
}

inline void wk_beat(wk_state_t &st) noexcept { ++st.watch; }
inline std::string wk_digest(const wk_state_t &st) noexcept {
  const std::vector<uintlen_t> idom = st.idoms();
  uintlen_t lit{};
  for (uintlen_t i{}; i < wk_n; ++i)
    lit += idom[size_t(i)] != uintlen_t(-1);
  const char hex[17] = "0123456789ABCDEF";
  std::string out = "[D] p";
  out += char('0' + st.sel);
  out += std::string(" m") + hex[st.mask >> 4 & 15] + hex[st.mask & 15];
  out += " c" + wk_chain(idom) + " l" + std::to_string(unsigned(lit)) + " o" +
         st.outcome();
  return out;
}

inline void wk_pad(std::string &out, const std::string &text) noexcept {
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

inline void wk_render(const wk_state_t &st, std::string &out) noexcept {
  out.clear();
  out += "\x1b[2J\x1b[H";
  const char pulse[4] = {'|', '/', '-', '\\'};
  std::string title =
      std::string("WARDKEEP -- the ward of the baily ") + pulse[st.tick % 4];
  wk_pad(out, std::string(80, ' ').replace((80 - title.size()) / 2,
                                           title.size(), title));
  wk_pad(out, "");
  wk_pad(out, " keys: h/l=walk the gate row x=raise/drop the portcullis"
              " r=reset q=quit");
  const std::vector<uintlen_t> idom = st.idoms();
  const std::string chain = wk_chain(idom);
  std::string gates;
  for (uintlen_t g{}; g < 6; ++g)
    gates += std::string(g == st.sel ? "[" : " ") +
             (st.mask >> g & 1 ? 'o' : '#') + (g == st.sel ? "]" : " ");
  wk_pad(out, " gates:" + gates);
  wk_pad(out, " [n] the hand 's gate , o open # dropped ; P0 4>9 P1 8>9 P2"
              " 2>5 P3 7>5 P4 7>8 P5 3>7");
  std::string halls;
  uintlen_t lit{}, open{};
  for (uintlen_t i{}; i < wk_n; ++i) {
    char ch = idom[size_t(i)] == uintlen_t(-1) ? 'd' : '.';
    if (ch == '.' && chain.find(char('0' + i)) != std::string::npos)
      ch = '*';
    halls += std::string(" ") +
             (i == 0   ? 'A'
              : i == 5 ? 'W'
              : i == 8 ? 'B'
              : i == 9 ? 'T'
                       : ch) +
             " ";
    lit += idom[size_t(i)] != uintlen_t(-1);
  }
  for (uintlen_t g{}; g < 6; ++g)
    open += st.mask >> g & 1;
  wk_pad(out, " halls:" + halls);
  wk_pad(out, " A barbican W the ward B beacon T treasury * on the chain , d"
              " dark");
  wk_pad(out, " the vault 's chain: " + chain + " ( the moat " +
                  std::to_string(unsigned(chain.size())) + " halls deep )");
  wk_pad(out, " lit halls " + std::to_string(unsigned(lit)) + "/10 | dark " +
                  std::to_string(unsigned(wk_n - lit)) + " | gates open " +
                  std::to_string(unsigned(open)) + " | watch " +
                  std::to_string(unsigned(st.watch)));
  wk_pad(out, " the ward law: the ward guards the vault iff every path to the");
  wk_pad(out, " treasury passes hall 5 , and the beacon 8 must stay lit .");
  wk_pad(out, " the kernel: calculate_dominators_from_entry");
  if (st.outcome() == 'W')
    wk_pad(out, " THE VAULT IS WARDED -- every path passes the ward");
  else
    wk_pad(out, " note: " + st.msg);
  wk_pad(out, wk_digest(st));
  while (out.size() < wk_frame_bytes)
    wk_pad(out, "");
  out.resize(wk_frame_bytes);
}

inline bool wk_audit(const std::string &fr, uintlen_t want,
                     const char *&why) noexcept {
  why = "";
  if (fr.size() % wk_frame_bytes || fr.size() / wk_frame_bytes != want)
    return why = "not the wanted whole 1951-byte frames", false;
  for (uintlen_t f{}; f < want; ++f) {
    const std::string one = fr.substr(f * wk_frame_bytes, wk_frame_bytes);
    if (one.compare(0, 7, "\x1b[2J\x1b[H"))
      return why = "a frame misses the clear-screen lead", false;
    for (uintlen_t i{7}; i < one.size(); ++i) {
      const unsigned char c = static_cast<unsigned char>(one[i]);
      if (c == 0x1b || (c < 0x20 && c != '\n'))
        return why = "a stray escape or control byte", false;
      if ((i - 7) % 81 == 80 && one[i] != '\n')
        return why = "a line is not 80 visible columns", false;
    }
  }
  return true;
}

inline std::string wk_last_digest(const std::string &fr) noexcept {
  if (fr.size() < wk_frame_bytes)
    return "";
  const std::string last = fr.substr(fr.size() - wk_frame_bytes);
  const uintlen_t hit = last.find("[D] ");
  if (hit == std::string::npos)
    return "";
  std::string out = last.substr(hit, last.find('\n', hit) - hit);
  while (!out.empty() && out.back() == ' ')
    out.pop_back();
  return out;
}

inline uint64_t wk_next(uint64_t &s) noexcept {
  s = s * 6364136223846793005ULL + 1442695040888963407ULL;
  uint64_t z = (s ^ (s >> 30)) * 0xbf58476d1ce4e5b9ULL;
  z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
  return z ^ (z >> 31);
}

} // namespace wardkeep_detail

// the app face : the closure 's captures ARE the keep .
inline tui_app_t make_wardkeep_app() noexcept {
  wardkeep_detail::wk_state_t st{};
  wardkeep_detail::wk_load(st);
  tui_app_t app{};
  app.step = [st](std::string &io) mutable {
    for (char key : io)
      wardkeep_detail::wk_apply_key(st, key);
    ++st.tick;
    wardkeep_detail::wk_beat(st);
    wardkeep_detail::wk_render(st, io);
    if (st.quit) {
      const std::string bye = "WARDKEEP closed -- the ward rests";
      io.replace(
          uintlen_t(7), 80,
          std::string(80, ' ').replace((80 - bye.size()) / 2, bye.size(), bye));
      return false;
    }
    return true;
  };
  return app;
}

namespace wardkeep_detail {

inline int wk_fact(bool ok, const char *desc, int &total, int &failed) {
  ++total;
  failed += ok ? 0 : 1;
  std::printf("wardkeep: %s ... %s\n", desc, ok ? "PASS" : "FAIL");
  return ok ? 0 : 1;
}

inline std::string wk_frames(const std::string &script,
                             uintlen_t settle) noexcept {
  tui_app_t app = make_wardkeep_app();
  std::string frames;
  tui_host_t::run_scripted(app, script, settle, frames);
  return frames;
}
inline std::string wk_play(const std::string &s, uintlen_t n) noexcept {
  return wk_last_digest(wk_frames(s, n));
}
inline int run_wardkeep_facts() noexcept {
  using namespace wardkeep_detail;
  int total = 0;
  int failed = 0;
  { // the census + the pinned dominators ( hand-known kernel answers )
    const auto forest = make_basic_forest<version_t{}>(wk_rows(0x3Fu));
    wk_fact(forest.node_count() == wk_n && forest.edge_count() == 14 &&
                wk_price(0x3Fu) ==
                    std::vector<uintlen_t>{0, 0, 1, 2, 3, 0, 0, 0, 7, 0} &&
                wk_chain(wk_price(0x3Fu)) == "90",
            "the census + the open keep 's idoms: 0 0 1 2 3 0 0 0 7 0"
            " ( the vault hangs straight off the barbican )",
            total, failed);
  }
  { // the pinned laws : the beacon , the warding , the moat , the stair
    const std::vector<uintlen_t> d = wk_price(0x2Fu);
    const std::vector<uintlen_t> w = wk_price(0x3Cu);
    const std::vector<uintlen_t> m = wk_price(0x30u);
    const std::vector<uintlen_t> s = wk_price(0x1Fu);
    wk_fact(d[8] == uintlen_t(-1) && d[9] == 0 && w[9] == 5 && w[5] == 0 &&
                wk_chain(w) == "950" && m[5] == 1 && wk_chain(m) == "9510" &&
                s[7] == 6 && s[8] == 7,
            "the pinned laws: P4 shut darkens the beacon ; both vault doors"
            " shut ward the vault ( 950 ) ; the shortcuts deepen it ( 9510 )"
            " ; the cross-passage shut gives 7<-6 , 8<-7",
            total, failed);
  }
  wk_fact(wk_play("", 1) == "[D] p0 m3F c90 l10 op",
          "the opening keep: the chain is 9<-0 , nothing warded", total,
          failed);
  wk_fact(wk_play("xlx", 0) == "[D] p1 m3C c950 l10 oW" &&
              wk_frames("xlx", 0).find("THE VAULT IS WARDED") !=
                  std::string::npos,
          "the win script xlx ( both vault doors dropped ) -- the banner",
          total, failed);
  wk_fact(wk_play("llxlxhhhxlx", 0) == "[D] p1 m30 c9510 l10 oW",
          "the deep moat : dropping P2 P3 ( then the vault doors ) puts hall"
          " 1 on the chain",
          total, failed);
  wk_fact(wk_play("xlxr", 0) == "[D] p0 m3F c90 l10 op",
          "'r' reopens the keep ( the gates all raised again )", total, failed);
  wk_fact(wk_play("xlxxxxx", 0) == "[D] p1 m3C c950 l10 oW",
          "the warded day freezes the keys ( only r and q work )", total,
          failed);
  {
    const char *why = "";
    wk_fact(wk_audit(wk_frames("xlxhlxxlrx", 2), 12, why) &&
                wk_frames("", 1).find("calculate_dominators_from_entry") !=
                    std::string::npos,
            "THE FRAME AUDIT: the 12-frame stream ( 10 keys + 2 settles ) is"
            " clean , the kernel 's name rides every frame",
            total, failed);
  }
  wk_fact(wk_frames("xlxhr.", 3) == wk_frames("xlxhr.", 3) &&
              wk_frames("h", 2) != wk_frames("x", 2),
          "the same script twice is byte-identical ; another key differs",
          total, failed);
  {
    tui_host_t host;
    std::string capture;
    mjz::graph_ns::test_ns::tui_app_t app_lval0_v = make_wardkeep_app();
    host.run_piped(app_lval0_v, "lq", 30, capture);
    std::string frames;
    mjz::graph_ns::test_ns::tui_app_t app_lval1_v = make_wardkeep_app();
    const uintlen_t steps =
        tui_host_t::run_scripted(app_lval1_v, "lq", 0, frames);
    wk_fact(capture.size() >= wk_frame_bytes &&
                capture.find("WARDKEEP closed") != std::string::npos &&
                steps == 1,
            "the piped face ends in the goodbye frame ; lq quits at step 1",
            total, failed);
  }
  std::printf("wardkeep facts: %d facts, %d failed\n", total, failed);
  return failed == 0 ? 0 : 1;
}

// the mini self-fuzz ( >= 500 checks ) : random key scripts vs the cheaply
// recomputed invariants -- the frame audit , the mask and chain bounds , the
// win law , the byte-identical replay of the same script .
inline int run_wardkeep_selffuzz(uint64_t iters, uint64_t seed) noexcept {
  using namespace wardkeep_detail;
  uint64_t state = seed ? seed : 0x776172646b6531ULL;
  uintlen_t checks = 0;
  uintlen_t fails = 0;
  const uintlen_t rounds = iters ? uintlen_t(iters) : 1000;
  const std::string key_bag = "hlxr.";
  for (uintlen_t round{}; round < rounds; ++round) {
    std::string script;
    const uintlen_t len = uintlen_t(6 + wk_next(state) % 25);
    for (uintlen_t i{}; i < len; ++i)
      script += key_bag[size_t(wk_next(state) % key_bag.size())];
    const std::string frames = wk_frames(script, 3);
    const std::string dig = wk_last_digest(frames);
    const char *why = "";
    ++checks;
    if (!wk_audit(frames, uintlen_t(script.size() + 3), why))
      ++fails;
    ++checks; // the mask bounds + the chain 's shape + the win law
    const uintlen_t mh = uintlen_t(dig.find("m") + 1);
    const uintlen_t ch = uintlen_t(dig.find("c") + 1);
    const std::string chain = dig.substr(ch, dig.find(' ', ch) - ch);
    bool ok = dig.compare(0, 5, "[D] p") == 0 && dig[mh] <= '3' &&
              dig[size_t(mh + 1)] <= 'F' && dig[5] >= '0' && dig[5] <= '5' &&
              !chain.empty() && chain[0] == '9' &&
              chain[chain.size() - 1] == '0';
    for (char c : chain)
      ok = ok && c >= '0' && c <= '9';
    ok = ok &&
         !(dig[dig.size() - 1] == 'W' && chain.find('5') == std::string::npos);
    if (!ok)
      ++fails;
    ++checks; // determinism : the same script replays byte-identical
    if (wk_frames(script, 3) != frames)
      ++fails;
  }
  std::printf("wardkeep self-fuzz: %u checks, %u fails\n", unsigned(checks),
              unsigned(fails));
  return int(fails);
}

} // namespace wardkeep_detail

inline int run_wardkeep() noexcept {
  return wardkeep_detail::run_wardkeep_facts() |
         wardkeep_detail::run_wardkeep_selffuzz(600, 0x776172646b6532ULL);
}

} // namespace mjz::graph_ns::test_ns

// THE NORMALIZED MAIN : the cmake wrapper 's face over the run entry .
namespace mjz::graph_ns::test_ns {
inline int
run_test_graph_users_tui_idea_comp_agent_a_usage_wardkeep(int argc,
                                                          char **argv) {
  (void)argc;
  (void)argv;
  return wardkeep_detail::run_wardkeep_facts();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_GRAPH_TEST_graph_users_tui_idea_comp_agent_a_wardkeep_FILE_
