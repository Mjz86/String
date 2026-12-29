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
// usage_camdrum.hpp -- THE PINNED DRUM : exhibit 1 of the museum of small
// machines , a music-box cylinder you may re-pin live -- the pins pluck the
// comb as the playhead sweeps , the input bytes mutate the pin lattice , the
// lattice effects the frame ( the round-two cause-and-effect law ) .
#ifndef MJZ_TUI_LIVE_agent_h_camdrum_FILE_
#define MJZ_TUI_LIVE_agent_h_camdrum_FILE_
#include "../../../tui_host.hpp"

namespace mjz::graph_ns::test_ns {
using namespace mjz;

inline constexpr uintlen_t cd_tines = 8;
inline constexpr uintlen_t cd_steps = 16;
inline constexpr const char *cd_tine_names_ = "cdefgabC";

inline constexpr const char *const cd_preset_names_[4] = {
    "OCTAVE WALTZ", "TICK TOCK", "PIN STORM", "SPARSE CHIME"};
inline constexpr const char *const cd_presets_[4][cd_tines] = {
    {"x...x...x...x...", "................", "..x...x...x...x.",
     "................", "....x.......x...", "................",
     "........x.......", "..............x."},
    {"x.....x.....x...", "..x...x...x...x.", "....x.....x.....",
     "......x.....x...", "................", "....x.......x...",
     "................", "................"},
    {"x.x.x.x.x.x.x.x.", ".x.x.x.x.x.x.x.x", "..x...x..x...x..",
     "...x...x...x...", "....x.x.x.x....", ".....x...x.....", "......x.x......",
     ".......x......."},
    {"x...............", ".x..............", "..x.............",
     "................", "................", "................",
     "................", "x..............x"}};

struct cd_state_t {
  uint8_t pins[cd_tines][cd_steps]{};
  uintlen_t head{};
  uintlen_t crow{3};
  uintlen_t ccol{4};
  bool motor{true};
  uint64_t tick{};
  uint64_t plucks{};
  int last_tine{-1};
  uint64_t last_pluck_tick{};
  char ticker[24]{};
  uintlen_t tick_at{};
  uint64_t lcg{0x9e3779b97f4a7c15ull};
  const char *tune{"OCTAVE WALTZ"};
  bool quit{};
};

inline uint64_t cd_next_(cd_state_t &st) noexcept {
  st.lcg = st.lcg * 6364136223846793005ull + 1442695040888963407ull;
  return st.lcg >> 33;
}

inline uintlen_t cd_rowcount_(const cd_state_t &st, uintlen_t r) noexcept {
  uintlen_t n{};
  for (uintlen_t c = 0; c < cd_steps; ++c)
    n += uintlen_t(st.pins[r][c] != 0);
  return n;
}

inline uintlen_t cd_count_(const cd_state_t &st) noexcept {
  uintlen_t n{};
  for (uintlen_t r = 0; r < cd_tines; ++r)
    n += cd_rowcount_(st, r);
  return n;
}

inline void cd_note_(cd_state_t &st, uintlen_t r) noexcept {
  ++st.plucks;
  st.last_tine = int(r);
  st.last_pluck_tick = st.tick;
  st.ticker[st.tick_at % 24] = cd_tine_names_[r];
  ++st.tick_at;
}

// the crank : forward plucks the pins , backward skips them ( the pawl ) .
inline void cd_crank_(cd_state_t &st, bool fwd) noexcept {
  if (fwd) {
    st.head = (st.head + 1) % cd_steps;
    for (uintlen_t r = 0; r < cd_tines; ++r)
      if (st.pins[r][st.head])
        cd_note_(st, r);
  } else {
    st.head = (st.head + cd_steps - 1) % cd_steps;
  }
}

inline void cd_tick_(cd_state_t &st) noexcept {
  ++st.tick;
  if (st.motor)
    cd_crank_(st, true);
}

inline void cd_load_(cd_state_t &st, uintlen_t w) noexcept {
  if (w > 3)
    w = 3;
  for (uintlen_t r = 0; r < cd_tines; ++r)
    for (uintlen_t c = 0; c < cd_steps; ++c)
      st.pins[r][c] = uint8_t(cd_presets_[w][r][c] == 'x');
  st.tune = cd_preset_names_[w];
}

inline void cd_rand_(cd_state_t &st) noexcept {
  for (uintlen_t r = 0; r < cd_tines; ++r)
    for (uintlen_t c = 0; c < cd_steps; ++c)
      st.pins[r][c] = uint8_t(cd_next_(st) & 1);
  st.tune = "RAND PINFIELD";
}

inline void cd_key_(cd_state_t &st, char k) noexcept {
  switch (k) {
  case 'q':
    st.quit = true;
    return;
  case 'h':
    st.ccol = (st.ccol + cd_steps - 1) % cd_steps;
    return;
  case 'l':
    st.ccol = (st.ccol + 1) % cd_steps;
    return;
  case 'k':
    st.crow = (st.crow + cd_tines - 1) % cd_tines;
    return;
  case 'j':
    st.crow = (st.crow + 1) % cd_tines;
    return;
  case ' ':
  case 'x':
    st.pins[st.crow][st.ccol] ^= uint8_t(1);
    st.tune = "EDIT ( live pins )";
    return;
  case ',':
    cd_crank_(st, false);
    return;
  case '.':
    cd_crank_(st, true);
    return;
  case 'g':
    st.motor = !st.motor;
    return;
  case 'r':
    cd_rand_(st);
    return;
  case 'c':
    for (uintlen_t r = 0; r < cd_tines; ++r)
      for (uintlen_t c = 0; c < cd_steps; ++c)
        st.pins[r][c] = 0;
    st.tune = "CLEARED";
    return;
  case '1':
  case '2':
  case '3':
  case '4':
    cd_load_(st, uintlen_t(k - '1'));
    return;
  default:
    return;
  }
}

inline std::string cd_num_(std::uint64_t v) noexcept {
  char buf[24];
  std::snprintf(buf, sizeof buf, "%llu", (unsigned long long)v);
  return std::string(buf);
}

inline void cd_frame_(const cd_state_t &st, std::string &out) noexcept {
  std::string rows[24];
  rows[0] = "THE PINNED DRUM -- exhibit 1 of the museum of small machines";
  rows[1] = "keys: hjkl move  sp/x pin  , . crank  g motor  r rand  c clear";
  {
    std::string s = "motor ";
    s += st.motor ? "ON " : "OFF";
    s += "   head ";
    s += cd_num_(st.head);
    s += "/16   tick ";
    s += cd_num_(st.tick);
    s += "   plucks ";
    s += cd_num_(st.plucks);
    s += "   pins ";
    s += cd_num_(cd_count_(st));
    rows[2] = s;
  }
  rows[3] = "+----- THE CYLINDER ( o pin  + cursor  ^ playhead ) -----";
  for (uintlen_t r = 0; r < cd_tines; ++r) {
    std::string ln = " tine ";
    ln += cd_tine_names_[r];
    ln += " |";
    for (uintlen_t c = 0; c < cd_steps; ++c) {
      const bool pin = st.pins[r][c] != 0;
      char ch = pin ? 'o' : '.';
      if (r == st.crow && c == st.ccol)
        ch = pin ? 'O' : '+';
      ln += ch;
    }
    ln += "|  pins:";
    ln += cd_num_(cd_rowcount_(st, r));
    rows[4 + r] = ln;
  }
  {
    std::string ru = "        |";
    for (uintlen_t c = 0; c < cd_steps; ++c)
      ru += (c == st.head) ? '^' : ((c % 4 == 0) ? '\'' : ' ');
    rows[12] = ru;
  }
  rows[13] = "+----- THE COMB ( ! = the tine still ringing ) -----";
  {
    const bool recent = st.last_tine >= 0 && st.tick <= st.last_pluck_tick + 1;
    std::string cb = " comb:";
    for (uintlen_t r = 0; r < cd_tines; ++r) {
      cb += ' ';
      cb += cd_tine_names_[r];
      if (recent && st.last_tine == int(r))
        cb += '!';
    }
    rows[14] = cb;
    if (recent) {
      std::string lp = " last pluck: tine ";
      lp += cd_tine_names_[uintlen_t(st.last_tine)];
      lp += " ( plink! ) at tick ";
      lp += cd_num_(st.last_pluck_tick);
      rows[15] = lp;
    } else {
      rows[15] = " last pluck: ( silence -- the comb waits )";
    }
  }
  {
    std::string tk = " the note wire:";
    for (uintlen_t k = 0; k < 16; ++k) {
      const uintlen_t idx = (st.tick_at + 24 - 16 + k) % 24;
      const char c = st.ticker[idx];
      tk += ' ';
      tk += c ? c : '.';
    }
    rows[16] = tk;
  }
  rows[17] = "tune: " + std::string(st.tune);
  rows[18] = "the museum 's law: one full sweep plucks every pin exactly once";
  rows[19] = "the pawl: a backward crank turns the drum but never plucks";
  rows[23] = "plaque 1 : THE PINNED DRUM -- [ tick " + cd_num_(st.tick) + " ]";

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

inline tui_app_t make_camdrum_app() noexcept {
  auto st = std::make_shared<cd_state_t>();
  cd_load_(*st, 0);
  tui_app_t app{};
  app.step = [st](std::string &io) -> bool {
    const std::string chunk = io;
    for (const char c : chunk)
      cd_key_(*st, c);
    cd_tick_(*st);
    io.clear();
    cd_frame_(*st, io);
    return !st->quit;
  };
  return app;
}

inline void cd_fact_(const char *desc, bool ok, uintlen_t &pass,
                     uintlen_t &fail) noexcept {
  std::printf("camdrum: %s ... %s\n", desc, ok ? "PASS" : "FAIL");
  if (ok)
    ++pass;
  else
    ++fail;
}

inline int run_camdrum() noexcept {
  uintlen_t pass = 0, fail = 0;
  std::uint64_t fz = 0, fz_fail = 0;

  // the pins : the presets carry exactly their pinned notes .
  {
    bool ok = true;
    for (uintlen_t w = 0; w < 4; ++w) {
      cd_state_t st{};
      cd_load_(st, w);
      uintlen_t brute = 0;
      for (uintlen_t r = 0; r < cd_tines; ++r)
        for (uintlen_t c = 0; c < cd_steps; ++c)
          brute += uintlen_t(cd_presets_[w][r][c] == 'x');
      if (cd_count_(st) != brute)
        ok = false;
    }
    cd_fact_("the four tunes carry their pinned notes ( engine == source )", ok,
             pass, fail);
  }
  // the cursor : wraps both ways , engine == formula .
  {
    cd_state_t st{};
    for (uintlen_t i = 0; i < 35; ++i)
      cd_key_(st, 'h');
    for (uintlen_t i = 0; i < 13; ++i)
      cd_key_(st, 'j');
    const uintlen_t bcol = (4 + 16 * 64 - 35) % cd_steps;
    const uintlen_t brow = (3 + 8 * 64 + 13) % cd_tines;
    cd_fact_("the cursor wraps both rails ( 35 h + 13 j from c4 r3 )",
             st.ccol == bcol && st.crow == brow && st.ccol == 1 && st.crow == 0,
             pass, fail);
  }
  // the sweep : a full motor sweep plucks every pin exactly once .
  {
    cd_state_t st{};
    cd_load_(st, 2);
    st.head = 0;
    const uint64_t before = st.plucks;
    for (uintlen_t i = 0; i < cd_steps; ++i)
      cd_tick_(st);
    uintlen_t brute = 0;
    for (uintlen_t r = 0; r < cd_tines; ++r)
      brute += cd_rowcount_(st, r);
    cd_fact_("one full sweep plucks every pin exactly once",
             st.plucks - before == brute && st.head == 0, pass, fail);
  }
  // the pawl : backward cranks never pluck .
  {
    cd_state_t st{};
    cd_load_(st, 2);
    st.head = 4;
    const uint64_t before = st.plucks;
    for (uintlen_t i = 0; i < cd_steps; ++i)
      cd_crank_(st, false);
    cd_fact_("the pawl: sixteen backward cranks turn the drum , pluck nothing",
             st.plucks == before && st.head == 4, pass, fail);
  }
  // the toggle : a pin flips on and off under the key .
  {
    cd_state_t st{};
    cd_key_(st, 'x');
    const uintlen_t one = cd_count_(st);
    cd_key_(st, 'x');
    cd_fact_("the x key flips one pin on then off",
             one == 1 && cd_count_(st) == 0, pass, fail);
  }
  // the motor : on , every empty tick cranks once .
  {
    cd_state_t st{};
    st.head = 0;
    for (uintlen_t i = 0; i < 5; ++i)
      cd_tick_(st);
    cd_fact_("motor on: five empty ticks crank the drum five columns",
             st.head == 5 && st.tick == 5, pass, fail);
  }
  // the quit : 'q' ends the scripted run after the good steps .
  {
    tui_app_t app = make_camdrum_app();
    std::string fr;
    const uintlen_t steps = tui_host_t::run_scripted(app, "hq", 0, fr);
    cd_fact_("the q key quits the scripted face", steps == 1, pass, fail);
  }
  // the frames : 12 frames , 24 x 80 , CSI-clean , distinct , key-sensitive .
  {
    tui_app_t app = make_camdrum_app();
    std::string fr;
    const uintlen_t steps =
        tui_host_t::run_scripted(app, "xhhhhlllljjj", 0, fr);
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
      for (uintlen_t ln = 0; ln < 24; ++ln)
        if (f.size() < 4 + ln * 81 + 80)
          dims = false;
      seen[k] = f;
      for (uintlen_t j = 0; j < k; ++j)
        if (seen[j] == f)
          distinct = false;
    }
    cd_fact_("the 12 scripted frames are 24x80 CSI-clean and all distinct",
             dims && csi && distinct, pass, fail);
    tui_app_t app2 = make_camdrum_app();
    std::string fr2;
    tui_host_t::run_scripted(app2, "xhhhhlllljjjk", 0, fr2);
    cd_fact_("a different key script streams a different frame reel", fr2 != fr,
             pass, fail);
    tui_app_t app3 = make_camdrum_app();
    std::string fr3;
    tui_host_t::run_scripted(app3, "", 8, fr3);
    bool allmove = fr3.size() == 8 * 1948;
    for (uintlen_t k = 1; k < 8; ++k)
      if (fr3.substr(k * 1948, 1948) == fr3.substr((k - 1) * 1948, 1948))
        allmove = false;
    cd_fact_("with no keys at all the motor keeps the frames turning", allmove,
             pass, fail);
  }
  // the piped smoke : the end-to-end face drains whole frames .
  {
    tui_app_t app = make_camdrum_app();
    tui_host_t host{};
    std::string cap;
    host.run_piped(app, "xgx", 4, cap);
    cd_fact_(
        "the piped face ( both queues , both threads ) drains whole frames",
        !cap.empty() && cap.size() % 1948 == 0 &&
            cap.compare(0, 4, "\x1b[2J") == 0,
        pass, fail);
  }

  // the self-fuzz : LCG drumfields , sweep vs popcount , cursor vs formula .
  {
    std::uint64_t st64 = 0x85a308d3243f6a88ull;
    const auto nxt = [&st64]() noexcept {
      st64 = st64 * 6364136223846793005ull + 1442695040888963407ull;
      return st64 >> 33;
    };
    for (uintlen_t round = 0; round < 300; ++round) {
      cd_state_t st{};
      cd_rand_(st);
      st.head = uintlen_t(nxt() % cd_steps);
      const uint64_t before = st.plucks;
      for (uintlen_t i = 0; i < cd_steps; ++i)
        cd_tick_(st);
      uintlen_t brute = 0;
      for (uintlen_t r = 0; r < cd_tines; ++r)
        for (uintlen_t c = 0; c < cd_steps; ++c)
          brute += uintlen_t(st.pins[r][c] != 0);
      ++fz;
      if (st.plucks - before != brute)
        ++fz_fail;
      // the cursor : random moves vs the count formula .
      cd_state_t st2{};
      uintlen_t H = 0, L = 0, K = 0, J = 0;
      std::string keys{};
      for (uintlen_t i = 0; i < 40; ++i) {
        const char k = "hjkl"[nxt() % 4];
        keys += k;
        if (k == 'h')
          ++H;
        else if (k == 'l')
          ++L;
        else if (k == 'k')
          ++K;
        else
          ++J;
      }
      for (const char k : keys)
        cd_key_(st2, k);
      ++fz;
      if (st2.crow != (3 + 8 * 64 + J - K) % cd_tines ||
          st2.ccol != (4 + 16 * 64 + L - H) % cd_steps)
        ++fz_fail;
      // the bounds : the cursor never leaves the drum .
      ++fz;
      if (st2.crow >= cd_tines || st2.ccol >= cd_steps)
        ++fz_fail;
      // the presets : random load keeps engine == source count .
      const uintlen_t w = uintlen_t(nxt() % 4);
      cd_state_t st3{};
      cd_load_(st3, w);
      uintlen_t brute3 = 0;
      for (uintlen_t r = 0; r < cd_tines; ++r)
        for (uintlen_t c = 0; c < cd_steps; ++c)
          brute3 += uintlen_t(cd_presets_[w][r][c] == 'x');
      ++fz;
      if (cd_count_(st3) != brute3)
        ++fz_fail;
    }
    std::printf("camdrum: self-fuzz: %llu checks, %llu fails\n",
                (unsigned long long)fz, (unsigned long long)fz_fail);
    if (fz_fail)
      ++fail;
  }

  std::printf("camdrum: %llu facts, %llu failed\n",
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
run_test_graph_users_tui_live_comp_agent_h_usage_camdrum(int argc,
                                                         char **argv) {
  (void)argc;
  (void)argv;
  return run_camdrum();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_TUI_LIVE_agent_h_camdrum_FILE_
