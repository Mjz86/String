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
#ifndef MJZ_SRC_GRAPH_TEST_graph_users_tui_inter_agent_d_busbank_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_users_tui_inter_agent_d_busbank_FILE_
#include "../../../../../byte_str/formatting/format.hpp"
#include "../../../../opt/distances.hpp"
#include "../../../tui_host.hpp"

// SYSTEMS-CONSOLE project 4 -- BUSBANK ( agent_d , the distances
// family ) : the memory-bus monitor . a 3x3 interconnect grid ( node 0
// = the memory controller ) with twelve bidirectional bus links , five
// DRAM banks parked on the grid , and a CONTENTION model : a link 's
// latency = base + 2 per bank seated at either endpoint . the keys
// MOVE banks around the grid ( hjkl ) , select them ( np ) , toggle
// bus links under a cursor ( [ ] x ) and flip the controller-row
// overlay ( t ) -- and the whole distance structure re-answers live :
// the Floyd-Warshall all-pairs latency matrix and the BFS-hop
// eccentricity sweep ( diameter / radius / center of the interconnect
// itself ) recompute from scratch over the live weighted CSR on EVERY
// keypress . the app state rides the std::function 's captures
// ( cause : the keys ; effect : the frame ) .
namespace mjz::graph_ns::test_ns {
namespace busbank_detail {

using namespace mjz;
using namespace mjz::graph_ns;
using namespace mjz::graph_ns::opt_ns;

inline constexpr uintlen_t busbank_n = 9;
inline constexpr uintlen_t busbank_links = 12;
inline constexpr uintlen_t busbank_banks = 5;
inline constexpr int64_t busbank_unreached = 0x7fffffffffffffffLL;
inline constexpr uintlen_t busbank_frame_bytes = uintlen_t(7 + 24 * 81);

struct busbank_link_t {
  uintlen_t a;
  uintlen_t b;
  uintlen_t base;
};
// the 3x3 interconnect : six horizontal + six vertical links , the
// bases are the wire latencies ( 2..4 ns )
inline constexpr busbank_link_t busbank_link[busbank_links] = {
    {0, 1, 2}, {1, 2, 3}, {3, 4, 2}, {4, 5, 3}, {6, 7, 2}, {7, 8, 3},
    {0, 3, 3}, {3, 6, 4}, {1, 4, 2}, {4, 7, 2}, {2, 5, 3}, {5, 8, 4}};

inline uintlen_t busbank_link_index(uintlen_t u, uintlen_t v) noexcept {
  for (uintlen_t k = 0; k < busbank_links; ++k)
    if ((busbank_link[k].a == u && busbank_link[k].b == v) ||
        (busbank_link[k].a == v && busbank_link[k].b == u))
      return k;
  return uintlen_t(-1);
}

inline void busbank_pad(const std::string &line, std::string &out) noexcept {
  const std::string fixed = line.substr(0, 80);
  out += fixed;
  if (fixed.size() < 80)
    out.append(80 - fixed.size(), ' ');
  out += '\n';
}

template <class StrT>
inline std::string busbank_std_str(const StrT &s) noexcept {
  return std::string(s.data(), s.data() + s.length());
}

struct busbank_state_t {
  std::array<uintlen_t, busbank_banks> pos{};
  uintlen_t sel{};
  uintlen_t cursor{};
  std::array<unsigned char, busbank_links> open{};
  bool overlay{};
  bool quit{};
  uintlen_t tick{};
  std::string msg{"controller row live -- worst bank 8->19 ns"};
};

inline void busbank_load(busbank_state_t &st) noexcept {
  st.pos = {{6, 7, 8, 5, 4}};
  st.sel = 0;
  st.cursor = 0;
  st.open.fill(1);
  st.open[11] = 0; // the ( 5,8 ) link starts dark
  st.overlay = false;
  st.quit = false;
  st.tick = 0;
  st.msg = "controller row live -- worst bank 8->19 ns";
}

// the contention model : base + 2 per bank seated at either endpoint
inline void busbank_loads(const busbank_state_t &st,
                          std::array<uintlen_t, busbank_n> &load) noexcept {
  load.fill(0);
  for (uintlen_t b = 0; b < busbank_banks; ++b)
    ++load[st.pos[b]];
}

inline uintlen_t busbank_weight(const std::array<uintlen_t, busbank_n> &load,
                                uintlen_t k) noexcept {
  return busbank_link[k].base + 2 * load[busbank_link[k].a] +
         2 * load[busbank_link[k].b];
}

// the live recompute : the Floyd all-pairs latency matrix + the BFS
// eccentricity sweep over the live weighted CSR .
struct busbank_view_t {
  std::array<int64_t, busbank_n> ctrl{};       // controller -> node latencies
  std::array<uintlen_t, busbank_banks> blat{}; // controller -> bank
  uintlen_t worst{};
  uintlen_t unreach{};
  uintlen_t diameter{};
  uintlen_t radius{};
  uintlen_t centers{};
};

inline void busbank_recompute(const busbank_state_t &st,
                              busbank_view_t &v) noexcept {
  v = busbank_view_t{};
  std::vector<std::vector<uintlen_t>> rows(busbank_n);
  for (uintlen_t k = 0; k < busbank_links; ++k) {
    if (!st.open[k])
      continue;
    rows[busbank_link[k].a].push_back(busbank_link[k].b);
    rows[busbank_link[k].b].push_back(busbank_link[k].a);
  }
  std::array<uintlen_t, busbank_n> load{};
  busbank_loads(st, load);
  std::vector<uintlen_t> flat{};
  for (uintlen_t u = 0; u < busbank_n; ++u)
    for (const uintlen_t w : rows[u])
      flat.push_back(busbank_weight(load, busbank_link_index(u, w)));
  const traversal_result_t<> g = make_basic_forest(rows);
  const auto ap = calculate_all_pairs_shortest_paths(g, flat);
  const auto ecc = calculate_eccentricities_unweighted(g);
  for (uintlen_t u = 0; u < busbank_n; ++u)
    v.ctrl[u] =
        u < ap.dist.size() ? ap.dist[0 * busbank_n + u] : busbank_unreached;
  v.worst = 0;
  for (uintlen_t b = 0; b < busbank_banks; ++b) {
    const int64_t d = v.ctrl[st.pos[b]];
    if (d >= busbank_unreached) {
      ++v.unreach;
      v.blat[b] = 0;
    } else {
      v.blat[b] = uintlen_t(d);
      if (v.blat[b] > v.worst)
        v.worst = v.blat[b];
    }
  }
  v.diameter = ecc.diameter;
  v.radius = ecc.radius;
  v.centers = ecc.center.size();
}

inline std::string busbank_digest(const busbank_state_t &st,
                                  const busbank_view_t &v) noexcept {
  uintlen_t mask = 0;
  for (uintlen_t k = 0; k < busbank_links; ++k)
    if (st.open[k])
      mask |= uintlen_t(1) << k;
  std::string out = "[D] b";
  out += char('a' + st.sel);
  out += " p";
  for (uintlen_t b = 0; b < busbank_banks; ++b)
    out += char('0' + st.pos[b]);
  out += " l";
  out += std::to_string(unsigned(mask));
  out += " w";
  out += std::to_string(unsigned(v.worst));
  out += " u";
  out += std::to_string(unsigned(v.unreach));
  out += " d";
  if (v.diameter == none_v)
    out += 'x';
  else
    out += std::to_string(unsigned(v.diameter));
  out += " r";
  if (v.radius == none_v)
    out += 'x';
  else
    out += std::to_string(unsigned(v.radius));
  out += " c";
  out += std::to_string(unsigned(v.centers));
  out += " o";
  out += std::to_string(unsigned(st.overlay ? 1u : 0u));
  return out;
}

inline void busbank_apply_key(busbank_state_t &st, char key) noexcept {
  if (st.quit)
    return;
  if (key == 'q') {
    st.quit = true;
    return;
  }
  if (key == 'r') {
    busbank_load(st);
    st.msg = "the bus resets -- five banks back on the dark corner";
    return;
  }
  if (key == 't') {
    st.overlay = !st.overlay;
    st.msg = st.overlay ? "controller-row overlay on -- the per-node "
                          "latencies"
                        : "controller-row overlay off";
    return;
  }
  if (key == 'n' || key == 'p') {
    st.sel = key == 'n' ? (st.sel + 1) % busbank_banks
                        : (st.sel + busbank_banks - 1) % busbank_banks;
    st.msg = std::string("bank ") + char('a' + st.sel) + " selected";
    return;
  }
  if (key == '[' || key == ']') {
    st.cursor = key == ']' ? (st.cursor + 1) % busbank_links
                           : (st.cursor + busbank_links - 1) % busbank_links;
    st.msg = std::string("link cursor -> ") +
             std::to_string(unsigned(st.cursor)) + " (R" +
             char('0' + busbank_link[st.cursor].a) + "-R" +
             char('0' + busbank_link[st.cursor].b) + ")";
    return;
  }
  if (key == 'x') {
    st.open[st.cursor] = static_cast<unsigned char>(st.open[st.cursor] ? 0 : 1);
    st.msg = std::string("link ") + std::to_string(unsigned(st.cursor)) +
             (st.open[st.cursor] ? " powers up" : " goes dark");
    return;
  }
  int dr = 0;
  int dc = 0;
  if (key == 'k')
    dr = -1;
  else if (key == 'j')
    dr = 1;
  else if (key == 'h')
    dc = -1;
  else if (key == 'l')
    dc = 1;
  else
    return; // unknown keys are ignored ( no state , no flash )
  const uintlen_t p = st.pos[st.sel];
  const int r = int(p / 3);
  const int c = int(p % 3);
  const int nr = r + dr;
  const int nc = c + dc;
  if (nr < 0 || nr > 2 || nc < 0 || nc > 2) {
    st.msg = "the grid has edges -- that move is blocked";
    return;
  }
  st.pos[st.sel] = uintlen_t(nr * 3 + nc);
  st.msg = std::string("bank ") + char('a' + st.sel) + " moves to node " +
           char('0' + st.pos[st.sel]);
}

inline void busbank_render(const busbank_state_t &st,
                           std::string &out) noexcept {
  out.clear();
  out += "\x1b[2J\x1b[H";
  const char pulse[4] = {'|', '/', '-', '\\'};
  std::string title = "BUSBANK -- memory bus monitor ";
  title += pulse[st.tick % 4];
  busbank_pad(std::string(80, ' ').replace((80 - title.size()) / 2,
                                           title.size(), title),
              out);
  busbank_pad(" keys: hjkl move bank  np select  [ ] link cursor  x=link"
              " on/off  t=row  r=reset  q=quit",
              out);
  busbank_view_t v;
  busbank_recompute(st, v);
  std::string hud = busbank_std_str(mjz::bstr_ns::format_ns::format(
      mjz::bstr_ns::format_ns::fmt_litteral_ns::operator_fmt<
          version_t{},
          " bank {} @n{} lat {}   worst {}   unreachable {}/5   link cursor "
          "{}">(),
      unsigned(st.sel), unsigned(st.pos[st.sel]), unsigned(v.blat[st.sel]),
      unsigned(v.worst), unsigned(v.unreach), unsigned(st.cursor)));
  busbank_pad(hud, out);
  busbank_pad(std::string(" >> ") + st.msg.substr(0, 72), out);
  // the grid : node digit + bank letters + load digit , open links '-'
  std::array<uintlen_t, busbank_n> load{};
  busbank_loads(st, load);
  for (uintlen_t r = 0; r < 3; ++r) {
    std::string line = " ";
    for (uintlen_t c = 0; c < 3; ++c) {
      const uintlen_t u = r * 3 + c;
      line += char('0' + u);
      uintlen_t shown = 0;
      for (uintlen_t b = 0; b < busbank_banks && shown < 2; ++b)
        if (st.pos[b] == u) {
          line += char('a' + b);
          ++shown;
        }
      if (shown < 2 && load[u] > shown)
        line += '+';
      else if (shown == 0)
        line += '.';
      else if (shown == 1)
        line += '.';
      line += char('0' + load[u]);
      if (c < 2) {
        const uintlen_t k = busbank_link_index(u, u + 1);
        line += st.open[k] ? '-' : ' ';
      }
    }
    busbank_pad(line, out);
    if (r < 2) {
      std::string vert = " ";
      for (uintlen_t c = 0; c < 3; ++c) {
        const uintlen_t k = busbank_link_index(r * 3 + c, (r + 1) * 3 + c);
        vert += st.open[k] ? '|' : ' ';
        if (c < 2)
          vert += "  ";
      }
      busbank_pad(vert, out);
    }
  }
  // the bank table
  for (uintlen_t b = 0; b < busbank_banks; ++b) {
    std::string line = " bk ";
    line += char('a' + b);
    line += " @n";
    line += char('0' + st.pos[b]);
    line += " lat ";
    if (v.blat[b] == 0 && v.ctrl[st.pos[b]] >= busbank_unreached) {
      line += "UNREACHABLE";
    } else {
      line += std::to_string(unsigned(v.blat[b]));
      line.append(v.blat[b] < 10 ? 1 : 0, ' ');
    }
    if (v.blat[b] == v.worst && v.unreach < busbank_banks) {
      line += "  <- the bottleneck bank";
    }
    if (st.sel == b)
      line += "  <== selected";
    busbank_pad(line, out);
  }
  std::string hops = " interconnect hops: diameter ";
  if (v.diameter == none_v)
    hops += "SPLIT";
  else
    hops += std::to_string(unsigned(v.diameter));
  hops += " radius ";
  if (v.radius == none_v)
    hops += "SPLIT";
  else
    hops += std::to_string(unsigned(v.radius));
  hops += " centers ";
  hops += std::to_string(unsigned(v.centers));
  busbank_pad(hops, out);
  if (st.overlay) {
    std::string row = " ctrl-row lat:";
    for (uintlen_t u = 0; u < busbank_n; ++u) {
      row += ' ';
      if (v.ctrl[u] >= busbank_unreached)
        row += "X";
      else
        row += std::to_string(unsigned(uintlen_t(v.ctrl[u])));
    }
    busbank_pad(row, out);
  } else {
    busbank_pad("", out);
  }
  busbank_pad(" " + busbank_digest(st, v), out);
  busbank_pad(" legend: 0=the controller  a-e banks  digit=node/load  - | "
              "live links  X unreachable",
              out);
  while (out.size() < busbank_frame_bytes)
    busbank_pad("", out);
  out.resize(busbank_frame_bytes);
}

} // namespace busbank_detail

// the app face : the closure 's captures ARE the state .
inline tui_app_t make_busbank_app() noexcept {
  busbank_detail::busbank_state_t st{};
  busbank_detail::busbank_load(st);
  tui_app_t app{};
  app.step = [st](std::string &io) mutable {
    for (const char key : io)
      busbank_detail::busbank_apply_key(st, key);
    ++st.tick;
    busbank_detail::busbank_render(st, io);
    if (st.quit) {
      const std::string bye_title =
          "BUSBANK closed -- the banks keep their own rows";
      const std::string bye_line = std::string(80, ' ').replace(
          (80 - bye_title.size()) / 2, bye_title.size(), bye_title);
      io.replace(uintlen_t(7), 80, bye_line);
      return false;
    }
    return true;
  };
  return app;
}

namespace busbank_detail {

inline bool busbank_audit_frames(const std::string &frames,
                                 uintlen_t expect_count, const char *&why) {
  why = "";
  if (frames.size() % busbank_frame_bytes != 0) {
    why = "frame stream is not a whole number of 1951-byte frames";
    return false;
  }
  const uintlen_t count = frames.size() / busbank_frame_bytes;
  if (count != expect_count) {
    why = "frame count mismatch";
    return false;
  }
  for (uintlen_t frame = 0; frame < count; ++frame) {
    const std::string one = frames.substr(
        uintlen_t(frame) * busbank_frame_bytes, busbank_frame_bytes);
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

inline std::string busbank_last_digest(const std::string &frames) {
  if (frames.size() < busbank_frame_bytes)
    return "";
  const std::string last =
      frames.substr(frames.size() - busbank_frame_bytes, busbank_frame_bytes);
  const uintlen_t hit = last.find("[D] ");
  if (hit == std::string::npos)
    return "";
  const uintlen_t end = last.find('\n', hit);
  std::string out = last.substr(hit, end - hit);
  while (!out.empty() && out.back() == ' ')
    out.pop_back();
  return out;
}

inline uint64_t busbank_next(uint64_t &state) noexcept {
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
// the independent oracles : a hand-rolled all-pairs relaxation + BFS
// hop sweep , no shared code with the lib 's Floyd / eccentricity
// kernels
inline void busbank_oracle_all_pairs(const busbank_state_t &st,
                                     int64_t dist[busbank_n][busbank_n]) {
  for (uintlen_t u = 0; u < busbank_n; ++u)
    for (uintlen_t w = 0; w < busbank_n; ++w)
      dist[u][w] = u == w ? 0 : busbank_unreached;
  std::array<uintlen_t, busbank_n> load{};
  busbank_loads(st, load);
  for (uintlen_t k = 0; k < busbank_links; ++k) {
    if (!st.open[k])
      continue;
    const uintlen_t wgt = busbank_weight(load, k);
    const uintlen_t a = busbank_link[k].a;
    const uintlen_t b = busbank_link[k].b;
    if (int64_t(wgt) < dist[a][b])
      dist[a][b] = int64_t(wgt);
    if (int64_t(wgt) < dist[b][a])
      dist[b][a] = int64_t(wgt);
  }
  for (uintlen_t mid = 0; mid < busbank_n; ++mid)
    for (uintlen_t u = 0; u < busbank_n; ++u)
      for (uintlen_t w = 0; w < busbank_n; ++w)
        if (dist[u][mid] < busbank_unreached &&
            dist[mid][w] < busbank_unreached &&
            dist[u][mid] + dist[mid][w] < dist[u][w])
          dist[u][w] = dist[u][mid] + dist[mid][w];
}

inline void busbank_oracle_hops(const busbank_state_t &st,
                                std::array<uintlen_t, busbank_n> &ecc,
                                uintlen_t &diameter, uintlen_t &radius,
                                uintlen_t &centers) {
  std::vector<std::vector<uintlen_t>> rows(busbank_n);
  for (uintlen_t k = 0; k < busbank_links; ++k)
    if (st.open[k]) {
      rows[busbank_link[k].a].push_back(busbank_link[k].b);
      rows[busbank_link[k].b].push_back(busbank_link[k].a);
    }
  for (uintlen_t s = 0; s < busbank_n; ++s) {
    std::array<uintlen_t, busbank_n> level{};
    level.fill(uintlen_t(-1));
    level[s] = 0;
    std::vector<uintlen_t> queue;
    queue.push_back(s);
    uintlen_t far = 0;
    bool all = true;
    for (uintlen_t head = 0; head < queue.size(); ++head) {
      const uintlen_t u = queue[head];
      for (const uintlen_t w : rows[u])
        if (level[w] == uintlen_t(-1)) {
          level[w] = level[u] + 1;
          if (level[w] > far)
            far = level[w];
          queue.push_back(w);
        }
    }
    for (uintlen_t u = 0; u < busbank_n; ++u)
      if (level[u] == uintlen_t(-1))
        all = false;
    ecc[s] = all ? far : none_v;
  }
  diameter = none_v;
  for (uintlen_t u = 0; u < busbank_n; ++u)
    if (ecc[u] != none_v)
      diameter =
          diameter == none_v ? ecc[u] : (ecc[u] > diameter ? ecc[u] : diameter);
  radius = none_v;
  for (uintlen_t u = 0; u < busbank_n; ++u)
    if (ecc[u] != none_v)
      radius = radius == none_v ? ecc[u] : (ecc[u] < radius ? ecc[u] : radius);
  centers = 0;
  if (radius != none_v)
    for (uintlen_t u = 0; u < busbank_n; ++u)
      if (ecc[u] == radius)
        ++centers;
}

} // namespace busbank_detail

// >= 20 deterministic facts : the distance computations AND the
// input-driven transitions .
inline bool run_busbank_facts() noexcept {
  using namespace busbank_detail;
  uintlen_t passed = 0;
  uintlen_t total = 0;
  const char *why = "";
  auto check = [&](const char *desc, bool ok) {
    ++total;
    if (ok)
      ++passed;
    else
      std::printf("busbank fact FAILED: %s\n", desc);
    return ok;
  };
  busbank_state_t st{};
  busbank_load(st);
  busbank_view_t v;
  busbank_recompute(st, v);
  int64_t od[busbank_n][busbank_n];
  busbank_oracle_all_pairs(st, od);
  std::array<uintlen_t, busbank_n> oecc{};
  uintlen_t odiam{}, orad{}, ocent{};
  busbank_oracle_hops(st, oecc, odiam, orad, ocent);
  // F01..F03 the baseline : the lib Floyd agrees with the oracle ,
  // every node reachable
  {
    bool same = true;
    for (uintlen_t u = 0; u < busbank_n; ++u)
      same = same && v.ctrl[u] == od[0][u];
    check("the lib controller row == the oracle row", same);
    uintlen_t reach = 0;
    for (uintlen_t u = 0; u < busbank_n; ++u)
      if (v.ctrl[u] < busbank_unreached)
        ++reach;
    check("every grid node is reachable from the controller", reach == 9);
    check("the baseline digest is pinned",
          busbank_digest(st, v) ==
              std::string("[D] ba p67854 l2047 w19 u0 d4 r2 c1 o0"));
  }
  // F04..F06 the hop sweep : diameter 4 , radius 2 , the center is
  // node 4 alone
  check("the interconnect diameter is the pinned 4", v.diameter == 4);
  check("the interconnect radius is the pinned 2", v.radius == 2);
  check("the center count is 1 ( node 4 )", v.centers == 1);
  check("the hop oracle agrees on diameter/radius/centers",
        v.diameter == odiam && v.radius == orad && v.centers == ocent);
  // F07 the worst bank is b2 at node 8 ( 19 ns )
  check("bank c ( @8 ) is the 19 ns bottleneck", v.worst == 19);
  // F08..F10 three scripted runs whose final frames differ
  {
    std::string fa{}, fb{}, fc{};
    tui_app_t a = make_busbank_app();
    tui_app_t b = make_busbank_app();
    tui_app_t c = make_busbank_app();
    tui_host_t::run_scripted(a, "k", 2, fa);
    tui_host_t::run_scripted(b, "x", 2, fb);
    tui_host_t::run_scripted(c, "t", 2, fc);
    check("script 'k' vs 'x' answer different frame streams", fa != fb);
    check("script 'k' vs 't' answer different frame streams", fa != fc);
    check("script 'x' vs 't' answer different frame streams", fb != fc);
    check("script 'k' audits as 3 clean 24x80 frames",
          busbank_audit_frames(fa, 3, why));
    // F11 bank a moves north to node 3 : the whole row re-answers
    check("bank a moves to node 3",
          busbank_last_digest(fa) ==
              std::string("[D] ba p37854 l2047 w19 u0 d4 r2 c1 o0"));
    // F12 the cursor link ( 0-1 ) goes dark : node 1 and 2 fall behind
    check("link 0 ( R0-R1 ) goes dark",
          busbank_last_digest(fb) ==
              std::string("[D] ba p67854 l2046 w20 u0 d4 r2 c1 o0"));
    // F13 the overlay flips the digest bit
    check("the controller-row overlay flips the digest 's o-bit",
          busbank_last_digest(fc) ==
              std::string("[D] ba p67854 l2047 w19 u0 d4 r2 c1 o1"));
  }
  // F14 a blocked move changes nothing ( bank a is at the west edge )
  {
    std::string fh{};
    tui_app_t a = make_busbank_app();
    tui_host_t::run_scripted(a, "hh", 1, fh);
    check("west is blocked at the grid edge -- no state change",
          busbank_last_digest(fh) ==
              std::string("[D] ba p67854 l2047 w19 u0 d4 r2 c1 o0"));
  }
  // F15 moving the bottleneck bank off node 8 relieves the worst
  {
    std::string fw{};
    tui_app_t a = make_busbank_app();
    tui_host_t::run_scripted(a, "nnh", 1, fw);
    check("bank c ( @8 ) moves west to node 7 : the worst drops",
          busbank_last_digest(fw) ==
              std::string("[D] bc p67754 l2047 w14 u0 d4 r2 c1 o0"));
  }
  // F16 moving it back restores the worst
  {
    std::string fbk{};
    tui_app_t a = make_busbank_app();
    tui_host_t::run_scripted(a, "nnhl", 1, fbk);
    check("bank c moves back east : the baseline worst returns",
          busbank_last_digest(fbk) ==
              std::string("[D] bc p67854 l2047 w19 u0 d4 r2 c1 o0"));
  }
  // F17 darkening all links splits the bus
  {
    busbank_state_t s2{};
    busbank_load(s2);
    s2.open.fill(0);
    busbank_view_t v2;
    busbank_recompute(s2, v2);
    check("all links dark : every bank is unreachable", v2.unreach == 5);
    check("all links dark : the diameter is SPLIT", v2.diameter == none_v);
    check("all links dark : the center list is empty", v2.centers == 0);
    int64_t od2[busbank_n][busbank_n];
    busbank_oracle_all_pairs(s2, od2);
    bool same = true;
    for (uintlen_t u = 0; u < busbank_n; ++u)
      same = same && v2.ctrl[u] == od2[0][u];
    check("the oracle agrees on the dark bus", same);
  }
  // F18 the bank table marks the bottleneck
  {
    std::string f1{};
    tui_app_t a = make_busbank_app();
    tui_host_t::run_scripted(a, "", 1, f1);
    check("the bank table marks the bottleneck bank",
          f1.find("the bottleneck bank") != std::string::npos);
  }
  // F19 unknown keys change nothing
  {
    std::string fz{};
    tui_app_t a = make_busbank_app();
    tui_host_t::run_scripted(a, "zyz", 1, fz);
    check("unknown keys leave the state alone",
          busbank_last_digest(fz) ==
              std::string("[D] ba p67854 l2047 w19 u0 d4 r2 c1 o0"));
  }
  // F20 reset after a scramble
  {
    std::string fr{};
    tui_app_t a = make_busbank_app();
    tui_host_t::run_scripted(a, "nnkjlh[]xx]xtr", 2, fr);
    check("reset after a scramble answers the baseline digest",
          busbank_last_digest(fr) ==
              std::string("[D] ba p67854 l2047 w19 u0 d4 r2 c1 o0"));
  }
  // F21 'q' quits on its own step
  {
    std::string fq{};
    tui_app_t a = make_busbank_app();
    const uintlen_t steps = tui_host_t::run_scripted(a, "q", 0, fq);
    check("'q' quits on its own step ( steps == 0 )", steps == 0);
    check("the quitting step streams no frame", fq.empty());
  }
  // F22..F27 the piped face : the end-to-end audit path , script 'kt'
  {
    tui_app_t a = make_busbank_app();
    tui_host_t host{};
    std::string cap{};
    const uintlen_t steps = host.run_piped(a, "kt", 2, cap);
    check("the piped face takes >= 4 steps", steps >= 4);
    check("the piped capture holds whole frames only",
          cap.size() % busbank_frame_bytes == 0);
    check("the piped capture holds >= 3 frames",
          cap.size() / busbank_frame_bytes >= 3);
    check("the piped capture starts with the clear-screen escape",
          cap.compare(0, 7, "\x1b[2J\x1b[H") == 0);
    check("the piped capture ends with the 'kt' digest",
          cap.size() >= busbank_frame_bytes &&
              busbank_last_digest(cap) ==
                  std::string("[D] ba p37854 l2047 w19 u0 d4 r2 c1 o1"));
  }
  // F28 idle ticks still render
  {
    std::string fe{};
    tui_app_t a = make_busbank_app();
    tui_host_t::run_scripted(a, "", 3, fe);
    check("three idle ticks render three clean frames",
          busbank_audit_frames(fe, 3, why));
  }
  // F29..F31 the cursor walks the 12 links and wraps
  {
    std::string fcw{};
    tui_app_t a = make_busbank_app();
    tui_host_t::run_scripted(a, "]]]]]]]]]]]]]", 1, fcw);
    check("13 cursor steps wrap back to link 0",
          busbank_last_digest(fcw) ==
              std::string("[D] ba p67854 l2047 w19 u0 d4 r2 c1 o0"));
  }
  // F32 the bank select walks the five banks and wraps
  {
    std::string fs{};
    tui_app_t a = make_busbank_app();
    tui_host_t::run_scripted(a, "nnnnn", 1, fs);
    check("5 select steps wrap back to bank a",
          busbank_last_digest(fs) ==
              std::string("[D] ba p67854 l2047 w19 u0 d4 r2 c1 o0"));
  }
  std::printf("busbank facts: %zu/%zu passed\n", size_t(passed), size_t(total));
  return passed == total;
}

// >= 1000 deterministic seeded checks : the lib distance faces vs the
// hand-rolled oracles over random placements and link masks , plus
// whole random key scripts replayed app-vs-model .
inline int run_busbank_selffuzz(uint64_t iters, uint64_t seed) noexcept {
  using namespace busbank_detail;
  uint64_t state = seed ? seed : 0x9e3779b97f4a7c15ULL;
  uintlen_t checks = 0;
  uintlen_t fails = 0;
  const uintlen_t rounds = iters ? uintlen_t(iters) : 1000;
  for (uintlen_t round = 0; round < rounds; ++round) {
    busbank_state_t st{};
    busbank_load(st);
    const uintlen_t moves = uintlen_t(1 + busbank_next(state) % 10u);
    for (uintlen_t i = 0; i < moves; ++i) {
      const uint64_t what = busbank_next(state) % 3u;
      if (what == 0)
        st.pos[busbank_next(state) % busbank_banks] =
            uintlen_t(busbank_next(state) % busbank_n);
      else if (what == 1)
        st.open[busbank_next(state) % busbank_links] =
            static_cast<unsigned char>(busbank_next(state) & 1u);
      else
        st.sel = uintlen_t(busbank_next(state) % busbank_banks);
    }
    busbank_view_t v;
    busbank_recompute(st, v);
    int64_t od[busbank_n][busbank_n];
    busbank_oracle_all_pairs(st, od);
    {
      bool same = true;
      for (uintlen_t u = 0; u < busbank_n; ++u)
        same = same && v.ctrl[u] == od[0][u];
      if (!same) {
        ++fails;
        if (fails <= 3)
          std::printf("busbank fuzz: lib Floyd != oracle Floyd\n");
      }
      ++checks;
    }
    // the worst + unreachable counts against the oracle row
    {
      uintlen_t want_worst = 0;
      uintlen_t want_unreach = 0;
      for (uintlen_t b = 0; b < busbank_banks; ++b) {
        const int64_t d = od[0][st.pos[b]];
        if (d >= busbank_unreached)
          ++want_unreach;
        else if (uintlen_t(d) > want_worst)
          want_worst = uintlen_t(d);
      }
      if (v.worst != want_worst || v.unreach != want_unreach) {
        ++fails;
        if (fails <= 3)
          std::printf("busbank fuzz: worst/unreach mismatch (%zu,%zu) vs "
                      "(%zu,%zu)\n",
                      size_t(v.worst), size_t(v.unreach), size_t(want_worst),
                      size_t(want_unreach));
      }
      ++checks;
    }
    // the hop sweep
    {
      std::array<uintlen_t, busbank_n> oecc{};
      uintlen_t odiam{}, orad{}, ocent{};
      busbank_oracle_hops(st, oecc, odiam, orad, ocent);
      if (v.diameter != odiam || v.radius != orad || v.centers != ocent) {
        ++fails;
        if (fails <= 3)
          std::printf("busbank fuzz: hop mismatch d%zu/%zu r%zu/%zu c%zu/%zu"
                      "\n",
                      size_t(v.diameter), size_t(odiam), size_t(v.radius),
                      size_t(orad), size_t(v.centers), size_t(ocent));
      }
      ++checks;
    }
    // every other round : a random key script , the app vs the model
    if ((round & 1u) == 0u) {
      std::string script{};
      const uintlen_t len = uintlen_t(1 + busbank_next(state) % 24u);
      static const char pool[13] = {'h', 'j', 'k', 'l', 'n', 'p', '[',
                                    ']', 'x', 't', 'r', 'z', 'y'};
      for (uintlen_t i = 0; i < len; ++i)
        script += pool[busbank_next(state) % 13u];
      tui_app_t app = make_busbank_app();
      std::string frames{};
      tui_host_t::run_scripted(app, script, 1, frames);
      // the model : its OWN key rules over its own state
      busbank_state_t m{};
      busbank_load(m);
      for (const char k : script) {
        if (k == 'r') {
          busbank_load(m);
        } else if (k == 't') {
          m.overlay = !m.overlay;
        } else if (k == 'n' || k == 'p') {
          m.sel = k == 'n' ? (m.sel + 1) % busbank_banks
                           : (m.sel + busbank_banks - 1) % busbank_banks;
        } else if (k == '[' || k == ']') {
          m.cursor = k == ']' ? (m.cursor + 1) % busbank_links
                              : (m.cursor + busbank_links - 1) % busbank_links;
        } else if (k == 'x') {
          m.open[m.cursor] =
              static_cast<unsigned char>(m.open[m.cursor] ? 0 : 1);
        } else if (k == 'h' || k == 'j' || k == 'k' || k == 'l') {
          const uintlen_t p = m.pos[m.sel];
          const int r = int(p / 3);
          const int c = int(p % 3);
          const int dr = k == 'k' ? -1 : k == 'j' ? 1 : 0;
          const int dc = k == 'h' ? -1 : k == 'l' ? 1 : 0;
          const int nr = r + dr;
          const int nc = c + dc;
          if (nr >= 0 && nr <= 2 && nc >= 0 && nc <= 2)
            m.pos[m.sel] = uintlen_t(nr * 3 + nc);
        }
      }
      // the model 's expected digest from ITS OWN oracles
      int64_t md[busbank_n][busbank_n];
      busbank_oracle_all_pairs(m, md);
      std::array<uintlen_t, busbank_n> mecc{};
      uintlen_t mdiam{}, mrad{}, mcent{};
      busbank_oracle_hops(m, mecc, mdiam, mrad, mcent);
      uintlen_t mask = 0;
      for (uintlen_t k = 0; k < busbank_links; ++k)
        if (m.open[k])
          mask |= uintlen_t(1) << k;
      uintlen_t mworst = 0;
      uintlen_t munreach = 0;
      for (uintlen_t b = 0; b < busbank_banks; ++b) {
        const int64_t d = md[0][m.pos[b]];
        if (d >= busbank_unreached)
          ++munreach;
        else if (uintlen_t(d) > mworst)
          mworst = uintlen_t(d);
      }
      std::string want = "[D] b";
      want += char('a' + m.sel);
      want += " p";
      for (uintlen_t b = 0; b < busbank_banks; ++b)
        want += char('0' + m.pos[b]);
      want += " l";
      want += std::to_string(unsigned(mask));
      want += " w";
      want += std::to_string(unsigned(mworst));
      want += " u";
      want += std::to_string(unsigned(munreach));
      want += " d";
      want += mdiam == none_v ? "x" : std::to_string(unsigned(mdiam));
      want += " r";
      want += mrad == none_v ? "x" : std::to_string(unsigned(mrad));
      want += " c";
      want += std::to_string(unsigned(mcent));
      want += " o";
      want += std::to_string(unsigned(m.overlay ? 1u : 0u));
      const std::string app_digest = busbank_last_digest(frames);
      if (app_digest != want) {
        ++fails;
        if (fails <= 3)
          std::printf("busbank fuzz: script replay mismatch\n  app   %s\n"
                      "  model %s\n",
                      app_digest.c_str(), want.c_str());
      }
      ++checks;
      if (frames.size() % busbank_frame_bytes != 0) {
        ++fails;
        if (fails <= 3)
          std::printf("busbank fuzz: replay frames not whole\n");
      }
      ++checks;
    }
  }
  std::printf("busbank selffuzz: %zu checks, %zu failed\n", size_t(checks),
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
inline int run_test_graph_users_tui_inter_agent_d_usage_busbank(int argc,
                                                                char **argv) {
  (void)argc;
  (void)argv;
  // ( 0 , 0 ) = the entry 's own defaults ( the rounds count + the golden seed
  // ) .
  return run_busbank_selffuzz(0, 0);
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_GRAPH_TEST_graph_users_tui_inter_agent_d_busbank_FILE_
