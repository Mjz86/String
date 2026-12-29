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
#ifndef MJZ_SRC_GRAPH_TEST_graph_users_tui_inter_agent_d_depdoc_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_users_tui_inter_agent_d_depdoc_FILE_
#include "../../../../../byte_str/formatting/format.hpp"
#include "../../../../toposort_acyclic.hpp"
#include "../../../tui_host.hpp"

// SYSTEMS-CONSOLE project 3 -- DEPDOC ( agent_d , the toposort family
// ) : the dependency doctor . a fleet of 12 services with a fixed
// prerequisite web ( DNS under DHCP/NTP under AUTH , a DB pair under
// QUEUE/WORKER , a METRICS<->ALERTS cycle that never resolves ) ; srv5
// ( DB-REPLICA ) starts DISABLED and starves the whole queue chain .
// every key toggles one service and the live graph rebuilds : a
// disabled service becomes a SELF-DEPENDENCY ( the one-edge trick --
// it blocks itself and everything that transitively needs it ) and
// the Kahn topological order + the parallel BOOT WAVES recompute from
// scratch over the live CSR on EVERY keypress : the bootable count ,
// the wave depth and the BLOCKED set ( the doctor 's complaint list )
// all move live under the keys . the app state rides the
// std::function 's captures ( cause : the keys ; effect : the frame ) .
namespace mjz::graph_ns::test_ns {
namespace depdoc_detail {

using namespace mjz;
using namespace mjz::graph_ns;
using namespace mjz::graph_ns::opt_ns;

inline constexpr uintlen_t depdoc_n = 12;
inline constexpr uintlen_t depdoc_frame_bytes = uintlen_t(7 + 24 * 81);

inline constexpr const char *const depdoc_name[depdoc_n] = {
    "DNS",   "DHCP",  "NTP", "AUTH",   "DB-PRIMARY", "DB-REPLICA",
    "QUEUE", "CACHE", "WEB", "WORKER", "METRICS",    "ALERTS"};

// pre[v] = the prerequisite list of service v ( u in pre[v] means
// "u before v" ). the METRICS<->ALERTS pair is the deliberate cycle .
inline constexpr const char *const depdoc_pre_desc[depdoc_n] = {
    "-",
    "DNS",
    "DNS",
    "DNS+DHCP",
    "DHCP",
    "DB-PRIMARY",
    "DB-REPLICA+AUTH",
    "AUTH",
    "CACHE+QUEUE",
    "QUEUE+DB-REPLICA",
    "ALERTS+WORKER",
    "METRICS"};

inline void depdoc_pre_of(uintlen_t v, std::vector<uintlen_t> &out) {
  out.clear();
  switch (v) {
  case 1:
    out.push_back(0);
    break;
  case 2:
    out.push_back(0);
    break;
  case 3:
    out.push_back(0);
    out.push_back(1);
    break;
  case 4:
    out.push_back(1);
    break;
  case 5:
    out.push_back(4);
    break;
  case 6:
    out.push_back(5);
    out.push_back(3);
    break;
  case 7:
    out.push_back(3);
    break;
  case 8:
    out.push_back(7);
    out.push_back(6);
    break;
  case 9:
    out.push_back(6);
    out.push_back(5);
    break;
  case 10:
    out.push_back(11);
    out.push_back(9);
    break;
  case 11:
    out.push_back(10);
    break;
  default:
    break;
  }
}

inline void depdoc_pad(const std::string &line, std::string &out) noexcept {
  const std::string fixed = line.substr(0, 80);
  out += fixed;
  if (fixed.size() < 80)
    out.append(80 - fixed.size(), ' ');
  out += '\n';
}

template <class StrT>
inline std::string depdoc_std_str(const StrT &s) noexcept {
  return std::string(s.data(), s.data() + s.length());
}

struct depdoc_state_t {
  std::array<unsigned char, depdoc_n> on{};
  bool wave_view{}; // false = boot index , true = wave number
  bool detail{};    // the blocked-complaint detail line
  bool quit{};
  uintlen_t tick{};
  std::string msg{"srv5 ( DB-REPLICA ) is disabled -- the queue chain "
                  "starves"};
};

inline void depdoc_load(depdoc_state_t &st) noexcept {
  st.on.fill(1);
  st.on[5] = 0; // DB-REPLICA starts disabled
  st.wave_view = false;
  st.detail = false;
  st.quit = false;
  st.tick = 0;
  st.msg = "srv5 ( DB-REPLICA ) is disabled -- the queue chain starves";
}

// the live rows : every prerequisite edge always rides ( pre -> dep )
// and every DISABLED service gains a self-loop -- the one-edge block
inline void depdoc_build_rows(const std::array<unsigned char, depdoc_n> &on,
                              std::vector<std::vector<uintlen_t>> &rows) {
  rows.assign(depdoc_n, {});
  for (uintlen_t v = 0; v < depdoc_n; ++v) {
    std::vector<uintlen_t> pre;
    depdoc_pre_of(v, pre);
    for (const uintlen_t u : pre)
      rows[u].push_back(v);
  }
  for (uintlen_t u = 0; u < depdoc_n; ++u)
    if (!on[u])
      rows[u].push_back(u); // the self-dependency of a disabled service
}

// the live recompute : the Kahn order + the parallel waves over the
// live rows -- pure function of the state , no mutation .
struct depdoc_view_t {
  uintlen_t ordered{};
  uintlen_t waves{};
  uintlen_t blocked{};
  std::array<uintlen_t, depdoc_n> pos{};  // boot index , none = -1
  std::array<uintlen_t, depdoc_n> wave{}; // wave number , none = -1
  std::vector<uintlen_t> order{};
};

inline void depdoc_recompute(const depdoc_state_t &st,
                             depdoc_view_t &v) noexcept {
  v = depdoc_view_t{};
  std::vector<std::vector<uintlen_t>> rows;
  depdoc_build_rows(st.on, rows);
  const traversal_result_t<> g = make_basic_forest(rows);
  const auto sort_pair = calculate_acyclic_graph_topological_sort_components(g);
  v.order = sort_pair.first;
  v.waves = sort_pair.second;
  for (uintlen_t u = 0; u < depdoc_n; ++u) {
    v.pos[u] = uintlen_t(-1);
    v.wave[u] = uintlen_t(-1);
  }
  for (uintlen_t i = 0; i < v.order.size() && i < depdoc_n; ++i) {
    const uintlen_t u = v.order[i];
    if (u >= depdoc_n)
      continue; // the tail padding rides -1
    v.pos[u] = i;
    ++v.ordered;
  }
  v.blocked = depdoc_n - v.ordered;
  const traversal_result_t<> waves =
      calculate_acyclic_graph_topological_sort_waves(g);
  const uintlen_t count = waves.node_count();
  for (uintlen_t k = 0; k < count; ++k) {
    const auto row = waves.get_row_of(k);
    for (const uintlen_t w : row)
      if (w < depdoc_n)
        v.wave[w] = k;
  }
}

inline std::string depdoc_digest(const depdoc_state_t &st,
                                 const depdoc_view_t &v) noexcept {
  uintlen_t mask = 0;
  for (uintlen_t u = 0; u < depdoc_n; ++u)
    mask |= uintlen_t(st.on[u]) << u;
  std::string out = "[D] e";
  out += std::to_string(unsigned(mask));
  out += " o";
  out += std::to_string(unsigned(v.ordered));
  out += " w";
  out += std::to_string(unsigned(v.waves));
  out += " b";
  out += std::to_string(unsigned(v.blocked));
  out += " v";
  out += std::to_string(unsigned(st.wave_view ? 1u : 0u));
  out += " x";
  out += std::to_string(unsigned(st.detail ? 1u : 0u));
  return out;
}

inline void depdoc_apply_key(depdoc_state_t &st, char key) noexcept {
  if (st.quit)
    return;
  if (key == 'q') {
    st.quit = true;
    return;
  }
  if (key == 'r') {
    depdoc_load(st);
    st.msg = "the fleet resets -- srv5 disabled again";
    return;
  }
  if (key == 'w') {
    st.wave_view = !st.wave_view;
    st.msg = st.wave_view ? "wave view -- the parallel boot waves"
                          : "boot view -- the linear boot order";
    return;
  }
  if (key == 'x') {
    st.detail = !st.detail;
    st.msg = st.detail ? "complaint detail on -- the blocked list"
                       : "complaint detail off";
    return;
  }
  uintlen_t idx = uintlen_t(-1);
  if (key >= '0' && key <= '9')
    idx = uintlen_t(key - '0');
  else if (key == 'a')
    idx = 10;
  else if (key == 'b')
    idx = 11;
  if (idx >= depdoc_n)
    return; // unknown keys are ignored ( no state , no flash )
  st.on[idx] = static_cast<unsigned char>(st.on[idx] ? 0 : 1);
  st.msg = std::string("srv") +
           char(idx < 10 ? char('0' + idx) : char('a' + idx - 10)) + " ( " +
           depdoc_name[idx] + " ) " +
           (st.on[idx] ? "returns to the fleet" : "leaves the fleet");
}

inline uintlen_t strlenSafe(const char *s) noexcept {
  uintlen_t n = 0;
  while (s[n])
    ++n;
  return n;
}

inline void depdoc_render(const depdoc_state_t &st, std::string &out) noexcept {
  out.clear();
  out += "\x1b[2J\x1b[H";
  const char pulse[4] = {'|', '/', '-', '\\'};
  std::string title = "DEPDOC -- dependency doctor ";
  title += pulse[st.tick % 4];
  depdoc_pad(std::string(80, ' ').replace((80 - title.size()) / 2, title.size(),
                                          title),
             out);
  depdoc_pad(" keys: 0-9ab toggle services  w=boot/wave view  x=blocked"
             " detail  r=reset  q=quit",
             out);
  depdoc_view_t v;
  depdoc_recompute(st, v);
  std::string hud = depdoc_std_str(mjz::bstr_ns::format_ns::format(
      mjz::bstr_ns::format_ns::fmt_litteral_ns::operator_fmt<
          version_t{},
          " bootable {}/12   boot waves {}   blocked {}   view {}">(),
      unsigned(v.ordered), unsigned(v.waves), unsigned(v.blocked),
      unsigned(st.wave_view ? 1u : 0u)));
  depdoc_pad(hud, out);
  depdoc_pad(std::string(" >> ") + st.msg.substr(0, 72), out);
  for (uintlen_t u = 0; u < depdoc_n; ++u) {
    std::string line = " ";
    line += char(u < 10 ? '0' + u : 'a' + u - 10);
    line += " srv";
    line += char(u < 10 ? '0' + u : 'a' + u - 10);
    line += " ";
    line += depdoc_name[u];
    const uintlen_t nlen = strlenSafe(depdoc_name[u]);
    line.append(nlen < 13 ? 13 - nlen : 1, ' ');
    line += st.on[u] ? "[on ] " : "[OFF] ";
    if (v.pos[u] != uintlen_t(-1)) {
      line += st.wave_view ? "wave " : "boot#";
      if (st.wave_view) {
        line += char('0' + v.wave[u]);
      } else {
        line += char(v.pos[u] < 10   ? '0' + v.pos[u]
                     : v.pos[u] < 36 ? 'a' + v.pos[u] - 10
                                     : 'z');
      }
      line += "  ";
      line += depdoc_pre_desc[u];
    } else {
      line += "!! blocked (";
      line += st.on[u] ? "starved or cyclic" : "disabled";
      line += ")";
    }
    depdoc_pad(line, out);
  }
  if (st.detail) {
    std::string complaints = " complaints:";
    for (uintlen_t u = 0; u < depdoc_n; ++u)
      if (v.pos[u] == uintlen_t(-1)) {
        complaints += " srv";
        complaints += char(u < 10 ? '0' + u : 'a' + u - 10);
      }
    depdoc_pad(complaints, out);
  } else {
    depdoc_pad("", out);
  }
  depdoc_pad(" " + depdoc_digest(st, v), out);
  depdoc_pad(" legend: on/OFF the fleet mask  boot# the linear order  wave"
             " the parallel wave  !! blocked",
             out);
  while (out.size() < depdoc_frame_bytes)
    depdoc_pad("", out);
  out.resize(depdoc_frame_bytes);
}

} // namespace depdoc_detail

// the app face : the closure 's captures ARE the state .
inline tui_app_t make_depdoc_app() noexcept {
  depdoc_detail::depdoc_state_t st{};
  depdoc_detail::depdoc_load(st);
  tui_app_t app{};
  app.step = [st](std::string &io) mutable {
    for (const char key : io)
      depdoc_detail::depdoc_apply_key(st, key);
    ++st.tick;
    depdoc_detail::depdoc_render(st, io);
    if (st.quit) {
      const std::string bye_title =
          "DEPDOC closed -- the fleet reboots without you";
      const std::string bye_line = std::string(80, ' ').replace(
          (80 - bye_title.size()) / 2, bye_title.size(), bye_title);
      io.replace(uintlen_t(7), 80, bye_line);
      return false;
    }
    return true;
  };
  return app;
}

namespace depdoc_detail {

inline bool depdoc_audit_frames(const std::string &frames,
                                uintlen_t expect_count, const char *&why) {
  why = "";
  if (frames.size() % depdoc_frame_bytes != 0) {
    why = "frame stream is not a whole number of 1951-byte frames";
    return false;
  }
  const uintlen_t count = frames.size() / depdoc_frame_bytes;
  if (count != expect_count) {
    why = "frame count mismatch";
    return false;
  }
  for (uintlen_t frame = 0; frame < count; ++frame) {
    const std::string one = frames.substr(uintlen_t(frame) * depdoc_frame_bytes,
                                          depdoc_frame_bytes);
    if (one.compare(0, 7, "\x1b[2J\x1b[H") != 0) {
      why = "a frame misses the clear-screen prefix";
      return false;
    }
    for (uintlen_t pass = 7; pass < one.size(); ++pass) {
      const uintlen_t byte = uintlen_t(static_cast<unsigned char>(one[pass]));
      if (byte == 0x1bu) {
        why = "a stray escape sequence inside a frame";
        return false;
      }
      if (byte < 0x20u && byte != uintlen_t('\n')) {
        why = "a control byte inside a frame";
        return false;
      }
    }
    for (uintlen_t row = 0; row < 24; ++row)
      if (one[uintlen_t(7) + row * 81 + 80] != '\n') {
        why = "a line is not exactly 80 visible columns";
        return false;
      }
  }
  return true;
}

inline std::string depdoc_last_digest(const std::string &frames) {
  if (frames.size() < depdoc_frame_bytes)
    return "";
  const std::string last =
      frames.substr(frames.size() - depdoc_frame_bytes, depdoc_frame_bytes);
  const uintlen_t hit = last.find("[D] ");
  if (hit == std::string::npos)
    return "";
  const uintlen_t end = last.find('\n', hit);
  std::string out = last.substr(hit, end - hit);
  while (!out.empty() && out.back() == ' ')
    out.pop_back();
  return out;
}

inline uint64_t depdoc_next(uint64_t &state) noexcept {
  constexpr uint64_t mul = 6364136223846793005ULL;
  constexpr uint64_t add = 1442695040888963407ULL;
  state = state * mul + add;
  uint64_t z = state;
  z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
  z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
  z = z ^ (z >> 31);
  return z;
}

// ---------------------------------------------------------------------
// the independent oracle : a hand-rolled smallest-first Kahn peel over
// its OWN rows copy -- the ordered set , the level/wave of every node
// and the blocked set , no shared code with the lib kernels .
struct depdoc_oracle_t {
  uintlen_t ordered{};
  uintlen_t waves{};
  std::array<uintlen_t, depdoc_n> level{};

