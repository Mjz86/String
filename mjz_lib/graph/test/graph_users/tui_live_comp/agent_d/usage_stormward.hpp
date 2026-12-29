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
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING
FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER
DEALINGS IN THE SOFTWARE.
*/
// usage_stormward.hpp -- STORMWARD ( the cartographer 's garret , the
// pass desk ) : the avalanche ridgewatch . twelve refuges on a 4x3
// ridge , the storm boiling in from the west column , the lantern
// room ( the garret ) at the north-east corner . the front walks one
// ridge every five ticks ( or on the siren key ) and floods every
// refuge within its BFS reach over the OPEN passes ; THE KEYS seal
// and unseal passes -- and the live census re-answers : the DSU
// ( disjoint_set_union_t ) re-unites the open-pass web on EVERY step ,
// the garret 's dry company , the doom flag ( the storm can EVER
// reach the lantern room ) and the flood clock per refuge recompute
// from scratch . seal the middle passes , ride the storm out -- THE
// RIDGE HOLDS .
#ifndef MJZ_SRC_TUI_LIVE_AGENT_D_STORMWARD_FILE_
#define MJZ_SRC_TUI_LIVE_AGENT_D_STORMWARD_FILE_
#include "../../../../dsu.hpp"
#include "../../../tui_host.hpp"
#include "agent_d_common.hpp"

