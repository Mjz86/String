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
// usage_telegraph.hpp -- THE TELEGRAPH KEY : exhibit 3 of the museum of
// small machines , a sounder and a paper tape -- you key the morse in , the
// wire buffer mutates , the tape decodes it letter by letter , the drill
// grades your fist ( the cause-and-effect law : bytes -> wire -> tape ) .
#ifndef MJZ_TUI_LIVE_agent_h_telegraph_FILE_
#define MJZ_TUI_LIVE_agent_h_telegraph_FILE_
#include "../../../tui_host.hpp"

namespace mjz::graph_ns::test_ns {
using namespace mjz;

inline constexpr uintlen_t tg_glyphs_n = 36;
inline constexpr const char *const tg_table_[tg_glyphs_n] = {
    ".-",    "-...",  "-.-.",  "-..",   ".",     "..-.",  "--.",   "....",
    "..",    ".---",  "-.-",   ".-..",  "--",    "-.",    "---",   ".--.",
    "--.-",  ".-.",   "...",   "-",     "..-",   "...-",  ".--",   "-..-",
    "-.--",  "--..",  "-----", ".----", "..---", "...--", "....-", ".....",
    "-....", "--...", "---..", "----."};
inline constexpr const char *tg_glyphs_ =
    "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789";

inline constexpr uintlen_t tg_words_n = 14;
inline constexpr const char *const tg_words_[tg_words_n] = {
    "SOS",  "WIRE",    "RELAY",    "KEY",  "MUSEUM", "BRASS", "DOT",
    "DASH", "MACHINE", "ELEVATOR", "DRUM", "CLOCK",  "PIN",   "GEAR"};

inline std::string tg_encode_letter_(char g) noexcept {
  for (uintlen_t i = 0; i < tg_glyphs_n; ++i)
    if (tg_glyphs_[i] == g)
      return std::string(tg_table_[i]);
  return std::string("?");
}

inline char tg_decode_letter_(const std::string &e) noexcept {
  for (uintlen_t i = 0; i < tg_glyphs_n; ++i)
    if (e == tg_table_[i])
      return tg_glyphs_[i];
  return '?';
}

inline std::string tg_encode_word_(const std::string &w) noexcept {
  std::string out{};
  for (size_t i = 0; i < w.size(); ++i) {
    if (i)
      out += ' ';
    out += tg_encode_letter_(w[i]);
  }
  return out;
}

inline std::string tg_decode_text_(const std::string &t) noexcept {
  std::string out{};
  std::string cur{};
  for (const char c : t) {
    if (c == ' ') {
      if (!cur.empty()) {
        out += tg_decode_letter_(cur);
        cur.clear();
      }
      continue;
    }
    cur += c;
  }
  if (!cur.empty())
    out += tg_decode_letter_(cur);
  return out;
}

struct tg_state_t {
  std::string elements{};
  std::string text{};
  std::string target{};
  std::string keyed{};
  uint64_t tick{};
  uint64_t letters{};
  uint64_t hits{};
  uint64_t misses{};
  int arm{};
  bool chart{true};
  bool quit{};
  uint64_t lcg{0x6c62272e07bb0142ull};
};

inline uint64_t tg_next_(tg_state_t &st) noexcept {
  st.lcg = st.lcg * 6364136223846793005ull + 1442695040888963407ull;
  return st.lcg >> 33;
}

inline void tg_commit_(tg_state_t &st) noexcept {
  if (st.elements.empty())
    return;
  const char g = tg_decode_letter_(st.elements);
  st.elements.clear();
  st.text += g;
  if (st.text.size() > 120)
    st.text.erase(0, st.text.size() - 120);
  ++st.letters;
  if (!st.target.empty()) {
    if (st.keyed.size() < st.target.size()) {
      if (g == st.target[st.keyed.size()])
        ++st.hits;
      else
        ++st.misses;
    }
    st.keyed += g;
  }
}

inline void tg_key_(tg_state_t &st, char k) noexcept {
  switch (k) {
  case 'q':
    st.quit = true;
    return;
  case '.':
  case '-':
    st.elements += k;
    st.arm = 2;
    return;
  case ' ':
    tg_commit_(st);
    return;
  case '/':
    tg_commit_(st);
    if (!st.text.empty() && st.text.back() != ' ')
      st.text += ' ';
    if (st.text.size() > 120)
      st.text.erase(0, st.text.size() - 120);
    return;
  case 'b':
    if (!st.elements.empty())
      st.elements.pop_back();
    else if (!st.text.empty())
      st.text.pop_back();
    return;
  case 'c':
    st.elements.clear();
    st.text.clear();
    return;
  case 't': {
    const uintlen_t w = uintlen_t(tg_next_(st) % tg_words_n);
    st.target = tg_words_[w];
    st.keyed.clear();
    st.hits = 0;
    st.misses = 0;
    return;
  }
  case 'm':
    st.chart = !st.chart;
    return;
  default:
    return;
  }
}

inline void tg_tick_(tg_state_t &st) noexcept {
  ++st.tick;
  if (st.arm > 0)
    --st.arm;
}

inline std::string tg_num_(std::uint64_t v) noexcept {
  char buf[24];
  std::snprintf(buf, sizeof buf, "%llu", (unsigned long long)v);
  return std::string(buf);
}

inline void tg_frame_(const tg_state_t &st, std::string &out) noexcept {
  std::string rows[24];
  rows[0] = "THE TELEGRAPH KEY -- exhibit 3 of the museum of small machines";
  rows[1] =
      "keys: . dit  - dah  sp letter gap  / word gap  b backspace  c clear";
  rows[2] = "      t drill target  m chart  q quit";
  {
    std::string s = "tick ";
    s += tg_num_(st.tick);
    s += "  arm ";
    s += st.arm > 0 ? "DOWN *clack*" : "UP   ( tik )";
    s += "  letters ";
    s += tg_num_(st.letters);
    s += "  hits ";
    s += tg_num_(st.hits);
    s += "  misses ";
    s += tg_num_(st.misses);
    rows[3] = s;
  }
  rows[4] = "+------ THE SOUNDER ------+";
  rows[5] = st.arm > 0
                ? "   |=======coil=======|---#   the arm is DOWN : clack !"
                : "   |=======coil=======|----   the arm is UP ( tik-tik )";
  {
    std::string w = "the wire holds: ";
    if (st.elements.empty())
      w += "( empty -- key . or - )";
    else
      for (size_t i = 0; i < st.elements.size() && i < 30; ++i) {
        w += st.elements[i];
        w += ' ';
      }
    rows[6] = w;
  }
  rows[7] = "+------ THE TAPE ------+";
  {
    const std::string tail =
        st.text.size() > 69 ? st.text.substr(st.text.size() - 69) : st.text;
    rows[8] = "  " + tail.substr(0, 23);
    rows[9] = "  " + (tail.size() > 23 ? tail.substr(23, 23) : std::string());
    rows[10] = "  " + (tail.size() > 46 ? tail.substr(46) : std::string());
  }
  rows[11] = "+------ THE DRILL ------+";
  if (!st.target.empty()) {
    rows[12] = "COPY THIS: " + tg_encode_word_(st.target);
    {
      std::string y = "YOU:       ";
      for (size_t i = 0; i < st.keyed.size(); ++i) {
        y += st.keyed[i];
        y += ' ';
      }
      rows[13] = y;
      std::string mk = "marks:     ";
      for (size_t i = 0; i < st.target.size(); ++i) {
        if (i < st.keyed.size())
          mk += st.keyed[i] == st.target[i] ? '*' : 'x';
        else
          mk += '.';
        mk += ' ';
      }
      mk += "  ( * right  x wrong  . waiting )";
      rows[14] = mk;
    }
    rows[15] = "score: " + tg_num_(st.hits) + " right / " + tg_num_(st.misses) +
               " wrong   ( t picks a fresh word )";
  } else {
    rows[12] = "COPY THIS: ( no target -- press t and the museum sends )";
    rows[13] = "YOU:       ( your fist is free practice )";
    rows[14] = "marks:     - - -";
    rows[15] = "score: " + tg_num_(st.hits) + " right / " + tg_num_(st.misses) +
               " wrong";
  }
  if (st.chart) {
    rows[16] = "+------ THE CODE CHART ( m toggles ) ------+";
    const uintlen_t blocks[4][2] = {{0, 8}, {8, 16}, {16, 24}, {24, 32}};
    for (uintlen_t b = 0; b < 4; ++b) {
      std::string ln = " ";
      for (uintlen_t i = blocks[b][0]; i < blocks[b][1]; ++i) {
        ln += tg_glyphs_[i];
        ln += ' ';
        ln += tg_table_[i];
        ln += "  ";
      }
      rows[17 + b] = ln;
    }
    {
      std::string ln = " ";
      for (uintlen_t i = 32; i < tg_glyphs_n; ++i) {
        ln += tg_glyphs_[i];
        ln += ' ';
        ln += tg_table_[i];
        ln += "  ";
      }
      rows[21] = ln;
    }
    rows[22] = "the museum 's law: encode and decode are one wire ( pinned )";
  } else {
    rows[16] = "+------ THE CODE CHART ( off -- press m ) ------+";
    rows[17] = "the E is one dot : the shortest wire of all";
    rows[18] = "the T is one dash";
    rows[19] = "five dots is 5 , five dashes is 0";
    rows[20] = "the drill : read the COPY line , key it back letter by letter";
    rows[21] = "b backs the wire , c clears the tape";
    rows[22] = "( the chart waits behind the m key )";
  }
  rows[23] =
      "plaque 3 : THE TELEGRAPH KEY -- [ tick " + tg_num_(st.tick) + " ]";

  out = "\x1b[2J";
  for (const auto &raw : rows) {
    std::string ln = raw;
    if (ln.size() >= 80)
      ln.resize(80);
    else
      ln.append(80 - ln.size(), ' ');
    out += ln;
    out += '\n';
  }
}

inline tui_app_t make_telegraph_app() noexcept {
  auto st = std::make_shared<tg_state_t>();
  st->target = "SOS";
  tui_app_t app{};
  app.step = [st](std::string &io) -> bool {
    const std::string chunk = io;
    for (const char c : chunk)
      tg_key_(*st, c);
    tg_tick_(*st);
    io.clear();
    tg_frame_(*st, io);
    return !st->quit;
  };
  return app;
}

inline void tg_fact_(const char *desc, bool ok, uintlen_t &pass,
                     uintlen_t &fail) noexcept {
  std::printf("telegraph: %s ... %s\n", desc, ok ? "PASS" : "FAIL");
  if (ok)
    ++pass;
  else
    ++fail;
}

inline int run_telegraph() noexcept {
  uintlen_t pass = 0, fail = 0;
  std::uint64_t fz = 0, fz_fail = 0;

  // the wire : encode and decode are one wire .
  {
    bool rt = true;
    for (uintlen_t i = 0; i < tg_glyphs_n; ++i)
      if (tg_decode_letter_(tg_table_[i]) != tg_glyphs_[i])
        rt = false;
    tg_fact_("every one of the 36 glyphs round-trips the wire", rt, pass, fail);
  }
  tg_fact_("encode(SOS) is dit-dit-dit dah-dah-dah",
           tg_encode_word_("SOS") == "... --- ...", pass, fail);
  tg_fact_("decode(... --- ...) reads SOS",
           tg_decode_text_("... --- ...") == "SOS", pass, fail);
  tg_fact_("decode with word gaps reads MUSEUM and OF",
           tg_decode_text_("-- ..- ... . ..- --") == "MUSEUM" &&
               tg_decode_text_("--- ..-.") == "OF",
           pass, fail);
  // the backspace : the wire shortens , then the tape shortens .
  {
    tg_state_t st{};
    tg_key_(st, '.');
    tg_key_(st, '-');
    tg_key_(st, '.');
    tg_key_(st, 'b');
    const std::string wire1 = st.elements;
    tg_key_(st, 'b');
    tg_key_(st, 'b');
    tg_key_(st, 'b');
    tg_key_(st, ' ');
    tg_key_(st, 'b');
    tg_fact_("b backs the wire then the tape ( never below empty )",
             wire1 == ".-" && st.elements.empty() && st.text.empty(), pass,
             fail);
  }
  // the unknown : a bad fist still makes exactly one tape char .
  {
    tg_state_t st{};
    const char bad[8] = {'.', '.', '.', '.', '-', '.', '-', '\0'};
    for (char c : std::string(bad))
      tg_key_(st, c);
    tg_key_(st, ' ');
    tg_fact_("seven elements are no glyph : the tape takes one '?'",
             st.text == "?" && st.letters == 1, pass, fail);
  }
  // the drill : a clean fist scores every letter , a bad one misses .
  {
    tg_state_t st{};
    st.target = "KEY";
    const std::string good = tg_encode_word_("KEY");
    for (const char c : good)
      tg_key_(st, c);
    tg_key_(st, ' ');
    tg_key_(st, ' ');
    const uint64_t hit1 = st.hits;
    tg_state_t st2{};
    st2.target = "KEY";
    const std::string bad2 = tg_encode_word_("PEN");
    for (const char c : bad2)
      tg_key_(st2, c);
    tg_key_(st2, ' ');
    tg_key_(st2, ' ');
    tg_fact_("the drill grades the fist ( KEY hits 3 , PEN misses 2 )",
             hit1 == 3 && st.misses == 0 && st2.hits == 1 && st2.misses == 2,
             pass, fail);
  }
  // the quit : 'q' ends the scripted run after the good steps .
  {
    tui_app_t app = make_telegraph_app();
    std::string fr;
    const uintlen_t steps = tui_host_t::run_scripted(app, ".q", 0, fr);
    tg_fact_("the q key quits the scripted face", steps == 1, pass, fail);
  }
  // the frames : 12 frames , 24 x 80 , CSI-clean , distinct , key-sensitive .
  {
    tui_app_t app = make_telegraph_app();
    std::string fr;
    const uintlen_t steps =
        tui_host_t::run_scripted(app, ".-.-.-.-.-.-", 0, fr);
    bool dims = steps == 12 && fr.size() == 12 * 1948;
    bool csi = true, distinct = true;
    std::string seen[12];
    for (uintlen_t k = 0; k < 12 && dims; ++k) {
      const std::string f = fr.substr(k * 1948, 1948);
      if (f.compare(0, 4, "\x1b[2J") != 0)
        csi = false;
      uintlen_t nl = 0, esc = 0;
      for (char c : f) {
        nl += uintlen_t(c == '\n');
        esc += uintlen_t(c == '\x1b');
      }
      if (nl != 24 || esc != 1)
        csi = false;
      seen[k] = f;
      for (uintlen_t j = 0; j < k; ++j)
        if (seen[j] == f)
          distinct = false;
    }
    tg_fact_("the 12 scripted frames are 24x80 CSI-clean and all distinct",
             dims && csi && distinct, pass, fail);
    tui_app_t app2 = make_telegraph_app();
    std::string fr2;
    tui_host_t::run_scripted(app2, "............", 0, fr2);
    tg_fact_("a different key script streams a different frame reel", fr2 != fr,
             pass, fail);
    tui_app_t app3 = make_telegraph_app();
    std::string fr3;
    tui_host_t::run_scripted(app3, "", 8, fr3);
    bool allmove = fr3.size() == 8 * 1948;
    for (uintlen_t k = 1; k < 8; ++k)
      if (fr3.substr(k * 1948, 1948) == fr3.substr((k - 1) * 1948, 1948))
        allmove = false;
    tg_fact_("with no keys the sounder arm decays and the frames still turn",
             allmove, pass, fail);
  }
  // the piped smoke : the end-to-end face drains whole frames .
  {
    tui_app_t app = make_telegraph_app();
    tui_host_t host{};
    std::string cap;
    host.run_piped(app, ".- m", 4, cap);
    tg_fact_(
        "the piped face ( both queues , both threads ) drains whole frames",
        !cap.empty() && cap.size() % 1948 == 0 &&
            cap.compare(0, 4, "\x1b[2J") == 0,
        pass, fail);
  }

  // the self-fuzz : LCG words and wires , lib vs the hand-cranked brute .
  {
    std::uint64_t st64 = 0x85a308d3243f6a88ull;
    const auto nxt = [&st64]() noexcept {
      st64 = st64 * 6364136223846793005ull + 1442695040888963407ull;
      return st64 >> 33;
    };
    for (uintlen_t round = 0; round < 300; ++round) {
      // (a) a random word round-trips the wire .
      std::string word{};
      const uintlen_t len = 1 + uintlen_t(nxt() % 7);
      for (uintlen_t i = 0; i < len; ++i)
        word += tg_glyphs_[nxt() % tg_glyphs_n];
      ++fz;
      if (tg_decode_text_(tg_encode_word_(word)) != word)
        ++fz_fail;
      // (b) the brute decoder : hand-rolled search over the table .
      std::string wire{};
      for (uintlen_t i = 0; i < len; ++i) {
        if (i)
          wire += ' ';
        wire += tg_table_[nxt() % tg_glyphs_n];
      }
      std::string brute{};
      {
        std::string cur{};
        for (const char c : wire) {
          if (c == ' ') {
            if (!cur.empty()) {
              char g = '?';
              for (uintlen_t j = 0; j < tg_glyphs_n; ++j) {
                bool same = cur.size() == std::string(tg_table_[j]).size();
                if (same)
                  for (size_t p = 0; p < cur.size(); ++p)
                    if (cur[p] != tg_table_[j][p])
                      same = false;
                if (same) {
                  g = tg_glyphs_[j];
                  break;
                }
              }
              brute += g;
              cur.clear();
            }
            continue;
          }
          cur += c;
        }
        if (!cur.empty()) {
          char g = '?';
          for (uintlen_t j = 0; j < tg_glyphs_n; ++j)
            if (cur == tg_table_[j])
              g = tg_glyphs_[j];
          brute += g;
        }
      }
      ++fz;
      if (tg_decode_text_(wire) != brute)
        ++fz_fail;
      // (c) the backspace : the wire length obeys the count law .
      tg_state_t st{};
      std::string keys{};
      for (uintlen_t i = 0; i < 40; ++i) {
        const char k = ".-b"[nxt() % 3];
        keys += k;
      }
      for (const char k : keys)
        tg_key_(st, k);
      // the brute : a counter law ( a pop below empty is a no-op ) .
      uintlen_t wl = 0;
      for (const char k : keys) {
        if (k == 'b') {
          if (wl)
            --wl;
        } else {
          ++wl;
        }
      }
      ++fz;
      if (st.elements.size() != wl)
        ++fz_fail;
      // (d) the drill bookkeeping : hits + misses == letters graded .
      tg_state_t st2{};
      st2.target = word;
      const std::string fist = tg_encode_word_("WIRE");
      for (const char c : fist)
        tg_key_(st2, c);
      for (uintlen_t i = 0; i < st2.target.size(); ++i)
        tg_key_(st2, ' ');
      const uintlen_t graded = st2.keyed.size() < st2.target.size()
                                   ? uintlen_t(st2.keyed.size())
                                   : uintlen_t(st2.target.size());
      ++fz;
      if (st2.hits + st2.misses != graded)
        ++fz_fail;
      ++fz;
      if (st2.hits + st2.misses > st2.target.size())
        ++fz_fail;
    }
    std::printf("telegraph: self-fuzz: %llu checks, %llu fails\n",
                (unsigned long long)fz, (unsigned long long)fz_fail);
    if (fz_fail)
      ++fail;
  }

  std::printf("telegraph: %llu facts, %llu failed\n",
              (unsigned long long)(pass + fail), (unsigned long long)fail);
  return int(fail) + int(fz_fail != 0);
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
run_test_graph_users_tui_live_comp_agent_h_usage_telegraph(int argc,
                                                           char **argv) {
  (void)argc;
  (void)argv;
  return run_telegraph();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_TUI_LIVE_agent_h_telegraph_FILE_
