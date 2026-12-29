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
#ifndef MJZ_SRC_GRAPH_TEST_graph_users_tui_inter_agent_d_linkops_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_users_tui_inter_agent_d_linkops_FILE_
#include "../../../../../byte_str/formatting/format.hpp"
#include "../../../../opt/cut.hpp"
#include "../../../tui_host.hpp"

// SYSTEMS-CONSOLE project 1 -- LINKOPS ( agent_d , the cut family ) :
// the network operations console . the NOC runs an 8-router backbone ;
// every key opens or closes one candidate trunk ( 12 links , each a
// capacity ) and the WHOLE cut structure re-answers live : the Stoer-
// Wagner global minimum cut ( the mesh 's weakest split -- how few
// capacity units take the whole network apart ) and the Gomory-Hu
// tree ( the all-pairs cut sketch , queried hub-vs-DR ) recompute
// from scratch over the live symmetric CSR on EVERY keypress . the
// cheapest split paints the router row ( A/B sides ) and the overlay
// stars the crossing trunks . the app state rides the std::function
// 's captures ( cause : the keys ; effect : the frame ) .
namespace mjz::graph_ns::test_ns {
namespace linkops_detail {

using namespace mjz;
using namespace mjz::graph_ns;
using namespace mjz::graph_ns::opt_ns;

inline constexpr uintlen_t linkops_n = 8;
inline constexpr uintlen_t linkops_links = 12;
inline constexpr uintlen_t linkops_hub = 0;
inline constexpr uintlen_t linkops_dr = 7;
inline constexpr uintlen_t linkops_frame_bytes = uintlen_t(7 + 24 * 81);

struct linkops_link_t {
  uintlen_t a;
  uintlen_t b;
  uintlen_t cap;
};
// the backbone 's candidate trunks : R0 = the NOC hub , R7 = the DR
// site , capacities 2..8 Gbps . L8 ( R5-R7 ) and L9 ( R6-R7 ) are the
// DR tail , L10 ( R2-R5 ) the cheap detour , L11 ( R0-R6 ) the
// northern shortcut .
inline constexpr linkops_link_t linkops_link[linkops_links] = {
    {0, 1, 7}, {0, 2, 5}, {1, 3, 6}, {2, 3, 4}, {3, 4, 3}, {1, 4, 5},
    {4, 5, 6}, {3, 6, 4}, {5, 7, 5}, {6, 7, 3}, {2, 5, 2}, {0, 6, 4}};

inline uintlen_t linkops_link_index(uintlen_t u, uintlen_t v) noexcept {
  for (uintlen_t k = 0; k < linkops_links; ++k)
    if ((linkops_link[k].a == u && linkops_link[k].b == v) ||
        (linkops_link[k].a == v && linkops_link[k].b == u))
      return k;
  return uintlen_t(-1);
}

inline void linkops_pad(const std::string &line, std::string &out) noexcept {
  const std::string fixed = line.substr(0, 80);
  out += fixed;
  if (fixed.size() < 80)
    out.append(80 - fixed.size(), ' ');
  out += '\n';
}

template <class StrT>
inline std::string linkops_std_str(const StrT &s) noexcept {
  return std::string(s.data(), s.data() + s.length());
}

struct linkops_state_t {
  std::array<unsigned char, linkops_links> open{};
  bool overlay{};
  bool quit{};
  uintlen_t tick{};
  std::string msg{"backbone nominal -- 12 trunks live"};
};

inline void linkops_load(linkops_state_t &st) noexcept {
  st.open.fill(1);
  st.overlay = false;
  st.quit = false;
  st.tick = 0;
  st.msg = "backbone nominal -- 12 trunks live";
}

// the live recompute : a fresh symmetric CSR over the open trunks ,
// then the Stoer-Wagner global cut + the Gomory-Hu tree , every step .
struct linkops_view_t {
  uintlen_t open_count{};
  uintlen_t min_cut{};
  uintlen_t hubdr{};
  uintlen_t cross_count{};
  std::array<char, linkops_n> side{};
  std::array<uintlen_t, linkops_n> deg{};
  bool connected{};
};

inline void linkops_recompute(const linkops_state_t &st,
                              linkops_view_t &v) noexcept {
  v = linkops_view_t{};
  std::vector<std::vector<uintlen_t>> rows(linkops_n);
  for (uintlen_t k = 0; k < linkops_links; ++k) {
    if (!st.open[k])
      continue;
    ++v.open_count;
    rows[linkops_link[k].a].push_back(linkops_link[k].b);
    rows[linkops_link[k].b].push_back(linkops_link[k].a);
    ++v.deg[linkops_link[k].a];
    ++v.deg[linkops_link[k].b];
  }
  std::vector<uintlen_t> flat{};
  for (uintlen_t u = 0; u < linkops_n; ++u)
    for (const uintlen_t w : rows[u])
      flat.push_back(linkops_link[linkops_link_index(u, w)].cap);
  const traversal_result_t<> g = make_basic_forest(rows);
  const auto cut = calculate_global_min_cut_undirected(g, flat);
  v.min_cut = uintlen_t(cut.weight);
  for (uintlen_t u = 0; u < linkops_n; ++u)
    if (u < cut.side.size())
      v.side[u] = cut.side[u] ? char(1) : char(0);
  const auto tree = calculate_gomory_hu_tree(g, flat);
  v.hubdr = uintlen_t(gomory_hu_query(tree, linkops_hub, linkops_dr));
  for (uintlen_t k = 0; k < linkops_links; ++k)
    if (st.open[k] && v.side[linkops_link[k].a] != v.side[linkops_link[k].b])
      ++v.cross_count;
  v.connected = v.min_cut != 0;
}

inline std::string linkops_digest(const linkops_state_t &st,
                                  const linkops_view_t &v) noexcept {
  uintlen_t mask = 0;
  for (uintlen_t k = 0; k < linkops_links; ++k)
    if (st.open[k])
      mask |= uintlen_t(1) << k;
  std::string out = "[D] o";
  out += std::to_string(unsigned(v.open_count));
  out += " m";
  out += std::to_string(unsigned(v.min_cut));
  out += " h";
  out += std::to_string(unsigned(v.hubdr));
  out += " k";
  out += std::to_string(unsigned(mask));
  out += " s";
  out += std::to_string(unsigned(st.overlay ? 1u : 0u));
  return out;
}

inline void linkops_apply_key(linkops_state_t &st, char key) noexcept {
  if (st.quit)
    return;
  if (key == 'q') {
    st.quit = true;
    return;
  }
  if (key == 'r') {
    linkops_load(st);
    st.msg = "the backbone resets -- all 12 trunks restored";
    return;
  }
  if (key == 's') {
    st.overlay = !st.overlay;
    st.msg = st.overlay ? "cut overlay on -- the starred trunks cross it"
                        : "cut overlay off";
    return;
  }
  uintlen_t idx = uintlen_t(-1);
  if (key >= '1' && key <= '9')
    idx = uintlen_t(key - '1');
  else if (key == 'a')
    idx = 9;
  else if (key == 'b')
    idx = 10;
  else if (key == 'c')
    idx = 11;
  if (idx >= linkops_links)
    return; // unknown keys are ignored ( no state , no flash )
  st.open[idx] = static_cast<unsigned char>(st.open[idx] ? 0 : 1);
  const char name = (idx < 9) ? char('1' + idx) : char('a' + idx - 9);
  st.msg = std::string("trunk L") + name +
           (st.open[idx] ? " opens -- the cuts re-answer"
                         : " closes -- the cuts re-answer");
}

inline void linkops_render(const linkops_state_t &st,
                           std::string &out) noexcept {
  out.clear();
  out += "\x1b[2J\x1b[H";
  const char pulse[4] = {'|', '/', '-', '\\'};
  std::string title = "LINKOPS -- network operations console ";
  title += pulse[st.tick % 4];
  linkops_pad(std::string(80, ' ').replace((80 - title.size()) / 2,
                                           title.size(), title),
              out);
  linkops_pad(" keys: 1-9abc toggle trunks L1-L12  s=cut overlay  r=reset"
              "  q=quit",
              out);
  linkops_view_t v;
  linkops_recompute(st, v);
  std::string hud = linkops_std_str(mjz::bstr_ns::format_ns::format(
      mjz::bstr_ns::format_ns::fmt_litteral_ns::operator_fmt<
          version_t{},
          " trunks {}/12  min cut {}  hub-DR cut {}  cross {}  mesh "
          "{}/1 up">(),
      unsigned(v.open_count), unsigned(v.min_cut), unsigned(v.hubdr),
      unsigned(v.cross_count), unsigned(v.connected ? 1u : 0u)));
  linkops_pad(hud, out);
  linkops_pad(std::string(" >> ") + st.msg.substr(0, 72), out);
  for (uintlen_t k = 0; k < linkops_links; ++k) {
    const linkops_link_t &lk = linkops_link[k];
    const char name = (k < 9) ? char('1' + k) : char('a' + k - 9);
    std::string line = " ";
    line += name;
    line += " L";
    line += name;
    line += " R";
    line += char('0' + lk.a);
    line += "-R";
    line += char('0' + lk.b);
    line += " cap ";
    line += char('0' + lk.cap);
    line += st.open[k] ? " [ OPEN ] " : " [CLOSED] ";
    if (st.open[k] && st.overlay && v.side[lk.a] != v.side[lk.b])
      line += "* crosses the global cut";
    else if (!st.open[k])
      line += "dark fiber";
    linkops_pad(line, out);
  }
  std::string routers = " routers:";
  for (uintlen_t u = 0; u < linkops_n; ++u) {
    routers += " R";
    routers += char('0' + u);
    routers += v.side[u] ? "(B" : "(A";
    routers += char('0' + v.deg[u]);
    routers += ')';
  }
  linkops_pad(routers, out);
  std::string split = " split: A={";
  for (uintlen_t u = 0; u < linkops_n; ++u)
    if (!v.side[u]) {
      split += "R";
      split += char('0' + u);
      split += ' ';
    }
  split += "} B={";
  for (uintlen_t u = 0; u < linkops_n; ++u)
    if (v.side[u]) {
      split += "R";
      split += char('0' + u);
      split += ' ';
    }
  linkops_pad(split + "}", out);
  linkops_pad(" " + linkops_digest(st, v), out);
  linkops_pad(" legend: R0=NOC hub  R7=DR site  * crossing trunk  "
              "(A/B the cut side , digit the degree)",
              out);
  while (out.size() < linkops_frame_bytes)
    linkops_pad("", out);
  out.resize(linkops_frame_bytes);
}

} // namespace linkops_detail

// the app face : the closure 's captures ARE the state .
inline tui_app_t make_linkops_app() noexcept {
  linkops_detail::linkops_state_t st{};
  linkops_detail::linkops_load(st);
  tui_app_t app{};
  app.step = [st](std::string &io) mutable {
    for (const char key : io)
      linkops_detail::linkops_apply_key(st, key);
    ++st.tick;
    linkops_detail::linkops_render(st, io);
    if (st.quit) {
      const std::string bye_title =
          "LINKOPS closed -- the backbone keeps its own counsel";
      const std::string bye_line = std::string(80, ' ').replace(
          (80 - bye_title.size()) / 2, bye_title.size(), bye_title);
      io.replace(uintlen_t(7), 80, bye_line);
      return false;
    }
    return true;
  };
  return app;
}

namespace linkops_detail {

inline bool linkops_audit_frames(const std::string &frames,
                                 uintlen_t expect_count, const char *&why) {
  why = "";
  if (frames.size() % linkops_frame_bytes != 0) {
    why = "frame stream is not a whole number of 1951-byte frames";
    return false;
  }
  const uintlen_t count = frames.size() / linkops_frame_bytes;
  if (count != expect_count) {
    why = "frame count mismatch";
    return false;
  }
  for (uintlen_t frame = 0; frame < count; ++frame) {
    const std::string one = frames.substr(
        uintlen_t(frame) * linkops_frame_bytes, linkops_frame_bytes);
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

inline std::string linkops_last_digest(const std::string &frames) {
  if (frames.size() < linkops_frame_bytes)
    return "";
  const std::string last =
      frames.substr(frames.size() - linkops_frame_bytes, linkops_frame_bytes);
  const uintlen_t hit = last.find("[D] ");
  if (hit == std::string::npos)
    return "";
  const uintlen_t end = last.find('\n', hit);
  std::string out = last.substr(hit, end - hit);
  while (!out.empty() && out.back() == ' ')
    out.pop_back();
  return out;
}

inline uint64_t linkops_next(uint64_t &state) noexcept {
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
// the independent oracles ( the fuzz witnesses ) : a 2^(n-1) brute-force
// split enumeration for the global cut and a Ford-Fulkerson max flow
// for the pair cut -- no shared code with the lib 's Stoer-Wagner or
// Gomory-Hu paths .
inline uintlen_t
linkops_brute_global_cut(const std::array<unsigned char, linkops_links> &open) {
  uintlen_t best = uintlen_t(-1);
  // bit u of assign = "u rides the far side" ; node 7 is pinned to
  // the near side , assign 0 ( the empty split ) is not a cut
  for (uintlen_t assign = 1; assign < (uintlen_t(1) << (linkops_n - 1));
       ++assign) {
    uintlen_t w = 0;
    for (uintlen_t k = 0; k < linkops_links; ++k) {
      if (!open[k])
        continue;
      const bool su = ((assign >> linkops_link[k].a) & 1u) != 0;
      const bool sv = ((assign >> linkops_link[k].b) & 1u) != 0;
      if (su != sv)
        w += linkops_link[k].cap;
    }
    if (w < best)
      best = w;
  }
  return best;
}

inline uintlen_t
linkops_ff_pair_cut(const std::array<unsigned char, linkops_links> &open,
                    uintlen_t s, uintlen_t t) {
  // each open trunk is two directed arcs of capacity cap ( the
  // symmetrization the Gomory-Hu face performs inside )
  uintlen_t cap[linkops_n][linkops_n] = {};
  for (uintlen_t k = 0; k < linkops_links; ++k)
    if (open[k]) {
      cap[linkops_link[k].a][linkops_link[k].b] = linkops_link[k].cap;
      cap[linkops_link[k].b][linkops_link[k].a] = linkops_link[k].cap;
    }
  uintlen_t flow = 0;
  for (;;) {
    uintlen_t from[linkops_n];
    for (uintlen_t u = 0; u < linkops_n; ++u)
      from[u] = uintlen_t(-1);
    std::vector<uintlen_t> queue;
    queue.push_back(s);
    from[s] = s;
    while (!queue.empty() && from[t] == uintlen_t(-1)) {
      const uintlen_t u = queue.front();
      queue.erase(queue.begin());
      for (uintlen_t v = 0; v < linkops_n; ++v)
        if (from[v] == uintlen_t(-1) && cap[u][v] > 0) {
          from[v] = u;
          queue.push_back(v);
        }
    }
    if (from[t] == uintlen_t(-1))
      break;
    uintlen_t bottleneck = uintlen_t(-1);
    for (uintlen_t v = t; v != s; v = from[v]) {
      const uintlen_t u = from[v];
      if (cap[u][v] < bottleneck)
        bottleneck = cap[u][v];
    }
    for (uintlen_t v = t; v != s; v = from[v]) {
      const uintlen_t u = from[v];
      cap[u][v] -= bottleneck;
      cap[v][u] += bottleneck;
    }
    flow += bottleneck;
  }
  return flow;
}

} // namespace linkops_detail

// >= 20 deterministic facts : the cut computations AND the input-driven
// transitions .
inline bool run_linkops_facts() noexcept {
  using namespace linkops_detail;
  uintlen_t passed = 0;
  uintlen_t total = 0;
  const char *why = "";
  auto check = [&](const char *desc, bool ok) {
    ++total;
    if (ok)
      ++passed;
    else
      std::printf("linkops fact FAILED: %s\n", desc);
    return ok;
  };
  linkops_state_t st{};
  linkops_load(st);
  linkops_view_t v;
  linkops_recompute(st, v);
  // F01 the baseline board : the oracle agrees on the global cut
  check("baseline global cut == brute oracle",
        v.min_cut == linkops_brute_global_cut(st.open));
  // F02 and on the hub-DR pair cut through the Gomory-Hu tree
  check("baseline hub-DR cut == FF oracle",
        v.hubdr == linkops_ff_pair_cut(st.open, linkops_hub, linkops_dr));
  // F03 the crossing-trunk capacity sum equals the reported cut weight
  uintlen_t cross_w = 0;
  for (uintlen_t k = 0; k < linkops_links; ++k)
    if (st.open[k] && v.side[linkops_link[k].a] != v.side[linkops_link[k].b])
      cross_w += linkops_link[k].cap;
  check("the reported side is a real cut ( crossing sum == weight )",
        cross_w == v.min_cut);
  // F04 the side is a proper split : both sides non-empty on the mesh
  uintlen_t ones = 0;
  for (uintlen_t u = 0; u < linkops_n; ++u)
    ones += uintlen_t(v.side[u] != 0);
  check("the cut side is a nontrivial split", ones > 0 && ones < linkops_n);
  // F05 the mesh starts connected ( cut > 0 )
  check("the full mesh is connected ( min cut > 0 )", v.connected);
  // F06 the baseline digest is the pinned literal
  check("the baseline digest is pinned",
        linkops_digest(st, v) == std::string("[D] o12 m8 h8 k4095 s0"));
  // F07..F12 three scripted runs whose FINAL frames differ : the
  // scripted face , one step per script byte plus the settle steps
  {
    std::string fa{}, fb{}, fc{};
    tui_app_t a = make_linkops_app();
    tui_app_t b = make_linkops_app();
    tui_app_t c = make_linkops_app();
    tui_host_t::run_scripted(a, "1", 2, fa);
    tui_host_t::run_scripted(b, "2", 2, fb);
    tui_host_t::run_scripted(c, "1s", 2, fc);
    check("script '1' vs '2' answer different frame streams", fa != fb);
    check("script '1' vs '1s' answer different frame streams", fa != fc);
    check("script '2' vs '1s' answer different frame streams", fb != fc);
    check("script '1' audits as 3 clean 24x80 frames",
          linkops_audit_frames(fa, 3, why));
    check("script '1s' audits as 4 clean 24x80 frames",
          linkops_audit_frames(fc, 4, why));
    check("the '1' digest shows trunk L1 closed ( cut stays 8 )",
          linkops_last_digest(fa) == std::string("[D] o11 m8 h8 k4094 s0"));
  }
  // F13 unknown keys change nothing ( the digest ignores them )
  {
    std::string fz{};
    tui_app_t z = make_linkops_app();
    tui_host_t::run_scripted(z, "zZ!", 1, fz);
    check("unknown keys leave the state alone",
          linkops_last_digest(fz) == std::string("[D] o12 m8 h8 k4095 s0"));
  }
  // F14..F16 closing every trunk incident to R7 isolates the DR site
  {
    linkops_state_t s2{};
    linkops_load(s2);
    for (uintlen_t k = 0; k < linkops_links; ++k)
      if (linkops_link[k].a == linkops_dr || linkops_link[k].b == linkops_dr)
        s2.open[k] = 0;
    linkops_view_t v2;
    linkops_recompute(s2, v2);
    check("isolating R7 drops the hub-DR cut to 0", v2.hubdr == 0);
    check("isolating R7 disconnects the mesh ( global cut 0 )",
          v2.min_cut == 0 && !v2.connected);
    check("the oracle agrees on the isolated board",
          v2.min_cut == linkops_brute_global_cut(s2.open));
  }
  // F17..F19 darkening the whole backbone : cut 0 , mesh SPLIT
  {
    linkops_state_t s3{};
    linkops_load(s3);
    s3.open.fill(0);
    linkops_view_t v3;
    linkops_recompute(s3, v3);
    check("all trunks dark : global cut 0", v3.min_cut == 0);
    check("all trunks dark : hub-DR cut 0", v3.hubdr == 0);
    check("all trunks dark : the mesh reports SPLIT", !v3.connected);
  }
  // F20 toggling the same trunk twice then reset then once equals once
  {
    std::string f1{}, f2{};
    tui_app_t a = make_linkops_app();
    tui_app_t b = make_linkops_app();
    tui_host_t::run_scripted(a, "1", 1, f1);
    tui_host_t::run_scripted(b, "11r", 1, f2);
    tui_host_t::run_scripted(b, "1", 1, f2);
    check("double-toggle , reset , toggle == the single toggle digest",
          linkops_last_digest(f2) == linkops_last_digest(f1));
  }
  // F21 the reset key rolls the board back
  {
    std::string f4{};
    tui_app_t a = make_linkops_app();
    tui_host_t::run_scripted(a, "19accr", 2, f4);
    check("reset after a scramble answers the baseline digest",
          linkops_last_digest(f4) == std::string("[D] o12 m8 h8 k4095 s0"));
  }
  // F22 'q' quits : step answers false after one step
  {
    std::string fq{};
    tui_app_t a = make_linkops_app();
    const uintlen_t steps = tui_host_t::run_scripted(a, "q", 0, fq);
    // the scripted face stops on the quitting step and does not
    // stream that frame -- the quit answers 0 counted steps
    check("'q' quits on its own step ( steps == 0 )", steps == 0);
    check("the quitting step streams no frame", fq.empty());
  }
  // F23..F28 the piped face : the end-to-end audit path , script '3c'
  {
    tui_app_t a = make_linkops_app();
    tui_host_t host{};
    std::string cap{};
    const uintlen_t steps = host.run_piped(a, "3c", 2, cap);
    check("the piped face takes >= 3 steps", steps >= 3);
    check("the piped capture holds whole frames only",
          cap.size() % linkops_frame_bytes == 0);
    check("the piped capture holds >= 3 frames",
          cap.size() / linkops_frame_bytes >= 3);
    check("the piped capture starts with the clear-screen escape",
          cap.compare(0, 7, "\x1b[2J\x1b[H") == 0);
    check("the piped capture ends with the '3c' digest",
          cap.size() >= linkops_frame_bytes &&
              linkops_last_digest(cap) ==
                  std::string("[D] o10 m7 h8 k2043 s0"));
  }
  // F29 idle ticks still render : empty input steps produce frames
  {
    std::string fe{};
    tui_app_t a = make_linkops_app();
    tui_host_t::run_scripted(a, "", 3, fe);
    check("three idle ticks render three clean frames",
          linkops_audit_frames(fe, 3, why));
  }
  // F30 the degrees are the open-trunk counts
  {
    bool deg_ok = true;
    for (uintlen_t u = 0; u < linkops_n; ++u) {
      uintlen_t want = 0;
      for (uintlen_t k = 0; k < linkops_links; ++k)
        if (st.open[k] && (linkops_link[k].a == u || linkops_link[k].b == u))
          ++want;
      deg_ok = deg_ok && v.deg[u] == want;
    }
    check("per-router degrees match the open trunks", deg_ok);
  }
  // F31..F32 pinned arithmetic : the full board 's cuts
  check("the full board 's min cut is 8 ( isolate R7 )", v.min_cut == 8);
  check("the full board 's hub-DR cut is 8", v.hubdr == 8);
  std::printf("linkops facts: %zu/%zu passed\n", size_t(passed), size_t(total));
  return passed == total;
}

// >= 1000 deterministic seeded checks : the lib cut faces vs the brute
// and FF oracles over random boards , plus whole random key scripts
// replayed app-vs-model .
inline int run_linkops_selffuzz(uint64_t iters, uint64_t seed) noexcept {
  using namespace linkops_detail;
  uint64_t state = seed ? seed : 0x9e3779b97f4a7c15ULL;
  uintlen_t checks = 0;
  uintlen_t fails = 0;
  const uintlen_t rounds = iters ? uintlen_t(iters) : 1000;
  for (uintlen_t round = 0; round < rounds; ++round) {
    std::array<unsigned char, linkops_links> open{};
    for (uintlen_t k = 0; k < linkops_links; ++k)
      open[k] = static_cast<unsigned char>(linkops_next(state) & 1u);
    linkops_state_t st{};
    st.open = open;
    linkops_view_t v;
    linkops_recompute(st, v);
    const uintlen_t brute = linkops_brute_global_cut(open);
    if (v.min_cut != brute) {
      ++fails;
      if (fails <= 3)
        std::printf("linkops fuzz: cut mismatch %zu vs %zu\n",
                    size_t(v.min_cut), size_t(brute));
    }
    ++checks;
    uintlen_t cross_w = 0;
    for (uintlen_t k = 0; k < linkops_links; ++k)
      if (open[k] && v.side[linkops_link[k].a] != v.side[linkops_link[k].b])
        cross_w += linkops_link[k].cap;
    if (cross_w != v.min_cut) {
      ++fails;
      if (fails <= 3)
        std::printf("linkops fuzz: side is not a cut (%zu vs %zu)\n",
                    size_t(cross_w), size_t(v.min_cut));
    }
    ++checks;
    const uintlen_t ff = linkops_ff_pair_cut(open, linkops_hub, linkops_dr);
    if (v.hubdr != ff) {
      ++fails;
      if (fails <= 3)
        std::printf("linkops fuzz: hub-DR mismatch %zu vs %zu\n",
                    size_t(v.hubdr), size_t(ff));
    }
    ++checks;
    if ((linkops_next(state) & 1u) != 0u) {
      const uintlen_t u = uintlen_t(linkops_next(state) % linkops_n);
      const uintlen_t w = uintlen_t(linkops_next(state) % linkops_n);
      if (u != w) {
        // the Gomory-Hu tree answers ANY pair , spot-checked vs FF
        std::vector<std::vector<uintlen_t>> rows(linkops_n);
        std::vector<uintlen_t> flat{};
        for (uintlen_t k = 0; k < linkops_links; ++k)
          if (open[k]) {
            rows[linkops_link[k].a].push_back(linkops_link[k].b);
            rows[linkops_link[k].b].push_back(linkops_link[k].a);
          }
        for (uintlen_t x = 0; x < linkops_n; ++x)
          for (const uintlen_t y : rows[x])
            flat.push_back(linkops_link[linkops_link_index(x, y)].cap);
        const traversal_result_t<> g = make_basic_forest(rows);
        const auto tree = calculate_gomory_hu_tree(g, flat);
        const uintlen_t gh = uintlen_t(gomory_hu_query(tree, u, w));
        const uintlen_t want = linkops_ff_pair_cut(open, u, w);
        if (gh != want) {
          ++fails;
          if (fails <= 3)
            std::printf("linkops fuzz: gomory-hu pair mismatch %zu vs "
                        "%zu\n",
                        size_t(gh), size_t(want));
        }
        ++checks;
      }
    }
    // every other round : a random key script , the app vs the model
    if ((round & 1u) == 0u) {
      std::string script{};
      const uintlen_t len = uintlen_t(1 + linkops_next(state) % 24u);
      static const char pool[17] = {'1', '2', '3', '4', '5', '6', '7', '8', '9',
                                    'a', 'b', 'c', 's', 'r', 'z', 'w', '0'};
      for (uintlen_t i = 0; i < len; ++i)
        script += pool[linkops_next(state) % 17u];
      tui_app_t app = make_linkops_app();
      std::string frames{};
      tui_host_t::run_scripted(app, script, 1, frames);
      // the model : its own key rules , no lib types
      std::array<unsigned char, linkops_links> mopen{};
      mopen.fill(1);
      bool mover = false;
      for (const char k : script) {
        if (k == 'r') {
          mopen.fill(1);
          mover = false;
        } else if (k == 's') {
          mover = !mover;
        } else {
          uintlen_t idx = uintlen_t(-1);
          if (k >= '1' && k <= '9')
            idx = uintlen_t(k - '1');
          else if (k == 'a')
            idx = 9;
          else if (k == 'b')
            idx = 10;
          else if (k == 'c')
            idx = 11;
          if (idx < linkops_links)
            mopen[idx] = static_cast<unsigned char>(mopen[idx] ? 0 : 1);
        }
      }
      std::string want = "[D] o";
      uintlen_t cnt = 0;
      uintlen_t mask = 0;
      for (uintlen_t k = 0; k < linkops_links; ++k)
        if (mopen[k]) {
          ++cnt;
          mask |= uintlen_t(1) << k;
        }
      want += std::to_string(unsigned(cnt));
      want += " m";
      want += std::to_string(unsigned(linkops_brute_global_cut(mopen)));
      want += " h";
      want += std::to_string(
          unsigned(linkops_ff_pair_cut(mopen, linkops_hub, linkops_dr)));
      want += " k";
      want += std::to_string(unsigned(mask));
      want += " s";
      want += std::to_string(unsigned(mover ? 1u : 0u));
      const std::string app_digest = linkops_last_digest(frames);
      if (app_digest != want) {
        ++fails;
        if (fails <= 3)
          std::printf("linkops fuzz: script replay mismatch\n  app   %s\n"
                      "  model %s\n",
                      app_digest.c_str(), want.c_str());
      }
      ++checks;
      if (frames.size() % linkops_frame_bytes != 0) {
        ++fails;
        if (fails <= 3)
          std::printf("linkops fuzz: replay frames not whole\n");
      }
      ++checks;
    }
  }
  std::printf("linkops selffuzz: %zu checks, %zu failed\n", size_t(checks),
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
inline int run_test_graph_users_tui_inter_agent_d_usage_linkops(int argc,
                                                                char **argv) {
  (void)argc;
  (void)argv;
  // ( 0 , 0 ) = the entry 's own defaults ( the rounds count + the golden seed
  // ) .
  return run_linkops_selffuzz(0, 0);
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_GRAPH_TEST_graph_users_tui_inter_agent_d_linkops_FILE_