//
namespace mjz::graph_ns::test_ns {
namespace sw_detail {

using namespace mjz;
using namespace mjz::graph_ns;

inline constexpr uintlen_t sw_rows_v = 4;
inline constexpr uintlen_t sw_cols_v = 3;
inline constexpr uintlen_t sw_refuges_v = sw_rows_v * sw_cols_v;
inline constexpr uintlen_t sw_h_passes_v = 8; // (r,c)-(r,c+1) , c in 0..1
inline constexpr uintlen_t sw_v_passes_v = 9; // (r,c)-(r+1,c) , r in 0..2
inline constexpr uintlen_t sw_passes_v = 17;
inline constexpr uintlen_t sw_front_cap_v = 6;
inline constexpr uintlen_t sw_garret_v = 2; // node ( 0,2 )
inline constexpr uintlen_t sw_unreached_v = 99;

inline constexpr uintlen_t sw_node(uintlen_t r, uintlen_t c) noexcept {
  return r * sw_cols_v + c;
}
inline constexpr uintlen_t sw_h_id(uintlen_t r, uintlen_t c) noexcept {
  return r * 2 + c; // c in 0..1
}
inline constexpr uintlen_t sw_v_id(uintlen_t r, uintlen_t c) noexcept {
  return 8 + r * 3 + c; // r in 0..2
}
inline constexpr bool sw_is_west(uintlen_t node) noexcept {
  return node % sw_cols_v == 0;
}

struct sw_state_t {
  uintlen_t r{1}, c{1}; // the warden cursor
  uint32_t seals{0};    // 17-bit mask
  uintlen_t front{1};   // 1..6 ( the storm exhausts at 6 )
  bool overlay{false};
  bool quit{};
  uintlen_t tick{};
  std::string msg{"the storm sits on the west ridge -- the lantern is lit"};
};

inline void sw_load(sw_state_t &st) noexcept {
  st.r = 1;
  st.c = 1;
  st.seals = 0;
  st.front = 1;
  st.overlay = false;
  st.quit = false;
  st.tick = 0;
  st.msg = "the storm sits on the west ridge -- the lantern is lit";
}

/* the pass web of the live state : node -> neighbor list over open
   passes ( the brute 's own adjacency ) */
inline std::vector<std::vector<uintlen_t>> sw_web_of(uint32_t seals) noexcept {
  std::vector<std::vector<uintlen_t>> rows(sw_refuges_v);
  for (uintlen_t r = 0; r < sw_rows_v; r++)
    for (uintlen_t c = 0; c + 1 < sw_cols_v; c++)
      if (!(seals & (uint32_t(1) << sw_h_id(r, c)))) {
        rows[sw_node(r, c)].push_back(sw_node(r, c + 1));
        rows[sw_node(r, c + 1)].push_back(sw_node(r, c));
      }
  for (uintlen_t r = 0; r + 1 < sw_rows_v; r++)
    for (uintlen_t c = 0; c < sw_cols_v; c++)
      if (!(seals & (uint32_t(1) << sw_v_id(r, c)))) {
        rows[sw_node(r, c)].push_back(sw_node(r + 1, c));
        rows[sw_node(r + 1, c)].push_back(sw_node(r, c));
      }
  return rows;
}

/* the view : the flood clock ( multi-source BFS from the west column )
   + the DSU census ( the lib ride ) + the outcome */
struct sw_view_t {
  uintlen_t level[sw_refuges_v]{};
  uintlen_t dry_company{}; // nodes sharing the garret 's root
  bool doomed{};           // the storm can EVER reach the garret
  char outcome{'p'};
};

inline void sw_recompute(const sw_state_t &st, sw_view_t &v) noexcept {
  v.dry_company = 0;
  v.doomed = false;
  const std::vector<std::vector<uintlen_t>> web = sw_web_of(st.seals);
  // the flood clock : a plain multi-source BFS from the west column
  for (uintlen_t i = 0; i < sw_refuges_v; i++)
    v.level[i] = sw_unreached_v;
  std::vector<uintlen_t> queue{};
  for (uintlen_t r = 0; r < sw_rows_v; r++) {
    const uintlen_t s = sw_node(r, 0);
    v.level[s] = 0;
    queue.push_back(s);
  }
  for (uintlen_t head = 0; head < queue.size(); ++head) {
    const uintlen_t u = queue[head];
    for (const uintlen_t w : web[u])
      if (v.level[w] == sw_unreached_v) {
        v.level[w] = v.level[u] + 1;
        queue.push_back(w);
      }
  }
  // the DSU census : the lib 's disjoint_set_union_t over the open web
  std::vector<uintlen_t> store(2 * sw_refuges_v, 0);
  disjoint_set_union_t<version_t{}, std::span<uintlen_t>> dsu{
      std::span<uintlen_t>(store)};
  dsu.init(sw_refuges_v);
  for (uintlen_t r = 0; r < sw_rows_v; r++)
    for (uintlen_t c = 0; c + 1 < sw_cols_v; c++)
      if (!(st.seals & (uint32_t(1) << sw_h_id(r, c))))
        dsu.find_and_unite_root(sw_node(r, c), sw_node(r, c + 1));
  for (uintlen_t r = 0; r + 1 < sw_rows_v; r++)
    for (uintlen_t c = 0; c < sw_cols_v; c++)
      if (!(st.seals & (uint32_t(1) << sw_v_id(r, c))))
        dsu.find_and_unite_root(sw_node(r, c), sw_node(r + 1, c));
  const uintlen_t garret_root = dsu.find_and_cache_root(sw_garret_v);
  v.dry_company = 0;
  for (uintlen_t i = 0; i < sw_refuges_v; i++) {
    v.dry_company += uintlen_t(dsu.find_and_cache_root(i) == garret_root);
    if (sw_is_west(i))
      v.doomed = v.doomed || dsu.find_and_cache_root(i) == garret_root;
  }
  // the outcome : the garret drowns or the ridge holds
  const bool garret_dry = v.level[sw_garret_v] >= st.front;
  if (!garret_dry)
    v.outcome = 'L';
  else if (st.front >= sw_front_cap_v)
    v.outcome = 'W';
}

inline std::string sw_digest(const sw_state_t &st) noexcept {
  sw_view_t v;
  sw_recompute(st, v);
  char buf[96];
  std::snprintf(buf, sizeof buf,
                "[S] c%llu,%llu f%llu s%llu d%u g%llu L%s o%u O %c",
                (unsigned long long)st.r, (unsigned long long)st.c,
                (unsigned long long)st.front,
                (unsigned long long)uintlen_t(__builtin_popcount(st.seals)),
                unsigned(v.doomed ? 1u : 0u), (unsigned long long)v.dry_company,
                v.level[sw_garret_v] == sw_unreached_v
                    ? "x"
                    : std::to_string(v.level[sw_garret_v]).c_str(),
                unsigned(st.overlay ? 1u : 0u), v.outcome);
  return std::string(buf);
}

inline void sw_advance(sw_state_t &st, std::string &msg) noexcept {
  if (st.front < sw_front_cap_v) {
    ++st.front;
    msg = st.front >= sw_front_cap_v
              ? "the storm spends itself on the whole west face"
              : "the front walks one ridge east";
  } else {
    msg = "the storm is spent -- the flood is as far as it goes";
  }
}

inline void sw_apply_key(sw_state_t &st, char key) noexcept {
  if (st.quit)
    return;
  if (key == 'q') {
    st.quit = true;
    return;
  }
  if (key == 'r') {
    sw_load(st);
    st.msg = "the ridge resets -- every pass open again";
    return;
  }
  if (key == 'm') {
    st.overlay = !st.overlay;
    st.msg = st.overlay ? "the flood-clock overlay on -- the hours per refuge"
                        : "the flood-clock overlay off";
    return;
  }
  if (key == 's') {
    sw_advance(st, st.msg);
    return;
  }
  if (key == 'h' || key == 'a' || key == '4') {
    if (st.c == 0) {
      st.msg = "the ridge 's west edge -- no refuge further west";
      return;
    }
    --st.c;
    st.msg = "the warden walks west";
    return;
  }
  if (key == 'l' || key == 'd' || key == '6') {
    if (st.c + 1 >= sw_cols_v) {
      st.msg = "the ridge 's east edge -- no refuge further east";
      return;
    }
    ++st.c;
    st.msg = "the warden walks east";
    return;
  }
  if (key == 'k' || key == 'w' || key == '8') {
    if (st.r == 0) {
      st.msg = "the ridge 's north edge -- no refuge further north";
      return;
    }
    --st.r;
    st.msg = "the warden walks north";
    return;
  }
  if (key == 'j' || key == 's' || key == '2') {
    if (st.r + 1 >= sw_rows_v) {
      st.msg = "the ridge 's south edge -- no refuge further south";
      return;
    }
    ++st.r;
    st.msg = "the warden walks south";
    return;
  }
  if (key == 'x') { // seal / unseal the east pass at the cursor
    if (st.c + 1 >= sw_cols_v) {
      st.msg = "no east pass at the ridge 's east edge";
      return;
    }
    const uint32_t bit = uint32_t(1) << sw_h_id(st.r, st.c);
    st.seals ^= bit;
    st.msg = std::string("the east pass off refuge ") +
             std::to_string(unsigned(sw_node(st.r, st.c))) +
             (st.seals & bit ? " is SEALED" : " reopens");
    return;
  }
  if (key == 'c') { // seal / unseal the south pass at the cursor
    if (st.r + 1 >= sw_rows_v) {
      st.msg = "no south pass at the ridge 's south edge";
      return;
    }
    const uint32_t bit = uint32_t(1) << sw_v_id(st.r, st.c);
    st.seals ^= bit;
    st.msg = std::string("the south pass off refuge ") +
             std::to_string(unsigned(sw_node(st.r, st.c))) +
             (st.seals & bit ? " is SEALED" : " reopens");
    return;
  }
  // unknown keys are ignored ( no state , no flash )
}

/* ------------------------------------------------------------------ the
   render : 24 rows x 80 columns , recomputed per step */
inline void sw_render(const sw_state_t &st, std::string &out) {
  out.clear();
  out += "\x1b[2J\x1b[H";
  char buf[96];
  std::snprintf(buf, sizeof buf,
                "STORMWARD -- the ridgewatch pass desk -- tick %llu front %llu"
                "/%llu",
                (unsigned long long)st.tick, (unsigned long long)st.front,
                (unsigned long long)sw_front_cap_v);
  dlv_row(out, buf);
  dlv_row(out, "keys: hjkl walk  x east pass  c south pass  s siren  m clock"
               " overlay  r reset  q quit");
  dlv_row(out, std::string(" >> ") + st.msg.substr(0, 72));
  sw_view_t v;
  sw_recompute(st, v);
  const char pulse[4] = {'|', '/', '-', '\\'};
  for (uintlen_t r = 0; r < sw_rows_v; r++) {
    std::string line = "  ";
    for (uintlen_t c = 0; c < sw_cols_v; c++) {
      const uintlen_t node = sw_node(r, c);
      const bool flooded = v.level[node] < st.front;
      const bool garret = node == sw_garret_v;
      const bool storm = sw_is_west(node);
      line += char(r == st.r && c == st.c ? '[' : ' ');
      line += "0123456789AB"[node];
      line += st.overlay ? char(v.level[node] == sw_unreached_v
                                    ? 'x'
                                    : char('0' + int(v.level[node])))
                         : char(garret    ? '#'
                                : storm   ? 'S'
                                : flooded ? '~'
                                          : '.');
      line += char(r == st.r && c == st.c ? ']' : ' ');
      if (c + 1 < sw_cols_v) {
        const uint32_t bit = uint32_t(1) << sw_h_id(r, c);
        line += st.seals & bit ? 'x' : '-';
      }
    }
    dlv_row(out, line);
    if (r + 1 < sw_rows_v) {
      std::string vert = "  ";
      for (uintlen_t c = 0; c < sw_cols_v; c++) {
        const uint32_t bit = uint32_t(1) << sw_v_id(r, c);
        vert += st.seals & bit ? '.' : '|';
        vert += pulse[st.tick % 4];
        vert += "  ";
      }
      dlv_row(out, vert);
    }
  }
  dlv_row(out, "");
  char longbuf[160];
  std::snprintf(longbuf, sizeof longbuf,
                "the lantern room : flood clock L=%s at front %llu -- %s",
                v.level[sw_garret_v] == sw_unreached_v
                    ? "sealed off ( unreachable )"
                    : std::to_string(v.level[sw_garret_v]).c_str(),
                (unsigned long long)st.front,
                v.outcome == 'L'   ? "DROWNED -- the lantern room is lost"
                : v.outcome == 'W' ? "THE RIDGE HOLDS -- the storm is spent"
                                   : "still dry");
  dlv_row(out, longbuf);
  std::snprintf(buf, sizeof buf,
                "the DSU census : dry company %llu/12 , the garret is %s",
                (unsigned long long)v.dry_company,
                v.doomed ? "DOOMED -- the storm can still reach it"
                         : "SAVED -- sealed off from the west");
  dlv_row(out, buf);
  dlv_bar(out, "the storm front", st.front, sw_front_cap_v, '#');
  dlv_bar(out, "the seals", uintlen_t(__builtin_popcount(st.seals)),
          sw_passes_v, '=');
  dlv_row(out, "cells: S storm source  ~ flooded  . dry  # the garret  | -"
               " passes  x . sealed");
  dlv_row(out, sw_digest(st));
  while (std::ranges::count(out, '\n') < int(dlv_frame_rows_v))
    dlv_row(out, "");
}

} // namespace sw_detail

/* the app face : the closure 's captures ARE the state . */
inline tui_app_t make_stormward_app() noexcept {
  sw_detail::sw_state_t st{};
  sw_detail::sw_load(st);
  tui_app_t app{};
  app.step = [st](std::string &io) mutable {
    for (const char key : io)
      sw_detail::sw_apply_key(st, key);
    ++st.tick;
    if (!st.quit && st.tick % 5 == 0)
      sw_detail::sw_advance(st, st.msg); // the storm walks on its own
    sw_detail::sw_render(st, io);
    if (st.quit) {
      const std::string bye = "STORMWARD closed -- the ridge keeps its passes";
      io.replace(
          uintlen_t(7), 80,
          std::string(80, ' ').replace((80 - bye.size()) / 2, bye.size(), bye));
      return false;
    }
    return true;
  };
  return app;
}

/* ------------------------------------------------------------------ the
   suite : the pinned facts + the self-fuzz + the frame audit */
inline int run_stormward() {
  using namespace sw_detail;
  dlv_facts_t facts{"stormward"};
  const sw_state_t base = [] {
    sw_state_t st{};
    sw_load(st);
    return st;
  }();
  sw_view_t v;
  sw_recompute(base, v);

  facts.check_val("the baseline front sits at one ridge", base.front, 1);
  facts.check_val("the garret 's flood clock reads two passes",
                  v.level[sw_garret_v], 2);
  facts.check("the baseline garret is DOOMED ( an open west path )", v.doomed);
  facts.check_val("the baseline dry company is the whole ridge", v.dry_company,
                  12);
  facts.check("the baseline outcome is still 'p' ( playing )",
              v.outcome == 'p');
  facts.check("the baseline digest is pinned",
              sw_digest(base) ==
                  std::string("[S] c1,1 f1 s0 d1 g12 L2 o0 O p"));
  {
    /* the siren path : five sirens walk the front to six -- the garret
       ( level 2 ) drowns */
    sw_state_t st = base;
    for (uintlen_t i = 0; i < 5; i++)
      sw_advance(st, st.msg);
    sw_view_t vs;
    sw_recompute(st, vs);
    facts.check_val("five sirens spend the storm ( front six )", st.front, 6);
    facts.check("the garret drowns at front three and after",
                vs.outcome == 'L');
    facts.check("the drowned digest is pinned",
                sw_digest(st) ==
                    std::string("[S] c1,1 f6 s0 d1 g12 L2 o0 O L"));
  }
  {
    /* the seal play : seal the four middle passes -- the east column is
       cut off , the storm can NEVER reach the lantern room */
    sw_state_t st = base;
    for (uintlen_t r = 0; r < sw_rows_v; r++)
      st.seals |= uint32_t(1) << sw_h_id(r, 1); // the ( r,1 )-( r,2 ) passes
    sw_view_t vs;
    sw_recompute(st, vs);
    facts.check_val("four seals cut the east column ( dry company four )",
                    vs.dry_company, 4);
    facts.check("the sealed garret is SAVED ( no west path )", !vs.doomed);
    facts.check_val("the sealed flood clock is unreachable",
                    vs.level[sw_garret_v], sw_unreached_v);
    facts.check("the sealed digest is pinned",
                sw_digest(st) == std::string("[S] c1,1 f1 s4 d0 g4 Lx o0 O p"));
    for (uintlen_t i = 0; i < 5; i++)
      sw_advance(st, st.msg);
    sw_view_t vw;
    sw_recompute(st, vw);
    facts.check("THE RIDGE HOLDS at the spent storm", vw.outcome == 'W');
    facts.check("the winning digest is pinned",
                sw_digest(st) == std::string("[S] c1,1 f6 s4 d0 g4 Lx o0 O W"));
  }
  {
    /* one seal is not enough : the storm slips around */
    sw_state_t st = base;
    st.seals = uint32_t(1) << sw_h_id(0, 1); // only the north middle pass
    sw_view_t vo;
    sw_recompute(st, vo);
    facts.check("one middle seal still leaves a west path", vo.doomed);
    facts.check_val("the garret 's clock detours to three",
                    vo.level[sw_garret_v], 3);
  }

  /* the interactive gates */
  const char *why = "";
  {
    std::string fa{}, fb{}, fc{}, fd{};
    tui_app_t a = make_stormward_app();
    tui_app_t b = make_stormward_app();
    tui_app_t c = make_stormward_app();
    tui_app_t d = make_stormward_app();
    tui_host_t::run_scripted(a, "x", 2, fa);
    tui_host_t::run_scripted(b, "s", 2, fb);
    tui_host_t::run_scripted(c, "c", 2, fc);
    tui_host_t::run_scripted(d, "m", 2, fd);
    facts.check("script 'x' vs 's' answer different frame streams", fa != fb);
    facts.check("script 'x' vs 'c' answer different frame streams", fa != fc);
    facts.check("script 's' vs 'm' answer different frame streams", fb != fd);
    facts.check("script 'x' audits as 3 clean 24x80 frames",
                dlv_audit_frames(fa, 3, why));
    facts.check("'x' seals the east pass off refuge 4",
                dlv_last_digest(fa, "S") ==
                    std::string("[S] c1,1 f1 s1 d1 g12 L2 o0 O p"));
    facts.check("'s' walks the front one ridge ( refuge floods )",
                dlv_last_digest(fb, "S") ==
                    std::string("[S] c1,1 f2 s0 d1 g12 L2 o0 O p"));
    facts.check("'c' seals the south pass off refuge 4",
                dlv_last_digest(fc, "S") ==
                    std::string("[S] c1,1 f1 s1 d1 g12 L2 o0 O p"));
    facts.check("'m' flips the clock overlay alone",
                dlv_last_digest(fd, "S") ==
                    std::string("[S] c1,1 f1 s0 d1 g12 L2 o1 O p"));
  }
  {
    /* the played game : walk to ( 1,2 ) , seal the east column 's four
       passes , then ride five sirens -- THE RIDGE HOLDS on keys alone */
    std::string fr{};
    tui_app_t a = make_stormward_app();
    tui_host_t::run_scripted(a, "xkxjjxjxsssss", 3, fr);
    facts.check("the seal-and-ride game audits as 16 clean frames",
                dlv_audit_frames(fr, 16, why));
    facts.check("sealing the middle column and riding the storm WINS",
                dlv_last_digest(fr, "S") ==
                    std::string("[S] c3,1 f6 s4 d0 g4 Lx o0 O W"));
  }
  {
    /* the tick storm : five idle ticks walk the front on their own */
    std::string ft{};
    tui_app_t a = make_stormward_app();
    tui_host_t::run_scripted(a, "", 6, ft);
    facts.check("six idle ticks render six clean frames",
                dlv_audit_frames(ft, 6, why));
    facts.check("the storm walks one ridge on every fifth tick",
                dlv_last_digest(ft, "S") ==
                    std::string("[S] c1,1 f2 s0 d1 g12 L2 o0 O p"));
  }
  {
    std::string fz{};
    tui_app_t a = make_stormward_app();
    tui_host_t::run_scripted(a, "zyz", 1, fz);
    facts.check("unknown keys leave the state alone ( four ticks , no storm )",
                dlv_last_digest(fz, "S") ==
                    std::string("[S] c1,1 f1 s0 d1 g12 L2 o0 O p"));
  }
  {
    std::string fq{};
    tui_app_t a = make_stormward_app();
    const uintlen_t steps = tui_host_t::run_scripted(a, "q", 0, fq);
    facts.check("'q' quits on its own step ( steps == 0 )", steps == 0);
    facts.check("the quitting step streams no frame", fq.empty());
  }
  {
    std::string fe{};
    tui_app_t a = make_stormward_app();
    tui_host_t::run_scripted(a, "", 3, fe);
    facts.check("three idle ticks render three clean frames",
                dlv_audit_frames(fe, 3, why));
    facts.check("idle ticks keep the baseline digest",
                dlv_last_digest(fe, "S") ==
                    std::string("[S] c1,1 f1 s0 d1 g12 L2 o0 O p"));
  }
  {
    std::string frr{};
    tui_app_t a = make_stormward_app();
    tui_host_t::run_scripted(a, "xcsmsrljhr", 1, frr);
    facts.check("reset after a ten-key scramble answers the baseline",
                dlv_last_digest(frr, "S") ==
                    std::string("[S] c1,1 f1 s0 d1 g12 L2 o0 O p"));
  }
  {
    tui_app_t a = make_stormward_app();
    tui_host_t host{};
    std::string cap{};
    host.run_piped(a, "x", 4, cap);
    facts.check("the piped capture holds whole frames only",
                cap.size() % dlv_frame_bytes_v == 0);
    facts.check("the piped capture starts with the clear-screen escape",
                cap.compare(0, 7, "\x1b[2J\x1b[H") == 0);
    facts.check("the piped capture holds >= 3 frames",
                cap.size() / dlv_frame_bytes_v >= 3);
    {
      uintlen_t with_digest = 0;
      for (uintlen_t f = 0; f * dlv_frame_bytes_v < cap.size(); ++f)
        with_digest += uintlen_t(
            cap.substr(f * dlv_frame_bytes_v, dlv_frame_bytes_v).find("[S] ") !=
            std::string::npos);
      facts.check("every piped frame carries the census line",
                  with_digest == cap.size() / dlv_frame_bytes_v);
    }
  }

  /* the self-fuzz : random seals + fronts -- the DSU partition vs the
     brute flood fill , the flood clock vs the brute BFS , and whole
     random key scripts replayed app-vs-model */
  {
    dlv_fuzz_t fuzz;
    dlv_rng_t rng;
    const char pool[12] = {'h', 'j', 'k', 'l', 'x', 'c',
                           's', 'm', 'r', 'z', 'y', 'w'};
    for (uintlen_t trial = 0; trial < 320; ++trial) {
      sw_state_t st{};
      sw_load(st);
      st.r = rng.pick(sw_rows_v);
      st.c = rng.pick(sw_cols_v);
      st.seals = uint32_t(rng.next() & 0x1FFFFu);
      st.front = 1 + rng.pick(sw_front_cap_v);
      sw_view_t v2;
      sw_recompute(st, v2);
      /* the brute flood fill : the partition from a plain reachability
         sweep per refuge */
      const std::vector<std::vector<uintlen_t>> web = sw_web_of(st.seals);
      std::vector<uintlen_t> label(sw_refuges_v, uintlen_t(-1));
      uintlen_t next_label = 0;
      for (uintlen_t s = 0; s < sw_refuges_v; s++) {
        if (label[s] != uintlen_t(-1))
          continue;
        std::vector<uintlen_t> stack{s};
        label[s] = next_label;
        while (!stack.empty()) {
          const uintlen_t u = stack.back();
          stack.pop_back();
          for (const uintlen_t w : web[u])
            if (label[w] == uintlen_t(-1)) {
              label[w] = next_label;
              stack.push_back(w);
            }
        }
        ++next_label;
      }
      /* the DSU partition must equal the flood-fill partition */
      std::vector<uintlen_t> store(2 * sw_refuges_v, 0);
      disjoint_set_union_t<version_t{}, std::span<uintlen_t>> dsu{
          std::span<uintlen_t>(store)};
      dsu.init(sw_refuges_v);
      for (uintlen_t r = 0; r < sw_rows_v; r++)
        for (uintlen_t c = 0; c + 1 < sw_cols_v; c++)
          if (!(st.seals & (uint32_t(1) << sw_h_id(r, c))))
            dsu.find_and_unite_root(sw_node(r, c), sw_node(r, c + 1));
      for (uintlen_t r = 0; r + 1 < sw_rows_v; r++)
        for (uintlen_t c = 0; c < sw_cols_v; c++)
          if (!(st.seals & (uint32_t(1) << sw_v_id(r, c))))
            dsu.find_and_unite_root(sw_node(r, c), sw_node(r + 1, c));
      bool same_partition = true;
      for (uintlen_t a = 0; a < sw_refuges_v; a++)
        for (uintlen_t b = 0; b < sw_refuges_v; b++)
          same_partition =
              same_partition &&
              ((dsu.find_and_cache_root(a) == dsu.find_and_cache_root(b)) ==
               (label[a] == label[b]));
      fuzz.note(same_partition);
      /* the garret census vs the brute labels */
      {
        uintlen_t company = 0;
        for (uintlen_t i = 0; i < sw_refuges_v; i++)
          company += uintlen_t(label[i] == label[sw_garret_v]);
        bool doomed = false;
        for (uintlen_t r = 0; r < sw_rows_v; r++)
          doomed = doomed || label[sw_node(r, 0)] == label[sw_garret_v];
        fuzz.note(company == v2.dry_company && doomed == v2.doomed);
      }
      /* the flood clock vs a fresh brute BFS ( re-written plain ) */
      {
        std::vector<uintlen_t> lvl(sw_refuges_v, sw_unreached_v);
        std::vector<uintlen_t> qq{};
        for (uintlen_t r = 0; r < sw_rows_v; r++) {
          lvl[sw_node(r, 0)] = 0;
          qq.push_back(sw_node(r, 0));
        }
        for (uintlen_t head = 0; head < qq.size(); ++head) {
          const uintlen_t u = qq[head];
          for (const uintlen_t w : web[u])
            if (lvl[w] == sw_unreached_v) {
              lvl[w] = lvl[u] + 1;
              qq.push_back(w);
            }
        }
        bool same_clock = true;
        for (uintlen_t i = 0; i < sw_refuges_v; i++)
          same_clock = same_clock && lvl[i] == v2.level[i];
        fuzz.note(same_clock);
      }
      /* the outcome law */
      const bool garret_dry = v2.level[sw_garret_v] >= st.front;
      fuzz.note(v2.outcome ==
                (!garret_dry ? 'L' : (st.front >= sw_front_cap_v ? 'W' : 'p')));
      /* the app-vs-model replay */
      if ((trial & 3u) == 0u) {
        std::string script{};
        const uintlen_t len = uintlen_t(1 + rng.pick(18));
        for (uintlen_t i = 0; i < len; i++)
          script += pool[rng.pick(12)];
        tui_app_t app = make_stormward_app();
        std::string frames{};
        const uintlen_t steps =
            tui_host_t::run_scripted(app, script, 1, frames);
        sw_state_t m{};
        sw_load(m);
        for (uintlen_t i = 0; i < steps; i++) {
          if (i < script.size())
            sw_apply_key(m, script[i]);
          ++m.tick;
          if (!m.quit && m.tick % 5 == 0)
            sw_advance(m, m.msg);
        }
        fuzz.note(dlv_last_digest(frames, "S") == sw_digest(m));
        fuzz.note(frames.size() % dlv_frame_bytes_v == 0);
      }
    }
    fuzz.finish("stormward");
    facts.check("the self-fuzz closes with zero fails", !fuzz.fails);
  }

  return int(facts.finish());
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
run_test_graph_users_tui_live_comp_agent_d_usage_stormward(int argc,
                                                           char **argv) {
  (void)argc;
  (void)argv;
  return run_stormward();
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_TUI_LIVE_AGENT_D_STORMWARD_FILE_
