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
// usage_cistern.hpp -- AGENT D / project 1 : CASCADE , the rain-fed weir
// works . ten vats : the RAIN feeds every open vat at wave 1 , the weirs
// ( +1 ) , flumes ( +3 ) and drains ( -2 ) carry the water on , a closed
// loop LOCKS its vats . EVERY step re-runs the lib toposort
// ( calculate_acyclic_graph_sequenced_components ) over the live CSR ; the
// commission : the SPRING ( 0 ) feeds the MILL ( 9 ) in <= 4 waves .
#ifndef MJZ_SRC_GRAPH_TEST_graph_users_tui_idea_comp_agent_d_cistern_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_users_tui_idea_comp_agent_d_cistern_FILE_
#include "../../../../toposort_acyclic.hpp"
#include "../../../tui_host.hpp"
#include <cstdio>
#include <string>
#include <vector>

namespace mjz::graph_ns::test_ns {
namespace cistern_detail {

using namespace mjz;
using namespace mjz::graph_ns;

using cis_rows_t = std::vector<std::vector<uintlen_t>>;
inline constexpr uintlen_t cis_vats = 10; // 0 the spring .. 9 the mill
inline constexpr uintlen_t cis_frame_bytes = uintlen_t(7 + 24 * 81);

// the live CSR from the three pipe masks ( bit k = vat k owns it )
inline cis_rows_t cis_rows(uint32_t p1, uint32_t p3, uint32_t p2) noexcept {
  cis_rows_t rows(cis_vats);
  for (uintlen_t k{}; k < cis_vats; ++k) {
    if (((p1 >> k) & 1u) && k + 1 < cis_vats)
      rows[size_t(k)].push_back(k + 1);
    if (((p3 >> k) & 1u) && k + 3 < cis_vats)
      rows[size_t(k)].push_back(k + 3);
    if (((p2 >> k) & 1u) && k >= 2)
      rows[size_t(k)].push_back(k - 2);
  }
  return rows;
}
// THE LIVE KERNEL : the fresh toposort over the live pipes .
inline auto cis_kernel(uint32_t p1, uint32_t p3, uint32_t p2) noexcept {
  return calculate_acyclic_graph_sequenced_components<version_t{}>(
      make_basic_forest<version_t{}>(cis_rows(p1, p3, p2)));
}
// the spring 's reach scan ( shared plumbing , not the kernel )
inline bool cis_reach(const cis_rows_t &rows) noexcept {
  std::vector<uint8_t> seen(cis_vats, 0);
  std::vector<uintlen_t> work{0};
  seen[0] = 1;
  while (!work.empty()) {
    const uintlen_t u = work.back();
    work.pop_back();
    for (uintlen_t to : rows[size_t(u)])
      if (!seen[size_t(to)]) {
        seen[size_t(to)] = 1;
        work.push_back(to);
      }
  }
  return seen[9] != 0;
}
// the derived board : the kernel 's answers + the census
struct cis_view_t {
  std::vector<intlen_t> wave{};
  uintlen_t waves{}, locked{}, rain{}, fed{};
  intlen_t mill{};
  bool reach{};
  char outcome{'p'};
};
inline cis_view_t cis_view(uint32_t p1, uint32_t p3, uint32_t p2) noexcept {
  cis_view_t v{};
  const cis_rows_t rows = cis_rows(p1, p3, p2);
  const auto [seq, waves] = cis_kernel(p1, p3, p2);
  v.wave.assign(seq.begin(), seq.begin() + intlen_t(cis_vats));
  v.waves = uintlen_t(waves);
  std::vector<uintlen_t> indeg(cis_vats, 0);
  for (uintlen_t k{}; k < cis_vats; ++k)
    for (uintlen_t to : rows[size_t(k)]) {
      ++indeg[size_t(to)];
      if (to == 9)
        ++v.fed;
    }
  for (uintlen_t k{}; k < cis_vats; ++k) {
    if (!indeg[size_t(k)])
      ++v.rain;
    if (!v.wave[size_t(k)])
      ++v.locked;
  }
  v.mill = v.wave[9];
  v.reach = cis_reach(rows);
  if (v.locked)
    v.outcome = 'L';
  else if (v.fed && v.reach && v.waves <= 4)
    v.outcome = 'W';
  return v;
}
struct cis_state_t {
  uintlen_t cur{};
  uint32_t p1{}, p3{}, p2{};
  uintlen_t tick{};
  bool lore{false}, quit{false};
  std::string msg{"raise the flumes -- the spring must feed the mill"};
};
inline void cis_apply_key(cis_state_t &st, char key) noexcept {
  const uint32_t bit = uint32_t(1u << st.cur);
  const std::string vat = std::string(1, char('0' + st.cur));
  switch (key) {
  case 'h':
  case 'a':
    if (st.cur)
      --st.cur;
    else
      st.msg = "the mason already stands at the spring";
    return;
  case 'l':
  case 'd':
    if (st.cur + 1 < cis_vats)
      ++st.cur;
    else
      st.msg = "the mason already stands at the mill";
    return;
  case '1':
    if (st.cur + 1 < cis_vats) {
      st.p1 ^= bit;
      st.msg = "weir +1 at vat " + vat +
               (((st.p1 & bit) != 0u) ? " rises" : " falls");
    } else
      st.msg = "no weir leaps off the row 's end";
    return;
  case '3':
    if (st.cur + 3 < cis_vats) {
      st.p3 ^= bit;
      st.msg = "flume +3 at vat " + vat +
               (((st.p3 & bit) != 0u) ? " spans" : " falls");
    } else
      st.msg = "no flume leaps off the row 's end";
    return;
  case '2':
    if (st.cur >= 2) {
      st.p2 ^= bit;
      st.msg = "drain -2 at vat " + vat +
               (((st.p2 & bit) != 0u) ? " opens" : " closes");
    } else
      st.msg = "no drain falls off the row 's head";
    return;
  case 'g':
    st.lore = !st.lore;
    st.msg = st.lore ? "the kernel line is up" : "the commission line is up";
    return;
  case 'r':
    st = cis_state_t{};
    return;
  case 'q':
    st.quit = true;
    return;
  default:
    st.msg = std::string("the key '") + key +
             "' is not on the bench -- try hl 123 g r q";
    return;
  }
}
inline void cis_pad(std::string &out, const std::string &text) noexcept {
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
inline void cis_render(const cis_state_t &st, std::string &out) noexcept {
  out.clear();
  out += "\x1b[2J\x1b[H";
  const char pulse[4] = {'|', '/', '-', '\\'};
  const cis_view_t v = cis_view(st.p1, st.p3, st.p2);
  std::string title = "CASCADE -- the rain-fed weir works ";
  title += pulse[st.tick % 4];
  cis_pad(out, std::string(80, ' ').replace((80 - title.size()) / 2,
                                            title.size(), title));
  cis_pad(out, "");
  cis_pad(out, " keys: h/l cursor 1 weir +1 3 flume +3 2 drain -2 g lore r "
               "reset q quit");
  std::string rail(80, ' '), r1(80, ' '), r3(80, ' '), r2(80, ' ');
  for (uintlen_t k{}; k < cis_vats; ++k) {
    const intlen_t w = v.wave[size_t(k)];
    const std::string cell = std::string(1, char('0' + k)) + ':' +
                             (w == 0 ? '#' : char(w < 10 ? '0' + w : 'T'));
    const size_t col = size_t(2 + k * 7);
    rail.replace(col, 5, st.cur == k ? "[" + cell + "]" : " " + cell + " ");
    if (k + 1 < cis_vats)
      r1.replace(col, 6, ((st.p1 >> k) & 1u) ? " --1->" : "  .   ");
    if (k + 3 < cis_vats)
      r3.replace(col, 6, ((st.p3 >> k) & 1u) ? " ==3=>" : "  .   ");
    if (k >= 2)
      r2.replace(col, 6, ((st.p2 >> k) & 1u) ? " <=2==" : "  .   ");
  }
  cis_pad(out, rail);
  cis_pad(out, " vats: k:w the wave the water reaches k ( # locked , T ten )");
  cis_pad(out, r1);
  cis_pad(out, r3);
  cis_pad(out, r2);
  cis_pad(out, " rails: +1 weir , +3 flume ( leaps three vats ) , -2 drain ( "
               "loops lock )");
  cis_pad(out, " cursor " + std::to_string(unsigned(st.cur)) + " | waves W" +
                   std::to_string(unsigned(v.waves)) + " | rain-fed " +
                   std::to_string(unsigned(v.rain)) + " | locked " +
                   std::to_string(unsigned(v.locked)) + " | mill wave " +
                   std::to_string(unsigned(v.mill < 0 ? 0 : v.mill)) +
                   " | spring->mill " + std::string(v.reach ? "yes" : "no"));
  cis_pad(out,
          st.lore
              ? std::string(
                    " the kernel: calculate_acyclic_graph_sequenced_components "
                    "( toposort_acyclic.hpp )")
              : std::string(" the commission: the SPRING ( 0 ) feeds the MILL "
                            "( 9 ) in <= 4 waves"));
  cis_pad(out, "");
  if (v.outcome == 'W')
    cis_pad(out, " THE POUR IS PERFECT -- four waves , the mill drinks");
  else if (v.outcome == 'L')
    cis_pad(out, " THE WEIR JAMS -- a closed loop locks its vats , 'r' resets");
  else
    cis_pad(out, std::string(" note: ") + st.msg);
  cis_pad(out, std::string("[D] c") + char('0' + st.cur) + " 1" +
                   std::to_string(unsigned(st.p1)) + " 3" +
                   std::to_string(unsigned(st.p3)) + " 2" +
                   std::to_string(unsigned(st.p2)) + " W" +
                   std::to_string(unsigned(v.waves)) + " M" +
                   std::to_string(unsigned(v.mill < 0 ? 0 : v.mill)) +
                   (v.reach ? " R1" : " R0") + " L" +
                   std::to_string(unsigned(v.locked)) + " F" +
                   std::to_string(unsigned(v.fed)) + " o" +
                   std::string(1, v.outcome));
  while (out.size() < cis_frame_bytes)
    cis_pad(out, "");
  out.resize(cis_frame_bytes);
}
inline bool cis_audit_frames(const std::string &frames, uintlen_t expect_count,
                             const char *&why) noexcept {
  why = "";
  if (frames.size() % cis_frame_bytes != 0) {
    why = "not whole 1951-byte frames";
    return false;
  }
  if (frames.size() / cis_frame_bytes != expect_count) {
    why = "frame count mismatch";
    return false;
  }
  for (uintlen_t frame{}; frame < expect_count; ++frame) {
    const std::string one =
        frames.substr(frame * cis_frame_bytes, cis_frame_bytes);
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
inline std::string cis_last_digest(const std::string &frames) noexcept {
  if (frames.size() < cis_frame_bytes)
    return "";
  const std::string last =
      frames.substr(frames.size() - cis_frame_bytes, cis_frame_bytes);
  const uintlen_t hit = last.find("[D] ");
  if (hit == std::string::npos)
    return "";
  std::string out = last.substr(hit, last.find('\n', hit) - hit);
  while (!out.empty() && out.back() == ' ')
    out.pop_back();
  return out;
}
inline uint64_t cis_next(uint64_t &state) noexcept {
  constexpr uint64_t mul = 6364136223846793005ULL, add = 1442695040888963407ULL;
  state = state * mul + add;
  uint64_t z = state;
  z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
  z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
  return z ^ (z >> 31);
}
// the author 's own kahn ( the independent oracle ) : the wave per node
// ( 0 = locked ) + the wave count , over plain rows .
inline std::pair<std::vector<uint64_t>, uint64_t>
cis_own(const cis_rows_t &rows) noexcept {
  const uintlen_t n = uintlen_t(rows.size());
  std::vector<uint64_t> indeg(n, 0), wv(n, 0), best(n, 0);
  std::vector<uintlen_t> queue;
  for (uintlen_t u{}; u < n; ++u)
    for (uintlen_t t : rows[size_t(u)])
      ++indeg[size_t(t)];
  for (uintlen_t u{}; u < n; ++u)
    if (!indeg[size_t(u)]) {
      wv[size_t(u)] = 1;
      queue.push_back(u);
    }
  for (uintlen_t head{}; head < queue.size(); ++head) {
    const uintlen_t u = queue[size_t(head)];
    for (uintlen_t t : rows[size_t(u)]) {
      if (best[size_t(t)] < wv[size_t(u)])
        best[size_t(t)] = wv[size_t(u)];
      if (--indeg[size_t(t)] == 0) {
        wv[size_t(t)] = best[size_t(t)] + 1;
        queue.push_back(t);
      }
    }
  }
  uint64_t maxw{};
  for (uintlen_t u{}; u < n; ++u)
    maxw = maxw < wv[size_t(u)] ? wv[size_t(u)] : maxw;
  return {wv, maxw};
}
// THE INDEPENDENT MODEL : the board re-derived with the author 's own
// kahn + reach scan ( no lib types , no lib calls ) .
struct cis_model_t {
  uintlen_t cur{};
  uint32_t p1{}, p3{}, p2{};
  void step(char key) noexcept {
    switch (key) {
    case 'h':
    case 'a':
      if (cur)
        --cur;
      return;
    case 'l':
    case 'd':
      if (cur + 1 < cis_vats)
        ++cur;
      return;
    case '1':
      if (cur + 1 < cis_vats)
        p1 ^= uint32_t(1u << cur);
      return;
    case '3':
      if (cur + 3 < cis_vats)
        p3 ^= uint32_t(1u << cur);
      return;
    case '2':
      if (cur >= 2)
        p2 ^= uint32_t(1u << cur);
      return;
    case 'r':
      *this = cis_model_t{};
      return;
    default:
      return; // g / q carry no board state
    }
  }
  std::string digest() const noexcept {
    const cis_rows_t rows = cis_rows(p1, p3, p2);
    const auto [wv, waves] = cis_own(rows);
    uint64_t locked{};
    for (uintlen_t k{}; k < cis_vats; ++k)
      if (!wv[size_t(k)])
        ++locked;
    const uint64_t fed =
        uint64_t(((p1 >> 8) & 1u) != 0u) + uint64_t(((p3 >> 6) & 1u) != 0u);
    const bool reach = cis_reach(rows);
    const char outcome =
        locked ? 'L' : ((fed && reach && waves <= 4) ? 'W' : 'p');
    return std::string("[D] c") + char('0' + cur) + " 1" +
           std::to_string(unsigned(p1)) + " 3" + std::to_string(unsigned(p3)) +
           " 2" + std::to_string(unsigned(p2)) + " W" +
           std::to_string(unsigned(waves)) + " M" +
           std::to_string(unsigned(wv[9])) + (reach ? " R1" : " R0") + " L" +
           std::to_string(unsigned(locked)) + " F" +
           std::to_string(unsigned(fed)) + " o" + std::string(1, outcome);
  }
};
// the kernel probe : the fresh toposort over the app 's own rows , as a
// short string ( wave count : the wave of every vat ) .
inline std::string cis_probe(uint32_t p1, uint32_t p3, uint32_t p2) noexcept {
  const auto [seq, waves] = cis_kernel(p1, p3, p2);
  std::string out = std::to_string(unsigned(waves < 0 ? 0 : waves)) + " :";
  for (uintlen_t u{}; u < cis_vats; ++u)
    out +=
        " " + std::to_string(unsigned(seq[size_t(u)] < 0 ? 0 : seq[size_t(u)]));
  return out;
}
} // namespace cistern_detail
// the app face : the closure 's captures ARE the board .
inline tui_app_t make_cistern_app() noexcept {
  cistern_detail::cis_state_t st{};
  tui_app_t app{};
  app.step = [st](std::string &io) mutable {
    for (char key : io)
      cistern_detail::cis_apply_key(st, key);
    ++st.tick;
    cistern_detail::cis_render(st, io);
    if (st.quit) {
      const std::string bye = "CASCADE closed -- the rain rests";
      io.replace(
          uintlen_t(7), 80,
          std::string(80, ' ').replace((80 - bye.size()) / 2, bye.size(), bye));
      return false;
    }
    return true;
  };
  return app;
}
namespace cistern_detail {
inline std::string cis_play(const std::string &keys,
                            uintlen_t settle) noexcept {
  tui_app_t app = make_cistern_app();
  std::string frames;
  tui_host_t::run_scripted(app, keys, settle, frames);
  return frames;
}
inline int cis_fact(bool ok, const char *desc, int &total, int &failed) {
  ++total;
  if (!ok)
    ++failed;
  std::printf("cistern: %s ... %s\n", desc, ok ? "PASS" : "FAIL");
  return ok ? 0 : 1;
}
inline int run_cistern_facts() noexcept {
  using namespace cistern_detail;
  int total = 0, failed = 0;
  cis_fact(cis_probe(0, 0, 0) == "1 : 1 1 1 1 1 1 1 1 1 1",
           "the bare row : one rain wave over ten vats", total, failed);
  cis_fact(cis_probe(7, 0, 0) == "4 : 1 2 3 4 1 1 1 1 1 1",
           "the +1 chain over vats 0-3 : waves 1 2 3 4", total, failed);
  cis_fact(cis_probe(3, 0, 4) == "1 : 0 0 0 1 1 1 1 1 1 1",
           "the whirl 0-1-2 : the closed loop locks its three vats", total,
           failed);
  cis_fact(cis_probe(8, 9, 0) == "3 : 1 1 1 2 3 1 3 1 1 1",
           "the fork : 0 flumes to 3 , both branches land at wave 3", total,
           failed);
  cis_fact(cis_probe(0, 73, 0) == "4 : 1 1 1 2 1 1 3 1 1 4",
           "the +3 ladder : the spring pours to the mill in four waves", total,
           failed);
  {
    cis_rows_t rows(3); // the same header 's order face
    rows[1].push_back(2);
    rows[2].push_back(1);
    const auto [order, owaves] =
        calculate_acyclic_graph_topological_sort_components<version_t{}>(
            make_basic_forest<version_t{}>(rows));
    cis_fact(order[1] == uintlen_t(-1) && order[2] == uintlen_t(-1) &&
                 owaves == 1,
             "the sort face : the loop 's pair sits at order -1 ( one wave )",
             total, failed);
  }
  cis_fact(cis_last_digest(cis_play("3lll3lll3", 0)) ==
               "[D] c6 10 373 20 W4 M4 R1 L0 F1 oW",
           "the ladder script : the spring feeds the mill in four waves ( W )",
           total, failed);
  cis_fact(cis_last_digest(cis_play("3l3l2l2l2", 0)) ==
               "[D] c4 10 33 228 W1 M1 R0 L5 F0 oL",
           "the five-vat loop script : the cycle locks vats 0-4 ( L )", total,
           failed);
  cis_fact(cis_last_digest(cis_play("1l1l1l1l1l1l1l1l1hhhhhh2lllll2", 0)) ==
               "[D] c7 1511 30 2132 W0 M0 R1 L10 F1 oL",
           "the total lock : every vat in a cycle , the chain still reaches "
           "the mill",
           total, failed);
  cis_fact(
      cis_play("g", 0).find("calculate_acyclic_graph_sequenced_components") !=
          std::string::npos,
      "a single 'g' lifts the kernel line", total, failed);
  {
    const std::string fa = cis_play("3lg.1rh2", 4),
                      fb = cis_play("3lg.1rh2", 4);
    const char *why = "";
    cis_fact(fa == fb && cis_audit_frames(fa, 12, why),
             "the same script twice is byte-identical + the 12-frame audit",
             total, failed);
  }
  cis_fact(cis_last_digest(cis_play("ll13.r", 0)) ==
                   "[D] c0 10 30 20 W1 M1 R0 L0 F0 op" &&
               cis_last_digest(cis_play("ll13.", 0)) !=
                   "[D] c0 10 30 20 W1 M1 R0 L0 F0 op",
           "'r' restores the opening row after five keys", total, failed);
  {
    tui_host_t host;
    tui_app_t app = make_cistern_app();
    std::string capture;
    std::string frames;
    host.run_piped(app, "lq", 30, capture);
    cis_fact(capture.size() >= cis_frame_bytes &&
                 capture.substr(capture.size() - cis_frame_bytes)
                         .compare(0, 7, "\x1b[2J\x1b[H") == 0 &&
                 capture.find("CASCADE closed") != std::string::npos,
             "the piped capture ends in the whole CASCADE goodbye frame", total,
             failed);
    tui_app_t app2 =
        make_cistern_app(); // a FRESH app : the piped one already quit
    cis_fact(
        tui_host_t::run_scripted(app2, "lq", 0, frames) == 1,
        "'q' quits on the second step of lq ( steps == 1 on the fresh app )",
        total, failed);
  }
  std::printf("cistern facts: %d facts, %d failed\n", total, failed);
  return failed == 0 ? 0 : 1;
}
// >= 500 deterministic seeded checks : arm A random digraphs -- the kernel
// vs the author 's own kahn ; arm B random scripts -- the app vs the model .
inline int run_cistern_selffuzz(uint64_t iters, uint64_t seed) noexcept {
  using namespace cistern_detail;
  uint64_t state = seed ? seed : 0x9e3779b97f4a7c15ULL;
  uintlen_t checks = 0, fails = 0;
  const uintlen_t rounds = iters ? uintlen_t(iters) : 700;
  for (uintlen_t round{}; round < rounds; ++round) {
    const uintlen_t n = 4 + uintlen_t(cis_next(state) % 9);
    cis_rows_t rows(n);
    for (uintlen_t u{}; u < n; ++u)
      for (uintlen_t a{}, arcs = uintlen_t(cis_next(state) % 4); a < arcs;
           ++a) {
        const uintlen_t v2 = uintlen_t(cis_next(state) % n);
        bool have = v2 == u;
        for (uintlen_t tt : rows[size_t(u)])
          have = have || tt == v2;
        if (!have)
          rows[size_t(u)].push_back(v2);
      }
    const auto [seq, waves] =
        calculate_acyclic_graph_sequenced_components<version_t{}>(
            make_basic_forest<version_t{}>(rows));
    const auto [wv, maxw] = cis_own(rows);
    ++checks;
    bool same = waves == intlen_t(maxw);
    for (uintlen_t u{}; u < n; ++u)
      same = same && seq[size_t(u)] == intlen_t(wv[size_t(u)]);
    if (!same)
      ++fails;
  }
  const std::string key_bag = "hjkladl123gr";
  for (uintlen_t round{}; round < 350; ++round) {
    cis_model_t model;
    std::string script;
    const uintlen_t len = uintlen_t(6 + cis_next(state) % 25);
    for (uintlen_t idx = 0; idx < len; ++idx)
      script += key_bag[uintlen_t(cis_next(state) % key_bag.size())];
    tui_app_t app = make_cistern_app();
    std::string frames;
    tui_host_t::run_scripted(app, script, 3, frames);
    for (char k : script)
      model.step(k);
    ++checks;
    if (cis_last_digest(frames) != model.digest())
      ++fails;
    const char *why = "";
    ++checks;
    if (!cis_audit_frames(frames, uintlen_t(script.size() + 3), why))
      ++fails;
  }
  std::printf("cistern self-fuzz: %u checks, %u fails\n", unsigned(checks),
              unsigned(fails));
  return int(fails);
}
} // namespace cistern_detail
inline int run_cistern() noexcept {
  return cistern_detail::run_cistern_facts() |
         cistern_detail::run_cistern_selffuzz(700, 0x6361736361646531ULL);
}
} // namespace mjz::graph_ns::test_ns
// THE NORMALIZED MAIN : int run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv)
// with _ being / -- the cmake wrapper calls this face over the run entry .
namespace mjz::graph_ns::test_ns {
inline int
run_test_graph_users_tui_idea_comp_agent_d_usage_cistern(int argc,
                                                         char **argv) {
  (void)argc;
  (void)argv;
  return cistern_detail::run_cistern_facts();
}
} // namespace mjz::graph_ns::test_ns
#endif // MJZ_SRC_GRAPH_TEST_graph_users_tui_idea_comp_agent_d_cistern_FILE_