  void run(const std::array<unsigned char, depdoc_n> &on) {
    std::vector<std::vector<uintlen_t>> rows(depdoc_n);
    for (uintlen_t v = 0; v < depdoc_n; ++v) {
      std::vector<uintlen_t> pre;
      depdoc_pre_of(v, pre);
      for (const uintlen_t u : pre)
        rows[u].push_back(v);
    }
    for (uintlen_t u = 0; u < depdoc_n; ++u)
      if (!on[u])
        rows[u].push_back(u);
    std::vector<uintlen_t> indeg(depdoc_n, 0);
    for (uintlen_t u = 0; u < depdoc_n; ++u)
      for (const uintlen_t w : rows[u])
        ++indeg[w];
    std::vector<uintlen_t> ready;
    for (uintlen_t u = 0; u < depdoc_n; ++u) {
      level[u] = uintlen_t(-1);
      if (indeg[u] == 0)
        ready.push_back(u);
    }
    ordered = 0;
    waves = 0;
    uintlen_t lv = 0;
    while (!ready.empty()) {
      std::vector<uintlen_t> next;
      for (const uintlen_t u : ready) {
        level[u] = lv;
        ++ordered;
        for (const uintlen_t w : rows[u])
          if (--indeg[w] == 0)
            next.push_back(w);
      }
      std::sort(next.begin(), next.end());
      ready = next;
      ++lv;
    }
    waves = lv;
  }
};

} // namespace depdoc_detail

// >= 20 deterministic facts : the toposort computations AND the
// input-driven transitions .
inline bool run_depdoc_facts() noexcept {
  using namespace depdoc_detail;
  uintlen_t passed = 0;
  uintlen_t total = 0;
  const char *why = "";
  auto check = [&](const char *desc, bool ok) {
    ++total;
    if (ok)
      ++passed;
    else
      std::printf("depdoc fact FAILED: %s\n", desc);
    return ok;
  };
  depdoc_state_t st{};
  depdoc_load(st);
  depdoc_view_t v;
  depdoc_recompute(st, v);
  depdoc_oracle_t orc{};
  orc.run(st.on);
  // F01..F03 the baseline : the lib order/waves agree with the Kahn
  // oracle and the pinned board ( srv5 disabled starves 6 services )
  check("baseline ordered == oracle", v.ordered == orc.ordered);
  check("baseline ordered is the pinned 6", v.ordered == 6);
  check("baseline waves == oracle", v.waves == orc.waves);
  check("baseline waves is the pinned 4", v.waves == 4);
  check("baseline blocked is the pinned 6", v.blocked == 6);
  // F04 the blocked set is exactly srv5,6,8,9,10,11
  {
    bool blk = true;
    for (uintlen_t u = 0; u < depdoc_n; ++u) {
      const bool want =
          (u == 5 || u == 6 || u == 8 || u == 9 || u == 10 || u == 11);
      blk =
          blk && (want ? v.pos[u] == uintlen_t(-1) : v.pos[u] != uintlen_t(-1));
    }
    check("the blocked set is { srv5, srv6, srv8, srv9, srv10, srv11 }", blk);
  }
  // F05 the lib order is a valid topological order
  {
    bool valid = v.order.size() == depdoc_n;
    for (uintlen_t i = 0; i < depdoc_n; ++i) {
      const uintlen_t u = v.order[i];
      if (u >= depdoc_n)
        continue;
      std::vector<uintlen_t> pre;
      depdoc_pre_of(u, pre);
      for (const uintlen_t p : pre)
        if (v.pos[p] != uintlen_t(-1))
          valid = valid && v.pos[p] < i;
        else
          valid = false; // an ordered node with a blocked prereq is a
                         // kernel bug
    }
    check("the lib order is a valid topological order", valid);
  }
  // F06 every ordered node 's wave equals the oracle level
  {
    bool lv = true;
    for (uintlen_t u = 0; u < depdoc_n; ++u)
      lv = lv && v.wave[u] == orc.level[u];
    check("the lib waves match the oracle levels per node", lv);
  }
  // F07 the pinned baseline digest
  check("the baseline digest is pinned",
        depdoc_digest(st, v) == std::string("[D] e4063 o6 w4 b6 v0 x0"));
  // F08..F10 three scripted runs whose final frames differ
  {
    std::string fa{}, fb{}, fc{};
    tui_app_t a = make_depdoc_app();
    tui_app_t b = make_depdoc_app();
    tui_app_t c = make_depdoc_app();
    tui_host_t::run_scripted(a, "5", 2, fa);
    tui_host_t::run_scripted(b, "4", 2, fb);
    tui_host_t::run_scripted(c, "5w", 2, fc);
    check("script '5' vs '4' answer different frame streams", fa != fb);
    check("script '5' vs '5w' answer different frame streams", fa != fc);
    check("script '4' vs '5w' answer different frame streams", fb != fc);
    check("script '5' audits as 3 clean 24x80 frames",
          depdoc_audit_frames(fa, 3, why));
    // F11 srv5 returns : only the METRICS<->ALERTS cycle stays blocked
    check("srv5 returns : 10 bootable , 6 waves , 2 blocked",
          depdoc_last_digest(fa) == std::string("[D] e4095 o10 w6 b2 v0 x0"));
    // F12 srv4 ( DB-PRIMARY ) leaves : the replica chain starves
    check("srv4 leaves : 5 bootable , 7 blocked",
          depdoc_last_digest(fb) == std::string("[D] e4047 o5 w4 b7 v0 x0"));
    // F13 the wave view flips the digest bit
    check("the wave view flips the digest 's v-bit",
          depdoc_last_digest(fc) == std::string("[D] e4095 o10 w6 b2 v1 x0"));
  }
  // F14 the whole-fleet board : the cycle is the only complaint
  {
    depdoc_state_t s2{};
    depdoc_load(s2);
    s2.on.fill(1);
    depdoc_view_t v2;
    depdoc_recompute(s2, v2);
    depdoc_oracle_t o2{};
    o2.run(s2.on);
    check("whole fleet : 10 bootable , 2 blocked ( the cycle )",
          v2.ordered == 10 && v2.blocked == 2);
    check("whole fleet : the blocked pair is srv10+srv11",
          v2.pos[10] == uintlen_t(-1) && v2.pos[11] == uintlen_t(-1) &&
              v2.pos[9] != uintlen_t(-1));
    check("whole fleet : the oracle agrees ( 10 ordered , 6 waves )",
          o2.ordered == 10 && v2.waves == o2.waves);
    // srv11 's blocked state does not leak into srv9 's order slot
    check("whole fleet : WORKER ( srv9 ) boots in wave 5", v2.wave[9] == 5);
  }
  // F15 no services at all : nothing boots , zero waves
  {
    depdoc_state_t s3{};
    depdoc_load(s3);
    s3.on.fill(0);
    depdoc_view_t v3;
    depdoc_recompute(s3, v3);
    check("empty fleet : 0 bootable , 12 blocked , 0 waves",
          v3.ordered == 0 && v3.blocked == 12 && v3.waves == 0);
  }
  // F16 DNS leaves : everything above it starves
  {
    depdoc_state_t s4{};
    depdoc_load(s4);
    s4.on[0] = 0;
    depdoc_view_t v4;
    depdoc_recompute(s4, v4);
    check("DNS leaves : nothing boots", v4.ordered == 0);
    check("DNS leaves : the whole fleet is blocked", v4.blocked == 12);
  }
  // F17..F19 toggling a service twice is the identity
  {
    std::string f1{}, f2{};
    tui_app_t a = make_depdoc_app();
    tui_app_t b = make_depdoc_app();
    tui_host_t::run_scripted(a, "6", 1, f1);
    tui_host_t::run_scripted(b, "66", 1, f2);
    check("double-toggle answers the baseline digest",
          depdoc_last_digest(f2) == std::string("[D] e4063 o6 w4 b6 v0 x0"));
    check("single '6' differs from double '66'",
          f1 != f2 || depdoc_last_digest(f1) != depdoc_last_digest(f2));
  }
  // F20 unknown keys change nothing
  {
    std::string fz{};
    tui_app_t a = make_depdoc_app();
    tui_host_t::run_scripted(a, "zyz", 1, fz);
    check("unknown keys leave the state alone",
          depdoc_last_digest(fz) == std::string("[D] e4063 o6 w4 b6 v0 x0"));
  }
  // F21 reset after a scramble
  {
    std::string fr{};
    tui_app_t a = make_depdoc_app();
    tui_host_t::run_scripted(a, "0123456789abwxr", 2, fr);
    check("reset after a scramble answers the baseline digest",
          depdoc_last_digest(fr) == std::string("[D] e4063 o6 w4 b6 v0 x0"));
  }
  // F22 'q' quits on its own step
  {
    std::string fq{};
    tui_app_t a = make_depdoc_app();
    const uintlen_t steps = tui_host_t::run_scripted(a, "q", 0, fq);
    check("'q' quits on its own step ( steps == 0 )", steps == 0);
    check("the quitting step streams no frame", fq.empty());
  }
  // F23..F28 the piped face : the end-to-end audit path , script '6w'
  {
    tui_app_t a = make_depdoc_app();
    tui_host_t host{};
    std::string cap{};
    const uintlen_t steps = host.run_piped(a, "5w", 2, cap);
    check("the piped face takes >= 4 steps", steps >= 4);
    check("the piped capture holds whole frames only",
          cap.size() % depdoc_frame_bytes == 0);
    check("the piped capture holds >= 3 frames",
          cap.size() / depdoc_frame_bytes >= 3);
    check("the piped capture starts with the clear-screen escape",
          cap.compare(0, 7, "\x1b[2J\x1b[H") == 0);
    check("the piped capture ends with the '5w' digest",
          cap.size() >= depdoc_frame_bytes &&
              depdoc_last_digest(cap) ==
                  std::string("[D] e4095 o10 w6 b2 v1 x0"));
  }
  // F29 idle ticks still render
  {
    std::string fe{};
    tui_app_t a = make_depdoc_app();
    tui_host_t::run_scripted(a, "", 3, fe);
    check("three idle ticks render three clean frames",
          depdoc_audit_frames(fe, 3, why));
  }
  // F30..F31 the complaint detail flips the digest bit and the
  // blocked rows carry the '!!' marks
  {
    std::string fx{};
    tui_app_t a = make_depdoc_app();
    tui_host_t::run_scripted(a, "x", 1, fx);
    check("the complaint detail flips the digest 's x-bit",
          depdoc_last_digest(fx) == std::string("[D] e4063 o6 w4 b6 v0 x1"));
    const bool marks = fx.find("!! blocked") != std::string::npos;
    check("the blocked rows carry the '!!' marks", marks);
  }
  std::printf("depdoc facts: %zu/%zu passed\n", size_t(passed), size_t(total));
  return passed == total;
}

// >= 1000 deterministic seeded checks : the lib toposort faces vs the
// hand-rolled Kahn oracle over random fleet masks , plus whole random
// key scripts replayed app-vs-model .
inline int run_depdoc_selffuzz(uint64_t iters, uint64_t seed) noexcept {
  using namespace depdoc_detail;
  uint64_t state = seed ? seed : 0x9e3779b97f4a7c15ULL;
  uintlen_t checks = 0;
  uintlen_t fails = 0;
  const uintlen_t rounds = iters ? uintlen_t(iters) : 1000;
  for (uintlen_t round = 0; round < rounds; ++round) {
    depdoc_state_t st{};
    depdoc_load(st);
    const uintlen_t flips = uintlen_t(1 + depdoc_next(state) % 12u);
    for (uintlen_t i = 0; i < flips; ++i)
      st.on[depdoc_next(state) % depdoc_n] =
          static_cast<unsigned char>(depdoc_next(state) & 1u);
    depdoc_view_t v;
    depdoc_recompute(st, v);
    depdoc_oracle_t orc{};
    orc.run(st.on);
    if (v.ordered != orc.ordered || v.blocked != depdoc_n - orc.ordered) {
      ++fails;
      if (fails <= 3)
        std::printf("depdoc fuzz: ordered mismatch %zu vs %zu\n",
                    size_t(v.ordered), size_t(orc.ordered));
    }
    ++checks;
    if (v.waves != orc.waves) {
      ++fails;
      if (fails <= 3)
        std::printf("depdoc fuzz: wave mismatch %zu vs %zu\n", size_t(v.waves),
                    size_t(orc.waves));
    }
    ++checks;
    bool levels = true;
    for (uintlen_t u = 0; u < depdoc_n; ++u)
      levels = levels && v.wave[u] == orc.level[u];
    if (!levels) {
      ++fails;
      if (fails <= 3)
        std::printf("depdoc fuzz: per-node wave mismatch\n");
    }
    ++checks;
    // the lib order is always a valid topological order of the
    // bootable set
    bool valid = v.order.size() == depdoc_n;
    for (uintlen_t i = 0; i < depdoc_n; ++i) {
      const uintlen_t u = v.order[i];
      if (u >= depdoc_n)
        continue;
      std::vector<uintlen_t> pre;
      depdoc_pre_of(u, pre);
      for (const uintlen_t p : pre)
        valid = valid && v.pos[p] != uintlen_t(-1) && v.pos[p] < i;
    }
    if (!valid) {
      ++fails;
      if (fails <= 3)
        std::printf("depdoc fuzz: the lib order is not a valid topo "
                    "order\n");
    }
    ++checks;
    // every other round : a random key script , the app vs the model
    if ((round & 1u) == 0u) {
      std::string script{};
      const uintlen_t len = uintlen_t(1 + depdoc_next(state) % 24u);
      static const char pool[17] = {'0', '1', '2', '3', '4', '5', '6', '7', '8',
                                    '9', 'a', 'b', 'w', 'x', 'r', 'z', ' '};
      for (uintlen_t i = 0; i < len; ++i)
        script += pool[depdoc_next(state) % 17u];
      tui_app_t app = make_depdoc_app();
      std::string frames{};
      tui_host_t::run_scripted(app, script, 1, frames);
      // the model : its own key rules over its own mask
      std::array<unsigned char, depdoc_n> on{};
      on.fill(1);
      on[5] = 0;
      bool wv = false;
      bool dt = false;
      for (const char k : script) {
        if (k == 'r') {
          on.fill(1);
          on[5] = 0;
          wv = false;
          dt = false;
        } else if (k == 'w') {
          wv = !wv;
        } else if (k == 'x') {
          dt = !dt;
        } else {
          uintlen_t idx = uintlen_t(-1);
          if (k >= '0' && k <= '9')
            idx = uintlen_t(k - '0');
          else if (k == 'a')
            idx = 10;
          else if (k == 'b')
            idx = 11;
          if (idx < depdoc_n)
            on[idx] = static_cast<unsigned char>(on[idx] ? 0 : 1);
        }
      }
      depdoc_oracle_t mo{};
      mo.run(on);
      uintlen_t mask = 0;
      for (uintlen_t u = 0; u < depdoc_n; ++u)
        mask |= uintlen_t(on[u]) << u;
      std::string want = "[D] e";
      want += std::to_string(unsigned(mask));
      want += " o";
      want += std::to_string(unsigned(mo.ordered));
      want += " w";
      want += std::to_string(unsigned(mo.waves));
      want += " b";
      want += std::to_string(unsigned(depdoc_n - mo.ordered));
      want += " v";
      want += std::to_string(unsigned(wv ? 1u : 0u));
      want += " x";
      want += std::to_string(unsigned(dt ? 1u : 0u));
      const std::string app_digest = depdoc_last_digest(frames);
      if (app_digest != want) {
        ++fails;
        if (fails <= 3)
          std::printf("depdoc fuzz: script replay mismatch\n  app   %s\n"
                      "  model %s\n",
                      app_digest.c_str(), want.c_str());
      }
      ++checks;
      if (frames.size() % depdoc_frame_bytes != 0) {
        ++fails;
        if (fails <= 3)
          std::printf("depdoc fuzz: replay frames not whole\n");
      }
      ++checks;
    }
  }
  std::printf("depdoc selffuzz: %zu checks, %zu failed\n", size_t(checks),
              size_t(fails));
  return fails ? 1 : 0;
}

} // namespace mjz::graph_ns::test_ns

// ------------------------------------------------------------------
// THE NORMALIZED MAIN ( the author 's 1b49d0d ask ) : int
// run_{RELATIVE_TO_GRAPH_FILENAME}(argc,argv) with _ being / -- the
// cmake wrapper ( the generated tus/<slug>.cpp ) calls this face over
// this program 's own run entry ( the historical spelling stays ) .
// ------------------------------------------------------------------
namespace mjz::graph_ns::test_ns {
inline int run_test_graph_users_tui_inter_agent_d_usage_depdoc(int argc,
                                                               char **argv) {
  (void)argc;
  (void)argv;
  // ( 0 , 0 ) = the entry 's own defaults ( the rounds count + the golden seed
  // ) .
  return run_depdoc_selffuzz(0, 0);
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_GRAPH_TEST_graph_users_tui_inter_agent_d_depdoc_FILE_
