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
// usage_tumbler.hpp -- GROUP C / buddy 1 , game 2 : TUMBLER , the glass
// labyrinth lock . nine slots , nine glyph tiles , one live permutation ;
// EVERY step re-runs the main-born bijective kernels : the board is the
// gather make_reorder_bijective_transform_indices , the in-place chase
// re-lays it + destroys its map copy to the identity ( the HUD shows the
// chase verdict ) , the pane lifts the inverse gather . map[i]==i in 14 .
#ifndef MJZ_SRC_GRAPH_TEST_graph_users_tui_buddy_comp_group_c_usage_tumbler_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_users_tui_buddy_comp_group_c_usage_tumbler_FILE_
#include "../../../../bijective.hpp"
#include "../../../tui_host.hpp"
namespace mjz::graph_ns::test_ns {
namespace tumbler_detail {
using namespace mjz;
using namespace mjz::graph_ns;

inline constexpr uintlen_t tb_slots = 9; // the nine tumblers
inline constexpr uintlen_t tb_cap = 14;  // the labyrinth 's patience
inline constexpr uintlen_t tb_frame_bytes = uintlen_t(7 + 24 * 81);
inline constexpr char tb_shelf[tb_slots + 1] = "GLASSKEYS"; // the open order
inline constexpr uintlen_t tb_open[tb_slots] = {1, 2, 0, 4, 5, 3, 7, 8, 6};

inline std::vector<uintlen_t> tb_open_map() noexcept {
  return std::vector<uintlen_t>(tb_open, tb_open + tb_slots);
}
inline std::vector<char> tb_shelf_vec() noexcept {
  return std::vector<char>(tb_shelf, tb_shelf + tb_slots);
}
// THE LIVE KERNEL FACES : the gather , the in-place chase , the inverse .
inline std::vector<char> tb_gather(const std::vector<uintlen_t> &map,
                                   const std::vector<char> &data) noexcept {
  return make_reorder_bijective_transform_indices<version_t{}>(map,
                                                               data.data());
}
inline bool tb_chase(const std::vector<uintlen_t> &map,
                     const std::vector<char> &expect) noexcept {
  std::vector<uintlen_t> m2(map);
  std::vector<char> d2 = tb_shelf_vec();
  reorder_range_bijective_transform_indices<version_t{}>(m2, d2.data());
  bool ok = m2.size() == map.size() && d2 == expect;
  for (uintlen_t i{}; ok && i < m2.size(); ++i)
    ok = m2[size_t(i)] == i;
  return ok; // the chase destroys its map copy to the identity
}
inline std::vector<char> tb_inv_gather(const std::vector<uintlen_t> &map,
                                       const std::vector<char> &data) noexcept {
  return make_reorder_inv_bijective_transform_indices<version_t{}>(map,
                                                                   data.data());
}
inline void tb_cycles(const std::vector<uintlen_t> &map, uintlen_t &count,
                      uintlen_t &longest) noexcept {
  count = longest = 0;
  std::vector<char> seen(map.size(), 0);
  for (uintlen_t s{}; s < map.size(); ++s) {
    if (seen[size_t(s)])
      continue;
    uintlen_t len{}, u = s;
    do {
      seen[size_t(u)] = 1;
      u = map[size_t(u)];
      ++len;
    } while (u != s);
    ++count;
    if (len > longest)
      longest = len;
  }
}
struct tb_state_t {
  std::vector<uintlen_t> map = tb_open_map();
  uintlen_t cursor{}, turns{}, tick{};
  bool pane{false}, quit{false};
  std::string msg{"restore the glyph shelf -- every tile home"};
  bool solved() const noexcept {
    for (uintlen_t i{}; i < map.size(); ++i)
      if (map[size_t(i)] != i)
        return false;
    return true;
  }
  char outcome() const noexcept {
    return solved() ? 'W' : (turns > tb_cap ? 'L' : 'p');
  }
};
inline void tb_load(tb_state_t &st) noexcept {
  st.map = tb_open_map();
  st.cursor = st.turns = st.tick = 0;
  st.pane = st.quit = false;
}
inline void tb_apply_key(tb_state_t &st, char key) noexcept {
  switch (key) {
  case 'h':
    st.cursor = (st.cursor + tb_slots - 1) % tb_slots;
    return;
  case 'l':
    st.cursor = (st.cursor + 1) % tb_slots;
    return;
  case 'a':
  case 'z':
  case 'o': {
    if (st.outcome() != 'p') {
      st.msg = "the lock is settled -- 'r' resets";
      return;
    }
    if (key == 'o') {
      std::vector<uintlen_t> nm(st.map.size());
      for (uintlen_t i{}; i < st.map.size(); ++i)
        nm[size_t(i)] = st.map[(i + 1) % st.map.size()];
      st.map = std::move(nm);
    } else {
      const uintlen_t other = key == 'a' ? (st.cursor + 1) % st.map.size()
                                         : (st.cursor + 4) % st.map.size();
      const uintlen_t tmp = st.map[size_t(st.cursor)];
      st.map[size_t(st.cursor)] = st.map[size_t(other)];
      st.map[size_t(other)] = tmp;
    }
    ++st.turns;
    st.msg = std::string("the tumblers turn ( ") + key + " )";
    return;
  }
  case 'g':
    st.pane = !st.pane;
    st.msg = "the pane flips";
    return;
  case 'r':
    tb_load(st);
    return;
  case 'q':
    st.quit = true;
    return;
  default:
    st.msg = (key == '.' || key == ' ')
                 ? "the labyrinth holds its breath"
                 : std::string("the key '") + key +
                       "' is not on the lock -- try hl a z o g r q";
  }
}
inline std::string tb_digest_of(const std::vector<uintlen_t> &map,
                                uintlen_t cursor, uintlen_t turns,
                                char oc) noexcept {
  uintlen_t cyc{}, longest{};
  tb_cycles(map, cyc, longest);
  std::string digits;
  for (uintlen_t i{}; i < map.size(); ++i)
    digits += char('1' + map[size_t(i)]);
  return "[D] c" + std::to_string(unsigned(cursor)) + " t" +
         std::to_string(unsigned(turns)) + " m" + digits + " y" +
         std::to_string(unsigned(cyc)) + " L" +
         std::to_string(unsigned(longest)) + " x" + std::string(1, oc);
}
inline void tb_pad(std::string &out, std::string text) noexcept {
  for (char &c : text)
    if (c < 32 || c > 126)
      c = '.';
  if (text.size() > 80)
    text.resize(80);
  text.append(80 - text.size(), ' ');
  out += text;
  out += '\n';
}
inline void tb_render(const tb_state_t &st, std::string &out) noexcept {
  out.clear();
  out += "\x1b[2J\x1b[H";
  const std::vector<char> shelf = tb_shelf_vec();
  const std::vector<char> laid = tb_gather(st.map, shelf); // THE LIVE GATHER
  const bool clean = tb_chase(st.map, laid); // THE LIVE IN-PLACE CHASE
  uintlen_t cyc{}, longest{};
  tb_cycles(st.map, cyc, longest);
  const char pulse[4] = {'|', '/', '-', '\\'};
  std::string t = "TUMBLER -- the glass labyrinth lock ";
  t += pulse[st.tick % 4];
  tb_pad(out, std::string(80, ' ').replace((80 - t.size()) / 2, t.size(), t));
  tb_pad(out, " keys: h/l=cursor a=swap next z=swap pin o=roll g=inv pane "
              "r=reset q=quit");
  tb_pad(out, "");
  { // the shelf , the laid board , the slot numbers , the map digits
    std::string sh(80, ' '), bd(80, ' '), sl(80, ' '), dg(80, ' ');
    for (uintlen_t i{}; i < st.map.size(); ++i) {
      const uintlen_t col = 4 + i * 8;
      sh[col] = tb_shelf[i];
      bd[col] = laid[size_t(i)];
      sl[col] = char('1' + i);
      dg[col] = char('1' + st.map[size_t(i)]);
      if (st.cursor == i) {
        dg[col - 1] = '[';
        dg[col + 1] = ']';
      }
    }
    tb_pad(out, sh);
    tb_pad(out, bd);
    tb_pad(out, sl);
    tb_pad(out, dg);
  }
  tb_pad(out, "");
  tb_pad(out, " cycles " + std::to_string(unsigned(cyc)) + " longest " +
                  std::to_string(unsigned(longest)) + " | turns " +
                  std::to_string(unsigned(st.turns)) + "/" +
                  std::to_string(unsigned(tb_cap)) + " | cursor " +
                  std::to_string(unsigned(st.cursor + 1)) +
                  " | the chase: " + (clean ? "clean" : "BROKEN"));
  tb_pad(out, "");
  if (st.pane) {
    const std::vector<char> inv = tb_inv_gather(st.map, shelf);
    std::string p = " inv view: ";
    for (uintlen_t i{}; i < inv.size(); ++i)
      p += inv[size_t(i)];
    tb_pad(out, p);
    tb_pad(out, " the kernel: make_reorder_inv_bijective_transform_indices ( "
                "bijective.hpp )");
  } else
    tb_pad(out, " law: the board is the kernel gather shelf[map[i]] ; the "
                "chase re-lays it in place");
  const char oc = st.outcome();
  if (oc == 'W')
    tb_pad(out,
           " THE LOCK OPENS -- the shelf reads true , the labyrinth yields");
  else if (oc == 'L')
    tb_pad(out, " THE LABYRINTH TIRES -- the turns ran out , 'r' resets");
  else
    tb_pad(out, " note: " + st.msg);
  tb_pad(out, tb_digest_of(st.map, st.cursor, st.turns, st.outcome()));
  while (out.size() < tb_frame_bytes)
    tb_pad(out, "");
  out.resize(tb_frame_bytes);
}
inline bool tb_audit_frames(const std::string &frames, uintlen_t expect_count,
                            const char *&why) noexcept {
  why = "";
  if (frames.size() % tb_frame_bytes != 0) {
    why = "not whole 1951-byte frames";
    return false;
  }
  if (frames.size() / tb_frame_bytes != expect_count) {
    why = "frame count mismatch";
    return false;
  }
  for (uintlen_t frame{}; frame < expect_count; ++frame) {
    const std::string one =
        frames.substr(frame * tb_frame_bytes, tb_frame_bytes);
    if (one.compare(0, 7, "\x1b[2J\x1b[H") != 0) {
      why = "a frame misses the clear-screen lead";
      return false;
    }
    for (uintlen_t pass = 7; pass < one.size(); ++pass) {
      const uintlen_t byte = uintlen_t(static_cast<unsigned char>(one[pass]));
      if (byte == 0x1bu || (byte < 0x20u && byte != uintlen_t('\n'))) {
        why = "a stray control byte";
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
inline std::string tb_last_digest(const std::string &frames) noexcept {
  if (frames.size() < tb_frame_bytes)
    return "";
  const std::string last =
      frames.substr(frames.size() - tb_frame_bytes, tb_frame_bytes);
  const uintlen_t hit = last.find("[D] ");
  if (hit == std::string::npos)
    return "";
  const uintlen_t end = last.find('\n', hit);
  std::string out = last.substr(hit, end == std::string::npos ? 80 : end - hit);
  while (!out.empty() && out.back() == ' ')
    out.pop_back();
  return out;
}
inline uint64_t tb_next(uint64_t &state) noexcept {
  state = state * 6364136223846793005ULL + 1442695040888963407ULL;
  uint64_t z = state;
  z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
  z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
  return z ^ (z >> 31);
}
// THE INDEPENDENT MODEL : the same rules , its own permutation state .
struct tb_game_model_t {
  std::vector<uintlen_t> map = tb_open_map();
  uintlen_t cursor{}, turns{};
  bool solved() const noexcept {
    for (uintlen_t i{}; i < map.size(); ++i)
      if (map[size_t(i)] != i)
        return false;
    return true;
  }
  char outcome() const noexcept {
    return solved() ? 'W' : (turns > tb_cap ? 'L' : 'p');
  }
  void step(char k) noexcept {
    if (k == 'h')
      cursor = (cursor + tb_slots - 1) % tb_slots;
    else if (k == 'l')
      cursor = (cursor + 1) % tb_slots;
    else if (k == 'a' || k == 'z' || k == 'o') {
      if (outcome() == 'p') {
        if (k == 'o') {
          std::vector<uintlen_t> nm(map.size());
          for (uintlen_t i{}; i < map.size(); ++i)
            nm[size_t(i)] = map[(i + 1) % map.size()];
          map = std::move(nm);
        } else {
          const uintlen_t other =
              k == 'a' ? (cursor + 1) % map.size() : (cursor + 4) % map.size();
          const uintlen_t tmp = map[size_t(cursor)];
          map[size_t(cursor)] = map[size_t(other)];
          map[size_t(other)] = tmp;
        }
        ++turns;
      }
    } else if (k == 'r') {
      map = tb_open_map();
      cursor = 0;
      turns = 0;
    }
  }
  std::string digest() const noexcept {
    return tb_digest_of(map, cursor, turns, outcome());
  }
};
} // namespace tumbler_detail

inline tui_app_t make_tumbler_app() noexcept {
  tumbler_detail::tb_state_t st{};
  tumbler_detail::tb_load(st);
  tui_app_t app{};
  app.step = [st](std::string &io) mutable {
    for (char key : io)
      tumbler_detail::tb_apply_key(st, key);
    ++st.tick;
    tumbler_detail::tb_render(st, io);
    if (st.quit) {
      const std::string bye = "TUMBLER closed -- the labyrinth rests";
      io.replace(
          uintlen_t(7), 80,
          std::string(80, ' ').replace((80 - bye.size()) / 2, bye.size(), bye));
      return false;
    }
    return true;
  };
  return app;
}
namespace tumbler_detail {
inline void tb_fact(bool ok, const char *desc, int &total, int &failed) {
  ++total;
  if (!ok)
    ++failed;
  std::printf("tumbler: %s ... %s\n", desc, ok ? "PASS" : "FAIL");
}
inline std::string tb_str(const std::vector<char> &v) noexcept {
  return std::string(v.begin(), v.end());
}
inline int run_tumbler_facts() noexcept {
  using namespace tumbler_detail;
  int total = 0, failed = 0;
  const std::vector<char> shelf = tb_shelf_vec();
  tui_app_t app = make_tumbler_app();
  std::string frames;
  tb_fact(tb_str(tb_gather(tb_open_map(), shelf)) == "LAGSKSYSE",
          "THE GATHER : the kernel lays shelf[map[i]] as LAGSKSYSE", total,
          failed);
  tb_fact(tb_chase(tb_open_map(), tb_gather(tb_open_map(), shelf)),
          "THE CHASE : re-lays the same board + destroys its map copy to the "
          "identity",
          total, failed);
  tb_fact(tb_str(tb_inv_gather(tb_open_map(), shelf)) == "AGLKSSSEY",
          "THE INVERSE GATHER : data[inv(map)[j]] = AGLKSSSEY", total, failed);
  app = make_tumbler_app();
  tui_host_t::run_scripted(app, "a", 0, frames);
  tb_fact(tb_last_digest(frames) == "[D] c0 t1 m321564897 y4 L3 xp",
          "'a' at slot 1 : the pair swap splits a 3-cycle , 4 cycles", total,
          failed);
  app = make_tumbler_app(); // THE SOLVE : 18 keys , 6 swaps , the lock opens
  tui_host_t::run_scripted(app, "lahallllahallllaha", 0, frames);
  tb_fact(tb_last_digest(frames) == "[D] c6 t6 m123456789 y9 L1 xW" &&
              frames.find("THE LOCK OPENS") != std::string::npos,
          "the 18-key solve : six swaps , map[i]==i , the banner rides", total,
          failed);
  app = make_tumbler_app(); // the reset
  tui_host_t::run_scripted(app, "azo", 0, frames);
  tui_host_t::run_scripted(app, "r", 0, frames);
  tb_fact(tb_last_digest(frames) == "[D] c0 t0 m231564897 y3 L3 xp",
          "'r' after three turns restores the dawn tumblers", total, failed);
  app = make_tumbler_app(); // the pane : the inverse kernel 's own name
  tui_host_t::run_scripted(app, "g", 0, frames);
  const std::string last =
      frames.substr(frames.size() - tb_frame_bytes, tb_frame_bytes);
  tb_fact(last.find("inv view: AGLKSSSEY") != std::string::npos &&
              last.find("make_reorder_inv_bijective_transform_indices") !=
                  std::string::npos,
          "a single 'g' lifts the inverse pane ( the kernel 's own name )",
          total, failed);
  tui_app_t app_a = make_tumbler_app(),
            app_b = make_tumbler_app(); // determinism
  std::string fa, fb;
  tui_host_t::run_scripted(app_a, "hlaszog a", 0, fa);
  tui_host_t::run_scripted(app_b, "hlaszog a", 0, fb);
  tb_fact(fa == fb, "the same script twice renders byte-identical streams",
          total, failed);
  const char *why = ""; // THE 10-KEY FRAME AUDIT
  app = make_tumbler_app();
  tui_host_t::run_scripted(app, "hlaszoahlo", 2, frames);
  tb_fact(tb_audit_frames(frames, 12, why),
          "THE 10-KEY FRAME AUDIT : 12 clean frames ( 24x80 )", total, failed);
  app = make_tumbler_app(); // THE GROUP_B LESSON : the quit returns BEFORE the
                            // append
  tb_fact(tui_host_t::run_scripted(app, "q", 0, frames) == 0 && frames.empty(),
          "the fresh-app lone 'q' : 0 steps , an EMPTY stream ( goodbye rides "
          "run_piped only )",
          total, failed);
  app = make_tumbler_app();
  tb_fact(tui_host_t::run_scripted(app, "lq", 0, frames) == 1 &&
              frames.size() == tb_frame_bytes,
          "'lq' scripted : the 'l' frame lands , the 'q' frame is dropped",
          total, failed);
  tui_host_t host;
  app = make_tumbler_app();
  std::string capture;
  host.run_piped(app, "lq", 30, capture);
  tb_fact(capture.find("TUMBLER closed") != std::string::npos &&
              capture.size() >= tb_frame_bytes,
          "the piped capture ends in the whole TUMBLER goodbye frame", total,
          failed);
  std::printf("tumbler facts: %d facts, %d failed\n", total, failed);
  return failed == 0 ? 0 : 1;
}
// >= 500 checks : arm A hunts all four bijective kernels vs plain permutation
// arithmetic ; arm B scripts .
inline int run_tumbler_selffuzz(uint64_t iters, uint64_t seed) noexcept {
  using namespace tumbler_detail;
  uint64_t state = seed ? seed : 0x9e3779b97f4a7c15ULL;
  uintlen_t checks = 0, fails = 0;
  const uintlen_t rounds = iters ? uintlen_t(iters) : 500;
  for (uintlen_t round{}; round < rounds; ++round) {       // A : the kernels
    const uintlen_t n = 4 + uintlen_t(tb_next(state) % 9); // 4..12 slots
    std::vector<uintlen_t> mp(n);
    for (uintlen_t i{}; i < n; ++i)
      mp[size_t(i)] = i;
    for (uintlen_t i = n; i > 1; --i) // the fisher-yates braid
      std::swap(mp[size_t(i - 1)], mp[size_t(uintlen_t(tb_next(state) % i))]);
    std::vector<char> data(n);
    for (uintlen_t i{}; i < n; ++i)
      data[size_t(i)] = char('a' + uintlen_t(tb_next(state) % 26));
    const std::vector<char> g1 = tb_gather(mp, data);
    std::vector<char> g2(n);
    for (uintlen_t i{}; i < n; ++i)
      g2[size_t(i)] = data[size_t(mp[size_t(i)])];
    ++checks;
    if (g1 != g2)
      ++fails; // the gather
    std::vector<uintlen_t> m2(mp);
    std::vector<char> d2(data);
    reorder_range_bijective_transform_indices<version_t{}>(m2, d2.data());
    bool chase = d2 == g2;
    for (uintlen_t i{}; chase && i < n; ++i)
      chase = m2[size_t(i)] == i;
    ++checks;
    if (!chase)
      ++fails; // the in-place chase
    std::vector<uintlen_t> invp(n, 0);
    for (uintlen_t i{}; i < n; ++i)
      invp[size_t(mp[size_t(i)])] = i;
    const std::vector<char> g3 = tb_inv_gather(mp, data);
    std::vector<char> g4(n);
    for (uintlen_t j{}; j < n; ++j)
      g4[size_t(j)] = data[size_t(invp[size_t(j)])];
    ++checks;
    if (g3 != g4)
      ++fails; // the inverse gather
    std::vector<uintlen_t> keys(n);
    for (uintlen_t i{}; i < n; ++i)
      keys[size_t(i)] = uintlen_t(tb_next(state) % 7);
    const std::vector<uintlen_t> ord =
        optimize_transformer_ordering<version_t{}>(
            n, [&keys](uintlen_t i) noexcept { return keys[size_t(i)]; });
    ++checks;
    bool sorted = ord.size() == n; // the argsort : a permutation , key-sorted
    std::vector<char> seen(n, 0);
    for (uintlen_t i{}; sorted && i < n; ++i) {
      sorted = ord[size_t(i)] < n && !seen[size_t(ord[size_t(i)])];
      if (sorted)
        seen[size_t(ord[size_t(i)])] = 1;
      if (i + 1 < n && sorted)
        sorted =
            keys[size_t(ord[size_t(i)])] <= keys[size_t(ord[size_t(i + 1)])];
    }
    if (!sorted)
      ++fails;
  }
  const std::string key_bag =
      "hlaszogr."; // no 'q' : the audit count stays sane
  for (uintlen_t round{}; round < 400; ++round) { // B : scripts vs the model
    tb_game_model_t model;
    std::string script;
    for (uintlen_t idx{}, len = uintlen_t(6 + tb_next(state) % 25); idx < len;
         ++idx)
      script += key_bag[size_t(uintlen_t(tb_next(state) % key_bag.size()))];
    tui_app_t app = make_tumbler_app();
    std::string frames;
    tui_host_t::run_scripted(app, script, 3, frames);
    for (char k : script)
      model.step(k);
    ++checks;
    if (tb_last_digest(frames) != model.digest())
      ++fails;
    const char *why = "";
    ++checks;
    if (!tb_audit_frames(frames, uintlen_t(script.size() + 3), why))
      ++fails;
  }
  std::printf("tumbler self-fuzz: %u checks, %u fails\n", unsigned(checks),
              unsigned(fails));
  return int(fails);
}
} // namespace tumbler_detail
inline int run_tumbler() noexcept {
  return tumbler_detail::run_tumbler_facts() |
         tumbler_detail::run_tumbler_selffuzz(500, 0x74756d626c657231ULL);
}
} // namespace mjz::graph_ns::test_ns
namespace mjz::graph_ns::test_ns {
inline int
run_test_graph_users_tui_buddy_comp_group_c_usage_tumbler(int argc,
                                                          char **argv) {
  (void)argc;
  (void)argv;
  return tumbler_detail::run_tumbler_facts();
}
} // namespace mjz::graph_ns::test_ns
#endif // MJZ_SRC_GRAPH_TEST_graph_users_tui_buddy_comp_group_c_usage_tumbler_FILE_
