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
#ifndef MJZ_SRC_GRAPH_TEST_graph_users_tui_inter_agent_d_gridflow_FILE_
#define MJZ_SRC_GRAPH_TEST_graph_users_tui_inter_agent_d_gridflow_FILE_
#include "../../../../../byte_str/formatting/format.hpp"
#include "../../../../opt/flow.hpp"
#include "../../../tui_host.hpp"

// SYSTEMS-CONSOLE project 2 -- GRIDFLOW ( agent_d , the flow family ) :
// the power-grid dispatcher . a plant bus feeds three generators ,
// eight transmission lines , four substations and four city districts
// into the city bus . every key reconfigures the plant ( a generator
// trips or returns ) , the trunk ( a substation feeder opens or
// closes ) , the demand plan ( normal / heatwave / rolling blackout )
// or the selected line 's capacity , and the Dinic max flow from the
// plant to the city re-answers live : the delivered MW , the per-line
// utilization bars , and the s-t minimum cut ( the lines that bound
// the delivery -- the reinforcement list ) recompute from scratch over
// the live CSR on EVERY keypress . the app state rides the
// std::function 's captures ( cause : the keys ; effect : the frame ) .
namespace mjz::graph_ns::test_ns {
namespace gridflow_detail {

using namespace mjz;
using namespace mjz::graph_ns;
using namespace mjz::graph_ns::opt_ns;

inline constexpr uintlen_t gridflow_n = 13;
inline constexpr uintlen_t gridflow_edges = 17;
inline constexpr uintlen_t gridflow_source = 0;
inline constexpr uintlen_t gridflow_sink = 12;
inline constexpr uintlen_t gridflow_frame_bytes = uintlen_t(7 + 24 * 81);

struct gridflow_edge_t {
  uintlen_t from;
  uintlen_t to;
  uintlen_t base;
};
// 0 = the plant bus , 1..3 the generators , 4..7 the substations ,
// 8..11 the districts , 12 the city bus . edges 0..2 plant->gen ,
// 3..8 gen->sub , 9..12 sub->district trunks , 13..16 the demand .
inline constexpr gridflow_edge_t gridflow_edge[gridflow_edges] = {
    {0, 1, 9},  {0, 2, 7},  {0, 3, 8},  {1, 4, 5},   {1, 5, 4},  {2, 5, 6},
    {2, 6, 3},  {3, 6, 5},  {3, 7, 6},  {4, 8, 6},   {5, 9, 5},  {6, 10, 4},
    {7, 11, 5}, {8, 12, 6}, {9, 12, 5}, {10, 12, 4}, {11, 12, 5}};

inline constexpr const char *const gridflow_edge_name[gridflow_edges] = {
    "PLANT->G1", "PLANT->G2", "PLANT->G3", "G1->S1",   "G1->S2",  "G2->S2",
    "G2->S3",    "G3->S3",    "G3->S4",    "S1->C1",   "S2->C2",  "S3->C3",
    "S4->C4",    "C1->CITY",  "C2->CITY",  "C3->CITY", "C4->CITY"};

inline void gridflow_pad(const std::string &line, std::string &out) noexcept {
  const std::string fixed = line.substr(0, 80);
  out += fixed;
  if (fixed.size() < 80)
    out.append(80 - fixed.size(), ' ');
  out += '\n';
}

template <class StrT>
inline std::string gridflow_std_str(const StrT &s) noexcept {
  return std::string(s.data(), s.data() + s.length());
}

struct gridflow_state_t {
  std::array<unsigned char, 3> gen{};   // generators online
  std::array<unsigned char, 4> trunk{}; // substation feeders closed
  uintlen_t plan{};                     // 0 normal 1 heatwave 2 blackout
  uintlen_t cursor{};                   // over edges 3..16
  std::array<uintlen_t, gridflow_edges> cap{};
  bool overlay{};
  bool quit{};
  uintlen_t tick{};
  std::string msg{"grid nominal -- 19 MW delivered"};
};

inline void gridflow_load(gridflow_state_t &st) noexcept {
  st.gen.fill(1);
  st.trunk.fill(1);
  st.plan = 0;
  st.cursor = 0;
  for (uintlen_t e = 0; e < gridflow_edges; ++e)
    st.cap[e] = gridflow_edge[e].base;
  st.overlay = false;
  st.quit = false;
  st.tick = 0;
  st.msg = "grid nominal -- 19 MW delivered";
}

// the live capacity of one input edge after the keys
inline uintlen_t gridflow_eff_cap(const gridflow_state_t &st,
                                  uintlen_t e) noexcept {
  uintlen_t c = st.cap[e];
  if (e < 3 && !st.gen[e])
    c = 0;
  if (e >= 9 && e <= 12 && !st.trunk[e - 9])
    c = 0;
  if (e >= 13) {
    if (st.plan == 2)
      c = 0;
    else if (st.plan == 1 && st.cap[e] <= 7)
      c = st.cap[e] + 2;
  }
  return c;
}

// the live recompute : the Dinic max flow + the s-t min cut over the
// live capacities -- pure function of the state , no mutation .
struct gridflow_view_t {
  uintlen_t flow{};
  uintlen_t cut_weight{};
  uintlen_t cut_edges{};
  std::array<uintlen_t, gridflow_edges> eflow{};
  std::array<char, gridflow_n> side{};
};

inline void gridflow_recompute(const gridflow_state_t &st,
                               gridflow_view_t &v) noexcept {
  v = gridflow_view_t{};
  std::vector<std::vector<uintlen_t>> rows(gridflow_n);
  std::vector<uintlen_t> eff{};
  for (uintlen_t e = 0; e < gridflow_edges; ++e) {
    rows[gridflow_edge[e].from].push_back(gridflow_edge[e].to);
    eff.push_back(gridflow_eff_cap(st, e));
  }
  const traversal_result_t<> g = make_basic_forest(rows);
  const auto mf =
      calculate_maximum_flow(gridflow_source, gridflow_sink, g, eff);
  v.flow = uintlen_t(mf.flow);
  for (uintlen_t e = 0; e < gridflow_edges; ++e)
    if (e < mf.edge_flow.size())
      v.eflow[e] = mf.edge_flow[e];
  const auto cut = calculate_st_min_cut(gridflow_source, gridflow_sink, g, eff);
  v.cut_weight = uintlen_t(cut.weight);
  for (uintlen_t u = 0; u < gridflow_n; ++u)
    if (u < cut.source_side.size())
      v.side[u] = cut.source_side[u] ? char(1) : char(0);
  v.cut_edges = cut.cut_edges.size();
}

inline std::string gridflow_digest(const gridflow_state_t &st,
                                   const gridflow_view_t &v) noexcept {
  uintlen_t gm = 0;
  for (uintlen_t i = 0; i < 3; ++i)
    gm |= uintlen_t(st.gen[i]) << i;
  uintlen_t tm = 0;
  for (uintlen_t i = 0; i < 4; ++i)
    tm |= uintlen_t(st.trunk[i]) << i;
  std::string out = "[D] f";
  out += std::to_string(unsigned(v.flow));
  out += " k";
  out += std::to_string(unsigned(v.cut_weight));
  out += " g";
  out += std::to_string(unsigned(gm));
  out += " t";
  out += std::to_string(unsigned(tm));
  out += " p";
  out += std::to_string(unsigned(st.plan));
  out += " c";
  out += std::to_string(unsigned(st.cursor));
  out += " u";
  out += std::to_string(unsigned(st.cap[3 + st.cursor]));
  out += " o";
  out += std::to_string(unsigned(st.overlay ? 1u : 0u));
  return out;
}

inline void gridflow_apply_key(gridflow_state_t &st, char key) noexcept {
  if (st.quit)
    return;
  if (key == 'q') {
    st.quit = true;
    return;
  }
  if (key == 'r') {
    gridflow_load(st);
    st.msg = "the grid resets -- every breaker and every plan restored";
    return;
  }
  if (key == 'c') {
    st.overlay = !st.overlay;
    st.msg = st.overlay ? "cut overlay on -- the '!' lines bound the "
                          "delivery"
                        : "cut overlay off";
    return;
  }
  if (key >= '1' && key <= '3') {
    const uintlen_t i = uintlen_t(key - '1');
    st.gen[i] = static_cast<unsigned char>(st.gen[i] ? 0 : 1);
    st.msg = std::string("generator G") + char('1' + i) +
             (st.gen[i] ? " returns to service" : " trips offline");
    return;
  }
  if (key >= '4' && key <= '7') {
    const uintlen_t i = uintlen_t(key - '4');
    st.trunk[i] = static_cast<unsigned char>(st.trunk[i] ? 0 : 1);
    st.msg = std::string("substation feeder S") + char('1' + i) + "->C" +
             char('1' + i) + (st.trunk[i] ? " closes" : " opens");
    return;
  }
  if (key == '8') {
    st.plan = (st.plan + 1) % 3;
    st.msg = st.plan == 0   ? "demand plan : NORMAL"
             : st.plan == 1 ? "demand plan : HEATWAVE (+2 MW per district)"
                            : "demand plan : ROLLING BLACKOUT";
    return;
  }
  if (key == 'n') {
    st.cursor = (st.cursor + 1) % 14;
    st.msg = std::string("line cursor -> ") + gridflow_edge_name[3 + st.cursor];
    return;
  }
  if (key == 'p') {
    st.cursor = (st.cursor + 13) % 14;
    st.msg = std::string("line cursor -> ") + gridflow_edge_name[3 + st.cursor];
    return;
  }
  if (key == 'u' || key == 'd') {
    uintlen_t &c = st.cap[3 + st.cursor];
    if (key == 'u' && c < 9) {
      ++c;
      st.msg = std::string(gridflow_edge_name[3 + st.cursor]) + " uprated to " +
               std::to_string(unsigned(c)) + " MW";
    } else if (key == 'd' && c > 0) {
      --c;
      st.msg = std::string(gridflow_edge_name[3 + st.cursor]) + " derated to " +
               std::to_string(unsigned(c)) + " MW";
    } else {
      st.msg = key == 'u' ? "that line is already at the 9 MW ceiling"
                          : "that line is already dark ( 0 MW )";
    }
    return;
  }
  // unknown keys are ignored ( no state , no flash )
}

inline void gridflow_render(const gridflow_state_t &st,
                            std::string &out) noexcept {
  out.clear();
  out += "\x1b[2J\x1b[H";
  const char pulse[4] = {'|', '/', '-', '\\'};
  std::string title = "GRIDFLOW -- power dispatch console ";
  title += pulse[st.tick % 4];
  gridflow_pad(std::string(80, ' ').replace((80 - title.size()) / 2,
                                            title.size(), title),
               out);
  gridflow_pad(" keys: 1-3 gens  4-7 feeders  8=plan  n/p cursor  u/d rate"
               "  c=cut  r=reset  q=quit",
               out);
  gridflow_view_t v;
  gridflow_recompute(st, v);
  std::string hud = gridflow_std_str(mjz::bstr_ns::format_ns::format(
      mjz::bstr_ns::format_ns::fmt_litteral_ns::operator_fmt<
          version_t{},
          " delivered {} MW   min cut {} MW over {} lines   plan {}   "
          "line cursor {}">(),
      unsigned(v.flow), unsigned(v.cut_weight), unsigned(v.cut_edges),
      unsigned(st.plan), unsigned(st.cursor)));
  gridflow_pad(hud, out);
  gridflow_pad(std::string(" >> ") + st.msg.substr(0, 72), out);
  for (uintlen_t e = 0; e < gridflow_edges; ++e) {
    const uintlen_t c = gridflow_eff_cap(st, e);
    const uintlen_t f = v.eflow[e];
    std::string line = " ";
    line += char(e < 10 ? '0' + e : 'a' + e - 10);
    line += " ";
    line += gridflow_edge_name[e];
    line += " cap ";
    line += char('0' + c);
    line += " flow ";
    line += char('0' + f);
    line += " [";
    for (uintlen_t i = 0; i < 8; ++i)
      line += (f * 8 >= (i + 1) * c && f != 0) ? char('#') : char('.');
    line += "]";
    if (st.overlay && v.side[gridflow_edge[e].from] == 1 &&
        v.side[gridflow_edge[e].to] == 0)
      line += " ! bounds the delivery";
    else if (c == 0)
      line += " OUT";
    line += (3 + st.cursor == e) ? "  <== selected" : "";
    gridflow_pad(line, out);
  }
  gridflow_pad(" " + gridflow_digest(st, v), out);
  gridflow_pad(" legend: gens G1-G3  subs S1-S4  districts C1-C4  ! a "
               "min-cut line  <== the selected line",
               out);
  while (out.size() < gridflow_frame_bytes)
    gridflow_pad("", out);
  out.resize(gridflow_frame_bytes);
}

} // namespace gridflow_detail

// the app face : the closure 's captures ARE the state .
inline tui_app_t make_gridflow_app() noexcept {
  gridflow_detail::gridflow_state_t st{};
  gridflow_detail::gridflow_load(st);
  tui_app_t app{};
  app.step = [st](std::string &io) mutable {
    for (const char key : io)
      gridflow_detail::gridflow_apply_key(st, key);
    ++st.tick;
    gridflow_detail::gridflow_render(st, io);
    if (st.quit) {
      const std::string bye_title =
          "GRIDFLOW closed -- the city keeps its lights on";
      const std::string bye_line = std::string(80, ' ').replace(
          (80 - bye_title.size()) / 2, bye_title.size(), bye_title);
      io.replace(uintlen_t(7), 80, bye_line);
      return false;
    }
    return true;
  };
  return app;
}

namespace gridflow_detail {

inline bool gridflow_audit_frames(const std::string &frames,
                                  uintlen_t expect_count, const char *&why) {
  why = "";
  if (frames.size() % gridflow_frame_bytes != 0) {
    why = "frame stream is not a whole number of 1951-byte frames";
    return false;
  }
  const uintlen_t count = frames.size() / gridflow_frame_bytes;
  if (count != expect_count) {
    why = "frame count mismatch";
    return false;
  }
  for (uintlen_t frame = 0; frame < count; ++frame) {
    const std::string one = frames.substr(
        uintlen_t(frame) * gridflow_frame_bytes, gridflow_frame_bytes);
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

inline std::string gridflow_last_digest(const std::string &frames) {
  if (frames.size() < gridflow_frame_bytes)
    return "";
  const std::string last =
      frames.substr(frames.size() - gridflow_frame_bytes, gridflow_frame_bytes);
  const uintlen_t hit = last.find("[D] ");
  if (hit == std::string::npos)
    return "";
  const uintlen_t end = last.find('\n', hit);
  std::string out = last.substr(hit, end - hit);
  while (!out.empty() && out.back() == ' ')
    out.pop_back();
  return out;
}

inline uint64_t gridflow_next(uint64_t &state) noexcept {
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
// the independent oracle : a plain Edmonds-Karp max flow over the 17
// edges with its OWN residual BFS -- no shared code with the lib 's
// Dinic path , and the residual side comes out of it for free .
struct gridflow_ek_t {
  uintlen_t cap[gridflow_n][gridflow_n] = {};
  uintlen_t value{};
  std::array<char, gridflow_n> side{};

  void run(const uintlen_t *eff) {
    for (uintlen_t u = 0; u < gridflow_n; ++u)
      for (uintlen_t w = 0; w < gridflow_n; ++w)
        cap[u][w] = 0;
    for (uintlen_t e = 0; e < gridflow_edges; ++e)
      cap[gridflow_edge[e].from][gridflow_edge[e].to] = eff[e];
    value = 0;
    for (;;) {
      uintlen_t from[gridflow_n];
      for (uintlen_t u = 0; u < gridflow_n; ++u)
        from[u] = uintlen_t(-1);
      std::vector<uintlen_t> queue;
      queue.push_back(gridflow_source);
      from[gridflow_source] = gridflow_source;
      while (!queue.empty() && from[gridflow_sink] == uintlen_t(-1)) {
        const uintlen_t u = queue.front();
        queue.erase(queue.begin());
        for (uintlen_t v = 0; v < gridflow_n; ++v)
          if (from[v] == uintlen_t(-1) && cap[u][v] > 0) {
            from[v] = u;
            queue.push_back(v);
          }
      }
      if (from[gridflow_sink] == uintlen_t(-1))
        break;
      uintlen_t bottleneck = uintlen_t(-1);
      for (uintlen_t v = gridflow_sink; v != gridflow_source; v = from[v]) {
        const uintlen_t u = from[v];
        if (cap[u][v] < bottleneck)
          bottleneck = cap[u][v];
      }
      for (uintlen_t v = gridflow_sink; v != gridflow_source; v = from[v]) {
        const uintlen_t u = from[v];
        cap[u][v] -= bottleneck;
        cap[v][u] += bottleneck;
      }
      value += bottleneck;
    }
    // the residual source side : the honest min-cut S side
    for (uintlen_t u = 0; u < gridflow_n; ++u)
      side[u] = 0;
    std::vector<uintlen_t> stack;
    stack.push_back(gridflow_source);
    side[gridflow_source] = 1;
    while (!stack.empty()) {
      const uintlen_t u = stack.back();
      stack.pop_back();
      for (uintlen_t v = 0; v < gridflow_n; ++v)
        if (cap[u][v] > 0 && !side[v]) {
          side[v] = 1;
          stack.push_back(v);
        }
    }
  }
};

} // namespace gridflow_detail

// >= 20 deterministic facts : the flow computations AND the input-driven
// transitions .
inline bool run_gridflow_facts() noexcept {
  using namespace gridflow_detail;
  uintlen_t passed = 0;
  uintlen_t total = 0;
  const char *why = "";
  auto check = [&](const char *desc, bool ok) {
    ++total;
    if (ok)
      ++passed;
    else
      std::printf("gridflow fact FAILED: %s\n", desc);
    return ok;
  };
  gridflow_state_t st{};
  gridflow_load(st);
  gridflow_view_t v;
  gridflow_recompute(st, v);
  std::vector<uintlen_t> eff{};
  for (uintlen_t e = 0; e < gridflow_edges; ++e)
    eff.push_back(gridflow_eff_cap(st, e));
  gridflow_ek_t ek{};
  ek.run(eff.data());
  // F01 the baseline : the lib Dinic value equals the Edmonds-Karp
  // oracle and the pinned 19 MW
  check("baseline delivery == EK oracle", v.flow == ek.value);
  check("baseline delivery is the pinned 19 MW", v.flow == 19);
  // F02 max-flow min-cut : the cut weight equals the flow value
  check("min cut weight == max flow", v.cut_weight == v.flow);
  // F03 the source rides the cut 's source side , the city does not
  check("the plant is on the cut 's source side", v.side[0] == 1);
  check("the city is on the cut 's far side", v.side[12] == 0);
  // F04 the cut side matches the oracle 's residual reachability
  {
    bool same = true;
    for (uintlen_t u = 0; u < gridflow_n; ++u)
      same = same && v.side[u] == ek.side[u];
    check("the lib cut side == the EK residual side", same);
  }
  // F05 flow conservation at every mid node
  {
    bool cons = true;
    for (uintlen_t u = 1; u + 1 < gridflow_n; ++u) {
      uintlen_t in = 0;
      uintlen_t wout = 0;
      for (uintlen_t e = 0; e < gridflow_edges; ++e) {
        if (gridflow_edge[e].to == u)
          in += v.eflow[e];
        if (gridflow_edge[e].from == u)
          wout += v.eflow[e];
      }
      cons = cons && in == wout;
    }
    check("flow conserves at every generator/sub/district", cons);
  }
  // F06 no line carries more than its live capacity
  {
    bool bound = true;
    for (uintlen_t e = 0; e < gridflow_edges; ++e)
      bound = bound && v.eflow[e] <= gridflow_eff_cap(st, e);
    check("every line 's flow <= its live capacity", bound);
  }
  // F07 the pinned baseline digest
  check("the baseline digest is pinned",
        gridflow_digest(st, v) ==
            std::string("[D] f19 k19 g7 t15 p0 c0 u5 o0"));
  // F08..F10 three scripted runs whose final frames differ
  {
    std::string fa{}, fb{}, fc{};
    tui_app_t a = make_gridflow_app();
    tui_app_t b = make_gridflow_app();
    tui_app_t c = make_gridflow_app();
    tui_host_t::run_scripted(a, "1", 2, fa);
    tui_host_t::run_scripted(b, "4", 2, fb);
    tui_host_t::run_scripted(c, "8", 2, fc);
    check("script '1' vs '4' answer different frame streams", fa != fb);
    check("script '1' vs '8' answer different frame streams", fa != fc);
    check("script '4' vs '8' answer different frame streams", fb != fc);
    check("script '1' audits as 3 clean 24x80 frames",
          gridflow_audit_frames(fa, 3, why));
    // F11 G1 trips : district C1 loses its only feed ( 19 -> 14 )
    check("G1 offline drops the delivery to 14 MW",
          gridflow_last_digest(fa) ==
              std::string("[D] f14 k14 g6 t15 p0 c0 u5 o0"));
    // F12 the S1->C1 feeder opens : the same 14 MW by another cause
    check("feeder 4 opens : the delivery drops to 14",
          gridflow_last_digest(fb) ==
              std::string("[D] f14 k14 g7 t14 p0 c0 u5 o0"));
    // F13 the heatwave plan : +2 MW of demand , still 19 delivered
    // ( the plant lines were not the binding cut )
    check("heatwave demand : the delivery stays 19",
          gridflow_last_digest(fc) ==
              std::string("[D] f19 k19 g7 t15 p1 c0 u5 o0"));
  }
  // F14 two plan steps = the rolling blackout : zero delivery
  {
    std::string fbb{};
    tui_app_t a = make_gridflow_app();
    tui_host_t::run_scripted(a, "88", 1, fbb);
    check("the rolling blackout answers 0 MW",
          gridflow_last_digest(fbb) ==
              std::string("[D] f0 k0 g7 t15 p2 c0 u5 o0"));
  }
  // F15 uprating the G1->S1 line to 6 MW lifts the delivery to 20
  {
    std::string fu{};
    tui_app_t a = make_gridflow_app();
    tui_host_t::run_scripted(a, "u", 1, fu);
    check("uprating G1->S1 to 6 MW lifts the delivery to 20",
          gridflow_last_digest(fu) ==
              std::string("[D] f20 k20 g7 t15 p0 c0 u6 o0"));
  }
  // F16 derating it back down returns to 19
  {
    std::string fd2{};
    tui_app_t a = make_gridflow_app();
    tui_host_t::run_scripted(a, "ud", 1, fd2);
    check("derating G1->S1 back to 5 MW returns 19",
          gridflow_last_digest(fd2) ==
              std::string("[D] f19 k19 g7 t15 p0 c0 u5 o0"));
  }
  // F17 the cursor moves over the 14 lines and wraps
  {
    std::string fnn{};
    tui_app_t a = make_gridflow_app();
    tui_host_t::run_scripted(a, "nnnnnnnnnnnnnnn", 1, fnn);
    check("15 cursor steps wrap back to line 1",
          gridflow_last_digest(fnn) ==
              std::string("[D] f19 k19 g7 t15 p0 c1 u4 o0"));
  }
  // F18 unknown keys change nothing
  {
    std::string fz{};
    tui_app_t a = make_gridflow_app();
    tui_host_t::run_scripted(a, "zX ", 1, fz);
    check("unknown keys leave the state alone",
          gridflow_last_digest(fz) ==
              std::string("[D] f19 k19 g7 t15 p0 c0 u5 o0"));
  }
  // F19 reset after a scramble
  {
    std::string fr{};
    tui_app_t a = make_gridflow_app();
    tui_host_t::run_scripted(a, "1234udnn8r", 2, fr);
    check("reset after a scramble answers the baseline digest",
          gridflow_last_digest(fr) ==
              std::string("[D] f19 k19 g7 t15 p0 c0 u5 o0"));
  }
  // F20 'q' quits on its own step
  {
    std::string fq{};
    tui_app_t a = make_gridflow_app();
    const uintlen_t steps = tui_host_t::run_scripted(a, "q", 0, fq);
    check("'q' quits on its own step ( steps == 0 )", steps == 0);
    check("the quitting step streams no frame", fq.empty());
  }
  // F21..F26 the piped face : the end-to-end audit path , script '1un'
  {
    tui_app_t a = make_gridflow_app();
    tui_host_t host{};
    std::string cap{};
    const uintlen_t steps = host.run_piped(a, "1un", 2, cap);
    check("the piped face takes >= 4 steps", steps >= 4);
    check("the piped capture holds whole frames only",
          cap.size() % gridflow_frame_bytes == 0);
    check("the piped capture holds >= 3 frames",
          cap.size() / gridflow_frame_bytes >= 3);
    check("the piped capture starts with the clear-screen escape",
          cap.compare(0, 7, "\x1b[2J\x1b[H") == 0);
    check("the piped capture ends with the '1un' digest",
          cap.size() >= gridflow_frame_bytes &&
              gridflow_last_digest(cap) ==
                  std::string("[D] f14 k14 g6 t15 p0 c1 u4 o0"));
  }
  // F27 idle ticks still render
  {
    std::string fe{};
    tui_app_t a = make_gridflow_app();
    tui_host_t::run_scripted(a, "", 3, fe);
    check("three idle ticks render three clean frames",
          gridflow_audit_frames(fe, 3, why));
  }
  // F28 every generator down : zero delivery , the plant is an island
  {
    gridflow_state_t s2{};
    gridflow_load(s2);
    s2.gen.fill(0);
    gridflow_view_t v2;
    gridflow_recompute(s2, v2);
    check("all generators down : 0 MW", v2.flow == 0);
    check("all generators down : the cut side is the plant alone",
          v2.side[0] == 1 && v2.side[1] == 0 && v2.side[2] == 0);
  }
  // F29 the overlay key flips the digest bit
  {
    std::string fo{};
    tui_app_t a = make_gridflow_app();
    tui_host_t::run_scripted(a, "c", 1, fo);
    check("the cut overlay flips the digest 's o-bit",
          gridflow_last_digest(fo) ==
              std::string("[D] f19 k19 g7 t15 p0 c0 u5 o1"));
  }
  std::printf("gridflow facts: %zu/%zu passed\n", size_t(passed),
              size_t(total));
  return passed == total;
}

// >= 1000 deterministic seeded checks : the lib flow + cut faces vs
// the Edmonds-Karp oracle over random reconfigurations , plus whole
// random key scripts replayed app-vs-model .
inline int run_gridflow_selffuzz(uint64_t iters, uint64_t seed) noexcept {
  using namespace gridflow_detail;
  uint64_t state = seed ? seed : 0x9e3779b97f4a7c15ULL;
  uintlen_t checks = 0;
  uintlen_t fails = 0;
  const uintlen_t rounds = iters ? uintlen_t(iters) : 1000;
  for (uintlen_t round = 0; round < rounds; ++round) {
    gridflow_state_t st{};
    st.gen.fill(1);
    st.trunk.fill(1);
    st.plan = 0;
    st.cursor = 0;
    for (uintlen_t e = 0; e < gridflow_edges; ++e)
      st.cap[e] = gridflow_edge[e].base;
    const uintlen_t hits = uintlen_t(1 + gridflow_next(state) % 8u);
    for (uintlen_t i = 0; i < hits; ++i) {
      const uint64_t what = gridflow_next(state) % 4u;
      if (what == 0)
        st.gen[gridflow_next(state) % 3u] =
            static_cast<unsigned char>(gridflow_next(state) & 1u);
      else if (what == 1)
        st.trunk[gridflow_next(state) % 4u] =
            static_cast<unsigned char>(gridflow_next(state) & 1u);
      else if (what == 2)
        st.plan = uintlen_t(gridflow_next(state) % 3u);
      else
        st.cap[3 + uintlen_t(gridflow_next(state) % 14u)] =
            uintlen_t(gridflow_next(state) % 10u);
    }
    gridflow_view_t v;
    gridflow_recompute(st, v);
    std::vector<uintlen_t> eff{};
    for (uintlen_t e = 0; e < gridflow_edges; ++e)
      eff.push_back(gridflow_eff_cap(st, e));
    gridflow_ek_t ek{};
    ek.run(eff.data());
    if (v.flow != ek.value) {
      ++fails;
      if (fails <= 3)
        std::printf("gridflow fuzz: value mismatch %zu vs %zu\n",
                    size_t(v.flow), size_t(ek.value));
    }
    ++checks;
    if (v.cut_weight != v.flow || v.cut_weight != ek.value) {
      ++fails;
      if (fails <= 3)
        std::printf("gridflow fuzz: cut weight != flow\n");
    }
    ++checks;
    bool side_ok = v.side[0] == 1 && v.side[12] == 0;
    for (uintlen_t u = 0; u < gridflow_n; ++u)
      side_ok = side_ok && v.side[u] == ek.side[u];
    if (!side_ok) {
      ++fails;
      if (fails <= 3)
        std::printf("gridflow fuzz: cut side mismatch\n");
    }
    ++checks;
    // the crossing lines of the lib side sum to the cut weight
    uintlen_t cross = 0;
    for (uintlen_t e = 0; e < gridflow_edges; ++e)
      if (v.side[gridflow_edge[e].from] == 1 &&
          v.side[gridflow_edge[e].to] == 0)
        cross += gridflow_eff_cap(st, e);
    if (cross != v.cut_weight) {
      ++fails;
      if (fails <= 3)
        std::printf("gridflow fuzz: crossing sum %zu != cut weight %zu\n",
                    size_t(cross), size_t(v.cut_weight));
    }
    ++checks;
    // conservation + capacity bounds
    bool cons = true;
    for (uintlen_t u = 1; u + 1 < gridflow_n; ++u) {
      uintlen_t in = 0;
      uintlen_t wout = 0;
      for (uintlen_t e = 0; e < gridflow_edges; ++e) {
        if (gridflow_edge[e].to == u)
          in += v.eflow[e];
        if (gridflow_edge[e].from == u)
          wout += v.eflow[e];
      }
      cons = cons && in == wout;
    }
    bool bound = true;
    for (uintlen_t e = 0; e < gridflow_edges; ++e)
      bound = bound && v.eflow[e] <= gridflow_eff_cap(st, e);
    if (!cons || !bound) {
      ++fails;
      if (fails <= 3)
        std::printf("gridflow fuzz: conservation %d bounds %d\n", int(cons),
                    int(bound));
    }
    checks += 2;
    // every other round : a random key script , the app vs the model
    if ((round & 1u) == 0u) {
      std::string script{};
      const uintlen_t len = uintlen_t(1 + gridflow_next(state) % 24u);
      static const char pool[19] = {'1', '2', '3', '4', '5', '6', '7',
                                    '8', 'n', 'p', 'u', 'd', 'c', 'r',
                                    'z', 'x', '9', '0', ' '};
      for (uintlen_t i = 0; i < len; ++i)
        script += pool[gridflow_next(state) % 19u];
      tui_app_t app = make_gridflow_app();
      std::string frames{};
      tui_host_t::run_scripted(app, script, 1, frames);
      // the model : its OWN key rules over its own state ( no shared
      // apply_key ) , its flow through the EK oracle
      gridflow_state_t m{};
      m.gen.fill(1);
      m.trunk.fill(1);
      m.plan = 0;
      m.cursor = 0;
      for (uintlen_t e = 0; e < gridflow_edges; ++e)
        m.cap[e] = gridflow_edge[e].base;
      m.overlay = false;
      for (const char k : script) {
        if (k == 'r') {
          m.gen.fill(1);
          m.trunk.fill(1);
          m.plan = 0;
          m.cursor = 0;
          for (uintlen_t e = 0; e < gridflow_edges; ++e)
            m.cap[e] = gridflow_edge[e].base;
          m.overlay = false;
        } else if (k == 'c') {
          m.overlay = !m.overlay;
        } else if (k >= '1' && k <= '3') {
          const uintlen_t i = uintlen_t(k - '1');
          m.gen[i] = static_cast<unsigned char>(m.gen[i] ? 0 : 1);
        } else if (k >= '4' && k <= '7') {
          const uintlen_t i = uintlen_t(k - '4');
          m.trunk[i] = static_cast<unsigned char>(m.trunk[i] ? 0 : 1);
        } else if (k == '8') {
          m.plan = (m.plan + 1) % 3;
        } else if (k == 'n') {
          m.cursor = (m.cursor + 1) % 14;
        } else if (k == 'p') {
          m.cursor = (m.cursor + 13) % 14;
        } else if (k == 'u' || k == 'd') {
          uintlen_t &c = m.cap[3 + m.cursor];
          if (k == 'u' && c < 9)
            ++c;
          else if (k == 'd' && c > 0)
            --c;
        }
      }
      // the model 's expected flow runs through the EK oracle
      std::vector<uintlen_t> meff{};
      for (uintlen_t e = 0; e < gridflow_edges; ++e)
        meff.push_back(gridflow_eff_cap(m, e));
      gridflow_ek_t mek{};
      mek.run(meff.data());
      uintlen_t gm = 0;
      for (uintlen_t i = 0; i < 3; ++i)
        gm |= uintlen_t(m.gen[i]) << i;
      uintlen_t tm = 0;
      for (uintlen_t i = 0; i < 4; ++i)
        tm |= uintlen_t(m.trunk[i]) << i;
      std::string want = "[D] f";
      want += std::to_string(unsigned(mek.value));
      want += " k";
      want += std::to_string(unsigned(mek.value));
      want += " g";
      want += std::to_string(unsigned(gm));
      want += " t";
      want += std::to_string(unsigned(tm));
      want += " p";
      want += std::to_string(unsigned(m.plan));
      want += " c";
      want += std::to_string(unsigned(m.cursor));
      want += " u";
      want += std::to_string(unsigned(m.cap[3 + m.cursor]));
      want += " o";
      want += std::to_string(unsigned(m.overlay ? 1u : 0u));
      const std::string app_digest = gridflow_last_digest(frames);
      if (app_digest != want) {
        ++fails;
        if (fails <= 3)
          std::printf("gridflow fuzz: script replay mismatch\n  app   %s"
                      "\n  model %s\n",
                      app_digest.c_str(), want.c_str());
      }
      ++checks;
      if (frames.size() % gridflow_frame_bytes != 0) {
        ++fails;
        if (fails <= 3)
          std::printf("gridflow fuzz: replay frames not whole\n");
      }
      ++checks;
    }
  }
  std::printf("gridflow selffuzz: %zu checks, %zu failed\n", size_t(checks),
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
inline int run_test_graph_users_tui_inter_agent_d_usage_gridflow(int argc,
                                                                 char **argv) {
  (void)argc;
  (void)argv;
  // ( 0 , 0 ) = the entry 's own defaults ( the rounds count + the golden seed
  // ) .
  return run_gridflow_selffuzz(0, 0);
}
} // namespace mjz::graph_ns::test_ns

#endif // MJZ_SRC_GRAPH_TEST_graph_users_tui_inter_agent_d_gridflow_FILE_
